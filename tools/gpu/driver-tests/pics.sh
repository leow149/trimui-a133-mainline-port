#!/bin/bash
# pics.sh TEST...: pictures of the installed and the new driver, compared on the laptop ("old" pictures are kept)
cd $(dirname $0); mkdir -p pic; for t in "$@"; do [ -e pic/$t.old ] || { ./dv.sh old "./$t $t.old" > pic/$t.old.txt; scp -q rocknix:/tmp/g/$t.old pic/; ssh rocknix "rm /tmp/g/$t.old"; }
./dv.sh "$DBG" "./$t $t.new" > pic/$t.new.txt; scp -q rocknix:/tmp/g/$t.new pic/; ssh rocknix "rm /tmp/g/$t.new"; python3 - $t <<'P'
import numpy as np,sys
t=sys.argv[1]; a,b=[np.fromfile('pic/%s.%s'%(t,x),np.uint8) for x in('old','new')]
if a.size!=b.size or not a.size: print(t,'SIZES',a.size,b.size); sys.exit()
a,b=[x[:x.size//262144*262144].reshape(-1,256,256,4).astype(int) for x in(a,b)]; d=abs(a-b)
print(t,len(a),'pictures, identical',sum(not x.any() for x in d),'| max diff > 2:',[(i,int(x.max()),int((x.max(2)>2).sum())) for i,x in enumerate(d) if x.max()>2][:20],'| distinct values min',min(len(np.unique(x)) for x in a))
P
done; ssh rocknix 'dmesg | grep -c "context reset"'
