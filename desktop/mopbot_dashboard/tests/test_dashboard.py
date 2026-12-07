import json
from pathlib import Path
import sys
import tempfile
import time
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from protocol import command, decode, frame
from server import Bridge


class ProtocolTests(unittest.TestCase):
    def test_command_and_corruption(self):
        self.assertEqual(command(1, 0), frame(b'1,0,0,0,0'))
        packet = frame(b'{"board":"MOPBOT","v":1,"type":"ack","seq":1,"ok":1,"error":0}')
        self.assertEqual(decode(packet)['seq'], 1)
        with self.assertRaises(ValueError):
            decode(packet.replace(b'"seq":1', b'"seq":2'))
        with self.assertRaises(ValueError):
            command(1, 4, 2**31)

    def test_schema(self):
        bridge = Bridge(True)
        try:
            packet = bridge.demo_packet()
            self.assertEqual(decode(frame(json.dumps(packet).encode())), packet)
            for key, value in [('tof', [1]), ('state', 'CLEAN'), ('battery_mv', float('nan'))]:
                bad = dict(packet, **{key: value})
                with self.assertRaises(ValueError):
                    decode(frame(json.dumps(bad).encode()))
        finally:
            bridge.close()


class BridgeTests(unittest.TestCase):
    def setUp(self):
        self.bridge = Bridge(True)
        self.bridge.connect('demo')
        self.bridge.accept(self.bridge.demo_packet())

    def tearDown(self):
        self.bridge.close()

    def test_start_gate_calibration_and_stop(self):
        b = self.bridge
        with self.assertRaises(ValueError):
            b.act('start', {})
        b.alive(True)
        b.act('start', {})
        self.assertNotEqual(b.demo_state, 2)
        b.act('calibrate', {})
        b.act('start', {})
        self.assertEqual(b.demo_state, 2)
        b.stop()
        self.assertEqual(b.demo_state, 5)
        self.assertFalse(b.control_enabled)

    def test_browser_lease_and_manual_expiration(self):
        b = self.bridge
        b.alive(True)
        b.demo_state = 2
        b.browser_alive = time.monotonic() - 1
        deadline = time.monotonic() + 1
        while b.control_enabled and time.monotonic() < deadline:
            time.sleep(.02)
        self.assertFalse(b.control_enabled)
        self.assertEqual(b.demo_state, 5)
        b.demo_state = 6
        b.demo_manual = (time.monotonic() - 1, 40, 40)
        b.demo_packet()
        self.assertEqual(b.demo_state, 5)

    def test_profile_load_stops(self):
        b = self.bridge
        settings = {key['name']: key['default'] for key in __import__('protocol').SPEC['config']}
        b.alive(True)
        b.accept(b.demo_packet())
        with patch.object(Path, 'read_text', return_value=json.dumps({'v':1,'values':settings})), patch('server.time.sleep'):
            b.profile_load()
        self.assertFalse(b.control_enabled)
        self.assertEqual(b.demo_state, 5)
        self.assertEqual(len(b.flatten(b.demo_packet())['board']), 6)

    def test_csv_and_raw_recording(self):
        b = self.bridge
        with tempfile.TemporaryDirectory() as folder, patch('server.HERE', Path(folder)):
            b.record(True)
            b.accept(b.demo_packet())
            b.record(False)
            logs = Path(folder) / 'logs'
            self.assertIn('tof_0', next(logs.glob('*.csv')).read_text())
            line = next(logs.glob('*.jsonl')).read_text().splitlines()[0]
            self.assertEqual(json.loads(line)['data']['board'], 'MOPBOT')

    def test_old_port_error_cannot_close_replacement(self):
        replacement = object()
        self.bridge.serial = replacement
        self.bridge.disconnect(expected=object())
        self.assertIs(self.bridge.serial, replacement)
        self.bridge.serial = None


if __name__ == '__main__':
    unittest.main()
