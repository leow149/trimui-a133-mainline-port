#!/bin/bash
# dc.sh: discard test, installed driver against new driver
cd $(dirname $0); [ "$1" = ref ] && ./dv.sh old "./gldisc dold.bin"; ./dv.sh "" "./gldisc dnew.bin"; scp -q rocknix:/tmp/g/dold.bin rocknix:/tmp/g/dnew.bin .
python3 -c "
import numpy as np
a,b=[np.fromfile(f,np.uint8).reshape(-1,256,256,4).astype(int) for f in('dold.bin','dnew.bin')]
print(len(a),len(b),'pictures; distinct values per picture (sanity)',[len(np.unique(x[...,0])) for x in a][:12])
for i in range(len(a)):
    d=abs(a[i]-b[i]).max(2); n=int((d>2).sum())
    if n: print('shader',i//6,'state',i//2%3,'depth' if i&1 else 'colour',n,'pixels differ')
print('pixels different by more than 2:',int((abs(a-b).max(3)>2).sum()),'of',a[...,0].size)"
