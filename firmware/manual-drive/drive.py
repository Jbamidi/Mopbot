import argparse
import os
import select
import signal
import sys
import termios
import time
import tty


SERIAL_POLL_SECONDS = 0.05
ESCAPE_SETTLE_SECONDS = 0.1


def write_command(port, command):
    _, writable, _ = select.select([], [port], [], SERIAL_POLL_SECONDS)
    if not writable:
        raise OSError("Serial output stalled. Stop Mopbot with J17 or the power switch.")
    if os.write(port, command) != len(command):
        raise OSError("Serial write incomplete. Stop Mopbot with J17 or the power switch.")


def configure_serial(port):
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


def terminate(_signum, _frame):
    raise KeyboardInterrupt


def main():
    parser = argparse.ArgumentParser(description="Mopbot manual UART control for macOS/Linux")
    parser.add_argument("port", help="USB UART device, for example /dev/cu.usbserial-...")
    args = parser.parse_args()
    if not sys.stdin.isatty():
        parser.error("Run this in an interactive terminal")
    terminal = sys.stdin.fileno()
    saved_terminal = termios.tcgetattr(terminal)
    port = os.open(args.port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    saved_serial = None
    try:
        saved_serial = termios.tcgetattr(port)
        configure_serial(port)
        for signum in (signal.SIGTERM, signal.SIGHUP, signal.SIGTSTP):
            signal.signal(signum, terminate)
        print("W forward | A left | S reverse | D right | SPACE/X stop | Q quit")
        print("Press SPACE once to unlock. Tap/repeat WASD; no Enter needed.")
        print("A direction stays active after you release the key.")
        print("Press SPACE or X to stop. Keep the PCB power switch within reach.")
        sys.stdout.flush()
        tty.setraw(terminal)
        write_command(port, b"x")
        escape_until = 0.0
        while True:
            readable, _, _ = select.select([terminal, port], [], [], SERIAL_POLL_SECONDS)
            if port in readable:
                received = os.read(port, 1024)
                if not received:
                    raise OSError("Serial adapter disconnected")
                sys.stdout.write(received.decode("ascii", errors="replace"))
                sys.stdout.flush()
            if terminal not in readable:
                continue
            data = os.read(terminal, 128).lower()
            if not data or b"\x03" in data or b"q" in data:
                break
            if b"\x1b" in data:
                escape_until = time.monotonic() + ESCAPE_SETTLE_SECONDS
                write_command(port, b"x")
                continue
            if time.monotonic() < escape_until:
                continue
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
