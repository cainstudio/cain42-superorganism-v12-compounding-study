import time
from lab import *
D=json.load(open('outside/dev.json'))[:1000]
for b in (3e3,1e4,3e4,1e5,3e5):
    t=time.time(); m=list(mark(D,solve(D,[],b)).values()); print(f'{b:.0e} solved {m.count(1)} wrong {m.count(-1)} {time.time()-t:.0f}s',flush=True)
for t in D[:14]: print(t['fam'],t['train'][0])
