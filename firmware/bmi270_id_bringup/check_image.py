"""Compiled ARM control-flow tests; no physical timing/electrical validation.
Requires the same local Unicorn dependency used by existing driver checks.
SDA samples are scripted at sample_sda; SCL/idle GPIO reads model pullups.
"""
from pathlib import Path
import struct
import sys
from collections import deque

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / '.local/reviews/driver_unloaded_testdeps'))
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS
from unicorn import UC_HOOK_MEM_WRITE, UC_HOOK_MEM_READ, UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_SP, UC_ARM_REG_PC, UC_ARM_REG_LR, UC_ARM_REG_R0

binary = (HERE/'build/mopbot_bmi270_id.bin').read_bytes()
sp, reset = struct.unpack_from('<II', binary)
assert sp == 0x20009000 and reset & 1
assert 0x080000C0 <= reset < 0x08000000 + len(binary)
image, base = {}, 0
for line in (HERE/'build/mopbot_bmi270_id.hex').read_text().splitlines():
    record = bytes.fromhex(line[1:])
    assert sum(record) % 256 == 0
    length, address, kind = record[0], int.from_bytes(record[1:3], 'big'), record[3]
    if kind == 4:
        base = int.from_bytes(record[4:6], 'big') << 16
    if kind == 0:
        for i, value in enumerate(record[4:4+length]):
            image[base+address+i] = value
assert len(image) == len(binary) < 128*1024
assert bytes(image[0x08000000+i] for i in range(len(binary))) == binary
symbols = {}
for line in (HERE/'build/mopbot_bmi270_id.symbols.txt').read_text().splitlines():
    fields = line.split()
    if len(fields) == 3:
        symbols[fields[2]] = int(fields[0], 16) & ~1
assert 'sample_sda' in symbols

def get(m, address):
    return struct.unpack('<I', m.mem_read(address, 4))[0]

def put(m, address, value):
    m.mem_write(address, struct.pack('<I', value))

def step(m, count=20000):
    m.emu_start(m.reg_read(UC_ARM_REG_PC)|1, 0x08020000, count=count)

def machine(samples=()):
    m = Uc(UC_ARCH_ARM, UC_MODE_THUMB|UC_MODE_MCLASS)
    for address, length in [(0x08000000,0x20000),(0x20000000,0x10000),
                            (0x40000000,0x30000),(0x50000000,0x2000),(0xE000E000,0x1000)]:
        m.mem_map(address, length)
    m.mem_write(0x08000000, binary)
    m.reg_write(UC_ARM_REG_SP, sp)
    m.reg_write(UC_ARM_REG_PC, reset)
    put(m, 0x50000410, 0x300)
    queue = deque(samples)
    def write(uc, access, address, size, value, _):
        for port in (0x50000000,0x50000400,0x50000800,0x50000C00):
            if address != port+0x18:
                continue
            high, low = value & 0xFFFF, value >> 16
            if port == 0x50000000:
                assert not high & 0x700, 'Actuator PWM asserted'
            if port == 0x50000800:
                assert not high & 0xF03, 'Actuator/sensor auxiliary enable asserted'
                if low & 0x1000:
                    assert get(uc, 0x50000400) & (0xF<<16) == 0, 'Bus drives during power-off'
            if port == 0x50000C00:
                assert not high & 3, 'Motor direction asserted'
            put(uc, port+0x14, (get(uc,port+0x14)&~low)|high)
    def read(uc, access, address, size, value, _):
        if address == 0xE000E010:
            put(uc, address, 0x10005)  # accelerate polled milliseconds, no real timing claim
    def sample(uc, address, size, _):
        assert queue, 'Unexpected SDA sample'
        uc.reg_write(UC_ARM_REG_R0, queue.popleft())
        uc.reg_write(UC_ARM_REG_PC, uc.reg_read(UC_ARM_REG_LR))
    m.hook_add(UC_HOOK_MEM_WRITE, write)
    m.hook_add(UC_HOOK_MEM_READ, read)
    m.hook_add(UC_HOOK_CODE, sample, begin=symbols['sample_sda'], end=symbols['sample_sda'])
    step(m)
    assert get(m,0x20000000)==0x4D4F5049
    assert get(m,0x20000024)==1 and get(m,0x20000028)==0
    assert get(m,0x2000000C)==1
    return m, queue

def enable(m):
    put(m,0x20000020,1)
    step(m)
    assert get(m,0x20000024)==2 and get(m,0x20000028)==1
    assert get(m,0x50000400)&(0xF<<16)==0
    assert get(m,0x20000020)==1  # retained for GUI verification

def finish(m):
    for _ in range(100):
        step(m,100000)
        if get(m,0x20000024) in (3,5):
            return
    raise AssertionError('Read did not terminate within instruction budget')

bits = lambda value: [(value>>i)&1 for i in range(7,-1,-1)]
m,q=machine(([0,0,0]+bits(0x24))*8)
put(m,0x20000020,2)
step(m)
assert get(m,0x20000024)==1  # cannot access bus before power command
enable(m)
put(m,0x20000020,2)
finish(m)
assert not q and get(m,0x20000008)==0
assert get(m,0x20000010)==0x24 and get(m,0x20000014)==8
assert get(m,0x20000030)==8 and get(m,0x20000024)==3
step(m)
assert get(m,0x20000030)==8  # no repeated transaction after completed command
put(m,0x20000020,3)
step(m)
assert get(m,0x20000024)==4 and get(m,0x20000028)==0

for samples, code in [([1],5),([0,1],6),([0,0,1],7),([0,0,0]+bits(0xFF),8)]:
    m,q=machine(samples)
    enable(m)
    put(m,0x20000020,2)
    finish(m)
    assert get(m,0x20000008)==code and get(m,0x20000028)==0

for levels, code in [(0x200,3),(0x100,3),(0,3)]:
    m,q=machine()
    enable(m)
    put(m,0x50000410,levels)
    put(m,0x20000020,2)
    finish(m)
    assert get(m,0x20000008)==code and get(m,0x20000028)==0

m,q=machine()
enable(m)
put(m,0x50000014,1<<9)
step(m)
assert get(m,0x20000008)==2 and get(m,0x20000028)==0
m,q=machine()
enable(m)
m.reg_write(UC_ARM_REG_PC,struct.unpack_from('<I',binary,8)[0])
step(m)
assert get(m,0x20000008)==1 and get(m,0x20000028)==0
print('PASS: HEX/BIN/vectors; boot off, deliberate enable/read/off, eight IDs,')
print('no repeat, no actuator assertions, NACK stages/bad ID/stuck bus,')
print('output corruption and exception shut sensor off. Not hardware validation.')
