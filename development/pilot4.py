import sys,time
from arms import *
D=json.load(open('outside/dev.json')); Q=D[:1000]; b=float(sys.argv[1]); K=int(sys.argv[2]); n=int(sys.argv[3]); G=int(sys.argv[4]); B=[D[1000+i*n:1000+(i+1)*n] for i in range(G)]
m=list(mark(Q,solve(Q,[],b)).values()); print(f'b={b:.0e} K={K} n={n} G0',m.count(1),m.count(-1),flush=True)
for a in ('REC','ONCE','NEVER'):
    t=time.time(); H=teach(a,B,b,K); r=[]
    for h in H: m=list(mark(Q,solve(Q,h['lib'],b)).values()); r.append((m.count(1),m.count(-1)))
    print(a,r,'ever',[h['ever'] for h in H],f"used {H[-1]['used']/1e6:.0f}M {time.time()-t:.0f}s",flush=True)
