import sys,json,random,time
from lab import *; from organism import *
T=load(); fam=lambda t:t.get('fam',t['id']); b=float(sys.argv[1]); G,C=int(sys.argv[2]),int(sys.argv[3]); out=open(sys.argv[4],'a')
for s in map(int,sys.argv[5:]):
    rng=random.Random(s); F=sorted({fam(t) for t in T}); rng.shuffle(F); A=set(F[:len(F)//2]); L=[t for t in T if fam(t) in A]; Q=[t for t in T if fam(t) not in A]
    ev=lambda l,bb=b:(lambda v:(v.count(1),v.count(-1)))(list(mark(Q,solve(Q,l,bb)).values()))
    R=dict(seed=s,b=b,n=len(Q),NONE=ev([])); p=solve(L,[],b); m=mark(L,p); R['ONCE']=ev(abstract({i:x[0] for i,x in p.items() if m[i]==1},30,2))
    for mode in ('REC','META','NONREC','RANDOM'):
        t=time.time(); h=run(L,b,G,C,mode,s); R[mode]=[ev(x['lib']) for x in h]; R[mode+'_h']=[(x['val'],x['used'],len(x['lib']),x['practice']) for x in h]; R[mode+'_lib']=h[-1]['lib']; R[mode+'_W']=h[-1]['W']; R[mode+'_s']=round(time.time()-t)
    out.write(json.dumps(R)+'\n'); out.flush(); print(s,len(Q),'NONE',R['NONE'],'ONCE',R['ONCE'],{k:([x[0] for x in R[k]],R[k+'_h'][-1],R[k+'_s']) for k in ('REC','META','NONREC','RANDOM')},flush=True)
