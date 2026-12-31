import serial,time,sys
s=serial.Serial(); s.port='/dev/ttyUSB0'; s.baudrate=115200; s.dtr=False; s.rts=False; s.timeout=0.3; s.open()
def rd(t):
    b=b''; e=time.time()+t
    while time.time()<e: b+=s.read(4096)
    return b.decode(errors='replace')
print('silent:',repr(rd(2)[-600:])); s.write(b'\n'); print('enter:',repr(rd(2)[-300:]))
s.write(b'uptime; dmesg | tail -25 | cut -c1-150\n'); print(rd(6)[-3500:])
