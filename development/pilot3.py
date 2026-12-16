import time,sys
from lab import *; from learn import *
D=json.load(open('outside/dev.json')); L,Q=D[1000:3000],D[:1000]; b=float(sys.argv[1]); K=int(sys.argv[2]); sh=float(sys.argv[3])
t=time.time(); m=list(mark(Q,solve(Q,[],b)).values()); print('g0',m.count(1),m.count(-1),f'{time.time()-t:.0f}s')
progs={}; lib=[]
for g in range(1,6):
    o=solve(L,lib,b,share=sh); mk=mark(L,o)
    uns=sum(o[t['id']][0] is not None and not ok(o[t['id']][0],t['train']) for t in L)
    for i,(p,_) in o.items():
        if mk[i]==1: progs[i]=p
    lib=functions(progs,K); t=time.time(); m=list(mark(Q,solve(Q,lib,b,share=sh)).values()); v=list(mk.values())
    print(f'g{g} practice solved {v.count(1)} ever {len(progs)} unsound {uns} lib {len(lib)} | test {m.count(1)} wrong {m.count(-1)} {time.time()-t:.0f}s',flush=True)
for x in lib[:25]: print(x)
