"""Local-only Mopbot serial dashboard. UI heartbeat is required for MCU heartbeat."""
import argparse
import atexit
from collections import deque
import csv
from datetime import datetime
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import math
from pathlib import Path
import secrets
import threading
import time
from urllib.parse import urlparse, parse_qs
import webbrowser

from protocol import SPEC, command, decode, frame

HERE = Path(__file__).resolve().parent
TOKEN = secrets.token_urlsafe(24)
CONFIG_BY_NAME = {k["name"]: k for k in SPEC["config"]}

class Bridge:
    def __init__(self, demo=False):
        self.lock = threading.RLock()
        self.write_lock = threading.RLock()
        self.serial = None
        self.demo = demo
        self.connected = False
        self.port = "Demo / simulated" if demo else ""
        self.latest = {}
        self.config = [k["default"] for k in SPEC["config"]]
        self.events = deque(maxlen=100)
        self.history = deque(maxlen=1800)
        self.sequence = 1
        self.packet_id = 0
        self.last_rx = 0.0
        self.browser_alive = 0.0
        self.control_enabled = False
        self.closed = False
        self.log_file = self.csv_file = self.csv_writer = None
        self.recording = False
        self.log_path = ""
        self.crc_errors = 0
        self.pending = {}
        self.demo_state = 1
        self.demo_fault = 0
        self.demo_started = time.monotonic()
        self.thread = threading.Thread(target=self.worker, daemon=True)
        self.thread.start()

    def event(self, message):
        with self.lock:
            self.events.append({"time": datetime.now().strftime("%H:%M:%S"), "text": str(message)})

    def ports(self):
        if self.demo:
            return [{"device": "demo", "description": "Simulated robot — no hardware"}]
        from serial.tools import list_ports
        return [{"device": p.device, "description": p.description} for p in list_ports.comports()]

    def connect(self, port):
        if type(port) is not str or not port or len(port) > 100:
            raise ValueError("Select a serial port")
        self.disconnect()
        if self.demo:
            with self.lock:
                self.connected = True
                self.port = "Demo / simulated"
            self.event("Connected to DEMO. Values are simulated.")
            return
        import serial
        device = serial.Serial(port=None, baudrate=115200, timeout=0.04, write_timeout=0.15)
        device.dtr = False
        device.rts = False
        device.port = port
        device.open()
        with self.lock:
            self.serial = device
            self.port = port
            self.connected = True
            self.latest = {}
            self.last_rx = 0
            self.browser_alive = 0
            self.control_enabled = False
            self.history.clear()
        self.event(f"Serial open: {port}, 115200 baud. Waiting for MOPBOT telemetry.")

    def disconnect(self, expected=None):
        with self.write_lock:
            with self.lock:
                if expected is not None and self.serial is not expected:
                    return
            self.stop()
            with self.lock:
                device, self.serial = self.serial, None
                self.connected = False
                self.control_enabled = False
                self.browser_alive = 0
                self.pending.clear()
                if device:
                    device.close()
            self.record(False)

    def send(self, op, a=0, b=0, c=0):
        with self.write_lock:
            with self.lock:
                if not self.connected:
                    raise ValueError("Not connected")
                seq = self.sequence
                self.sequence = (seq + 1) & 0xFFFFFFFF
                packet = command(seq, op, a, b, c)
                device = self.serial
                self.pending[seq] = (time.monotonic(), op)
            if self.demo:
                self.demo_command(seq, op, a, b, c)
            elif device:
                device.write(packet)
            else:
                raise ValueError("Serial port closed")
        return seq

    def stop(self):
        with self.lock:
            self.control_enabled = False
            device = self.serial
            connected = self.connected
        try:
            if device:
                with self.write_lock:
                    device.write(b"\x18\x18\x18")
            if connected:
                self.send(1)
        except (OSError, ValueError) as exc:
            self.event(f"Stop write unavailable: {exc}; MCU heartbeat timeout remains active.")

    def alive(self, enabled):
        with self.lock:
            was = self.control_enabled
            self.control_enabled = bool(enabled)
            self.browser_alive = time.monotonic()
        if was and not enabled:
            self.stop()

    def act(self, action, data):
        operations = {"start": 2, "clear": 3, "calibrate": 7, "reinitialize": 8, "config": 6}
        if action == "stop":
            self.stop()
            return None
        with self.lock:
            fresh = time.monotonic() - self.last_rx < 0.75
            permitted = self.control_enabled and time.monotonic() - self.browser_alive < 0.5
        if action in ("start", "manual", "calibrate") and not (fresh and permitted):
            raise ValueError("Enable live control with fresh telemetry and keep this page visible")
        if action == "manual":
            return self.send(4, int(data["left"]), int(data["right"]), 0)
        if action == "set":
            key = CONFIG_BY_NAME.get(data.get("name"))
            value = data.get("value")
            if key is None or type(value) is not int or not key["min"] <= value <= key["max"]:
                raise ValueError("Setting outside allowed range")
            return self.send(5, key["id"], value, 0)
        if action not in operations:
            raise ValueError("Unknown action")
        return self.send(operations[action])

    def accept(self, packet):
        now = time.monotonic()
        with self.lock:
            kind = packet["type"]
            if kind == "t":
                self.latest = packet
                self.last_rx = now
                reported = packet.get("rx_seq", 0)
                if 0 <= reported < 0xFFFFFF00:
                    self.sequence = max(self.sequence, reported + 1)
                self.packet_id += 1
                self.history.append({"id": self.packet_id, "data": packet})
                if self.recording:
                    self.log_file.write(json.dumps({"host_time": datetime.now().isoformat(), "data": packet}) + "\n")
                    flat = self.flatten(packet)
                    if self.csv_writer is None:
                        self.csv_writer = csv.DictWriter(self.csv_file, fieldnames=list(flat))
                        self.csv_writer.writeheader()
                    self.csv_writer.writerow(flat)
                    self.log_file.flush()
                    self.csv_file.flush()
            elif kind == "cfg":
                values = packet.get("values")
                if isinstance(values, list) and len(values) == len(SPEC["config"]) and all(type(v) is int for v in values):
                    self.config = values
            elif kind == "ack":
                pending = self.pending.pop(packet.get("seq"), None)
                if pending and pending[1] != 0:
                    errors = {1:"old/repeated sequence", 2:"wrong mode; stop first", 3:"start/calibration conditions not met", 4:"fault cause still present", 5:"invalid setting/argument"}
                    self.event(f"Command {packet['seq']}: " + ("accepted" if packet.get("ok") else "rejected — " + errors.get(packet.get("error"), "unknown error")))

    @staticmethod
    def flatten(packet):
        flat = {"host_time": datetime.now().isoformat()}
        for k, v in packet.items():
            if isinstance(v, list):
                flat.update({f"{k}_{i}": x for i, x in enumerate(v)})
            else:
                flat[k] = v
        return flat

    def record(self, enabled):
        with self.lock:
            if self.log_file:
                self.log_file.close()
                self.csv_file.close()
            self.log_file = self.csv_file = self.csv_writer = None
            self.recording = False
            if enabled:
                path = HERE / "logs"
                path.mkdir(exist_ok=True)
                stem = datetime.now().strftime("mopbot_%Y%m%d_%H%M%S_%f")
                self.log_file = (path / (stem + ".jsonl")).open("w", encoding="utf-8")
                self.csv_file = (path / (stem + ".csv")).open("w", encoding="utf-8", newline="")
                self.log_path = str(path / stem)
                self.recording = True

    def profile_save(self):
        with self.lock:
            values = list(self.config)
            if self.latest.get("floor"):
                values[22:24] = self.latest["floor"]
            saved = {k["name"]: values[k["id"]] for k in SPEC["config"]}
        (HERE / "profile.json").write_text(json.dumps({"v": 1, "values": saved}, indent=2) + "\n")
        self.event("Profile saved on laptop. Recheck floor calibration after changing height/surface.")

    def profile_load(self):
        saved = json.loads((HERE / "profile.json").read_text())
        if saved.get("v") != 1 or not isinstance(saved.get("values"), dict):
            raise ValueError("Invalid profile")
        with self.lock:
            if self.latest.get("state") not in (1, 5, 7):
                raise ValueError("Stop the robot before loading settings")
        for key in SPEC["config"]:
            value = saved["values"].get(key["name"])
            if type(value) is not int or not key["min"] <= value <= key["max"]:
                raise ValueError("Invalid profile setting: " + key["name"])
        self.stop()
        # Pace writes so the MCU RX ring is not flooded; acknowledgements remain visible.
        for key in SPEC["config"]:
            self.act("set", {"name": key["name"], "value": saved["values"][key["name"]]})
            time.sleep(0.025)
        self.send(6)

    def snapshot(self, after=0):
        with self.lock:
            return {"connected": self.connected, "port": self.port, "demo": self.demo,
                    "telemetry_age": round(time.monotonic() - self.last_rx, 3) if self.last_rx else None,
                    "latest": self.latest, "config": self.config,
                    "packets": [p for p in self.history if p["id"] > after][-30:],
                    "events": list(self.events)[-30:], "recording": self.recording,
                    "log_path": self.log_path, "crc_errors": self.crc_errors,
                    "control_enabled": self.control_enabled, "packet_id": self.packet_id}

    def demo_command(self, seq, op, a, b, c):
        error = 0
        if op == 1:
            self.demo_state = 5
        elif op == 2:
            if not self.config[22] or not self.config[23]: error = 3
            elif self.demo_fault: error = 3
            else: self.demo_state = 2
        elif op == 3:
            self.demo_fault = 0
            self.demo_state = 1
        elif op == 4:
            self.demo_state = 6
            self.demo_manual = (time.monotonic(), a, b)
        elif op == 5:
            if self.demo_state in (2, 3, 4, 6): error = 2
            elif 0 <= a < len(self.config): self.config[a] = b
            else: error = 5
        elif op == 7:
            self.config[22] = 1700
            self.config[23] = 1550
            self.event("DEMO floor reference captured (simulated).")
        elif op == 8:
            self.demo_state = 1
            self.demo_fault = 0
        self.accept({"board":"MOPBOT", "v":1, "type":"ack", "seq":seq, "ok":int(not error), "error":error})
        if op in (5, 6, 7, 8):
            self.accept({"board":"MOPBOT", "v":1, "type":"cfg", "values":list(self.config)})

    def demo_packet(self):
        t = time.monotonic() - self.demo_started
        moving = self.demo_state in (2, 4, 6)
        if self.demo_state == 6 and time.monotonic() - getattr(self, "demo_manual", (0,0,0))[0] > 0.25:
            self.demo_state = 5
            moving = False
        speed = int(60 + 3*math.sin(t)) if moving else 0
        floors = self.config[22:24]
        packet = {"board":"MOPBOT", "v":1, "type":"t", "ms":int(t*1000),
            "state":self.demo_state, "fault":self.demo_fault, "ready":1, "stage":6,
            "rx_seq":self.sequence-1, "can_start":int(all(floors) and not self.demo_fault),
            "blocked":4 if not all(floors) else self.demo_fault,
            "link_age":0 if self.control_enabled else 999999,
            "battery_mv":int(11600-20*math.sin(t/10)), "current_ma":[220 if moving else 0,210 if moving else 0,75 if moving else 0],
            "adc":[2300,2500,300,1280,290,100], "tof":[int(550+90*math.sin(t/3)),int(900+150*math.sin(t/5)),int(630+70*math.cos(t/3))],
            "tof_status":[11,11,11], "tof_valid":[1,1,1], "tof_age":[15,30,45],
            "cliff_off":[4080,4078], "cliff_on":[2380,2528], "cliff_delta":[1700,1550], "floor":floors,
            "accel":[int(35*math.sin(t)),int(25*math.cos(t)),8192], "gyro":[0,0,int(25*math.sin(t/2))],
            "mag":[int(-800+50*math.sin(t)),5000,5800], "encoder":[int(t*1000) if moving else 0,int(t*995) if moving else 0],
            "speed":[speed,speed-1 if moving else 0], "target":[60,60] if moving else [0,0],
            "duty":[240,235,200] if moving else [0,0,0], "bumpers":0,"start":0,"drivers":7,
            "imu_age":20,"mag_age":35,"cliff_age":10,"adc_age":3,"rx_errors":0,"tx_drops":0}
        return packet

    def worker(self):
        incoming = bytearray()
        previous_device = None
        last_heartbeat = last_demo = 0.0
        while not self.closed:
            with self.lock:
                device = self.serial
                connected = self.connected
                lease = self.control_enabled and time.monotonic()-self.browser_alive < 0.5
                enabled = self.control_enabled
            now = time.monotonic()
            if device is not previous_device:
                incoming.clear()
                previous_device = device
            try:
                if connected and enabled and not lease:
                    self.stop()
                    self.event("Live page heartbeat expired — stop sent and MCU heartbeat withdrawn.")
                if connected and lease and now-last_heartbeat >= 0.2:
                    self.send(0)
                    last_heartbeat = now
                if self.demo and connected and now-last_demo >= 0.1:
                    self.accept(self.demo_packet())
                    last_demo = now
                elif device:
                    data = device.read(256)
                    with self.lock:
                        if device is not self.serial:
                            continue
                    if data:
                        incoming.extend(data)
                        while b"\n" in incoming:
                            line, _, incoming = incoming.partition(b"\n")
                            try:
                                self.accept(decode(bytes(line)))
                            except (ValueError, TypeError, KeyError):
                                self.crc_errors += 1
                        if len(incoming)>2000:
                            incoming.clear()
                            self.crc_errors += 1
                else:
                    time.sleep(0.02)
                with self.lock:
                    expired = [s for s,(at,op) in self.pending.items() if now-at>2]
                    for seq in expired:
                        _, op = self.pending.pop(seq)
                        if op != 0: self.event(f"Command {seq} acknowledgement timeout")
            except Exception as exc:
                self.event(f"Serial connection lost: {exc}")
                self.disconnect(expected=device)
                incoming.clear()
                time.sleep(0.1)

    def close(self):
        self.disconnect()
        self.closed = True

class Handler(BaseHTTPRequestHandler):
    bridge = None
    def log_message(self, *_):
        pass

    def respond(self, data, status=200, content_type="application/json"):
        body = json.dumps(data, allow_nan=False).encode() if content_type=="application/json" else data
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        parsed = urlparse(self.path)
        try:
            if parsed.path == "/api/state":
                after = int(parse_qs(parsed.query).get("after", ["0"])[0])
                self.respond(self.bridge.snapshot(after))
            elif parsed.path == "/api/spec": self.respond(SPEC)
            elif parsed.path == "/api/ports": self.respond(self.bridge.ports())
            elif parsed.path in ("/", "/index.html"):
                body = (HERE/"static/index.html").read_text(encoding="utf-8").replace("__TOKEN__", TOKEN).encode()
                self.respond(body, content_type="text/html; charset=utf-8")
            elif parsed.path in ("/app.js", "/style.css"):
                p = HERE/"static"/parsed.path[1:]
                self.respond(p.read_bytes(), content_type="text/javascript; charset=utf-8" if p.suffix==".js" else "text/css; charset=utf-8")
            else: self.respond({"error":"Not found"},404)
        except (ValueError, OSError) as exc: self.respond({"error":str(exc)},400)

    def do_POST(self):
        # Bind loopback + reject cross-origin writes, even from another local webpage.
        origin = self.headers.get("Origin")
        host = self.headers.get("Host", "")
        if self.headers.get("X-Mopbot-Token") != TOKEN or (origin and origin not in (f"http://{host}", f"https://{host}")):
            self.respond({"error":"Invalid local session"},403)
            return
        try:
            length = int(self.headers.get("Content-Length", "0"))
            if not 0 <= length <= 8192: raise ValueError("Request too large")
            data = json.loads(self.rfile.read(length) or b"{}")
            if not isinstance(data, dict): raise ValueError("Object required")
            path = urlparse(self.path).path
            result = None
            if path == "/api/connect": self.bridge.connect(data.get("port"))
            elif path == "/api/disconnect": self.bridge.disconnect()
            elif path == "/api/alive": self.bridge.alive(data.get("enabled",False))
            elif path == "/api/action": result = self.bridge.act(data.get("action"),data)
            elif path == "/api/record": self.bridge.record(bool(data.get("enabled")))
            elif path == "/api/profile/save": self.bridge.profile_save()
            elif path == "/api/profile/load": self.bridge.profile_load()
            else: raise ValueError("Unknown endpoint")
            self.respond({"ok":True, "seq":result})
        except Exception as exc: self.respond({"error":str(exc)},400)

def main():
    parser = argparse.ArgumentParser(description="Mopbot local serial dashboard")
    parser.add_argument("--demo",action="store_true",help="Simulated telemetry; no hardware")
    parser.add_argument("--port",type=int,default=8765,help="Local web port, not serial COM port")
    parser.add_argument("--no-browser",action="store_true")
    args = parser.parse_args()
    bridge = Bridge(args.demo)
    Handler.bridge = bridge
    server = ThreadingHTTPServer(("127.0.0.1",args.port), Handler)
    atexit.register(bridge.close)
    url = f"http://127.0.0.1:{server.server_port}"
    print(f"Mopbot dashboard: {url}" + (" [DEMO — simulated]" if args.demo else ""))
    if not args.no_browser: webbrowser.open(url)
    try: server.serve_forever()
    except KeyboardInterrupt: pass
    finally: bridge.close(); server.server_close()

if __name__ == "__main__":
    main()
