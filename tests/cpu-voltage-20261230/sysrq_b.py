import serial,time
s=serial.Serial(); s.port='/dev/ttyUSB0'; s.baudrate=115200; s.dtr=False; s.rts=False; s.timeout=0.3; s.open(); s.send_break(0.3); time.sleep(0.2); s.write(b'b'); b=b''; e=time.time()+15
while time.time()<e: b+=s.read(65536)
print(len(b), b.decode(errors='replace')[:200].replace('\r',''), '...', b.decode(errors='replace')[-300:].replace('\r',''))
