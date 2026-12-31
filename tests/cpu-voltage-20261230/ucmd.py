import serial,time,sys,re
s=serial.Serial(); s.port='/dev/ttyUSB0'; s.baudrate=115200; s.dtr=False; s.rts=False; s.timeout=0.3; s.open(); s.reset_input_buffer()
s.write(sys.argv[1].encode()+b'\n'); b=b''; e=time.time()+float(sys.argv[2])
while time.time()<e: b+=s.read(65536)
open(sys.argv[3],'wb').write(b); print(re.sub(r'\x1b\[[0-9;?]*[a-zA-Z]|\r','',b.decode(errors='replace'))[-11000:])
