"""Run the compiled image against modeled GPIO, I2C2, USART2 and VL53L0X parts. No hardware."""
from pathlib import Path
import struct
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / '.local/reviews/driver_unloaded_testdeps'))
from unicorn import (Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS, UC_HOOK_MEM_WRITE,
                     UC_HOOK_MEM_READ, UC_HOOK_BLOCK)
from unicorn.arm_const import UC_ARM_REG_SP

BIN = (HERE / 'build/mopbot_tof_diag.bin').read_bytes()
SYM = {f[2]: int(f[0], 16) for l in (HERE / 'build/symbols.txt').read_text().splitlines()
       if len(f := l.split()) == 3}
assert SYM['status'] == 0x20000000
assert struct.unpack_from('<II', BIN) == (0x20009000, SYM['Reset_Handler'] | 1)
assert struct.unpack_from('<I', BIN, 60)[0] == SYM['SysTick_Handler'] | 1


def hexbytes():  # HEX and BIN must hold the same image
    out, base = {}, 0
    for l in (HERE / 'build/mopbot_tof_diag.hex').read_text().split():
        b = bytes.fromhex(l[1:])
        assert sum(b) & 255 == 0
        if b[3] == 4:
            base = int.from_bytes(b[4:6], 'big') << 16
        if b[3] == 0:
            for i, v in enumerate(b[4:4 + b[0]]):
                out[base + (b[1] << 8 | b[2]) + i] = v
    return out


h = hexbytes()
assert len(h) == len(BIN) and all(h[0x08000000 + i] == v for i, v in enumerate(BIN))


class Dev:
    def __init__(s, wired=True, swapped=False, xshut=True, id0=0xEE, cut=None, mm=250, st=11):
        s.wired, s.swapped, s.xshut, s.id0, s.cut, s.mm, s.st = wired, swapped, xshut, id0, cut, mm, st
        s.up = not xshut
        s.dead = False
        s.ops = 0
        s.boot()

    def boot(s):
        s.r = bytearray(256)
        s.r[0xC0:0xC3] = bytes([s.id0, 0xAA, 0x10])
        s.r[0x50], s.r[0x70], s.r[0x91], s.r[0x92] = 6, 4, 0x3C, 0x85
        s.r[0xB0:0xB6] = b'\xff' * 6
        s.addr, s.ptr = 0x29, 0

    def power(s, on):
        if on and not s.up:
            s.boot()
        s.up = on

    def read(s, reg):
        if reg == 0x13:
            return 4
        if reg == 0x83:
            return 1
        if 0x14 <= reg < 0x20:
            return bytes([s.st << 3, 0, 0, 0, 0, 0, 2, 0x80, 0, 4, s.mm >> 8, s.mm & 255])[reg - 0x14]
        return s.r[reg & 255]

    def write(s, reg, v):
        s.r[reg & 255] = v
        if reg == 0x8A:
            s.addr = v

    def alive(s):
        return s.wired and s.up and not s.dead


class Run:
    def __init__(s, devs, seconds=3, stuck=None, event=None, fault=False, highz=None, irq=True):
        s.devs, s.limit, s.stuck, s.event, s.highz = devs, seconds * 1000, stuck, event, highz
        s.out, s.ms, s.k, s.irq, s.cf = bytearray(), 0, 0, irq, 0
        s.cr2, s.sel, s.isr, s.n, s.first = 0, None, 1, 0, True
        s.bb = dict(c=1, d=1, state='idle', pull=0, n=0, v=0)
        s.drive, s.odr, s.error = {10: 1, 11: 1}, [0] * 4, None
        m = s.m = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
        for a, n in [(0x08000000, 0x20000), (0x20000000, 0x10000), (0x40000000, 0x30000),
                     (0x50000000, 0x2000), (0xE000E000, 0x2000)]:
            m.mem_map(a, n)
        m.mem_write(0x08000000, BIN)
        s.w(0x40021060, 1 << 27)
        for k, v in enumerate([0xEBFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF]):
            s.w(0x50000000 + 0x400 * k, v)
        m.hook_add(UC_HOOK_MEM_WRITE, s.onw, begin=0x40000000, end=0x50001000)
        m.hook_add(UC_HOOK_MEM_READ, s.onr, begin=0x40000000, end=0x50001000)
        m.hook_add(UC_HOOK_BLOCK, s.tick)
        m.hook_add(UC_HOOK_MEM_READ, s.sys, begin=0xE000E010, end=0xE000E013)
        m.mem_map(0, 0x1000)
        m.mem_write(0, BIN[:192])
        m.reg_write(UC_ARM_REG_SP, 0x20009000)
        start = SYM['Default_Handler' if fault else 'Reset_Handler']
        m.emu_start(start | 1, 0xFFFFFFFE, count=200000 if fault else 0)
        if s.error:
            raise AssertionError(s.error)
        s.text = s.out.decode()

    def w(s, a, v):
        s.m.mem_write(a, struct.pack('<I', v & 0xFFFFFFFF))

    def g(s, a):
        return int.from_bytes(s.m.mem_read(a, 4), 'little')

    def fail(s, text):
        s.error = s.error or text
        s.m.emu_stop()

    def tick(s, uc, a, n, _):
        s.k += 1
        if s.k % 100 == 0:
            s.ms += 1
            s.cf = 1
            if s.irq:
                s.w(0x20000004, s.g(0x20000004) + 1)
            if s.event:
                s.event(s)
            if s.ms >= s.limit:
                uc.emu_stop()

    def sys(s, uc, acc, a, n, v, _):
        s.w(a, s.g(a) & 0xFFFF | s.cf << 16)
        s.cf = 0

    def find(s, addr):
        c = [d for d in s.devs if d.alive() and not d.swapped and d.addr == addr]
        if len(c) > 1:
            s.fail('address collision at %#x' % addr)
        if not c:
            return None
        c[0].ops += 1
        return None if c[0].cut and c[0].ops > c[0].cut else c[0]

    def lvl(s, pin):
        if s.stuck == pin or (pin == 10 and s.bb['pull']):
            return 0
        return s.drive[pin]

    def onw(s, uc, acc, a, n, v, _):
        v &= 0xFFFFFFFF
        if a == 0x40004428:
            s.out.append(v & 255)
        for k in range(4):
            p = 0x50000000 + 0x400 * k
            if a == p + 0x18:
                s.odr[k] = (s.odr[k] & ~(v >> 16)) | (v & 0xFFFF)
                if k == 2:
                    for i, d in enumerate(s.devs):
                        if d.xshut:
                            d.power(bool(s.odr[2] >> (9 + i) & 1))
                if k == 1:
                    s.bbstep()
                if s.odr[0] & 0x700 or s.odr[2] & 0x1103 or s.odr[3] & 3:
                    s.fail('actuator/emitter/IMU output driven high')
        if a == 0x40005804 and v & (1 << 13):
            s.cr2, s.n = v, v >> 16 & 255
            s.sel = s.find(v >> 1 & 127)
            s.first = True
            s.isr = 0x31 if not s.sel else 4 if v & (1 << 10) else 2
        if a == 0x40005828 and s.sel:
            if s.first:
                s.sel.ptr, s.first = v & 255, False
            else:
                s.sel.write(s.sel.ptr, v & 255)
                s.sel.ptr += 1
            s.n -= 1
            s.isr = 2 if s.n else 0x20 if s.cr2 & (1 << 25) else 0x40
        if a == 0x4000581C:
            s.isr &= ~(v & 0x3F38)
        if a == 0x40005800 and not v & 1:
            s.isr = 1

    def onr(s, uc, acc, a, n, v, _):
        if a == 0x4000441C:
            s.w(a, 128)
        if a == 0x40005818:
            s.w(a, 1 if s.stuck else s.isr)
        if a == 0x40005824 and s.sel:
            s.w(a, s.sel.read(s.sel.ptr))
            s.sel.ptr += 1
            s.n -= 1
            s.isr = 4 if s.n else 0x20
        if a == 0x50000410:
            s.w(a, s.lvl(10) << 10 | s.lvl(11) << 11 |
                sum(1 << b for b, d in zip((0, 1, 5), s.devs) if d.wired))
        if a == 0x50000810:
            s.w(a, sum(int(s.highz == i or (s.odr[2] >> (9 + i) & 1 and d.wired)) << (9 + i)
                       for i, d in enumerate(s.devs)))

    def bbstep(s):
        """Independent slave: module SCL on PB11, SDA on PB10 (exchanged wires)."""
        o, b = s.odr[1], s.bb
        s.drive = {10: o >> 10 & 1, 11: o >> 11 & 1}
        c, d = s.drive[11], s.drive[10]
        dev = next((x for x in s.devs if x.alive() and x.swapped), None)
        oc, od = b['c'], b['d']
        b['c'], b['d'] = c, d
        if not dev:
            b.update(pull=0, state='idle')
        elif oc and c and od and not d:
            b.update(state='addr', n=0, v=0, pull=0)
        elif oc and c and not od and d:
            b.update(state='idle', pull=0)
        elif b['state'] == 'idle':
            pass
        elif not oc and c:
            if b['n'] < 8:
                b['v'] = b['v'] << 1 | d
            b['n'] += 1
        elif oc and not c:
            if b['state'] == 'read':
                b['pull'] = int(b['n'] < 8 and not dev.read(dev.ptr) >> (7 - b['n']) & 1)
            elif b['n'] == 8:
                b['pull'] = int(b['state'] == 'reg' or b['v'] >> 1 == 0x29)
            elif b['n'] == 9:
                b['pull'] = 0
                if b['state'] == 'reg':
                    dev.ptr = b['v']
                    b['state'] = 'idle'
                elif b['v'] >> 1 != 0x29:
                    b['state'] = 'idle'
                elif b['v'] & 1:
                    b.update(state='read', n=0, pull=int(not dev.read(dev.ptr) & 128))
                else:
                    b.update(state='reg', n=0, v=0)


def N():
    return Dev(wired=False)


def has(r, *t):
    for x in t:
        assert x in r.text, f'missing {x!r} in:\n{r.text}'


def lines(r):
    return [l for l in r.text.splitlines() if l.startswith('t=')]


NAMES = ['LEFT (J8)', 'CENTER (J9)', 'RIGHT (J12)']

r = Run([Dev(mm=251), Dev(mm=366), Dev(mm=1234)])
has(r, 'MOPBOT TOF DIAG v2', 'Reset flags: POWER', 'none (expected)', *[n + ': RUNNING' for n in NAMES])
assert [d.addr for d in r.devs] == [0x2A, 0x2B, 0x2C]
l = lines(r)[-1]
for t in ('LEFT 251mm avg 251 [251-251]', 'CENTER 366mm', 'RIGHT 1234mm', 'sig 5.00 amb 0.03'):
    assert t in l, l
assert r.g(0x4000440C) == 139 and r.g(0x50000C00) >> 10 & 3 == 2 and r.g(0x50000804) & 0xE00 == 0xE00
assert r.g(0x20000000) == 0x4D4F5444 and r.g(0x50000800) >> 18 & 63 == 0b010101
has(r, 'vectors OK', 'Timer OK (interrupt)')
assert r.g(0xE000ED08) == 0x08000000
print('three sensors ok:', l)
r = Run([Dev(mm=251), N(), Dev(mm=300)], irq=False, seconds=12)
has(r, 'TIMER INTERRUPT NOT ARRIVING', 'Using polled timer instead', 'LEFT 251mm', 'RIGHT 300mm')
assert 'drop 0' in lines(r)[-1] and 'LOST' not in r.text, lines(r)[-1]

r = Run([N(), N(), N()], seconds=20)
has(r, 'XSHUT_STUCK_LOW')
assert len(lines(r)) >= 30 and r.text.count('=== MOPBOT') >= 2, 'must keep talking with no sensors'

for i in range(3):
    ds = [N(), N(), N()]
    ds[i] = Dev(mm=100)
    r = Run(ds)
    assert [n + ': RUNNING' in r.text for n in NAMES] == [j == i for j in range(3)], r.text
    ds = [N(), N(), N()]
    ds[i] = Dev(swapped=True)
    r = Run(ds)
    assert [n + ': SDA_SCL_SWAPPED' in r.text for n in NAMES] == [j == i for j in range(3)], r.text

# Straight-through cable: SDA/SCL and XSHUT/INT both exchanged, so always awake.
r = Run([N(), N(), Dev(swapped=True, xshut=False)])
has(r, 'RIGHT (J12): SDA_SCL_SWAPPED')
r = Run([N(), N(), Dev(xshut=False)])
has(r, 'XSHUT low: 0x29', 'ALREADY_AWAKE')
dead = Dev()
dead.dead = True
has(Run([dead, N(), N()]), 'LEFT (J8): NO_ACK')
has(Run([Dev(), N(), N()], highz=0), 'LEFT (J8): XSHUT_STUCK_HIGH')
has(Run([Dev(id0=0x12), N(), N()]), 'LEFT (J8): BAD_ID')
has(Run([Dev(cut=40), Dev(), N()]), 'LEFT (J8): INIT_FAILED', 'i2c_error', 'CENTER 250mm')
for pin, t in ((10, 'SCL_STUCK_LOW'), (11, 'SDA_STUCK_LOW')):
    r = Run([Dev(), Dev(), Dev()], stuck=pin)
    has(r, t)
    assert len(lines(r)) >= 2
has(Run([Dev(mm=8190, st=4), Dev(st=6), Dev(st=10)]),
    'NO_TARGET_OR_WEAK(raw 8190,st 4)', 'OUT_OF_RANGE', 'TOO_CLOSE')


def glitch(run):
    if run.ms == 2000:
        run.devs[1].dead = True
    if run.ms == 4000:
        run.devs[1].dead = False


r = Run([Dev(), Dev(), Dev()], seconds=12, event=glitch)
has(r, 'CENTER (J9): LOST')
l = lines(r)[-1]
assert 'drop 1' in l and 'CENTER 250mm' in l, l
assert 'LEFT (J8): LOST' not in r.text and 'SWAPPED' not in r.text
has(Run([N(), N(), N()], fault=True), 'CPU FAULT')
print('PASS: compiled image against modeled hardware. Normal, empty, single-port, swapped SDA/SCL,')
print('straight-through cable, open/stuck XSHUT, no ACK, bad ID, init loss, stuck bus, range statuses,')
print('dropout with recovery, CPU fault text. Actuator outputs stayed low. Not a hardware test.')
