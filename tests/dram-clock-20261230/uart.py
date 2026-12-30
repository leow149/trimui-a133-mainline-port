import serial,sys,time
s=serial.Serial(); s.port='/dev/ttyUSB0'; s.baudrate=115200; s.dtr=False; s.rts=False; s.timeout=0.3; s.open(); e=time.time()+float(sys.argv[2])
with open(sys.argv[1],'wb') as f:
    while time.time()<e: f.write(s.read(65536)); f.flush()
