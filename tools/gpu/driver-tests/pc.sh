#!/bin/bash
# pc.sh: compare the 50 test pictures of the installed (old.bin) and the new driver, on the laptop. PCO_DEBUG from $1
cd $(dirname $0); ./dv.sh "$1" "./glcrc new.bin" > crcnew.txt; scp -q rocknix:/tmp/g/old.bin rocknix:/tmp/g/new.bin .
python3 -c "
import numpy as np
a,b=[np.fromfile(f+'.bin',np.uint8).reshape(-1,256,256,4).astype(int) for f in('old','new')]
m=[int(abs(a[i]-b[i]).max()) for i in range(len(a))]; print('pictures by max difference',{k:m.count(k) for k in sorted(set(m))},'wrong:',[(i,v,int((abs(a[i]-b[i]).max(2)>2).sum())) for i,v in enumerate(m) if v>2])"
