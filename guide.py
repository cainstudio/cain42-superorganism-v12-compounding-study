"""A guide CAIN trains on its own solutions: which of its functions suit a task, judging only by the visible examples."""
import array,math,judge
from evolve import show
from learn import layers
def feats(t):
    X=t['train']; f=[]; al=lambda g:all(g(a,b) for a,b in X); fr=lambda g:sum(g(a,b) for a,b in X)/len(X); from collections import Counter as C
    f+=[al(lambda a,b:len(a)==len(b)),al(lambda a,b:len(b)==1),al(lambda a,b:len(b)<len(a) or not a),al(lambda a,b:len(b)>len(a)),al(lambda a,b:len(b)>=2*len(a)),al(lambda a,b:len(b)%2==0),al(lambda a,b:len(b)==2*len(a)),al(lambda a,b:len(b)==2*len(a)-1 or not a),len({len(b) for a,b in X})==1,len({len(b)-len(a) for a,b in X})==1]
    f+=[al(lambda a,b:b==sorted(b)),al(lambda a,b:set(b)<={0,1}),al(lambda a,b:set(b)<=set(a)),al(lambda a,b:not C(b)-C(a)),al(lambda a,b:C(a)==C(b)),al(lambda a,b:len(set(b))==len(b)),al(lambda a,b:all(x>=0 for x in b)),al(lambda a,b:b==b[::-1]),al(lambda a,b:a[:1]==b[:1]),al(lambda a,b:a[-1:]==b[-1:]),al(lambda a,b:b[:len(b)//2]==b[(len(b)+1)//2:]),al(lambda a,b:len(set(b))<=1),al(lambda a,b:all(x%2==0 for x in b))]
    f+=[fr(lambda a,b:not b)>0,fr(lambda a,b:max(b,default=0)>max(a,default=0))>.5,fr(lambda a,b:max(map(abs,b),default=0)>40)>.2,fr(lambda a,b:min(b,default=0)<0)>.3,fr(lambda a,b:b==sorted(b))>.7,fr(lambda a,b:set(b)<=set(a))>.6,fr(lambda a,b:len(b)>len(a))>.5,fr(lambda a,b:any(b[i]==b[i+1] for i in range(len(b)-1)))>.3]
    NE=[b for _,b in X if b] or [[99]]
    for k in range(-5,17): f+=[all(k in b for b in NE),all(b[0]==k for b in NE),all(b[-1]==k for b in NE),all(k not in b for b in NE) and any(k in a for a,_ in X)]
    for m in (3,4,5): f.append(al(lambda a,b:all(x%m==0 for x in b)))
    return [k for k,v in enumerate(f) if v] # indices of the features that hold
NF=160
class Guide:
    def __init__(s,lib,progs,F,alpha=1.,w=.6):
        """lib: functions; progs: {task id: program}; F: {task id: active features}. Naive Bayes with smoothing toward the overall rate."""
        ix={f:i for i,(_,f,_) in enumerate(lib)}; K=len(lib); n=[0]*K; M=[[0]*NF for _ in lib]; bg=[1.]*NF
        for i,p in progs.items():
            for k in F[i]: bg[k]+=1
            for f in {show(x) for x in layers(judge.parse(p))}|{p}:
                if f in ix:
                    j=ix[f]; n[j]+=1
                    for k in F[i]: M[j][k]+=1
        N=len(progs)+2; bg=[x/N for x in bg]; s.base=[]; s.d=[[0.]*K for _ in range(NF)]
        for j in range(K):
            z=math.log2(n[j]+.5)
            for k in range(NF):
                p=(M[j][k]+alpha*bg[k])/(n[j]+alpha); a=w*math.log2(p/bg[k]); b=w*math.log2((1-p)/(1-bg[k])) if p<1 and bg[k]<1 else 0.; z+=b; s.d[k][j]=a-b
            s.base.append(z)
    def cost(s,T,F):
        """bytes: one row of int16 costs per task"""
        o=array.array('h')
        for t in T:
            z=s.base
            for k in F[t['id']]: z=list(map(float.__add__,z,s.d[k])) if F[t['id']] else z
            m=max(z); L=m+math.log2(sum(2.**(x-m) for x in z)); o.extend(max(1,min(30,round(L-x))) for x in z)
        return o
def shuffled(o,K,rng):
    """control: the same cost rows, handed to the wrong tasks"""
    R=[o[i:i+K] for i in range(0,len(o),K)]; rng.shuffle(R); q=array.array('h')
    for x in R: q.extend(x)
    return q
