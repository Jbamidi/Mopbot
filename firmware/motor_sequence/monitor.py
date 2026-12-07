"""Read-only serial monitor for the motor sequence test. Finds the FTDI adapter, reconnects, logs to logs/."""
import datetime
import pathlib
import sys
import time

import serial
from serial.tools import list_ports

QUIET = 3
HELP = ('[monitor] No data for {}s. The port is open, so the USB adapter works. Check: board power '
        '(D3 lit, TP6 about 3.37 V to TP5), J4-1 to adapter GND, J4-2 to adapter RX, '
        'motor_sequence HEX flashed with Verify + Run, then press SW1.')


def choose(wanted):
    if wanted:
        return wanted
    ports = list(list_ports.comports())
    ftdi = [p.device for p in ports if p.vid == 0x0403]
    if len(ftdi) == 1:
        return ftdi[0]
    if len(ports) == 1 and ports[0].vid:
        return ports[0].device
    if ports:
        names = ', '.join(f'{p.device} ({p.description})' for p in ports)
        return None, f'Cannot tell which port is the adapter: {names}. Run: OpenMonitor.cmd COMx'
    return None, 'No serial ports found. Plug in the USB-UART adapter (try another cable/USB port).'


def main():
    wanted = sys.argv[1] if len(sys.argv) > 1 else None
    folder = pathlib.Path(__file__).resolve().parent / 'logs'
    folder.mkdir(exist_ok=True)
    path = folder / datetime.datetime.now().strftime('motors_%Y-%m-%d_%H%M%S.log')
    print('Mopbot motor monitor, 115200 8N1. Ctrl+C to quit.')
    last = None
    with open(path, 'a', encoding='utf-8') as log:
        def say(text):
            print(text, flush=True)
            log.write(text + '\n')
            log.flush()

        say(f'[monitor] Saving to {path}')
        while True:
            port, why = (c, None) if not isinstance(c := choose(wanted), tuple) else c
            if port:
                try:
                    with serial.serial_for_url(port, 115200, timeout=0.2) as s:
                        say(f'[monitor] Connected to {port}. Now power on the board or press SW1.')
                        last = None
                        heard = warned = time.monotonic()
                        buffer = b''
                        while True:
                            data = s.read(max(1, min(s.in_waiting, 4096)))
                            now = time.monotonic()
                            if data:
                                heard = warned = now
                                buffer += data
                                while b'\n' in buffer:
                                    row, buffer = buffer.split(b'\n', 1)
                                    say(row.rstrip(b'\r').decode('ascii', 'replace'))
                                if len(buffer) > 1000:  # wrong baud or noise
                                    say('[monitor] Unreadable data: ' + buffer[:40].hex(' '))
                                    buffer = b''
                            elif now - warned >= QUIET:
                                if buffer:
                                    say('[monitor] Partial data: ' + buffer.decode('ascii', 'replace'))
                                    buffer = b''
                                say(HELP.format(int(now - heard)))
                                warned = now + 7  # then about every 10 s
                except (serial.SerialException, OSError) as e:
                    why = f'{port}: {e}'
                    if 'denied' in why.lower() or 'access' in why.lower():
                        why += ' -> another program has it open. Close other monitors or the dashboard.'
            if why != last:
                say(f'[monitor] {why}\n[monitor] Waiting and retrying...')
                last = why
            time.sleep(1)


if __name__ == '__main__':
    try:
        main()
    except KeyboardInterrupt:
        print('\nClosed.')
