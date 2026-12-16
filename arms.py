"""Teacher arms. Every arm sees the same fresh practice batch each generation at the same budget per task, and learns the same way.
REC: the newest organism solves the next batch. ONCE: the first improved organism solves every later batch. STOP3: the organism of generation 3 solves every later batch.
NEVER: the starting engine solves every batch.
HAND: a handwritten library replaces the invented one; prices and guide are learned from its own solutions."""
import random
from hand import H as HANDLIB
from lab import *; from learn import *; from guide import *
class Org:
    """a library plus the guide trained on the same solved programs"""
    def __init__(s,lib=(),g=None,light=40,share=.5): s.lib=list(lib); s.g=g; s.kw=dict(light=light,share=share)
    def solve(s,T,b,F,shuffle=None,**k):
        c=s.g.cost(T,F) if s.g else None
        if c and shuffle is not None: c=shuffled(c,len(s.lib),random.Random(shuffle))
        return solve(T,s.lib,b,guide=c,**{**s.kw,**k})
def learn(progs,F,K,alpha=5.,w=.3,guide=True,hand=False,**kw):
    lib=[('F',h,8) for h in HANDLIB] if hand else functions(progs,K); return Org(lib,Guide(lib,progs,F,alpha,w) if guide else None,**kw)
def teach(mode,batches,b,K,F,tk={},**kw):
    progs={}; hand=mode=='HAND'; org=first=third=Org([('F',h,8) for h in HANDLIB]) if hand else Org(); used=0; H=[]
    for g,B in enumerate(batches,1):
        o=(org if mode in('REC','HAND') or (mode=='STOP3' and g<=3) else third if mode=='STOP3' else first if mode=='ONCE' else Org()).solve(B,b,F,**tk); used+=sum(v[1] for v in o.values()); m=mark(B,o)
        for t in B:
            if m[t['id']]==1: progs[t['id']]=o[t['id']][0]
        known={f for _,f,_ in org.lib}
        org=learn(progs,F,K,hand=hand,**kw); first=org if g==1 else first; third=org if g==3 else third
        H.append(dict(g=g,solved=sum(v==1 for v in m.values()),of=len(B),ever=len(progs),used=used,org=org,funcs=len({show(x) for p in progs.values() for x in layers(judge.parse(p))}),new=len({f for _,f,_ in org.lib}-known)))
    return H
