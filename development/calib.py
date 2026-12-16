import time
from lab import *
T=load(); print(len(T))
for b in (3e3,1e4,3e4,1e5,3e5,1e6,4e6):
    t=time.time(); o=solve(T,[],b); m=mark(T,o); bad=[x['id'] for x in T if o[x['id']][0] and not ok(o[x['id']][0],x['train'])]
    f=lambda c:sum(v==1 for k,v in m.items() if k[0]==c); print(f'{b:.0e} list250 {f("c")} dream214 {f("u")} wrong {sum(v==-1 for v in m.values())} mean evals {sum(v[1] for v in o.values())/len(T):.0f} {time.time()-t:.0f}s unsound {len(bad)}',flush=True)
