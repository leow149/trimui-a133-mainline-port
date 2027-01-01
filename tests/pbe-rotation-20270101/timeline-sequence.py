import sys,re,gzip
for p in sys.argv[1:]:
    fr=[];cur={};fb={};pend=None;off=[];T=None
    for l in gzip.open(p,"rt",errors="replace"):
        m=re.match(r"\[(\d+):(\d+):([\d.]+)\]",l)
        if not m: continue
        t=(int(m[1])*3600+int(m[2])*60+float(m[3]))*1000
        if m2:=re.search(r"wp_presentation#\d+\.feedback\(.*feedback#(\d+)",l): pend=m2[1]
        elif re.search(r"-> wl_surface#27\.commit",l):
            f={"c":t}; fr.append(f); 
            if pend: fb[pend]=f; pend=None
        elif "wl_callback#" in l and ".done" in l and fr: fr[-1].setdefault("d",t)
        elif m2:=re.search(r"wp_presentation_feedback#(\d+)\.presented\(0, (\d+), (\d+)",l):
            f=fb.pop(m2[1],None); pt=int(m2[2])*1000+int(m2[3])/1e6
            if f: f["p"]=pt; off.append(t-pt)
    o=min(off[200:]); fr=[f for f in fr if "p" in f and "d" in f][-700:-60]
    for f in fr: f["p"]+=o
    q=lambda x:"%5.1f %5.1f %5.1f"%tuple(sorted(x)[int(len(x)*a)] for a in(.1,.5,.9))
    print(p.split("tl-")[1],"frames",len(fr),"| commit->flip",q([f["p"]-f["c"] for f in fr]),"| callback-flip(own)",q([f["d"]-f["p"] for f in fr]),"| callback - previous flip",q([b["d"]-a["p"] for a,b in zip(fr,fr[1:])]),"| next commit-callback",q([b["c"]-a["d"] for a,b in zip(fr,fr[1:])]))
    i=300; b=fr[i]["p"]; print("   "+"  ".join("c%+.0f d%+.0f F%.0f"%(f["c"]-b,f["d"]-b,(f["p"]-b)/16.835) for f in fr[i:i+14]))
    g=[round((y["p"]-x["p"])/16.835) for x,y in zip(fr,fr[1:])]; print("   gaps","".join(map(str,g[280:380])))
