"""Run the compiled image against modeled GPIO/USART with scripted button presses. No hardware."""
from pathlib import Path
import struct
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / '.local/reviews/driver_unloaded_testdeps'))
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS, UC_HOOK_MEM_WRITE, UC_HOOK_MEM_READ, UC_HOOK_BLOCK
from unicorn.arm_const import UC_ARM_REG_SP

BIN = (HERE / 'build/mopbot_button_diag.bin').read_bytes()
SYM = {f[2]: int(f[0], 16) for l in (HERE / 'build/symbols.txt').read_text().splitlines()
       if len(f := l.split()) == 3}
assert SYM['status'] == 0x20000000
assert struct.unpack_from('<II', BIN) == (0x20009000, SYM['Reset_Handler'] | 1)
assert struct.unpack_from('<I', BIN, 60)[0] == SYM['SysTick_Handler'] | 1

out, base = {}, 0
for l in (HERE / 'build/mopbot_button_diag.hex').read_text().split():
    b = bytes.fromhex(l[1:])
    assert sum(b) & 255 == 0
    if b[3] == 4:
        base = int.from_bytes(b[4:6], 'big') << 16
    if b[3] == 0:
        for i, v in enumerate(b[4:4 + b[0]]):
            out[base + (b[1] << 8 | b[2]) + i] = v
assert len(out) == len(BIN) and all(out[0x08000000 + i] == v for i, v in enumerate(BIN))

PINS = [(2, 2), (2, 3), (3, 9)]  # (port index C=2/D=3, pin) for J15, J16, J17


class Run:
    """low(i, ms) -> True when button i reads pressed (pin low)."""

    def __init__(s, low=lambda i, t: False, seconds=3, irq=True, fault=False):
        s.low, s.limit, s.irq, s.ms, s.k, s.cf, s.out, s.error = low, seconds * 1000, irq, 0, 0, 0, bytearray(), None
        s.odr = [0] * 4
        m = s.m = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
        for a, n in [(0x08000000, 0x20000), (0x20000000, 0x10000), (0x40000000, 0x30000),
                     (0x50000000, 0x2000), (0xE000E000, 0x2000), (0, 0x1000)]:
            m.mem_map(a, n)
        m.mem_write(0x08000000, BIN)
        m.mem_write(0, BIN[:192])
        s.w(0x40021060, 1 << 27)
        for k, v in enumerate([0xEBFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF]):
            s.w(0x50000000 + 0x400 * k, v)  # reset MODER: analog
        m.hook_add(UC_HOOK_MEM_WRITE, s.onw, begin=0x40000000, end=0x50001000)
        m.hook_add(UC_HOOK_MEM_READ, s.onr, begin=0x40000000, end=0x50001000)
        m.hook_add(UC_HOOK_BLOCK, s.tick)
        m.hook_add(UC_HOOK_MEM_READ, s.sys, begin=0xE000E010, end=0xE000E013)
        m.reg_write(UC_ARM_REG_SP, 0x20009000)
        m.emu_start(SYM['Default_Handler' if fault else 'Reset_Handler'] | 1, 0xFFFFFFFE,
                    count=200000 if fault else 0)
        if s.error:
            raise AssertionError(s.error)
        s.text = s.out.decode()

    def w(s, a, v):
        s.m.mem_write(a, struct.pack('<I', v & 0xFFFFFFFF))

    def g(s, a):
        return int.from_bytes(s.m.mem_read(a, 4), 'little')

    def tick(s, uc, a, n, _):
        s.k += 1
        if s.k % 100 == 0:
            s.ms += 1
            s.cf = 1
            if s.irq:
                s.w(0x20000004, s.g(0x20000004) + 1)
            if s.ms >= s.limit:
                uc.emu_stop()

    def sys(s, uc, acc, a, n, v, _):
        s.w(a, s.g(a) & 0xFFFF | s.cf << 16)
        s.cf = 0

    def onw(s, uc, acc, a, n, v, _):
        v &= 0xFFFFFFFF
        if a == 0x40004428:
            s.out.append(v & 255)
        for k in range(4):
            if a == 0x50000018 + 0x400 * k:
                s.odr[k] = (s.odr[k] & ~(v >> 16)) | (v & 0xFFFF)
                if s.odr[0] & 0x700 or s.odr[2] & 0x1F03 or s.odr[3] & 3:
                    s.error = s.error or 'actuator/emitter/IMU/XSHUT output driven high'
                    uc.emu_stop()

    def onr(s, uc, acc, a, n, v, _):
        if a == 0x4000441C:
            s.w(a, 0xC0)
        for k in (2, 3):
            if a == 0x50000010 + 0x400 * k:
                lvl = 0
                for i, (pk, pin) in enumerate(PINS):
                    moder = s.g(0x50000000 + 0x400 * pk) >> (2 * pin) & 3
                    if pk == k and moder == 0 and not s.low(i, s.ms):
                        lvl |= 1 << pin  # external pull-up; analog mode reads 0
                s.w(a, lvl)


def has(r, *t):
    for x in t:
        assert x in r.text, f'missing {x!r} in:\n{r.text}'


def lacks(r, *t):
    for x in t:
        assert x not in r.text, f'unexpected {x!r} in:\n{r.text}'


def presses(i, starts, hold=200, bounce=True):
    """Button i pressed at each start for hold ms, with contact bounce at both edges."""
    def low(j, t):
        if j != i:
            return False
        for s0 in starts:
            d = t - s0
            if bounce and (0 <= d < 4 or 0 <= d - hold < 4):
                return d % 2 == (0 if d < hold else 1)
            if 0 <= d < hold:
                return True
        return False
    return low


NAMES = ['LEFT bumper (J15)', 'RIGHT bumper (J16)', 'START/PAUSE (J17)']

r = Run(seconds=5)
has(r, 'MOPBOT BUTTON DIAG v1', 'Reset flags: POWER', 'Timer OK (interrupt)',
    *[n + ' ' for n in NAMES], 'released (expected)', 'LEFT up presses 0', 'raw L1 R1 S1')
lacks(r, 'PRESSED', 'GLITCH', 'LOW -')
assert r.g(0x20000000) == 0x4D4F5442 and r.g(0x20000014) == 7
assert r.g(0x4000440C) == 139 and r.g(0xE000ED08) == 0x08000000
assert r.g(0x50000800) >> 4 & 15 == 0 and r.g(0x50000C00) >> 18 & 3 == 0, 'inputs must be digital inputs'
assert r.g(0x5000080C) >> 4 & 15 == 0 and r.g(0x50000C0C) >> 18 & 3 == 0, 'no internal pulls'
print('idle ok')

for i in range(3):
    r = Run(presses(i, [1000, 1600, 2200]), seconds=4)
    for n in range(1, 4):
        has(r, f'{NAMES[i]} PRESSED   #{n}', f'{NAMES[i]} released  #{n}  held 20')
    has(r, f'{NAMES[i]}: PASS (3 clean')
    lacks(r, 'GLITCH', '#4', 'crossed')
    assert [r.g(0x20000018 + 4 * j) for j in range(3)] == [3 if j == i else 0 for j in range(3)]
    print(i, 'three bounced presses counted once each ok')

r = Run(lambda i, t: i == 2 and t < 2500, seconds=4)
has(r, 'START/PAUSE (J17) PD9/U2-41 via R50, TP10: 0  LOW', 'START HELD SINCE POWER-ON', 'released, now armed')
lacks(r, 'PRESSED')
print('held at power-on ok')

r = Run(lambda i, t: i == 0 and 1000 <= t < 1006, seconds=3)
has(r, 'LEFT bumper (J15) GLITCH: 2 raw edges', 'glitches 1')
lacks(r, 'PRESSED')
print('glitch ok')

r = Run(lambda i, t: i == 1 and t >= 500, seconds=12)
has(r, 'RIGHT bumper (J16) PRESSED   #1', 'held for 10 s', 'RIGHT DOWN 1')
assert r.text.count('held for 10 s') == 1
print('stuck ok')

r = Run(lambda i, t: i in (0, 1) and 1000 <= t < 1300, seconds=3)
has(r, 'RIGHT was pressed', 'crossed/shorted wires') if 'LEFT was pressed' not in r.text else has(r, 'crossed/shorted wires')
print('together ok')

r = Run(presses(0, [1000]), seconds=17)
has(r, 'checklist (repeats every 15 s, NOT a restart)', 'LEFT bumper (J15): working, 1 of 3',
    'RIGHT bumper (J16): not pressed yet')
assert r.text.count('Reset flags') == 1
print('checklist ok')

r = Run(presses(2, [8000, 8600, 9200]), seconds=11, irq=False)
has(r, 'TIMER INTERRUPT NOT ARRIVING', 'Using polled timer instead', 'START/PAUSE (J17): PASS')
print('polled timer ok')

has(Run(fault=True), 'CPU FAULT')
print('PASS: compiled image against modeled GPIO/USART: idle, bounced presses on each input, held at')
print('power-on, glitch, stuck, two together, checklist, timer fallback, fault text. Outputs stayed low.')
print('Not a hardware test.')
