import random,sys,json
from lab import *; from evolve import *
T=load(); fam=lambda t:t.get('fam',t['id'])
for b in (3e3,1e4,3e4):
  for k,c in ((10,1),(30,1),(30,2)):
    tot=collections.Counter(); N=0
    for s in (1,2):
        rng=random.Random(s); F=sorted({fam(t) for t in T}); rng.shuffle(F); A=set(F[:len(F)//2]); L=[t for t in T if fam(t) in A]; Q=[t for t in T if fam(t) not in A]; N+=len(Q); tr=[]
        lib4,u=recursive(L,b,4,k,c,tr); lib1,u1=recursive(L,b,1,k,c); once,uo=recursive(L,4*b,1,k,c)
        arms=dict(none=([],b),gen1=(lib1,b),rec4=(lib4,b),once4x=(once,b),rand=(randlib(rng,lib4),b),none_plus=([],b+u/len(Q)))
        for a,(l,bb) in arms.items():
            m=mark(Q,solve(Q,l,bb)); tot[a]+=sum(v==1 for v in m.values()); tot[a+'_wrong']+=sum(v==-1 for v in m.values())
    print(f'{b:.0e} k{k} c{c}',N,{a:(tot[a],tot[a+"_wrong"]) for a in arms},[x['answered'] for x in tr],[e for e,_ in lib4[:6]],flush=True)
