import sys,re,gzip,statistics as st
for p in sys.argv[1:]:
    ev=[]
    for l in gzip.open(p,"rt",errors="replace"):
        m=re.match(r"\[(\d+):(\d+):([\d.]+)\]",l)
        if not m: continue
        t=(int(m[1])*3600+int(m[2])*60+float(m[3]))*1000
        k=None
        if re.search(r"-> wl_surface#27\.(frame|commit|attach)",l): k=re.search(r"#27\.(\w+)",l)[1]
        elif "wl_callback#" in l and ".done" in l: k="done"
        elif m2:=re.search(r"wp_presentation_feedback#(\d+)\.(presented|discarded)\((.*?)\)",l):
            k=m2[2]; a=m2[3].split(", ")
            ev.append((t,k,m2[1],(int(a[1])*1000+int(a[2])/1e6) if k=="presented" else None)); continue
        elif m2:=re.search(r"wp_presentation#\d+\.feedback\(.*feedback#(\d+)",l): ev.append((t,"fb",m2[1],None)); continue
        if k: ev.append((t,k,None,None))
    T=ev[-1][0]; ev=[e for e in ev if T-22000<e[0]<T-2000]
    f=lambda x:"%5.1f/%5.1f/%5.1f"%tuple(sorted(x)[int(len(x)*q)] for q in(.1,.5,.9)) if x else "-"
    pair=lambda a,b:[next((y-x for y in B if y>=x),0) for x in [e[0] for e in ev if e[1]==a]] if (B:=[e[0] for e in ev if e[1]==b]) else []
    def nxt(a,b):
        B=[e[0] for e in ev if e[1]==b]; i=0; o=[]
        for x in [e[0] for e in ev if e[1]==a]:
            while i<len(B) and B[i]<x: i+=1
            if i<len(B): o.append(B[i]-x)
        return o
    C=[e[0] for e in ev if e[1]=="commit"]; P=[e[3] for e in ev if e[1]=="presented"]
    print(p.split("/")[-1],"commits",len(C),"presented",len(P),"discarded",sum(e[1]=="discarded" for e in ev))
    print("  commit->commit",f([b-a for a,b in zip(C,C[1:])])," frame->commit",f(nxt("frame","commit"))," commit->done",f(nxt("commit","done"))," done->frame",f(nxt("done","frame")))
    g=[round((b-a)/16.83) for a,b in zip(P,P[1:])]; print("  presented gaps",{k:g.count(k) for k in sorted(set(g))})
    # frames requested between commits
    n=[];c=0
    for e in ev:
        if e[1]=="frame": c+=1
        if e[1]=="commit": n.append(c); c=0
    print("  frame requests per commit",{k:n.count(k) for k in sorted(set(n))})
