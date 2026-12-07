"""Compiled ARM ADC/command tests with peripheral mocks; no physical validation."""
from pathlib import Path
import struct,sys,xml.etree.ElementTree as ET
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parents[1]/'.local/reviews/driver_unloaded_testdeps'))
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_THUMB,UC_MODE_MCLASS,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE
from unicorn.arm_const import UC_ARM_REG_SP,UC_ARM_REG_PC
side=HERE.name.removeprefix('cliff_').removesuffix('_bringup')
position,channel,ctrl,magic,connector,adcpin,ctrlpin={'left':(1,2,0,0x4D4F5043,'J13','19','13'),'right':(2,3,1,0x4D4F5046,'J14','20','14')}[side]
stem='mopbot_cliff_'+side
binary=(HERE/'build'/f'{stem}.bin').read_bytes()
sp,reset=struct.unpack_from('<II',binary)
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
assert symbols['status']==0x20000000
net=ET.parse(HERE.parents[1]/'.local/reviews/2026-11-02-bringup-handoff/main-netlist.xml').getroot()
for jp,up in [('3',adcpin),('4',ctrlpin)]:
 assert any(any(x.get('ref')==connector and x.get('pin')==jp for x in n.findall('node')) and any(x.get('ref')=='U2' and x.get('pin')==up for x in n.findall('node')) for n in net.findall('./nets/net'))
contract=(HERE.parents[1]/'docs/Mopbot_Firmware_Handoff.md').read_text(encoding='utf-8')
assert f'| CLIFF_{side.upper()}_OUT | PA{channel} | {adcpin} |' in contract
assert f'| CLIFF_{side.upper()}_LED_EN | PC{ctrl} | {ctrlpin} |' in contract
S=0x20000000;ADC=0x40012400
def get(m,a):return int.from_bytes(m.mem_read(a,4),'little')
def put(m,a,v):m.mem_write(a,struct.pack('<I',v&0xFFFFFFFF))
def step(m,n=30000):m.emu_start(m.reg_read(UC_ARM_REG_PC)|1,0x08020000,count=n)
def until(m,predicate):
 for _ in range(100):
  step(m)
  if predicate():return
 raise AssertionError('finite instruction budget exceeded')
def machine(failure=None,reverse=False):
 m=Uc(UC_ARCH_ARM,UC_MODE_THUMB|UC_MODE_MCLASS)
 for a,n in [(0x08000000,0x20000),(S,0x10000),(0x40000000,0x30000),(0x50000000,0x2000),(0xE000E000,0x1000)]:m.mem_map(a,n)
 m.mem_write(0x08000000,binary);m.reg_write(UC_ARM_REG_SP,sp);m.reg_write(UC_ARM_REG_PC,reset)
 hw={0:0,4:0,8:0,12:0,16:0,20:0,40:0,64:0,180:42}
 model={'count':0,'off':0,'on':0,'highs':0,'clock':False,'reset':False,'regulator_at':None,'cal_at':None,'on_at':None,'off_at':0}
 def write(uc,access,a,size,v,_):
  if a==0x40021040:model['clock']=bool(v&(1<<20))
  if a==0x40021030 and v&(1<<20):model['reset']=True
  for p in [0x50000000,0x50000400,0x50000800,0x50000C00]:
   if a!=p+0x18:continue
   high,low=v&65535,v>>16
   if p==0x50000000:assert not high&0x700,'Actuator PWM asserted'
   if p==0x50000C00:assert not high&3,'Motor direction asserted'
   if p==0x50000800:
    assert not high&0x1F00,'Actuator/ToF/local rail asserted'
    assert not high&(3^(1<<ctrl)),'Other cliff emitter asserted'
    if high&(1<<ctrl):
     assert get(uc,S+0x24)==3 and get(uc,S+0x2C)==1,'Emitter enabled before deliberate sampling'
     assert get(uc,S+4)-model['off_at']>=10,'Insufficient emitter-off dwell'
     model['highs']+=1;model['on_at']=get(uc,S+4)
    if low&(1<<ctrl):model['off_at']=get(uc,S+4)
   put(uc,p+0x14,(get(uc,p+0x14)&~low)|high)
  if ADC<=a<=ADC+180:
   off=a-ADC
   if off==0:hw[0]&=~v # W1C
   elif off==8:
    assert model['clock'] and model['reset'],'ADC clock/reset missing'
    hw[8]=v
    if v&(1<<28) and model['regulator_at'] is None:model['regulator_at']=get(uc,S+4)
    if v&(1<<31):
     assert not v&1 and get(uc,S+4)-model['regulator_at']>=1
     if failure!='calibration':hw[8]&=~(1<<31);model['cal_at']=get(uc,S+4)
    if v&1:
     assert model['cal_at'] is not None and get(uc,S+4)-model['cal_at']>=1
     if failure!='ready':hw[0]|=1
    if v&4:
     assert hw[8]&1 and hw[40]==1<<channel
     assert hw[12]==0 and hw[16]==0x80000000 and hw[20]==7
     on=bool(get(uc,0x50000814)&(1<<ctrl))
     assert get(uc,S+4)-(model['on_at'] if on else model['off_at'])>=10
     if failure!='conversion' and not(failure=='on_conversion' and on):
      offset=model['count']%4
      hi,lo=(800,3400) if reverse else (3400,800)
      hw[64]=(lo if on else hi)+offset
      model['count']+=1;model['on' if on else 'off']+=1
      hw[0]|=4|8
      if failure=='overrun':hw[0]|=16
      hw[8]&=~4
   else:
    hw[off]=v
    if off==40 and failure!='channel':hw[0]|=1<<13
 def read(uc,access,a,size,v,_):
  if a==0xE000E010:put(uc,a,0x10005)
  if a-ADC in hw:put(uc,a,hw[a-ADC])
 m.hook_add(UC_HOOK_MEM_WRITE,write);m.hook_add(UC_HOOK_MEM_READ,read)
 step(m)
 assert get(m,S)==magic and get(m,S+0x24)==1 and get(m,S+0x28)==0 and get(m,S+0x0C)==1
 assert get(m,S+0x10)==channel and get(m,S+0x14)==ctrl and get(m,S+0x18)==position
 assert model['count']==0 and model['highs']==0
 return m,model
def run(failure=None,reverse=False):
 m,model=machine(failure,reverse)
 put(m,S+0x20,1);until(m,lambda:get(m,S+0x24) in [2,5])
 if get(m,S+0x24)==5:return m,model
 assert get(m,S+0x2C)==1 and get(m,S+0x68)==42 and get(m,S+0x6C)==1<<channel
 assert model['count']==0 and model['highs']==0
 put(m,S+0x20,2)
 until(m,lambda:get(m,S+0x24)==5 or (get(m,S+0x3C)>=20 and get(m,S+0x50)%2==0))
 return m,model
m,model=run()
assert get(m,S+8)==0 and get(m,S+0x24)==3 and get(m,S+0x3C)>=20
assert get(m,S+0x30)==3402 and get(m,S+0x34)==802 and get(m,S+0x38)==2600
assert [get(m,S+i) for i in [0x40,0x44,0x48,0x4C]]==[3400,3403,800,803]
assert model['off']>=320 and model['on']>=320
put(m,S+0x20,3);step(m);assert get(m,S+0x24)==4 and get(m,S+0x28)==0
old=model['count'];step(m);assert model['count']==old
m,model=run(reverse=True);assert get(m,S+0x38)==((-2600)&0xFFFFFFFF),'Signed subtraction lost'
for failure,code in [('calibration',3),('ready',4),('channel',5),('conversion',6),('on_conversion',6),('overrun',7)]:
 m,model=run(failure)
 assert get(m,S+8)==code and get(m,S+0x24)==5,(failure,get(m,S+8))
 assert not get(m,0x50000814)&3 and get(m,S+0x28)==0
 old=model['count'];put(m,S+0x20,1);step(m);put(m,S+0x20,2);step(m)
 assert model['count']==old and get(m,S+0x24)==5,'Fault auto-rearmed'
m,model=machine();put(m,S+0x20,2);step(m);assert get(m,S+0x24)==1 and model['highs']==0
put(m,0x50000014,1<<9);step(m);assert get(m,S+8)==2 and get(m,S+0x28)==0
m,model=machine();m.reg_write(UC_ARM_REG_PC,struct.unpack_from('<I',binary,8)[0]);step(m)
assert get(m,S+8)==1 and not get(m,0x50000814)&3
print('PASS:',side,'image/vector/status + independent board pin contract; compiled ADC register sequence;')
print('regulator/calibration/enable/channel handshake + long acquisition; 20 off/on averaged pairs,')
print('means/min/max/signed delta, no unintended emitter/actuator enables, stop and fault latch;')
print('calibration/ready/channel/conversion/on-conversion/overrun/output/exception failures.')
print('Peripheral mocks only: no physical ADC accuracy, optical response or timing validation.')
