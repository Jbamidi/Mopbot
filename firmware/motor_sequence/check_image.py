"""Run the compiled image against modeled GPIO, TIM1/2/3, ADC, IWDG and USART. No hardware."""
from pathlib import Path
import re
import struct
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / '.local/reviews/driver_unloaded_testdeps'))
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS, UC_HOOK_MEM_WRITE, UC_HOOK_MEM_READ, UC_HOOK_BLOCK
from unicorn.arm_const import UC_ARM_REG_SP

BIN = (HERE / 'build/mopbot_motor_sequence.bin').read_bytes()
SYM = {f[2]: int(f[0], 16) for l in (HERE / 'build/symbols.txt').read_text().splitlines()
       if len(f := l.split()) == 3}
assert SYM['status'] == 0x20000000
assert struct.unpack_from('<II', BIN) == (0x20009000, SYM['Reset_Handler'] | 1)
assert struct.unpack_from('<I', BIN, 60)[0] == SYM['SysTick_Handler'] | 1
out, base = {}, 0
for l in (HERE / 'build/mopbot_motor_sequence.hex').read_text().split():
    b = bytes.fromhex(l[1:])
    assert sum(b) & 255 == 0
    if b[3] == 4:
        base = int.from_bytes(b[4:6], 'big') << 16
    if b[3] == 0:
        for i, v in enumerate(b[4:4 + b[0]]):
            out[base + (b[1] << 8 | b[2]) + i] = v
assert len(out) == len(BIN) and all(out[0x08000000 + i] == v for i, v in enumerate(BIN))

GA, GB, GC, GD = (0x50000000 + 0x400 * k for k in range(4))
TIM1, TIM2, TIM3, ADC = 0x40012C00, 0x40000000, 0x40000400, 0x40012400


class Run:
    """press: ms -> set of pressed buttons {'L','R','S'}. Model options change wheels/supply."""

    def __init__(s, press=lambda t: set(), seconds=4, irq=True, fault=False, nfault=None,
                 vin=12000, sag=None, ma=150, stall=None, encoder=True, hang=None):
        s.press, s.limit, s.irq, s.nfault, s.vin, s.sag, s.ma = press, seconds * 1000, irq, nfault, vin, sag, ma
        s.stall, s.encoder, s.hang = stall, encoder, hang
        s.ms, s.k, s.cf, s.out, s.error, s.adc_i = 0, 0, 0, bytearray(), None, 0
        s.pos = [0.0, 0.0]
        s.trace = []          # (ms, awake, left signed duty, right signed duty)
        s.wd_on, s.wd_gap = False, 0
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

    def moder(s, port, pin):
        return s.g(port) >> (2 * pin) & 3

    def drive(s):
        """Signed duty fraction actually reaching each driver, and whether awake."""
        awake = bool(s.g(GC + 0x14) >> 8 & 1)
        moe = s.g(TIM1 + 0x44) >> 15 & 1 and s.g(TIM1) & 1
        d = []
        for ch, pin, ph in ((0x34, 8, 0), (0x38, 9, 1)):
            en_pwm = s.moder(GA, pin) == 2 and moe
            en_gpio = s.moder(GA, pin) == 1 and s.g(GA + 0x14) >> pin & 1
            duty = s.g(TIM1 + ch) / 800 if en_pwm else (1.0 if en_gpio else 0.0)
            sign = 1 if s.g(GD + 0x14) >> ph & 1 else -1
            d.append(sign * duty)
        return awake, d

    def tick(s, uc, a, n, _):
        s.k += 1
        if s.k % 100:
            return
        s.ms += 1
        s.cf = 1
        if s.irq and not (s.hang and s.hang <= s.ms):
            s.w(0x20000004, s.g(0x20000004) + 1)
        awake, d = s.drive()
        if not s.ms % 10:
            # Bench 1 Dec 2026: left wheel rolls forward with PH LOW, right with PH high.
            s.trace.append((s.ms, awake, -d[0], d[1]))
        if s.g(GA + 0x14) & 0x400 or s.g(GC + 0x14) & 0x1E03:
            s.fail('pump/emitter/IMU/XSHUT output driven high')
        if any(abs(x) > 0.26 for x in d):
            s.fail(f'duty above 25 % at {s.ms} ms: {d}')
        if awake and s.encoder:
            for i in range(2):
                if not (s.stall and s.stall[0] == i and s.ms >= s.stall[1]):
                    s.pos[i] += d[i] * 40  # raw counts follow PH on both, as measured
            s.w(TIM2 + 0x24, int(s.pos[0]) & 0xFFFFFFFF)
            s.w(TIM3 + 0x24, int(s.pos[1]) & 0xFFFF)
        s.wd_gap += s.wd_on
        if s.wd_gap > 1000:
            s.fail('watchdog not refreshed for 1 s (would reset)')
        if s.ms >= s.limit:
            uc.emu_stop()

    def sys(s, uc, acc, a, n, v, _):
        s.w(a, s.g(a) & 0xFFFF | s.cf << 16)
        s.cf = 0

    def onw(s, uc, acc, a, n, v, _):
        v &= 0xFFFFFFFF
        if a == 0x40004428:
            s.out.append(v & 255)
        if a == 0x40003000 and v == 0xCCCC:
            s.wd_on = True
        if a == 0x40003000 and v == 0xAAAA:
            s.wd_gap = 0
        if a in (GC + 0x18, GD + 0x18, GA + 0x18):
            k = (a - 0x50000018) // 0x400
            p = 0x50000014 + 0x400 * k
            s.w(p, (s.g(p) & ~(v >> 16)) | (v & 0xFFFF))
        if a == GD + 0x18 and v & 3 and s.g(GC + 0x14) >> 8 & 1:
            # direction change while awake must happen with zero duty
            if s.g(TIM1 + 0x34) or s.g(TIM1 + 0x38):
                s.fail('direction changed while PWM duty nonzero')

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
            awake, d = s.drive()
            ch = s.adc_i % 3
            s.adc_i += 1
            if ch == 1:
                mv = s.sag(s.ms) if s.sag else s.vin
                s.w(a, int(mv / 11 * 4095 / 3370))
            else:
                ma = (s.ma(s.ms) if callable(s.ma) else s.ma) if awake and d[ch // 2] else 0
                s.w(a, int(ma * 1.5 * 4095 / 3370))
        if a in (GB + 0x10, GC + 0x10, GD + 0x10):
            pr = s.press(s.ms)
            nf = 0 if s.nfault and s.ms >= s.nfault else 1
            if a == GB + 0x10:
                s.w(a, nf << 13)
            if a == GC + 0x10:
                s.w(a, ('L' not in pr) << 2 | ('R' not in pr) << 3)
            if a == GD + 0x10:
                s.w(a, ('S' not in pr) << 9 | 1 << 4)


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
    for t, awake, *_ in r.trace:
        if awake and start is None:
            start = t
        if not awake and start is not None:
            spans.append((start, t))
            start = None
    return spans


# 1. Idle: nothing moves, no wake, prompt shown.
r = Run(seconds=3)
has(r, 'MOPBOT MOTOR SEQUENCE v2', 'Reset flags: POWER', 'Timer OK (interrupt)', 'ADC OK',
    'VIN 11.9', '(press START)')
assert not awake_spans(r) and r.pos == [0.0, 0.0]
assert r.g(0x20000000) == 0x4D4F534D
print('idle ok')

# 2. Full sequence: order, directions, ramps, completion, sleep afterwards.
r = Run(tap(1000), seconds=14)
has(r, 'run #1', 'STEP 1/4 FORWARD', 'STEP 2/4 BACKWARD', 'STEP 3/4 RIGHT', 'STEP 4/4 LEFT',
    'SEQUENCE COMPLETE')
lacks(r, 'STOPPED:')
names = re.findall(r'STEP \d/4 (\w+)', r.text)
assert names == ['FORWARD', 'BACKWARD', 'RIGHT', 'LEFT'], names
spans = awake_spans(r)
assert len(spans) == 1 and r.trace[-1][1] is False, spans
signs = {}
for t, awake, l, rr in r.trace:
    if awake and abs(l) > 0.2:
        signs.setdefault((l > 0, rr > 0), t)
order = [k for k, _ in sorted(signs.items(), key=lambda x: x[1])]
assert order == [(True, True), (False, False), (True, False), (False, True)], order
peak = max(abs(l) for _, _, l, _ in r.trace)
assert 0.24 <= peak <= 0.2501, peak
first = next(t for t, a, l, _ in r.trace if abs(l) > 0)
full = next(t for t, a, l, _ in r.trace if abs(l) >= 0.249)
assert full - first >= 250, 'ramp up too short'
done = re.findall(r'(FORWARD|BACKWARD|RIGHT|LEFT) done: LEFT ([+-]\d+) counts, RIGHT ([+-]\d+)', r.text)
assert [(n, int(a) > 0, int(b) > 0) for n, a, b in done] == [
    ('FORWARD', True, True), ('BACKWARD', False, False), ('RIGHT', True, False), ('LEFT', False, True)], done
assert 'L enc +' in r.text and 'VIN 11.9' in r.text
print('full sequence ok:', done)
has(r, 'FORWARD: LEFT forward (PH=0), RIGHT forward (PH=1)', 'RIGHT: LEFT forward (PH=0), RIGHT backward (PH=0)')

# 3. START during the run stops at once.
r = Run(tap(1000, 2500), seconds=4)
has(r, 'STOPPED: START pressed', 'at step 1 FORWARD')
lacks(r, 'STEP 2/4')
end = awake_spans(r)[0][1]
assert end <= 2500 + 20 + 30, end
print('START abort ok at', end)

# 4. Bumper stops at once.
r = Run(lambda t: tap(1000)(t) | tap(4000, who='L')(t), seconds=5)
has(r, 'STOPPED: bumper pressed', 'at step 2 BACKWARD')
print('bumper abort ok')

# 5. Rerun after a stop needs 2 s, then works.
r = Run(tap(1000, 2000, 2600, 4800), seconds=6)
has(r, 'STOPPED: START pressed', 'START ignored: wait 2 s', 'run #2')
print('cooldown and rerun ok')

# 6. Driver fault, supply sag, over current, stall, missing encoder.
has(Run(tap(1000), nfault=1800, seconds=3), 'STOPPED: nFAULT low')
has(Run(tap(1000), sag=lambda t: 9800 if t > 1600 else 12000, seconds=3), 'input voltage sagged')
has(Run(tap(1000), ma=lambda t: 900 if t > 1600 else 150, seconds=3), 'STOPPED: over current')
r = Run(tap(1000), stall=(1, 1800), seconds=4)
has(r, 'STOPPED: stall or no encoder counts', 'at step 1 FORWARD')
has(Run(tap(1000), encoder=False, seconds=3), 'STOPPED: stall or no encoder counts')
print('fault, sag, over current, stall and no-encoder stops ok')

# 7. Holding START at power-on does not start a run.
r = Run(lambda t: {'S'} if t < 2000 else set(), seconds=3)
has(r, 'a button is held')
lacks(r, 'run #1')
assert not awake_spans(r)
print('held at power-on ok')

# 8. Timer fallback, CPU fault text.
r = Run(tap(9000), seconds=13, irq=False)
has(r, 'Using polled timer instead', 'STEP 1/4 FORWARD')
has(Run(fault=True), 'CPU FAULT')
print('PASS: compiled image against modeled drivers/encoders/ADC/buttons: sequence order and')
print('directions, 25 % cap, ramps, sleep after, START/bumper abort, cooldown, nFAULT, supply sag,')
print('over current, stall, missing encoder, held START, watchdog refresh, timer fallback, fault text.')
print('Not a hardware test.')
