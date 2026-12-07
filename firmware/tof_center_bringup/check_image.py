"""Compiled ARM tests with register-transfer mocks, not sensor/electrical tests."""
from pathlib import Path
import struct,sys,json,hashlib
from collections import deque
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parents[1]/'.local/reviews/driver_unloaded_testdeps'))
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_THUMB,UC_MODE_MCLASS,UC_HOOK_CODE,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_READ
from unicorn.arm_const import UC_ARM_REG_SP,UC_ARM_REG_PC,UC_ARM_REG_LR,UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2
name=HERE.name.removeprefix('tof_').removesuffix('_bringup')
position,pin,magic={'left':(1,9,0x4D4F5054),'center':(2,10,0x4D4F5056),'right':(3,11,0x4D4F5057)}[name]
stem='mopbot_tof_'+name
binary=(HERE/'build'/f'{stem}.bin').read_bytes()
sp,reset=struct.unpack_from('<II',binary)
assert sp==0x20009000 and reset&1 and 0x080000C0<=reset<0x08000000+len(binary)
image={};base=0
for line in (HERE/'build'/f'{stem}.hex').read_text().splitlines():
 record=bytes.fromhex(line[1:]);assert sum(record)%256==0
 n,addr,kind=record[0],int.from_bytes(record[1:3],'big'),record[3]
 if kind==4:base=int.from_bytes(record[4:6],'big')<<16
 if kind==0:image.update({base+addr+i:b for i,b in enumerate(record[4:4+n])})
assert bytes(image[0x08000000+i] for i in range(len(binary)))==binary
assert len(image)==len(binary)<128*1024
meta=json.loads((HERE/'vendor/SOURCE.json').read_text())
for f,sha in meta['files'].items():assert hashlib.sha256((HERE/'vendor'/f).read_bytes()).hexdigest()==sha
symbols={}
for line in (HERE/'build'/f'{stem}.symbols.txt').read_text().splitlines():
 f=line.split()
 if len(f)==3:symbols[f[2]]=int(f[0],16)&~1
for s in ['status','bus_read_reg','bus_write_reg','tof_initialize','tof_sample','sample_sda']:assert s in symbols
assert symbols['status']==0x20000000
# Board contract checked independently of the firmware constants.
import xml.etree.ElementTree as ET
netlist=ET.parse(HERE.parents[1]/'.local/reviews/2026-11-02-bringup-handoff/main-netlist.xml').getroot()
for netname,pinnum in [('/TOF_SCL','30'),('/TOF_SDA','31')]:
 net=next(n for n in netlist.findall('./nets/net') if n.get('name')==netname)
 assert any(n.get('ref')=='U2' and n.get('pin')==pinnum for n in net.findall('node'))
contract=(HERE.parents[1]/'docs/Mopbot_Firmware_Handoff.md').read_text(encoding='utf-8')
assert '| TOF_SCL | PB10 | 30 |' in contract and '| TOF_SDA | PB11 | 31 |' in contract
source=(HERE/'main.c').read_text()
assert '#define BUS ((1u<<10)|(1u<<11))' in source
assert 'output(B,10,1,1); output(B,11,1,1);' in source
S=0x20000000
def get(m,a):return int.from_bytes(m.mem_read(a,4),'little')
def put(m,a,v):m.mem_write(a,struct.pack('<I',v))
def ret(m,v):m.reg_write(UC_ARM_REG_R0,v);m.reg_write(UC_ARM_REG_PC,m.reg_read(UC_ARM_REG_LR))
def step(m,n=30000):m.emu_start(m.reg_read(UC_ARM_REG_PC)|1,0x08020000,count=n)
def until(m,predicate):
 for _ in range(200):
  step(m,50000)
  if predicate():return
 raise AssertionError('instruction budget exceeded')
def machine():
 m=Uc(UC_ARCH_ARM,UC_MODE_THUMB|UC_MODE_MCLASS)
 for a,n in [(0x08000000,0x20000),(S,0x10000),(0x40000000,0x30000),(0x50000000,0x2000),(0xE000E000,0x1000)]:m.mem_map(a,n)
 m.mem_write(0x08000000,binary);m.reg_write(UC_ARM_REG_SP,sp);m.reg_write(UC_ARM_REG_PC,reset)
 put(m,0x50000410,0xC00)
 def write(uc,access,a,size,v,_):
  for p in [0x50000000,0x50000400,0x50000800,0x50000C00]:
   if a!=p+0x18:continue
   high,low=v&65535,v>>16
   if p==0x50000000:assert not high&0x700,'Actuator PWM high'
   if p==0x50000C00:assert not high&3,'Motor direction high'
   if p==0x50000800:
    assert not high&0x1103,'Actuator/local sensor/cliff enable high'
    assert not high&(0xE00^(1<<pin)),'Wrong XSHUT released'
    if high&(1<<pin):assert get(uc,p+4)&(1<<pin),'XSHUT push-pull high'
   put(uc,p+0x14,(get(uc,p+0x14)&~low)|high)
 def read(uc,access,a,size,v,_):
  if a==0xE000E010:put(uc,a,0x10005)
 m.hook_add(UC_HOOK_MEM_WRITE,write);m.hook_add(UC_HOOK_MEM_READ,read)
 step(m)
 assert get(m,S)==magic and get(m,S+0x24)==1 and get(m,S+0x28)==0
 assert get(m,S+0x0C)==1 and get(m,S+0x3C)==position
 return m
class Model:
 def __init__(self,m,failure=None):
  self.failure=failure;self.page=0;self.regs={};self.started=False;self.writes=[];self.ids=0
  self.defaults={0x50:6,0x70:4,0x46:0x25,0x51:0,0x52:0x96,0x71:1,0x72:0xFE,0x91:0x3c}
  m.hook_add(UC_HOOK_CODE,self.read,begin=symbols['bus_read_reg'],end=symbols['bus_read_reg'])
  m.hook_add(UC_HOOK_CODE,self.write,begin=symbols['bus_write_reg'],end=symbols['bus_write_reg'])
 def write(self,m,a,n,_):
  reg=m.reg_read(UC_ARM_REG_R0)&255;p=m.reg_read(UC_ARM_REG_R1);n=m.reg_read(UC_ARM_REG_R2)
  data=bytes(m.mem_read(p,n));self.writes.append((self.page,reg,data))
  if self.failure=='write_nack':put(m,S+8,9);ret(m,0);return
  for i,v in enumerate(data):self.regs[(self.page,reg+i)]=v
  if reg==0xFF:self.page=data[0]
  if self.page==0 and reg==0 and data==b'\x02':self.started=True
  ret(m,1)
 def read(self,m,a,n,_):
  reg=m.reg_read(UC_ARM_REG_R0)&255;p=m.reg_read(UC_ARM_REG_R1);n=m.reg_read(UC_ARM_REG_R2)
  if self.failure=='address_nack':put(m,S+8,5);ret(m,0);return
  if reg==0xC0 and self.page==0:self.ids+=1;data=bytes([0 if self.failure=='wrong_id' else 0xEE])
  elif reg==0x83:data=bytes([0 if self.failure=='init_timeout' else 1])
  elif reg==0x92:data=b'\x85'
  elif reg==0x13:data=bytes([0 if self.started and self.failure=='range_timeout' else 7])
  elif reg==0x14 and n==12:
   if self.failure=='sample_nack':put(m,S+8,7);ret(m,0);return
   data=bytes([0x20 if self.failure=='invalid_range' else 0x58,0,0x05,0x80,0,0,0x01,0x40,0,0x20,0x01,0x5E])
  else:data=bytes(self.regs.get((self.page,reg+i),0xFF if 0xB0<=reg+i<=0xB5 else self.defaults.get(reg+i,0)) for i in range(n))
  assert len(data)==n,(reg,n,data)
  m.mem_write(p,data);ret(m,1)
def enable(m):
 put(m,S+0x20,1);step(m)
 assert get(m,S+0x24)==2 and get(m,S+0x28)==1
 assert get(m,0x50000814)&0xE00==1<<pin
 assert get(m,0x50000400)&(0xF<<20)==0
def run(failure=None):
 m=machine();model=Model(m,failure);enable(m);put(m,S+0x20,2)
 until(m,lambda:get(m,S+0x24)==5 or (get(m,S+0x50)>=20 and get(m,S+0x58)%2==0))
 return m,model
m,model=run()
assert get(m,S+8)==0 and get(m,S+0x24)==3 and get(m,S+0x74)==1
assert get(m,S+0x10)==0xEE and get(m,S+0x14)==8 and model.ids==9
assert get(m,S+0x40)==350 and get(m,S+0x48)==11
assert get(m,S+0x60)==320 and get(m,S+0x64)==32 and get(m,S+0x68)==1408
assert model.started and (0,0x0B,b'\x01') in model.writes
assert not any(p==0 and r==0x8A for p,r,d in model.writes),'Unexpected address reassignment'
put(m,S+0x20,3);step(m);assert get(m,S+0x24)==4 and get(m,S+0x28)==0
assert get(m,0x50000400)&(0xF<<20)==0
for failure,code in [('wrong_id',8),('address_nack',5),('write_nack',9),('init_timeout',10),('range_timeout',13),('sample_nack',7)]:
 m,model=run(failure)
 assert get(m,S+8)==code and get(m,S+0x24)==5,(failure,get(m,S+8),get(m,S+0x24))
 assert get(m,S+0x28)==0 and get(m,0x50000814)&0xE00==0
 assert get(m,0x50000400)&(0xF<<20)==0
 writes=len(model.writes);put(m,S+0x20,1);step(m);put(m,S+0x20,2);step(m)
 assert len(model.writes)==writes and get(m,S+0x24)==5,'Fault rearmed'
m,model=run('invalid_range');assert get(m,S+0x48)==4 and get(m,S+0x44)==0x20
m=machine();put(m,S+0x20,2);step(m);assert get(m,S+0x24)==1
enable(m);put(m,0x50000014,1<<9);step(m);assert get(m,S+8)==2 and get(m,S+0x28)==0
m=machine();enable(m);m.reg_write(UC_ARM_REG_PC,struct.unpack_from('<I',binary,8)[0]);step(m)
assert get(m,S+8)==1 and get(m,S+0x28)==0

# Actual compiled GPIO transport ACK/NACK and byte extraction on PB11.
def transport(bits,read=True,idr=0xC00):
 m=machine();q=deque(bits);put(m,0x50000410,idr)
 def sda(uc,a,n,_):
  assert q,'Unexpected SDA sample';ret(uc,q.popleft())
 m.hook_add(UC_HOOK_CODE,sda,begin=symbols['sample_sda'],end=symbols['sample_sda'])
 m.reg_write(UC_ARM_REG_R0,0xC0);m.reg_write(UC_ARM_REG_R1,S+0x400);m.reg_write(UC_ARM_REG_R2,1)
 m.reg_write(UC_ARM_REG_LR,0x0801FFF1);m.reg_write(UC_ARM_REG_PC,symbols['bus_read_reg' if read else 'bus_write_reg']|1)
 m.emu_start(m.reg_read(UC_ARM_REG_PC)|1,0x0801FFF0,count=3000000)
 assert m.reg_read(UC_ARM_REG_PC)==0x0801FFF0
 return m,q
m,q=transport([0,0,0]+[int(b) for b in f'{0xEE:08b}']);assert m.mem_read(S+0x400,1)==b'\xEE' and not q
for bits,code in [([1],5),([0,1],6),([0,0,1],7)]:
 m,q=transport(bits);assert get(m,S+8)==code and not q
m,q=transport([],idr=0);assert get(m,S+8)==3
m,q=transport([0,0,1],read=False);assert get(m,S+8)==9
for levels,expected in [(0xC0,0),(0x800,1),(0xC00,1),(0,0)]:
 m=machine();put(m,0x50000410,levels)
 m.reg_write(UC_ARM_REG_LR,0x0801FFF1);m.reg_write(UC_ARM_REG_PC,symbols['sample_sda']|1)
 m.emu_start(m.reg_read(UC_ARM_REG_PC)|1,0x0801FFF0,count=100)
 assert m.reg_read(UC_ARM_REG_R0)==expected,'SDA must sample PB11, not unconnected PB7/PB6'
m=machine()
def stretch(uc,access,a,size,v,_):
 if a==0x50000418 and v==0x400:put(uc,0x50000410,0x800)
m.hook_add(UC_HOOK_MEM_WRITE,stretch)
m.reg_write(UC_ARM_REG_R0,0xC0);m.reg_write(UC_ARM_REG_R1,S+0x400);m.reg_write(UC_ARM_REG_R2,1)
m.reg_write(UC_ARM_REG_LR,0x0801FFF1);m.reg_write(UC_ARM_REG_PC,symbols['bus_read_reg']|1)
m.emu_start(m.reg_read(UC_ARM_REG_PC)|1,0x0801FFF0,count=3000000)
assert m.reg_read(UC_ARM_REG_PC)==0x0801FFF0 and get(m,S+8)==4,'Unbounded SCL wait'
print('PASS:',name,'HEX/BIN/vector/status/vendor integrity; real vendor init under register mocks;')
print('20 frames, distance/rates/status extraction, selected open-drain XSHUT only, stop;')
print('ID/NACK/init-timeout/range-timeout/output/exception shutdown and no automatic rearm;')
print('compiled GPIO PB10/PB11 ACK/NACK/read extraction. No hardware/timing/optical validation.')
