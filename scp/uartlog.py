"""uartlog.py SECONDS OUT: record the serial console (115200) without sending anything."""
import os,sys,termios,time,select
f=os.open('/dev/ttyUSB0',os.O_RDWR|os.O_NOCTTY); a=termios.tcgetattr(f); a[0]=a[1]=a[3]=0; a[2]=termios.CS8|termios.CREAD|termios.CLOCAL; a[4]=a[5]=termios.B115200; termios.tcsetattr(f,termios.TCSANOW,a)
o=open(sys.argv[2],'wb',buffering=0); e=time.time()+float(sys.argv[1])
while time.time()<e:
    if select.select([f],[],[],.2)[0]: o.write(os.read(f,4096))
