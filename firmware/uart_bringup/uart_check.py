"""Small Windows UART check window for the Mopbot UART-only image."""
import time
import tkinter as tk
from tkinter import ttk, messagebox


class Monitor:
    def __init__(self):
        self.pending = {}
        self.counter = self.pongs = self.ticks = self.timeouts = 0
        self.last_rx = 0.0
        self.last_ping = 0.0
        self.rtt = None

    def ping(self, now):
        self.counter += 1
        token = str(self.counter)
        self.pending[token] = now
        self.last_ping = now
        return ('PING ' + token + '\n').encode('ascii')

    def receive(self, line, now):
        if line.startswith('TICK ') or line.startswith('MOPBOT_UART_TEST READY '):
            self.last_rx = now
            self.ticks += 1
        if line.startswith('PONG '):
            token = line[5:]
            if token in self.pending:
                self.rtt = (now - self.pending.pop(token)) * 1000
                self.last_rx = now
                self.pongs += 1

    def expire(self, now):
        for key in list(self.pending):
            if now - self.pending[key] > 1.5:
                self.pending.pop(key)
                self.timeouts += 1


def main():
    import serial
    from serial.tools import list_ports
    root = tk.Tk()
    root.title('Mopbot · UART wiring check')
    root.geometry('850x560')
    root.minsize(660, 420)
    root.configure(bg='#101923')
    style = ttk.Style(root)
    style.theme_use('clam')
    style.configure('TFrame', background='#101923')
    style.configure('TLabel', background='#101923', foreground='#e0eaf4', font=('Segoe UI', 11))
    style.configure('Title.TLabel', font=('Segoe UI', 17, 'bold'))
    body = ttk.Frame(root, padding=18)
    body.pack(fill='both', expand=True)
    ttk.Label(body, text='UART check · motors and pump OFF', style='Title.TLabel').pack(anchor='w')
    ttk.Label(body, text='115200 baud · J4: 1 GND / 2 board TX → adapter RX / 3 board RX ← adapter TX').pack(anchor='w', pady=(5, 12))
    bar = ttk.Frame(body)
    bar.pack(fill='x')
    ports = ttk.Combobox(bar, state='readonly', width=48)
    ports.pack(side='left', fill='x', expand=True)
    device = None
    incoming = bytearray()
    monitor = Monitor()
    last_error = ''
    status = tk.StringVar(value='Disconnected · select the adapter COM port')
    counts = tk.StringVar(value='Waiting for board data')
    ttk.Label(body, textvariable=status, style='Title.TLabel').pack(anchor='w', pady=(18, 6))
    ttk.Label(body, textvariable=counts).pack(anchor='w', pady=(0, 12))
    log = tk.Text(body, bg='#0b111a', fg='#a9ded9', insertbackground='white', font=('Consolas', 11), wrap='word', state='disabled')

    def append(text):
        log.configure(state='normal')
        log.insert('end', time.strftime('%H:%M:%S') + '  ' + text + '\n')
        if int(log.index('end-1c').split('.')[0]) > 300:
            log.delete('1.0', '40.0')
        log.see('end')
        log.configure(state='disabled')

    choices = {}

    def refresh():
        choices.clear()
        for p in list_ports.comports():
            choices[f'{p.device} · {p.description}'] = p.device
        ports['values'] = list(choices)
        if choices:
            ports.current(0)

    def disconnect():
        nonlocal device
        if device:
            device.close()
            device = None
        status.set('Disconnected')

    def connect():
        nonlocal device, monitor, last_error
        disconnect()
        port = choices.get(ports.get())
        if not port:
            messagebox.showinfo('Select a port', 'Select the USB–UART adapter COM port first.')
            return
        try:
            candidate = serial.Serial(port=None, baudrate=115200, timeout=0, write_timeout=.2)
            candidate.dtr = candidate.rts = False
            candidate.port = port
            candidate.open()
            device = candidate
            incoming.clear()
            monitor = Monitor()
            last_error = ''
            append(f'Connected to {port}. Sending PING every 2 seconds.')
            status.set('Connected · waiting for UART-only firmware')
        except (OSError, ValueError) as exc:
            messagebox.showerror('Connection failed', str(exc))

    def write(data):
        if device:
            device.write(data)
            append('TX  ' + data.decode('ascii').strip())

    def poll():
        nonlocal last_error
        now = time.monotonic()
        if device:
            try:
                incoming.extend(device.read(1024))
                while b'\n' in incoming:
                    line, _, rest = incoming.partition(b'\n')
                    incoming[:] = rest
                    text = line.rstrip(b'\r').decode('ascii', errors='replace')
                    append('RX  ' + text)
                    monitor.receive(text, now)
                if len(incoming) > 4096:
                    incoming.clear()
                    append('No newline / buffer overflow: check baud and wiring.')
                if now - monitor.last_ping >= 2:
                    write(monitor.ping(now))
                monitor.expire(now)
                fresh = monitor.last_rx and now - monitor.last_rx < 2.5
                status.set('PASS · UART works in both directions' if fresh and monitor.pongs else
                           'Board → laptop works · waiting for PONG' if fresh else
                           'Waiting / no fresh board response · check wiring and firmware')
                counts.set(f'Board reports: {monitor.ticks}   PONG replies: {monitor.pongs}   Timeouts: {monitor.timeouts}' +
                           (f'   Last round trip: {monitor.rtt:.0f} ms' if monitor.rtt is not None else ''))
            except (OSError, ValueError) as exc:
                last_error = str(exc)
                disconnect()
                status.set('Connection lost')
                append('ERROR  ' + last_error)
        root.after(50, poll)

    ttk.Button(bar, text='Refresh', command=refresh).pack(side='left', padx=6)
    ttk.Button(bar, text='Connect', command=connect).pack(side='left')
    ttk.Button(bar, text='Disconnect', command=disconnect).pack(side='left', padx=(6, 0))
    ttk.Label(body, text='Use verified 3.3 V adapter TX. Leave adapter VCC and DTR disconnected.').pack(side='bottom', anchor='w', pady=(12, 0))
    log.pack(fill='both', expand=True, pady=(0, 8))
    def close():
        disconnect()
        root.destroy()
    root.protocol('WM_DELETE_WINDOW', close)
    refresh()
    poll()
    root.mainloop()


if __name__ == '__main__':
    main()
