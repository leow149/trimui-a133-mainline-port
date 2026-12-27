import re,subprocess,collections
t=open('ft.txt',errors='replace').read(); L='tsanlib/libvulkan_powervr_mesa.so'
rep=t.split('WARNING: ThreadSanitizer: ')[1:]
off=sorted(set(re.findall(r'libvulkan_powervr_mesa\.so\+(0x[0-9a-f]+)',t)))
o=subprocess.run(['addr2line','-Cfe',L]+off,capture_output=True,text=True).stdout.split('\n')
m={a:(o[2*i],o[2*i+1].split('/')[-1]) for i,a in enumerate(off)}
c=collections.Counter(); ex={}
for r in rep:
    st=[]
    for blk in re.split(r'\n\s*\n',r)[:2]:
        fr=re.findall(r'#\d+ .*?\((\S+?)\+(0x[0-9a-f]+)\)',blk); 
        st.append(' < '.join((m.get(a,('?','?'))[0]+' '+m.get(a,('?','?'))[1]) if 'powervr_mesa' in l else l.split('/')[-1] for l,a in fr[:5]))
    k=(r.split(' (pid')[0],)+tuple(st); c[k]+=1
for k,n in c.most_common(25): print(n,*[x[:330] for x in k],sep='\n   ')
