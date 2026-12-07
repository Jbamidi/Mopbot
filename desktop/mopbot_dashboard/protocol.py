"""Small, bounded CRC-framed serial protocol shared with the MCU."""
import binascii
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SPEC = json.loads((ROOT / "protocol/spec.json").read_text())

def frame(payload: bytes) -> bytes:
    return b"@" + payload + b"*%04X\n" % binascii.crc_hqx(payload, 0xFFFF)

def command(sequence: int, op: int, a: int = 0, b: int = 0, c: int = 0) -> bytes:
    if not 0 <= sequence <= 0xFFFFFFFF or not 0 <= op <= 8:
        raise ValueError("Invalid sequence or operation")
    if any(type(v) is not int or not -2147483648 <= v <= 2147483647 for v in (a, b, c)):
        raise ValueError("Command arguments must be 32-bit integers")
    return frame(f"{sequence},{op},{a},{b},{c}".encode("ascii"))

def decode(line: bytes) -> dict:
    if len(line) > 1600 or not line.startswith(b"@"):
        raise ValueError("Invalid frame")
    body = line.rstrip(b"\r\n")
    if len(body) < 7 or body[-5:-4] != b"*":
        raise ValueError("Missing checksum")
    payload = body[1:-5]
    if binascii.crc_hqx(payload, 0xFFFF) != int(body[-4:], 16):
        raise ValueError("CRC mismatch")
    data = json.loads(payload)
    if not isinstance(data, dict) or data.get("board") != "MOPBOT" or data.get("v") != 1:
        raise ValueError("Wrong board or protocol version")
    if data.get("type") not in ("t", "ack", "cfg"):
        raise ValueError("Unknown packet")
    for value in data.values():
        if isinstance(value, list):
            if any(type(v) is not int for v in value):
                raise ValueError("Expected integer array")
        elif type(value) not in (int, str):
            raise ValueError("Unexpected value type")
    if data["type"] == "t":
        arrays = {"current_ma":3,"adc":6,"tof":3,"tof_status":3,"tof_valid":3,
                  "tof_age":3,"cliff_off":2,"cliff_on":2,"cliff_delta":2,"floor":2,
                  "accel":3,"gyro":3,"mag":3,"encoder":2,"speed":2,"target":2,"duty":3}
        for key, count in arrays.items():
            if type(data.get(key)) is not list or len(data[key]) != count:
                raise ValueError("Invalid telemetry array: " + key)
        for key in ("ms","state","fault","ready","stage","rx_seq","can_start","blocked",
                    "link_age","battery_mv","bumpers","start","drivers","imu_age",
                    "mag_age","cliff_age","adc_age","rx_errors","tx_drops"):
            if type(data.get(key)) is not int:
                raise ValueError("Missing integer telemetry: " + key)
    return data
