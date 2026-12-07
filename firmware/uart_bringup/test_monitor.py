import unittest
from uart_check import Monitor

class Tests(unittest.TestCase):
    def test_roundtrip_and_unmatched_reply(self):
        m=Monitor()
        self.assertEqual(m.ping(10), b'PING 1\n')
        m.receive('PONG 2', 10.1)
        self.assertEqual(m.pongs, 0)
        m.receive('PONG 1', 10.2)
        self.assertEqual(m.pongs, 1)
        self.assertAlmostEqual(m.rtt, 200)
        m.receive('PONG 1', 10.3)
        self.assertEqual(m.pongs, 1)
    def test_timeout_and_receive_only(self):
        m=Monitor()
        m.ping(10)
        m.receive('garbage', 10.1)
        self.assertFalse(m.last_rx)
        m.receive('TICK seq=1 ms=1000 rx=0 lines=0 errors=0 outputs=OFF', 11)
        self.assertEqual(m.ticks, 1)
        m.expire(12)
        self.assertEqual(m.timeouts, 1)
        self.assertEqual(m.pongs, 0)

if __name__=='__main__':unittest.main()
