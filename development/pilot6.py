import sys,time
from arms import *
D=json.load(open('outside/dev.json')); Q=D[:1000]; b=float(sys.argv[1]); K=int(sys.argv[2]); n=int(sys.argv[3]); G=int(sys.argv[4]); B=[D[1000+i*n:1000+(i+1)*n] for i in range(G)]; F={t['id']:feats(t) for t in D[:1000+n*G]}
for a in sys.argv[5:]:
    t=time.time(); r=[]; H=teach(a,B,b,K,F)
    for h in H: m=list(mark(Q,h['org'].solve(Q,b,F)).values()); r.append((m.count(1),m.count(-1)))
    print(f'{b:.0e} K{K} n{n}',a,r,'practice',[h['solved'] for h in H],f"used {H[-1]['used']/1e6:.0f}M {time.time()-t:.0f}s",flush=True)
