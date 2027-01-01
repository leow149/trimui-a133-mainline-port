import time,re,collections
p="/sys/kernel/debug/dri/display-engine/state"; t=time.time(); last=None; n=0; seen=collections.Counter(); per=[]; lt=t
while time.time()-t<4:
    m=re.findall(r"\tfb=([1-9]\d*)",open(p).read()); k=tuple(m); n+=1
    if k!=last: per.append(time.time()-lt); lt=time.time(); last=k; seen[k]+=1
    time.sleep(.002)
print("samples",n,"changes",len(per)-1,"per s",round((len(per)-1)/4,1),dict(seen)); print([round(x*1000) for x in per[1:40]])
