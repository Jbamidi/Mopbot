"""Run the compiled image against modeled GPIO, TIM1, ADC, IWDG and USART. No hardware."""
from pathlib import Path
import re
import struct
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / '.local/reviews/driver_unloaded_testdeps'))
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS, UC_HOOK_MEM_WRITE, UC_HOOK_MEM_READ, UC_HOOK_BLOCK
from unicorn.arm_const import UC_ARM_REG_SP

BIN = (HERE / 'build/mopbot_pump_test.bin').read_bytes()
SYM = {f[2]: int(f[0], 16) for l in (HERE / 'build/symbols.txt').read_text().splitlines()
       if len(f := l.split()) == 3}
assert SYM['status'] == 0x20000000
assert struct.unpack_from('<II', BIN) == (0x20009000, SYM['Reset_Handler'] | 1)
assert struct.unpack_from('<I', BIN, 60)[0] == SYM['SysTick_Handler'] | 1
out, base = {}, 0
for l in (HERE / 'build/mopbot_pump_test.hex').read_text().split():
    b = bytes.fromhex(l[1:])
    assert sum(b) & 255 == 0
    if b[3] == 4:
        base = int.from_bytes(b[4:6], 'big') << 16
    if b[3] == 0:
        for i, v in enumerate(b[4:4 + b[0]]):
            out[base + (b[1] << 8 | b[2]) + i] = v
assert len(out) == len(BIN) and all(out[0x08000000 + i] == v for i, v in enumerate(BIN))

GA, GB, GC, GD = (0x50000000 + 0x400 * k for k in range(4))
TIM1, ADC = 0x40012C00, 0x40012400


class Run:
    def __init__(s, press=lambda t: set(), seconds=4, irq=True, fault=False, nfault=None,
                 vin=12000, sag=None, ma=lambda duty: 250 * duty):
        s.press, s.limit, s.irq, s.nfault, s.vin, s.sag, s.ma = press, seconds * 1000, irq, nfault, vin, sag, ma
        s.ms, s.k, s.cf, s.out, s.error, s.adc_i = 0, 0, 0, bytearray(), None, 0
        s.trace, s.wd_on, s.wd_gap = [], False, 0
        m = s.m = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
        for a, n in [(0x08000000, 0x20000), (0x20000000, 0x10000), (0x40000000, 0x30000),
                     (0x50000000, 0x2000), (0xE000E000, 0x2000), (0, 0x1000)]:
            m.mem_map(a, n)
        m.mem_write(0x08000000, BIN)
        m.mem_write(0, BIN[:192])
        s.w(0x40021060, 1 << 27)
        for k, v in enumerate([0xEBFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF]):
            s.w(0x50000000 + 0x400 * k, v)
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

    def fail(s, text):
        s.error = s.error or text
        s.m.emu_stop()

    def duty(s):
        awake = bool(s.g(GC + 0x14) >> 8 & 1)
        mode = s.g(GA) >> 20 & 3
        moe = s.g(TIM1 + 0x44) >> 15 & 1 and s.g(TIM1) & 1
        if mode == 2 and moe:
            d = min(s.g(TIM1 + 0x3C), 800) / 800
        else:
            d = 1.0 if mode == 1 and s.g(GA + 0x14) >> 10 & 1 else 0.0
        return awake, d

    def tick(s, uc, a, n, _):
        s.k += 1
        if s.k % 100:
            return
        s.ms += 1
        s.cf = 1
        if s.irq:
            s.w(0x20000004, s.g(0x20000004) + 1)
        awake, d = s.duty()
        if not s.ms % 10:
            s.trace.append((s.ms, awake, d))
        if s.g(0x20000000) and (s.g(GA + 0x14) & 0x300 or (s.g(GA) >> 16 & 15) != 5):
            s.fail('wheel EN PA8/PA9 must stay GPIO low')
        if s.g(GC + 0x14) & 0x1E03 or s.g(GD + 0x14) & 3:
            s.fail('emitter/IMU/XSHUT/wheel PH output driven high')
        s.wd_gap += s.wd_on
        if s.wd_gap > 1000:
            s.fail('watchdog not refreshed for 1 s')
        if s.ms >= s.limit:
            uc.emu_stop()

    def sys(s, uc, acc, a, n, v, _):
        s.w(a, s.g(a) & 0xFFFF | s.cf << 16)
        s.cf = 0

    def onw(s, uc, acc, a, n, v, _):
        v &= 0xFFFFFFFF
        if a == 0x40004428:
            s.out.append(v & 255)
        if a == 0x40003000:
            s.wd_on |= v == 0xCCCC
            if v == 0xAAAA:
                s.wd_gap = 0
        if a in (GA + 0x18, GC + 0x18, GD + 0x18):
            p = a - 4
            s.w(p, (s.g(p) & ~(v >> 16)) | (v & 0xFFFF))

    def onr(s, uc, acc, a, n, v, _):
        if a == 0x4000441C:
            s.w(a, 0xC0)
        if a == 0x4000300C:
            s.w(a, 0)
        if a == ADC + 8:
            s.w(a, s.g(a) & ~(1 << 31) & ~4)
        if a == ADC:
            s.w(a, 1 | 4 | 8 | (1 << 13))
        if a == ADC + 0x40:
            ch = s.adc_i % 2
            s.adc_i += 1
            if ch == 0:
                mv = s.sag(s.ms) if s.sag else s.vin
                s.w(a, int(mv / 11 * 4095 / 3370))
            else:
                awake, d = s.duty()
                ma = s.ma(d) if awake else 0
                s.w(a, min(4095, int(ma * 2.2 * 4095 / 3370)))
        if a in (GC + 0x10, GD + 0x10):
            pr = s.press(s.ms)
            if a == GC + 0x10:
                s.w(a, ('L' not in pr) << 2 | ('R' not in pr) << 3)
            else:
                nf = 0 if s.nfault and s.ms >= s.nfault else 1
                s.w(a, ('S' not in pr) << 9 | nf << 8)


def has(r, *t):
    for x in t:
        assert x in r.text, f'missing {x!r} in:\n{r.text[-3000:]}'


def lacks(r, *t):
    for x in t:
        assert x not in r.text, f'unexpected {x!r} in:\n{r.text[-3000:]}'


def tap(*at, who='S', hold=150):
    return lambda t: {who} if any(a <= t < a + hold for a in at) else set()


def awake_spans(r):
    spans, start = [], None
    for t, awake, _ in r.trace:
        if awake and start is None:
            start = t
        if not awake and start is not None:
            spans.append((start, t))
            start = None
    return spans


r = Run(seconds=3)
has(r, 'MOPBOT PUMP TEST v1', 'Reset flags: POWER', 'Timer OK (interrupt)', 'ADC OK', 'VIN 11.9', '(press START)')
assert not awake_spans(r) and r.g(0x20000000) == 0x4D4F5050
print('idle ok')

r = Run(tap(1000), seconds=12)
has(r, 'run #1', 'LEVEL 1/3: 30% duty', 'LEVEL 2/3: 60% duty', 'LEVEL 3/3: 100% duty', 'PUMP TEST COMPLETE')
lacks(r, 'STOPPED:', 'WARNING')
spans = awake_spans(r)
assert len(spans) == 1 and not r.trace[-1][1], spans
held = {round(d, 2) for t, a, d in r.trace if a}
for want in (0.3, 0.6, 1.0):
    assert want in held, held
first = next(t for t, a, d in r.trace if d > 0)
full = next(t for t, a, d in r.trace if d >= 0.299)
assert full - first >= 250, 'no soft start'
avg = [int(x) for x in re.findall(r'% done: average I (\d+) mA', r.text)]
assert len(avg) == 3 and 60 < avg[0] < 90 and 230 < avg[2] < 260, avg
assert 9800 <= spans[0][1] - spans[0][0] <= 10200, spans
print('full run ok, averages', avg, 'awake', spans)

r = Run(tap(1000, 2500), seconds=4)
has(r, 'STOPPED: START pressed')
assert awake_spans(r)[0][1] <= 2560
has(Run(lambda t: tap(1000)(t) | tap(5000, who='R')(t), seconds=6), 'STOPPED: bumper pressed')
has(Run(tap(1000, 2000, 2600, 4800), seconds=6), 'START ignored: wait 2 s', 'run #2')
has(Run(tap(1000), nfault=1500, seconds=2), 'STOPPED: nFAULT low')
has(Run(tap(1000), sag=lambda t: 9900 if t > 1500 else 12000, seconds=2), 'input voltage sagged')
has(Run(tap(1000), ma=lambda d: 900 if d > 0.5 else 100, seconds=6), 'STOPPED: over current')
r = Run(tap(1000), ma=lambda d: 0, seconds=12)
has(r, 'WARNING: almost no pump current', 'PUMP TEST COMPLETE')
assert r.text.count('WARNING') == 1
r = Run(lambda t: {'S'} if t < 2000 else set(), seconds=3)
has(r, 'a button is held')
assert not awake_spans(r)
print('aborts, cooldown, nFAULT, sag, over current, open-load warning, held START ok')

has(Run(tap(9000), seconds=11, irq=False), 'Using polled timer instead', 'LEVEL 1/3')
has(Run(fault=True), 'CPU FAULT')
print('PASS: compiled image against modeled pump driver/ADC/buttons: 30/60/100 % levels, soft start,')
print('sleep after, wheel EN held low, START/bumper abort, cooldown, nFAULT, sag, over current,')
print('open-load warning, held START, watchdog refresh, timer fallback, fault text. Not a hardware test.')
