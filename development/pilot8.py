import sys,time
from arms import *
D=json.load(open('outside/dev.json')); Q=D[8000:10500]; b,bt=float(sys.argv[1]),float(sys.argv[2]); n,G=int(sys.argv[3]),int(sys.argv[4]); B=[D[i*n:(i+1)*n] for i in range(G)]; F={t['id']:feats(t) for t in D[:n*G]+Q}
for a in sys.argv[5:]:
    mode,sh,x=a.split(','); t=time.time(); r=[]; H=teach(mode,B,bt,600,F,tk=dict(share=float(sh),explore=int(x)))
    for h in [H[0],H[1],H[3],H[-1]]: m=list(mark(Q,h['org'].solve(Q,b,F)).values()); r.append((m.count(1),m.count(-1)))
    print(f'test {b:.0e} teach {bt:.0e} n{n}',a,r,'practice',[h['solved'] for h in H],'distinct functions',[h['funcs'] for h in H],f"used {H[-1]['used']/1e6:.0f}M {time.time()-t:.0f}s",flush=True)
