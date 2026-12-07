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
from unicorn.arm_const import UC_ARM_REG_SP, UC_ARM_REG_PC, UC_ARM_REG_LR, UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2

binary = (HERE/'build/mopbot_mmc5983ma.bin').read_bytes()
sp, reset = struct.unpack_from('<II', binary)
assert sp == 0x20009000 and reset & 1
assert 0x080000C0 <= reset < 0x08000000 + len(binary)
image, base = {}, 0
for line in (HERE/'build/mopbot_mmc5983ma.hex').read_text().splitlines():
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
for line in (HERE/'build/mopbot_mmc5983ma.symbols.txt').read_text().splitlines():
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
    assert get(m,0x20000000)==0x4D4F5047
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



class MagnetModel:
    # Register-transfer stubs; not an electrical/I2C model.
    def __init__(self,m,fail=None):
        self.fail=fail; self.frame=0; self.writes=[]; self.ids=0
        m.hook_add(UC_HOOK_CODE,self.write,begin=symbols['write_regs'],end=symbols['write_regs'])
        m.hook_add(UC_HOOK_CODE,self.read,begin=symbols['read_regs'],end=symbols['read_regs'])
    def ret(self,m,value):
        m.reg_write(UC_ARM_REG_R0,value)
        m.reg_write(UC_ARM_REG_PC,m.reg_read(UC_ARM_REG_LR))
    def write(self,m,address,size,_):
        reg=m.reg_read(UC_ARM_REG_R0)&255
        data=bytes(m.mem_read(m.reg_read(UC_ARM_REG_R1),m.reg_read(UC_ARM_REG_R2)))
        self.writes.append((reg,data))
        if self.fail=='nack':
            put(m,0x20000008,9); self.ret(m,0); return
        assert len(data)==1
        assert reg != 8, 'Status clear is unnecessary with interrupts disabled'
        assert (reg,data[0]) in [(10,0),(11,0),(9,8),(9,32),(9,33)]
        if (reg,data[0])==(9,33): self.frame+=1
        self.ret(m,1)
    def read(self,m,address,size,_):
        reg=m.reg_read(UC_ARM_REG_R0)&255
        pointer=m.reg_read(UC_ARM_REG_R1); length=m.reg_read(UC_ARM_REG_R2)
        if reg==0x2F:
            self.ids+=1; data=bytes([0 if self.fail=='id' else 0x30])
        elif reg==8:
            data=bytes([(0 if self.fail=='otp' else 16) | (1 if self.frame and self.fail!='timeout' else 0)])
        elif reg==0:
            x,y,z=131072+self.frame,130001,140003
            data=bytes([x>>10,(x>>2)&255,y>>10,(y>>2)&255,z>>10,(z>>2)&255,
                        ((x&3)<<6)|((y&3)<<4)|((z&3)<<2)])
        else:
            raise AssertionError(('unexpected read',reg))
        assert len(data)==length
        m.mem_write(pointer,data); self.ret(m,1)

def run(failure=None):
    m,q=machine(); model=MagnetModel(m,failure)
    enable(m); put(m,0x20000020,2)
    for _ in range(600):
        step(m,100000)
        if get(m,0x20000024)==5 or (get(m,0x20000058)>=20 and get(m,0x20000068)%2==0):
            return m,model
    raise AssertionError('State transition did not finish')

m,model=run()
assert get(m,0x20000008)==0 and get(m,0x20000024)==3
assert get(m,0x20000010)==0x30 and get(m,0x20000014)==8 and model.ids==8
assert get(m,0x20000074)==1 and get(m,0x20000064)==1
assert get(m,0x20000058)>=20
assert get(m,0x20000040)==get(m,0x2000004C)-131072
assert get(m,0x20000044)==((-1071)&0xFFFFFFFF)
assert get(m,0x20000048)==8931
assert get(m,0x20000050)==130001 and get(m,0x20000054)==140003
assert model.writes[:4]==[(10,bytes([0])),(11,bytes([0])),(9,bytes([8])),(9,bytes([32]))]
put(m,0x20000020,3); step(m)
assert get(m,0x20000024)==4 and get(m,0x20000028)==0
for failure,code in [('id',8),('otp',10),('nack',9),('timeout',13)]:
    m,model=run(failure)
    assert get(m,0x20000024)==5 and get(m,0x20000008)==code,(failure,get(m,0x20000008))
    assert get(m,0x20000028)==0
m,q=machine(); enable(m)
put(m,0x50000014,1<<9); step(m)
assert get(m,0x20000008)==2 and get(m,0x20000028)==0
m,q=machine(); enable(m)
m.reg_write(UC_ARM_REG_PC,struct.unpack_from('<I',binary,8)[0]); step(m)
assert get(m,0x20000008)==1 and get(m,0x20000028)==0
print('PASS: image integrity, boot off, deliberate power/identity/measure/off;')
print('eight IDs, OTP check, SET/AutoSR/one-shot commands, 18-bit extraction/centering;')
print('no actuator assertions; wrong-ID/OTP/NACK/timeout/output/exception shutdown.')
print('Register-transfer mocks: not physical I2C, timing or magnetometer validation.')
