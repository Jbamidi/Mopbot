"""Compiled GPIO/debounce tests with MMIO/time mocks, not hardware validation."""
from pathlib import Path
import struct,sys,xml.etree.ElementTree as ET
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parents[1]/'.local/reviews/driver_unloaded_testdeps'))
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_THUMB,UC_MODE_MCLASS,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE
from unicorn.arm_const import UC_ARM_REG_PC,UC_ARM_REG_SP
name=HERE.name.removeprefix('switch_').removesuffix('_bringup')
pos,port,pin,magic,connector,series,upin={'left':(1,'C',2,0x4D4F5061,'J15','R36','15'),'right':(2,'C',3,0x4D4F5062,'J16','R37','16'),'start':(3,'D',9,0x4D4F5063,'J17','R50','41')}[name]
P={'C':0x50000800,'D':0x50000C00}[port];S=0x20000000
stem='mopbot_switch_'+name
binary=(HERE/'build'/f'{stem}.bin').read_bytes();sp,reset=struct.unpack_from('<II',binary)
assert sp==0x20009000 and reset&1 and 0x080000C0<=reset<0x08000000+len(binary)
image={};base=0
for line in (HERE/'build'/f'{stem}.hex').read_text().splitlines():
 b=bytes.fromhex(line[1:]);assert sum(b)%256==0
 n,a,t=b[0],int.from_bytes(b[1:3],'big'),b[3]
 if t==4:base=int.from_bytes(b[4:6],'big')<<16
 if t==0:image.update({base+a+i:v for i,v in enumerate(b[4:4+n])})
assert len(image)==len(binary)<128*1024
assert bytes(image[0x08000000+i] for i in range(len(binary)))==binary
symbols={}
for line in (HERE/'build'/f'{stem}.symbols.txt').read_text().splitlines():
 f=line.split()
 if len(f)==3:symbols[f[2]]=int(f[0],16)&~1
assert symbols['status']==S
net=ET.parse(HERE.parents[1]/'.local/reviews/2026-11-02-bringup-handoff/main-netlist.xml').getroot()
nodes=[[(x.get('ref'),x.get('pin')) for x in n.findall('node')] for n in net.findall('./nets/net')]
assert any((connector,'1') in n and any(x[0]==series for x in n) for n in nodes)
assert any(('U2',upin) in n and any(x[0]==series for x in n) for n in nodes)
assert any((connector,'2') in n and ('TP5','1') in n for n in nodes)
contract=(HERE.parents[1]/'docs/Mopbot_Firmware_Handoff.md').read_text(encoding='utf-8')
signal={'left':'BUMPER_LEFT','right':'BUMPER_RIGHT','start':'START_PAUSE'}[name]
assert f'| {signal} | P{port}{pin} | {upin} |' in contract
def get(m,a):return int.from_bytes(m.mem_read(a,4),'little')
def put(m,a,v):m.mem_write(a,struct.pack('<I',v&0xFFFFFFFF))
def step(m,n=200):m.emu_start(m.reg_read(UC_ARM_REG_PC)|1,0x08020000,count=n)
def advance(m,ms):
 start=get(m,S+4)
 for _ in range(ms*100+100):
  if (get(m,S+4)-start)&0xFFFFFFFF>=ms:return
  step(m)
 raise AssertionError('Clock did not advance')
def level(m,v):put(m,P+0x10,(get(m,P+0x10)&~(1<<pin))|(v<<pin))
def machine(held=False):
 m=Uc(UC_ARCH_ARM,UC_MODE_THUMB|UC_MODE_MCLASS)
 for a,n in [(0x08000000,0x20000),(S,0x10000),(0x40000000,0x30000),(0x50000000,0x2000),(0xE000E000,0x1000)]:m.mem_map(a,n)
 m.mem_write(0x08000000,binary);m.reg_write(UC_ARM_REG_SP,sp);m.reg_write(UC_ARM_REG_PC,reset)
 put(m,0x50000810,0xC);put(m,0x50000C10,0x200)
 if held:level(m,0)
 def write(uc,access,a,size,v,_):
  for p in [0x50000000,0x50000400,0x50000800,0x50000C00]:
   if a!=p+0x18:continue
   hi,lo=v&65535,v>>16
   if p==0x50000000:assert not hi&0x700,'ActuatorPWMhigh'
   if p==0x50000800:assert not hi&0x1F03,'Actuator/ToF/local/cliff enable high'
   if p==0x50000C00:assert not hi&3,'Motor direction high'
   put(uc,p+0x14,(get(uc,p+0x14)&~lo)|hi)
 def read(uc,access,a,size,v,_):
  if a==0xE000E010:put(uc,a,0x10005)
 m.hook_add(UC_HOOK_MEM_WRITE,write);m.hook_add(UC_HOOK_MEM_READ,read)
 for _ in range(20):step(m)
 assert get(m,S)==magic and get(m,S+0x24)==1 and get(m,S+0x0C)==1
 assert get(m,S+0x10)==pos and get(m,S+0x14)==ord(port) and get(m,S+0x18)==pin
 assert get(m,P)&(3<<(2*pin))==0 and get(m,P+0xC)&(3<<(2*pin))==0
 return m
def command(m,v):
 put(m,S+0x20,v);advance(m,5)
def start(held=False):
 m=machine(held);command(m,1);assert get(m,S+0x24)==2 and get(m,S+0x58)==0
 command(m,2);advance(m,40)
 assert get(m,S+0x24)==3 and get(m,S+0x64)==1
 return m
m=start();assert get(m,S+0x60)==1 and get(m,S+0x30)==0
# Bounce below20ms must not create multiple presses/releases.
for v in [0,1,0,1,0,1]:level(m,v);advance(m,3)
assert get(m,S+0x34)==0
level(m,0);advance(m,35);assert get(m,S+0x30)==1 and get(m,S+0x34)==1
advance(m,300);assert get(m,S+0x34)==1 and get(m,S+0x50)>=250
for v in [1,0,1,0,1,0]:level(m,v);advance(m,3)
assert get(m,S+0x38)==0
level(m,1);advance(m,35)
assert get(m,S+0x30)==0 and get(m,S+0x34)==1 and get(m,S+0x38)==1
assert get(m,S+0x78)==2 and get(m,S+0x50)>=300
for _ in range(4):level(m,0);advance(m,30);level(m,1);advance(m,30)
assert get(m,S+0x34)==5 and get(m,S+0x38)==5
assert get(m,S+0x3C)>10 and get(m,S+0x58)>0
# Other input changes cannot masquerade as selected-input events.
otherP,otherpin=(0x50000C00,9) if port=='C' else (0x50000800,2)
put(m,otherP+0x10,get(m,otherP+0x10)&~(1<<otherpin));advance(m,40)
assert get(m,S+0x34)==5 and get(m,S+0x38)==5
command(m,3);assert get(m,S+0x24)==4
count=get(m,S+0x58);level(m,0);advance(m,100);assert get(m,S+0x58)==count
m=start(held=True);assert get(m,S+0x60)==0 and get(m,S+0x34)==0
advance(m,100);assert get(m,S+0x34)==0
level(m,1);advance(m,30);assert get(m,S+0x60)==1 and get(m,S+0x38)==0
level(m,0);advance(m,30);assert get(m,S+0x34)==1
# Unsigned tick wrap must preserve debounce and held timing.
m=start();put(m,S+4,0xFFFFFFF0);advance(m,2)
level(m,0);advance(m,40);assert get(m,S+0x34)==1
level(m,1);advance(m,35);assert get(m,S+0x38)==1
m=machine();command(m,2);assert get(m,S+0x24)==1 and get(m,S+0x58)==0
put(m,0x50000014,1<<9);advance(m,5);assert get(m,S+8)==2 and get(m,S+0x24)==5
command(m,1);command(m,2);assert get(m,S+0x24)==5
m=start();m.reg_write(UC_ARM_REG_PC,struct.unpack_from('<I',binary,8)[0]);step(m,500)
assert get(m,S+8)==1 and get(m,S+0x24)==5
print('PASS:',name,'HEX/BIN/vectors/status + independent board/header/series-resistor pin contract;')
print('compiled raw active-low input, bounce suppression, press/release/hold/counts, no held autorepeat,')
print('boot-held release-before-arm, other-input isolation, timer wrap, stop, output/exception fault latch;')
print('no actuator/sensor enable paths. MMIO/time mocks, not physical contacts/timing qualification.')
