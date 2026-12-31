# mm.sh: run min/ in F32 and F16 and compare each shader
cd "$(dirname "$0")"; ssh root@169.254.170.2 'rm -rf /tmp/f16/min'; scp -qr min root@169.254.170.2:/tmp/f16/; bash step.sh m0 PCO_F16=none f16d.so min >/dev/null; bash step.sh m1 PCO_F16=1 f16d.so min; python3 - <<'P'
import numpy as np,glob
F=sorted(glob.glob('min/*')); a,b=[np.fromfile('pic/%s/min'%m,np.uint8).reshape(-1,65536,4).astype(int) for m in('m0','m1')]
for i,f in enumerate(F):
    d=abs(a[i]-b[i]); q=d.max(1).argmax(); print('%-22s max %3d'%(f[4:-5],d.max()), '' if d.max()<4 else 'channels wrong %s  %s %s'%((d>4).mean(0).round(2),a[i][q],b[i][q]))
P
