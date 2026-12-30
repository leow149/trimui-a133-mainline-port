# guard.py: watches the UART; at every start of the handheld it loads the test device tree. Ends when the file "guard.on" is gone.
import serial,time,os
p=serial.Serial(); p.port='/dev/ttyUSB0'; p.baudrate=115200; p.timeout=.1; p.dtr=False; p.rts=False; p.open()
f=open('uart.log','ab')
def rd(t,stop):
    o=b''; e=time.time()+t
    while time.time()<e and os.path.exists('guard.on'):
        d=p.read(4096); f.write(d); f.flush(); o+=d
        if stop in o: return o
    return o
def cmd(c,t=20):
    for ch in c: p.write(ch.encode()); time.sleep(.003)
    p.write(b'\r'); return rd(t,b'=> ')
def say(x): open('guard.log','a').write(time.strftime('%H:%M:%S ')+x+'\n')
say('watching')
while os.path.exists('guard.on'):
    if b'Hit any key' not in rd(5,b'Hit any key'): continue
    p.write(b'   '); rd(1,b'=> '); p.write(b'\r'); rd(1,b'=> ')
    a=cmd('load mmc 0:1 ${kernel_addr_r} /KERNEL.test',30); b=cmd('load mmc 0:1 ${fdt_addr_r} /test.dtb')
    if b'bytes read' not in a or b'bytes read' not in b: say('LOAD FAILED '+repr(b[-150:])); cmd('reset',1); continue
    cmd('setenv bootargs boot=LABEL=ROCKNIX disk=LABEL=STORAGE quiet console=ttyS0,115200 console=tty0 systemd.debug_shell=ttyS0 powervr.exp_hw_support=1')
    p.write(b'booti ${kernel_addr_r} - ${fdt_addr_r}\r'); say('test start')
say('end')
