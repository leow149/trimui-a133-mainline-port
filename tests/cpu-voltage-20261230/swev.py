import struct,sys,os
f=os.open('/dev/input/event4',os.O_WRONLY); v=int(sys.argv[1])
os.write(f,struct.pack('llHHi',0,0,5,1,v)+struct.pack('llHHi',0,0,0,0,0))
