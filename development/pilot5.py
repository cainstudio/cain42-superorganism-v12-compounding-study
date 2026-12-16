import sys,time
from arms import *; from guide import *
D=json.load(open('outside/dev.json')); Q=D[:1000]; b=float(sys.argv[1]); K=int(sys.argv[2]); F={t['id']:feats(t) for t in D[:4000]}
B=D[1000:4000]; o=solve(B,[],b); m=mark(B,o); progs={i:o[i][0] for i in m if m[i]==1}; lib=functions(progs,K); s=lambda **k:(lambda v:(v.count(1),v.count(-1)))(list(mark(Q,solve(Q,lib,b,**k)).values()))
print(b,'K',len(lib),'no guide',s(),'share.8',s(share=.8),flush=True)
for a in (1.,5.):
  for w in (.3,.6,1.):
    g=Guide(lib,progs,F,a,w).cost(Q,F); t=time.time(); print(a,w,s(guide=g),s(guide=g,share=.8,light=80),s(guide=g,share=.3,light=200),f'{time.time()-t:.0f}s',flush=True)
import random; g=Guide(lib,progs,F,1.,.6).cost(Q,F); print('shuffled guide',s(guide=shuffled(g,len(lib),random.Random(1))))
