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

binary = (HERE / 'build/mopbot_driver_unloaded.bin').read_bytes()
sp, reset = struct.unpack_from('<II', binary)
assert sp == 0x20009000 and reset & 1
assert 0x080000C0 <= reset < 0x08000000 + len(binary)
memory, base = {}, 0
for line in (HERE / 'build/mopbot_driver_unloaded.hex').read_text().splitlines():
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
                    assert not (set_bits & 0x700), 'PWM write high'
                if port == 0x50000C00:
                    assert not (set_bits & 3), 'DIR write high'
                odr = get32(uc, port+0x14)
                set32(uc, port+0x14, (odr & ~clear_bits) | set_bits)
    m.hook_add(UC_HOOK_MEM_WRITE, bsrr)
    step(m, 5000)
    assert get32(m, 0x20000000) == 0x4D4F5055
    assert get32(m, 0x20000024) == 1
    assert not (get32(m, 0x50000814) & 0x100)
    return m

def step(m, count=1000):
    m.emu_start(m.reg_read(UC_ARM_REG_PC) | 1, 0x08001000, count=count)

def wake(m):
    set32(m, 0x20000020, 0x57414B45)
    step(m)
    assert get32(m, 0x20000020) == 0
    assert get32(m, 0x20000024) == 2
    assert get32(m, 0x50000814) & 0x100

m = machine()
set32(m, 0x20000020, 123)  # invalid token does not wake
step(m)
assert get32(m, 0x20000024) == 1
wake(m)
set32(m, 0x20000004, 5)
step(m)
assert get32(m, 0x20000024) == 3
set32(m, 0x20000004, 59999)
step(m)
assert get32(m, 0x20000024) == 3
set32(m, 0x20000004, 60000)
step(m)
assert get32(m, 0x20000024) == 4
assert not (get32(m, 0x50000814) & 0x100)
set32(m, 0x20000020, 0x57414B45)
step(m)
assert get32(m, 0x20000024) == 4 and get32(m, 0x20000030) == 1

m = machine()
wake(m)
set32(m, 0x50000410, 0)
set32(m, 0x20000004, 5)
step(m)
assert get32(m, 0x20000024) == 5 and get32(m, 0x20000008) == 3
assert not (get32(m, 0x50000814) & 0x100)

m = machine()
set32(m, 0x50000014, 1 << 8)  # emulate unexpected PWM ODR high
step(m)
assert get32(m, 0x20000024) == 5 and get32(m, 0x20000008) == 2
assert not (get32(m, 0x50000014) & 0x700)
assert not (get32(m, 0x50000814) & 0x100)
print('PASS: image format/vector; compiled ARM boot asleep, invalid command,')
print('deliberate wake, grace period, awake, timeout boundary, no retrigger,')
print('nFAULT shutdown and unexpected-output shutdown. No PWM/DIR set-high writes.')
