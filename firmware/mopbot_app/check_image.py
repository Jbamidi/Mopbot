"""Real compiled ARM controller/protocol/driver tests; MMIO/sensor models, not bench validation."""
from pathlib import Path
import binascii,ctypes as C,json,re,struct,sys,hashlib,xml.etree.ElementTree as ET
H=Path(__file__).resolve().parent; ROOT=H.parents[1]
sys.path.insert(0,str(ROOT/'.local/reviews/driver_unloaded_testdeps'))
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_THUMB,UC_MODE_MCLASS,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_READ,UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_PC,UC_ARM_REG_SP,UC_ARM_REG_LR,UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3
binary=(H/'build/mopbot_app.bin').read_bytes(); sp,reset=struct.unpack_from('<II',binary)
assert sp==0x20009000 and reset&1 and len(binary)<128*1024
image={};base=0
for line in (H/'build/mopbot_app.hex').read_text().splitlines():
 b=bytes.fromhex(line[1:]);assert sum(b)%256==0
 if b[3]==4:base=int.from_bytes(b[4:6],'big')<<16
 if b[3]==0:image.update({base+int.from_bytes(b[1:3],'big')+i:v for i,v in enumerate(b[4:4+b[0]])})
assert len(image)==len(binary) and bytes(image[0x08000000+i] for i in range(len(binary)))==binary
syms={}
for line in (H/'build/mopbot_app.symbols.txt').read_text().splitlines():
 f=line.split()
 if len(f)==3:syms[f[2]]=int(f[0],16)
assert struct.unpack_from('<I',binary,15*4)[0]==(syms['SysTick_Handler']|1)
assert struct.unpack_from('<I',binary,44*4)[0]==(syms['USART2_IRQHandler']|1)
header=(H/'src/app.h').read_text()
def cstruct(name):
 body=re.search(r'typedef struct \{([^{}]+)\}\s*'+name+r';',header).group(1)
 fields=[]
 for decl in body.split(';'):
  decl=decl.strip().replace('volatile ','')
  if not decl:continue
  kind,names=decl.split(None,1);assert kind in ('int32_t','uint32_t'),decl
  for n in names.split(','):
   m=re.fullmatch(r'(\w+)(?:\[(\d+)\])?',n.strip());assert m,decl
   t=C.c_int32 if kind=='int32_t' else C.c_uint32
   fields.append((m[1],t*int(m[2]) if m[2] else t))
 return type(name,(C.LittleEndianStructure,),{'_fields_':fields})
App,Sensors,Config=map(cstruct,['App','Sensors','Config'])
def get(m,a):return int.from_bytes(m.mem_read(a,4),'little')
def put(m,a,v):m.mem_write(a,struct.pack('<I',v&0xFFFFFFFF))
def obj(m,name,t):return t.from_buffer_copy(bytes(m.mem_read(syms[name],C.sizeof(t))))
def edit(m,name,t,**values):
 o=obj(m,name,t)
 for k,v in values.items():
  if isinstance(v,(list,tuple)):
   for i,x in enumerate(v):getattr(o,k)[i]=x
  else:setattr(o,k,v)
 m.mem_write(syms[name],bytes(o))
def result(m,v):m.reg_write(UC_ARM_REG_R0,v);m.reg_write(UC_ARM_REG_PC,m.reg_read(UC_ARM_REG_LR))
def call(m,name,*args,limit=3000000):
 for reg,value in zip([UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3],args):m.reg_write(reg,value&0xFFFFFFFF)
 m.reg_write(UC_ARM_REG_SP,sp-128)
 for i,v in enumerate(args[4:]):put(m,sp-128+4*i,v)
 m.reg_write(UC_ARM_REG_LR,0x0801FFF1);m.reg_write(UC_ARM_REG_PC,syms[name]|1)
 m.emu_start(m.reg_read(UC_ARM_REG_PC)|1,0x0801FFF0,count=limit)
 assert m.reg_read(UC_ARM_REG_PC)==0x0801FFF0,('did not return',name)
 return m.reg_read(UC_ARM_REG_R0)
def machine():
 m=Uc(UC_ARCH_ARM,UC_MODE_THUMB|UC_MODE_MCLASS)
 for a,n in [(0x08000000,0x20000),(0x20000000,0x10000),(0x40000000,0x30000),(0x50000000,0x2000),(0xE000E000,0x2000)]:m.mem_map(a,n)
 m.mem_write(0x08000000,binary)
 put(m,0x50000810,12);put(m,0x50000410,1<<13);put(m,0x50000C10,(1<<4)|(1<<8)|(1<<9))
 def bs(uc,access,a,n,v,_):
  for p in (0x50000000,0x50000400,0x50000800,0x50000C00):
   if a==p+0x18:put(uc,p+0x14,(get(uc,p+0x14)&~(v>>16))|(v&65535))
 m.hook_add(UC_HOOK_MEM_WRITE,bs)
 call(m,'control_init')
 return m
def now(m,t):put(m,syms['clock_ms'],t)
def healthy(m,t=1000):
 now(m,t)
 edit(m,'sensors',Sensors,now=t,adc_tick=t,cliff_tick=t,imu_tick=t,mag_tick=t,tof_tick=[t]*3,
      battery_mv=12000,cliff_delta=[1700,1550],accel=[0,0,8192],tof_mm=[700,800,700],
      tof_valid=[1]*3,tof_status=[11]*3,fault_pins=7,imu_ok=1,mag_ok=1,adc_ok=1,tof_ok=1,cliff_ok=1)
 edit(m,'cfg',Config,floor_left=1700,floor_right=1550)
def fixture(t=1000):
 m=machine();healthy(m,t);edit(m,'app',App,state=1,ready=1,heartbeat_seen=1,heartbeat_tick=t,last_step=t,control_tick=t)
 return m
def step(m,t,**sensor_values):
 healthy(m,t)
 edit(m,'app',App,heartbeat_tick=t,heartbeat_seen=1)
 if sensor_values:edit(m,'sensors',Sensors,**sensor_values)
 call(m,'control_step',t)
def app(m):return obj(m,'app',App)
def cmd(m,seq,op,a=0,b=0,c=0):return call(m,'control_command',seq,op,a,b,c)

# Independent board/netlist contract, including prior ToF pin-map regression.
net=ET.parse(ROOT/'.local/reviews/2026-11-02-bringup-handoff/main-netlist.xml').getroot()
allnodes={n.get('name'):{(x.get('ref'),x.get('pin')) for x in n.findall('node')} for n in net.findall('./nets/net')}
expected={'/TOF_SCL':('30','PB10'),'/TOF_SDA':('31','PB11'),'/IMU_SCL':('62','PB8'),'/IMU_SDA':('63','PB9'),
 '/BUMPER_LEFT':('15','PC2'),'/BUMPER_RIGHT':('16','PC3'),'/CLIFF_LEFT_OUT':('19','PA2'),'/CLIFF_RIGHT_OUT':('20','PA3')}
for name,(pin,_) in expected.items():assert ('U2',pin) in allnodes[name],name
contract=(ROOT/'docs/Mopbot_Firmware_Handoff.md').read_text(encoding='utf-8')
for signal,pin in [('TOF_SCL','PB10'),('TOF_SDA','PB11'),('UART_TX','PD5'),('UART_RX','PD6'),('START_PAUSE','PD9')]:assert f'| {signal} | {pin} |' in contract
spec=json.loads((ROOT/'protocol/spec.json').read_text())
m=machine();assert app(m).state==0 and app(m).ready==0 and not app(m).active
for key in spec['config']:assert call(m,'config_get',key['id'])==key['default']&0xFFFFFFFF
assert not call(m,'config_set',12,0) and not call(m,'config_set',0,999)
m=fixture();assert cmd(m,1,2)==0;step(m,1020,speed=[30,30]);assert app(m).state==2 and app(m).duties[2]==200
assert cmd(m,2,5,0,100)==2,'Moving settings must be rejected'
assert cmd(m,3,1)==0 and app(m).state==5 and not app(m).active and app(m).duties[2]==0
assert cmd(m,4,2)==3,'Stop revokes heartbeat permission until refreshed'
assert cmd(m,5,0)==0 and cmd(m,6,2)==0
# Every health fault must zero all actuator requests and sleep the shared driver net.
for value,bit in [({'battery_mv':8500},8),({'cliff_delta':[0,0]},4),({'tof_valid':[1,0,1]},16),
                  ({'imu_ok':0},32),({'mag_ok':0},64),({'adc_ok':0},128),({'fault_pins':3},2),({'accel':[6000,0,3000]},1024)]:
 m=fixture();cmd(m,1,2);step(m,1020,**value)
 assert app(m).fault&bit and app(m).state==7 and list(app(m).duties)==[0,0,0] and not get(m,0x50000814)&256,(value,app(m).fault)
 assert cmd(m,2,2)!=0
m=fixture();cmd(m,1,2);now(m,1800);healthy(m,1800);call(m,'control_step',1800);assert app(m).fault&1
m=fixture();edit(m,'cfg',Config,floor_left=0,floor_right=0);assert cmd(m,1,2)==3
m=fixture();cmd(m,1,2);step(m,1020,tof_mm=[700,100,800]);assert app(m).state==3 and app(m).duties[2]==0
step(m,1250);assert app(m).state==4
step(m,2100);assert app(m).state==2 and app(m).duties[2]==0
m=fixture();cmd(m,1,2);step(m,1020,bumper=1);assert app(m).state==3
step(m,1400,bumper=1);assert app(m).state==3 and not app(m).active
step(m,4100,bumper=1);assert app(m).fault&4096
# Manual deadman expires; manual pump requests are prohibited.
m=fixture();assert cmd(m,1,4,30,30,1)==5
assert cmd(m,2,4,30,30,0)==0;step(m,1300);assert app(m).state==5 and not app(m).active
# Automatic pump only with measured forward motion, never turning/stopped/stalled.
m=fixture();cmd(m,1,2);step(m,1020,speed=[0,0]);assert app(m).duties[2]==0
# Button held at boot cannot start; released then pressed starts and held start does not immediately stop.
m=fixture();edit(m,'sensors',Sensors,start=1,start_raw=1);call(m,'control_step',1000);assert app(m).state==1
step(m,1020,start=0,start_raw=0);step(m,1040,start=1,start_raw=1);assert app(m).state==2 and app(m).start_armed==0
now(m,1041);put(m,0x50000C10,(1<<4)|(1<<8));call(m,'SysTick_Handler');assert not app(m).stop_request
step(m,1080,start=0,start_raw=0);assert app(m).start_armed
put(m,0x50000C10,(1<<4)|(1<<8));call(m,'SysTick_Handler');assert app(m).stop_request and not app(m).active
step(m,1090,start=0,start_raw=1);step(m,1110,start=1,start_raw=1);assert app(m).state==5,'Raw stop must not become a new start after debounce'
# Interrupt safety cutoff is independent of main controller progression.
for reason in ('link','deadline','driver'):
 m=fixture();edit(m,'app',App,state=2,active=1,heartbeat_tick=1000,control_tick=1000)
 put(m,0x50000814,256);put(m,0x40012C44,0x8000);put(m,0x40012C34,200)
 if reason=='link':now(m,1800)
 elif reason=='deadline':now(m,1200);edit(m,'app',App,heartbeat_tick=1200)
 else:
  now(m,1010);put(m,0x50000410,0)
 call(m,'SysTick_Handler')
 assert app(m).fault&{'link':1,'deadline':256,'driver':2}[reason] and not app(m).active and get(m,0x40012C44)==0
# No silent reset/resume: explicit clear returns IDLE, requires another start.
m=fixture();call(m,'control_fault',1);assert cmd(m,1,3)==0 and app(m).state==1 and not app(m).active
# Floor calibration with a real loop's sample sums; no guessed default floor reference.
m=fixture();assert cmd(m,1,7)==0;edit(m,'app',App,cal_count=60,cal_sum=[102000,93000]);healthy(m,2510);edit(m,'app',App,heartbeat_tick=2510);call(m,'control_step',2510)
assert app(m).state==1 and obj(m,'cfg',Config).floor_left==1700
# Protocol CRC, replay, oversized fields, and CAN stop use the compiled parser.
def send_bytes(m,b):
 for v in b:call(m,'protocol_byte',v)
def frame(s):
 b=s.encode();return b'@'+b+b'*%04X\n'%binascii.crc_hqx(b,0xFFFF)
m=fixture();send_bytes(m,frame('1,2,0,0,0'));assert app(m).state==2
send_bytes(m,frame('1,1,0,0,0'));assert app(m).state==2,'Replay command accepted'
send_bytes(m,b'@2,1,0,0,0*0000\n');assert app(m).state==2
send_bytes(m,frame('2,4,2147483648,0,0'));assert app(m).state==2 and app(m).rx_errors>=2
send_bytes(m,b'\x18');call(m,'control_step',1000);assert app(m).state==5 and not app(m).active
print('PASS: image/board contract/config + actual compiled controller, CRC/replay parser;')
print('boot idle, start/stop, reactive obstacle/bumper/turn, calibrated-floor gate, automatic pump,')
print('manual lease, held-start and raw/debounced stop, fault latching, ISR link/driver/deadline cutoff.')

# Execute actual hardware initialization against ready ADC/time models and inspect pin/timer setup.
m=machine()
def background(uc,a,n,_):put(uc,syms['clock_ms'],get(uc,syms['clock_ms'])+1);result(uc,0)
m.hook_add(UC_HOOK_CODE,background,begin=syms['platform_background']&~1,end=syms['platform_background']&~1)
def adc_ready(uc,access,a,n,v,_):
 if a==0x40012400:put(uc,a,0x280D)
 if a==0x40012408:put(uc,a,get(uc,a)&~(1<<31))
m.hook_add(UC_HOOK_MEM_READ,adc_ready)
call(m,'platform_init')
assert not app(m).active and not get(m,0x50000814)&256 and get(m,0x40012C44)==0
assert get(m,0x40012C2C)==799 and get(m,0x40012C20)==0x111
for pin in (10,11):assert (get(m,0x50000424)>>(4*(pin-8)))&15==6
assert (get(m,0x50000C20)>>20)&255==0 and get(m,0x4000440C)==139
assert get(m,0x40012428)==sum(1<<c for c in [2,3,5,16,17,18])
print('PASS: compiled GPIO/UART/PWM/encoder/ADC initialization, sleep-before-drive defaults.')

# Full production sensor init + actual Pololu algorithm under register-transfer models.
m=machine();m.hook_add(UC_HOOK_CODE,background,begin=syms['platform_background']&~1,end=syms['platform_background']&~1)
pages={i:0 for i in range(3)};regs={};addresses=[0x29]*3;uploaded=bytearray();wrote=[]
defaults={0x50:6,0x70:4,0x46:0x25,0x51:0,0x52:0x96,0x71:1,0x72:0xFE,0x91:0x3C}
def device(address):
 candidates=[i for i in range(3) if addresses[i]==address and get(m,0x50000814)&(1<<(9+i))]
 assert len(candidates)==1,('address collision / missing shutdown',address,candidates)
 return candidates[0]
def transfer(uc,a,n,_,write):
 bus=uc.reg_read(UC_ARM_REG_R0);address=uc.reg_read(UC_ARM_REG_R1);reg=uc.reg_read(UC_ARM_REG_R2)&255
 pointer=uc.reg_read(UC_ARM_REG_R3);length=get(uc,uc.reg_read(UC_ARM_REG_SP))
 assert not app(uc).active and not get(uc,0x50000814)&256
 put(uc,syms['clock_ms'],get(uc,syms['clock_ms'])+1)
 if write:
  data=bytes(uc.mem_read(pointer,length));wrote.append((bus,address,reg,data))
  if bus:
   i=device(address)
   for j,v in enumerate(data):regs[(i,pages[i],reg+j)]=v
   if reg==0xFF:pages[i]=data[0]
   if reg==0x8A and pages[i]==0:addresses[i]=data[0]
  else:
   for j,v in enumerate(data):regs[(address,reg+j)]=v
   if address==0x68 and reg==0x5E:uploaded.extend(data)
  result(uc,1);return
 if bus:
  i=device(address)
  if reg==0xC0 and pages[i]==0:data=b'\xEE'
  elif reg==0x83:data=b'\x01'
  elif reg==0x92:data=b'\x85'
  elif reg==0x13:data=b'\x07'
  elif reg==0x14 and length==12:data=bytes([0x58,0,5,128,0,0,1,0,0,16,3,32])
  else:data=bytes(regs.get((i,pages[i],reg+j),255 if 0xB0<=reg+j<=0xB5 else defaults.get(reg+j,0)) for j in range(length))
 elif address==0x68:
  if reg==0:data=b'\x24'
  elif reg==0x21:data=b'\x01'
  elif reg==3:data=b'\xC0'
  elif reg==0x0C:data=struct.pack('<hhhhhh',0,0,8192,1,2,3)+bytes(3)
  else:data=bytes(regs.get((address,reg+j),0) for j in range(length))
 else:
  assert address==0x30
  if reg==0x2F:data=b'\x30'
  elif reg==8:data=b'\x11'
  elif reg==0:data=bytes([128,0,128,1,128,2,0])
  else:data=bytes(length)
 assert len(data)==length,(address,reg,length,data)
 uc.mem_write(pointer,data);result(uc,1)
m.hook_add(UC_HOOK_CODE,lambda *a:transfer(*a,True),begin=syms['bus_write']&~1,end=syms['bus_write']&~1)
m.hook_add(UC_HOOK_CODE,lambda *a:transfer(*a,False),begin=syms['bus_read']&~1,end=syms['bus_read']&~1)
assert call(m,'sensors_initialize',limit=15000000)==1
assert len(uploaded)==8192 and addresses==[0x2A,0x2B,0x2C]
blobsyms=syms['bmi270_config'];assert uploaded==m.mem_read(blobsyms,8192)
edit(m,'app',App,state=1)
for _ in range(20):now(m,get(m,syms['clock_ms'])+6);call(m,'sensors_task')
s=obj(m,'sensors',Sensors)
assert list(s.tof_valid)==[1,1,1] and list(s.tof_mm)==[800]*3 and s.accel[2]==8192
assert s.imu_tick and s.mag_tick and s.mag[0]==0
assert not any(bus==0 and address==0x30 and reg==8 for bus,address,reg,data in wrote),'Unnecessary MMC status clear returned'
print('PASS: full 8192-byte Bosch config/readback, MMC one-shot sampling, three-device unique')
print('ToF enumeration with actual vendor init/timing/range extraction; no address collisions.')
# Execute actual register-level bus code, including NACK and a bounded timeout.
for bus in (0,1):
 for failure in (0,0x10,-1):
  m=fixture();base=0x40005400+bus*0x400;received=[]
  m.hook_add(UC_HOOK_CODE,background,begin=syms['platform_background']&~1,end=syms['platform_background']&~1)
  def flags(uc,access,a,n,v,_):
   if a==base+0x18:put(uc,a,0x66 if failure==0 else max(0,failure))
   if a==base+0x24:put(uc,a,0xAB)
  def writes(uc,access,a,n,v,_):
   if a==base+0x28:received.append(v)
  m.hook_add(UC_HOOK_MEM_READ,flags);m.hook_add(UC_HOOK_MEM_WRITE,writes)
  pointer=0x20008000;m.mem_write(pointer,b'\x12\x34')
  assert call(m,'bus_write',bus,0x29,0xC0,pointer,2)==int(failure==0)
  if failure==0:
   assert received==[0xC0,0x12,0x34]
   assert call(m,'bus_read',bus,0x29,0xC0,pointer,2)==1
   assert m.mem_read(pointer,2)==b'\xAB\xAB'
  else:assert app(m).fault and not app(m).active

# Exercise scan ordering and off/on floor contrast through the actual ADC task.
m=fixture();sample=[4080,4070,300,1280,290,100];scan=[0]
def adc_scan(uc,access,a,n,v,_):
 if a==0x40012400:put(uc,a,12)
 if a==0x40012440:
  put(uc,a,sample[scan[0]%6]);scan[0]+=1
m.hook_add(UC_HOOK_MEM_READ,adc_scan)
call(m,'platform_adc_task');sample[:2]=[2380,2520];now(m,1010);call(m,'platform_adc_task')
s=obj(m,'sensors',Sensors)
assert list(s.adc)==sample and list(s.cliff_delta)==[1700,1550] and s.adc_ok and s.cliff_ok
assert 11000<s.battery_mv<12000

# Signed wraparound for both hardware encoder counter widths.
m=fixture();put(m,0x40000024,0xFFFFFFFE);put(m,0x40000424,65534)
call(m,'platform_encoder_task');assert list(obj(m,'sensors',Sensors).encoder)==[2,-2]  # left encoder sign -1 (bench 1 Dec 2026)
now(m,1020);put(m,0x40000024,2);put(m,0x40000424,2);call(m,'platform_encoder_task')
assert list(obj(m,'sensors',Sensors).encoder)==[-2,2]
m=fixture();assert cmd(m,1,4,-2147483648,0,0)==5

# Cross-check real firmware output against the laptop parser, and UART bandwidth.
sys.path.insert(0,str(ROOT/'desktop/mopbot_dashboard'))
from protocol import decode
m=fixture();packets=[]
def capture(uc,a,n,_):
 packets.append(bytes(uc.mem_read(uc.reg_read(UC_ARM_REG_R0),uc.reg_read(UC_ARM_REG_R1))));result(uc,1)
m.hook_add(UC_HOOK_CODE,capture,begin=syms['uart_send']&~1,end=syms['uart_send']&~1)
call(m,'protocol_telemetry');packet=decode(packets[-1]);assert packet['tof']==[700,800,700]
assert len(packets[-1])*10 < 11520,'Telemetry exceeds UART wire capacity'
call(m,'protocol_config');assert len(decode(packets[-1])['values'])==26
print('PASS: actual I2C register transfers/NACK/timeout, ADC channel/contrast extraction,')
print('encoder signed wraparound, INT_MIN rejection, firmware-to-laptop CRC/schema and UART capacity.')
print('ALL CHECKS USE MOCK PERIPHERALS: no physical flashing, timing, electrical or navigation qualification.')
