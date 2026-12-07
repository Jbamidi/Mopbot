"""Execute the compiled UART diagnostic with modeled UART/GPIO, never a physical board."""
from pathlib import Path
import struct
import sys

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parents[1]/'.local/reviews/driver_unloaded_testdeps'))
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_THUMB,UC_MODE_MCLASS,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_READ
from unicorn.arm_const import UC_ARM_REG_PC,UC_ARM_REG_SP,UC_ARM_REG_LR,UC_ARM_REG_R0

binary=(HERE/'build/mopbot_uart.bin').read_bytes()
symbols={f[2]:int(f[0],16) for line in (HERE/'build/mopbot_uart.symbols.txt').read_text().splitlines() if len(f:=line.split())==3}
assert symbols['status']==0x20000000
assert struct.unpack_from('<I',binary,0)[0]==0x20009000
assert struct.unpack_from('<I',binary,15*4)[0]==symbols['SysTick_Handler']|1
assert struct.unpack_from('<I',binary,44*4)[0]==symbols['USART2_IRQHandler']|1
m=Uc(UC_ARCH_ARM,UC_MODE_THUMB|UC_MODE_MCLASS)
for a,n in [(0x08000000,0x20000),(0x20000000,0x10000),(0x40000000,0x30000),(0x50000000,0x2000),(0xE000E000,0x2000)]:m.mem_map(a,n)
m.mem_write(0x08000000,binary)
def put(a,v):m.mem_write(a,struct.pack('<I',v&0xFFFFFFFF))
def get(a):return int.from_bytes(m.mem_read(a,4),'little')
def status(i):return get(0x20000000+4*i)
def call(name,arg=0):
 m.reg_write(UC_ARM_REG_R0,arg);m.reg_write(UC_ARM_REG_SP,0x20008F00)
 m.reg_write(UC_ARM_REG_LR,0x0801FFF1)
 m.emu_start(symbols[name]|1,0x0801FFF0,count=500000)
 assert m.reg_read(UC_ARM_REG_PC)==0x0801FFF0,name
 return m.reg_read(UC_ARM_REG_R0)
out=bytearray();flags=[128];rx=[0]
def writes(uc,access,a,n,v,_):
 for port in (0x50000000,0x50000800,0x50000C00):
  if a==port+0x18:put(port+0x14,(get(port+0x14)&~(v>>16))|(v&65535))
 if a==0x40004428:out.append(v&255)
def reads(uc,access,a,n,v,_):
 if a==0x4000441C:put(a,flags[0])
 if a==0x40004424:put(a,rx[0])
m.hook_add(UC_HOOK_MEM_WRITE,writes);m.hook_add(UC_HOOK_MEM_READ,reads)
call('initialize')
assert status(0)==0x4D4F5055 and status(3)==1 and status(4)==115200
assert get(0x4000440C)==139 and get(0x40004400)==45
assert (get(0x50000C00)>>(5*2))&15==10
assert get(0x50000C20)&0x0FF00000==0
def safe():
 assert not get(0x50000014)&0x700
 assert not get(0x50000814)&0x1F03
 assert not get(0x50000C14)&3
safe()
for c in b'PING 12345\r\n':
 rx[0]=c;flags[0]=160;call('USART2_IRQHandler')
flags[0]=128;call('service')
assert out==b'PONG 12345\r\n' and status(8)==1 and status(6)==12 and status(7)==1
out.clear()
for c in b'hello\nSTATUS\n':call('receive_byte',c)
assert out.startswith(b'ECHO hello\r\nTICK seq=1 ms=0 rx=12 lines=3 errors=0 outputs=OFF\r\n')
out.clear()
for c in b'x'*100+b'\nPING\n':call('receive_byte',c)
assert out==b'ERROR line too long or non-ASCII\r\nPONG\r\n' and status(9)==1
call('SysTick_Handler');assert status(1)==1
flags[0]=15;call('USART2_IRQHandler');assert status(9)==2
for i in range(260):rx[0]=65;flags[0]=160;call('USART2_IRQHandler')
assert status(13)>0
put(0x50000814,256);call('guard');assert status(2)==2;safe()
call('guard');assert status(2)==2,'Safety fault must latch'
flags[0]=0
def timeout_clock(uc,access,a,n,v,_):
 if a==0x4000441C:put(0x20000004,status(1)+1)
m.hook_add(UC_HOOK_MEM_READ,timeout_clock)
assert call('send_char',65)==0 and status(12)==1,'Blocked TX must time out'
print('PASS: real ARM pin/UART setup, outputs off, RX IRQ ring, exact PING/PONG, echo/status,')
print('line overflow recovery, UART error/ring overflow counters, TX timeout, tick and latched safety guard.')
print('Modeled peripherals only; physical USB-UART communication is still untested.')
