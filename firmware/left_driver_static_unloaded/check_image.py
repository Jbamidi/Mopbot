"""Image checks plus compiled ARM control-flow tests with simple MMIO models.
Not a model of actual STM32 timing, reset faults, DRV8876 or electrical behavior.
Uses locally installed Unicorn under .local/reviews/driver_unloaded_testdeps.
"""
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / '.local/reviews/driver_unloaded_testdeps'))
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS, UC_HOOK_MEM_WRITE
from unicorn.arm_const import UC_ARM_REG_SP, UC_ARM_REG_PC

binary = (HERE / 'build/mopbot_static_unloaded.bin').read_bytes()
sp, reset = struct.unpack_from('<II', binary)
assert sp == 0x20009000 and reset & 1
assert 0x080000C0 <= reset < 0x08000000 + len(binary)
memory, base = {}, 0
for line in (HERE / 'build/mopbot_static_unloaded.hex').read_text().splitlines():
    record = bytes.fromhex(line[1:])
    assert sum(record) % 256 == 0
    length, address, kind = record[0], int.from_bytes(record[1:3], 'big'), record[3]
    data = record[4:4+length]
    if kind == 4:
        base = int.from_bytes(data, 'big') << 16
    if kind == 0:
        for i, value in enumerate(data):
            memory[base+address+i] = value
assert len(memory) == len(binary)
assert bytes(memory[0x08000000+i] for i in range(len(binary))) == binary

def get32(machine, address):
    return struct.unpack('<I', machine.mem_read(address, 4))[0]

def set32(machine, address, value):
    machine.mem_write(address, struct.pack('<I', value))

def machine():
    m = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
    for address, length in [(0x08000000, 0x1000), (0x20000000, 0x10000),
                            (0x40000000, 0x30000), (0x50000000, 0x2000),
                            (0xE000E000, 0x1000)]:
        m.mem_map(address, length)
    m.mem_write(0x08000000, binary)
    m.reg_write(UC_ARM_REG_SP, sp)
    m.reg_write(UC_ARM_REG_PC, reset)
    set32(m, 0x50000410, 1 << 13)  # model nFAULT pull-up
    def bsrr(uc, access, address, size, value, _):
        for port in [0x50000000, 0x50000400, 0x50000800, 0x50000C00]:
            if address == port + 0x18:
                set_bits, clear_bits = value & 0xFFFF, value >> 16
                if port == 0x50000000:
                    assert not (set_bits & 0x600), 'Right/pump PWM high'
                    if set_bits & 0x100:
                        assert get32(uc, 0x20000024) == 2
                        assert get32(uc, 0x50000814) & 0x100
                if port == 0x50000C00:
                    assert not (set_bits & 2), 'Right DIR high'
                    if set_bits & 1:
                        assert not (get32(uc, 0x50000014) & 0x100), 'PH changed with EN high'
                odr = get32(uc, port+0x14)
                set32(uc, port+0x14, (odr & ~clear_bits) | set_bits)
    m.hook_add(UC_HOOK_MEM_WRITE, bsrr)
    step(m, 5000)
    assert get32(m, 0x20000000) == 0x4D4F5044
    assert get32(m, 0x20000024) == 1
    assert not (get32(m, 0x50000814) & 0x100)
    return m

def step(m, count=1000):
    m.emu_start(m.reg_read(UC_ARM_REG_PC) | 1, 0x08001000, count=count)

def begin(m, command):
    set32(m, 0x20000020, command)
    step(m)
    assert get32(m, 0x20000020) == command  # stable GUI readback
    assert get32(m, 0x20000024) == 2
    assert get32(m, 0x50000814) & 0x100
    assert not (get32(m, 0x50000014) & 0x700)
    assert get32(m, 0x50000C14) & 3 == command - 1

for command in (1, 2):
    for start in (0, 0xFFFFFFF0):
        m = machine()
        set32(m, 0x20000004, start)
        begin(m, command)
        for elapsed, state, en in [(4,2,0),(5,3,1),(20004,3,1),(20005,4,0)]:
            set32(m, 0x20000004, (start+elapsed) & 0xFFFFFFFF)
            step(m)
            assert get32(m, 0x20000024) == state
            assert ((get32(m, 0x50000014) >> 8) & 7) == en
            assert (get32(m, 0x50000C14) & 3) == (command-1 if en or state==2 else 0)
            assert ((get32(m, 0x50000814) >> 8) & 1) == (state in (2,3))
            assert get32(m, 0x20000008) == 0
        set32(m, 0x20000020, 3-command)
        step(m)
        assert get32(m, 0x20000024) == 4 and get32(m, 0x20000030) == 1

m = machine()
set32(m, 0x20000020, 99)
step(m)
assert get32(m, 0x20000024) == 1
assert not (get32(m, 0x50000814) & 0x100)

for failure_tick in (5, 6):
    m = machine()
    begin(m, 2)
    if failure_tick == 6:
        set32(m, 0x20000004, 5)
        step(m)
        assert get32(m, 0x20000024) == 3
    set32(m, 0x50000410, 0)
    set32(m, 0x20000004, failure_tick)
    step(m)
    assert get32(m, 0x20000024) == 5 and get32(m, 0x20000008) == 3
    assert not (get32(m, 0x50000814) & 0x100)
    assert not (get32(m, 0x50000014) & 0x700)
    assert not (get32(m, 0x50000C14) & 3)

m = machine()
set32(m, 0x50000014, 1 << 9)
step(m)
assert get32(m, 0x20000024) == 5 and get32(m, 0x20000008) == 2

m = machine()
begin(m, 2)
set32(m, 0x20000004, 5)
step(m)
m.reg_write(UC_ARM_REG_PC, struct.unpack_from('<I', binary, 8)[0])
step(m)
assert get32(m, 0x20000008) == 1 and get32(m, 0x20000024) == 5
assert not (get32(m, 0x50000814) & 0x100)
assert not (get32(m, 0x50000014) & 0x700)
assert not (get32(m, 0x50000C14) & 3)
print('PASS: static unloaded image; boot asleep, both PH commands, stable command,')
print('wake grace/drive/timeout boundaries incl uptime wrap, no retrigger, invalid token,')
print('fault before/during drive, forbidden-output fault, exception shutdown.')
