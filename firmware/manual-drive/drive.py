import argparse
import os
import select
import signal
import sys
import termios
import time
import tty


def write_command(port, command):
    _, writable, _ = select.select([], [port], [], 0.05)
    if not writable:
        raise OSError("Serial output stalled; firmware will time out and stop")
    if os.write(port, command) != len(command):
        raise OSError("Incomplete serial write; firmware will time out and stop")


def terminate(signum, frame):
    raise KeyboardInterrupt


def main():
    parser = argparse.ArgumentParser(description="Mopbot manual UART control for macOS/Linux")
    parser.add_argument("port", help="USB UART device, for example /dev/cu.usbserial-...")
    args = parser.parse_args()
    if not sys.stdin.isatty():
        parser.error("Run this in an interactive terminal")
    port = os.open(args.port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    terminal = sys.stdin.fileno()
    saved_terminal = termios.tcgetattr(terminal)
    saved_serial = None
    try:
        saved_serial = termios.tcgetattr(port)
        settings = termios.tcgetattr(port)
        settings[0] = 0
        settings[1] = 0
        settings[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
        settings[3] = 0
        settings[4] = termios.B115200
        settings[5] = termios.B115200
        settings[6][termios.VMIN] = 0
        settings[6][termios.VTIME] = 0
        termios.tcsetattr(port, termios.TCSANOW, settings)
        termios.tcflush(port, termios.TCIOFLUSH)
        signal.signal(signal.SIGTERM, terminate)
        signal.signal(signal.SIGHUP, terminate)
        signal.signal(signal.SIGTSTP, terminate)
        print("W forward | A left | S reverse | D right | SPACE/X stop | Q quit")
        print("Press SPACE once to unlock. Tap/repeat WASD; no Enter needed.")
        print("A direction stays active after you release the key.")
        print("Press SPACE or X to stop. Keep the PCB power switch within reach.")
        sys.stdout.flush()
        tty.setraw(terminal)
        write_command(port, b"x")
        escape_until = 0.0
        while True:
            readable, _, _ = select.select([terminal, port], [], [], 0.05)
            if port in readable:
                received = os.read(port, 1024)
                if not received:
                    raise OSError("Serial adapter disconnected")
                sys.stdout.write(received.decode("ascii", errors="replace"))
                sys.stdout.flush()
            if terminal not in readable:
                continue
            data = os.read(terminal, 128)
            if not data or b"\x03" in data or b"q" in data.lower():
                break
            if b"\x1b" in data:
                escape_until = time.monotonic() + 0.1
                write_command(port, b"x")
                continue
            if time.monotonic() < escape_until:
                continue
            data = data.lower()
            if any(byte not in b"wasd" for byte in data):
                write_command(port, b"x")
            else:
                write_command(port, data[-1:])
    except KeyboardInterrupt:
        pass
    finally:
        try:
            write_command(port, b"x")
        except OSError:
            pass
        termios.tcsetattr(terminal, termios.TCSANOW, saved_terminal)
        try:
            if saved_serial is not None:
                termios.tcsetattr(port, termios.TCSANOW, saved_serial)
        except termios.error:
            pass
        os.close(port)
        print("\nKeyboard helper closed.")


if __name__ == "__main__":
    try:
        main()
    except (OSError, termios.error) as error:
        sys.exit(str(error))
