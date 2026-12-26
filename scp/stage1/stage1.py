"""AR100 test program: DRAM self-refresh from the SCP while Linux runs. Output: hex words for SRAM A2 0x104000.
Parameters at 0x4f00: mode (1 self-refresh, 2 DFI low power, 4 DRAM clocks off, 8 PLL_DDR off), hold ticks (24 MHz). Log at 0x5000: magic, then (tag, ticks, value) triples."""
import re,sys
from enc import *
c=[]; L={}
def e(*x): c.extend(x)
def lab(n): assert n not in L; L[n]=len(c)
uid=[0]
def u(): uid[0]+=1; return 'u%d'%uid[0]
def li(r,v): e(movhi(r,v>>16),ori(r,r,v&0xffff))
def rd(r,a): li(20,a); e(lwz(r,0,20))
def wr(a,v): li(20,a); li(21,v); e(sw(0,20,21))
def rmw(a,clr,st): li(20,a); e(lwz(21,0,20)); li(22,~clr&0xffffffff); e(and_(21,21,22)); li(22,st); e(or_(21,21,22),sw(0,20,21))
def log(tag,a=None):
    if a: rd(23,a)
    e(addi(24,0,tag),mfspr(25,0,0x5001),sw(0,10,24),sw(4,10,25),sw(8,10,23),addi(10,10,12))
    li(20,0x7000110); e(sw(0,20,24)); li(20,0x7000114); e(sw(0,20,23))   # survives a reset
def wait(a,mask,val,tag,tmo=240000):      # 10 ms, then go on and log what is there
    l,o=u(),u(); e(mfspr(26,0,0x5001)); li(27,tmo); li(20,a); lab(l)
    e(lwz(23,0,20)); li(22,mask); e(and_(21,23,22)); li(22,val); e(sfeq(21,22),(BF,o),NOP,mfspr(28,0,0x5001),sub(28,28,26),sfltu(28,27),(BF,l),NOP); lab(o); log(tag)
def delay(r=None,ticks=0):
    l=u(); e(mfspr(26,0,0x5001))
    if r is None: li(27,ticks); r=27
    lab(l); e(mfspr(28,0,0x5001),sub(28,28,26),sfltu(28,r),(BF,l),NOP)
def unless(bit,to): e(andi(21,11,bit),sfeqi(21,0),(BF,to),NOP)
J,BF=0,0x10000000
MC,CCU=0x4820000,0x3001000
sw_ctl=lambda v: wr(MC+0x320,v)
e(movhi(0,0)); li(10,0x5000); wr(0x5000,0x5c900001); e(addi(10,10,4))
li(21,0xc0000000); e(mtspr(0,0,0x5001),mtspr(0,21,0x5000))
rd(11,0x4f00); rd(12,0x4f04); log(0x01,MC+4)
unless(1,'hold')
rmw(MC+0x30,0,0x20); wait(MC+4,7,3,0x10)
unless(2,'e2')
delay(ticks=48); sw_ctl(0); rmw(MC+0x1b0,1,0x1f00); rmw(MC+0x1b0,0,0x20); sw_ctl(1); wait(MC+0x1bc,1,0,0x20); delay(ticks=240)
lab('e2'); unless(4,'e4')
rmw(CCU+0x80c,1,0); rmw(CCU+0x800,0x80000000,0); log(0x30,CCU+0x800)
lab('e4'); unless(8,'hold')
rmw(CCU+0x10,0x80000000,0); log(0x38,CCU+0x10)
lab('hold'); delay(r=12); log(0x40)
unless(8,'x4')
rmw(CCU+0x10,0,0x80000000); wait(CCU+0x10,0x10000000,0x10000000,0x39); delay(ticks=2400)
lab('x4'); unless(4,'x2')
rmw(CCU+0x800,0,0x80000000); rmw(CCU+0x80c,0,1); delay(ticks=240); log(0x32,MC+4)
lab('x2'); unless(2,'x1')
sw_ctl(0); wr(MC+0x1b0,0x21); sw_ctl(1); wait(MC+0x324,1,1,0x23); sw_ctl(0); wr(MC+0x1b0,0x01); sw_ctl(1); wait(MC+0x324,1,1,0x24); wait(MC+0x1bc,1,1,0x21)
lab('x1'); unless(1,'end')
rmw(MC+0x30,0x20,0); wait(MC+4,7,1,0x11)
unless(2,'end'); delay(ticks=240); sw_ctl(0); wr(MC+0x1b0,0); sw_ctl(1); wait(MC+0x324,1,1,0x22)
lab('end'); log(0x7f,MC+4); wr(0x4f08,0x600d600d); lab('stop'); e((J,'stop'),NOP)
for i,x in enumerate(c):
    if isinstance(x,tuple): c[i]=x[0]|((L[x[1]]-i)&0x3ffffff)
assert len(c)*4<0xf00
open('stage1.h','w').write('static const unsigned int prog[]={'+','.join('0x%08x'%x for x in c)+'};\n'); print(len(c)*4,'bytes')
