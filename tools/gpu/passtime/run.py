import sys,json,os,importlib.machinery,importlib.util
D=os.path.dirname(os.path.abspath(__file__))+'/../../perfkit/'; os.chdir(D); sys.path.insert(0,D); sys.dont_write_bytecode=True
l=importlib.machinery.SourceFileLoader('pk',D+'perfkit'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('pk',l)); l.exec_module(m)
n=sys.argv[1]; j=dict(json.load(open('scenarios.json'))[n],name=n,label='pt',cool_to=70,warmup=int(sys.argv[2]),secs=int(sys.argv[3]),pre='export LD_PRELOAD=/tmp/pt.so '+' '.join(sys.argv[4:]))
r,d=m.one(j); m.line(r); print(d)
