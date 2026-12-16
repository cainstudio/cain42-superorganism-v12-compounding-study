"""CAIN-42 V12 organism. Each generation: solve practice tasks, propose library edits from its own programs, keep an edit only if a
separate set of validation tasks confirms it. META also learns which kinds of edit to propose (the improver improves itself)."""
import collections,math,random
from lab import solve,mark
from evolve import abstract,subs,show,size,BAD,randlib
import judge
MOVES=('add','compose','tweak','drop','cost'); BIN='+ - * / % max min absd = < and or'.split(); BOOL={'=','<','and','or','not'}
LEAF='x j n fst lst snd a1 mx mn sum cnt sofar rank cmax 0 1 2 3 4 5'.split(); CAP=60
isb=lambda t:not isinstance(t,str) and t[0] in BOOL
def pool_of(progs):
    n=collections.Counter()
    for p in progs.values():
        for s in {show(q) for q in subs(judge.parse(p)) if size(q)<=20}:
            if len(s)<200 and not BAD.search(s): n[s]+=size(judge.parse(s))-1
    return n
def compose(r,src):
    """joins two known functions, or wraps one, respecting true/false and number types"""
    a=judge.parse(r.choice(src)); b=judge.parse(r.choice(src+LEAF)); 
    if isb(a): return show([r.choice(['and','or']),a,b] if isb(b) else ['not',a])
    if isb(b): b=r.choice(LEAF)
    return show(r.choice([[r.choice(BIN[:10]),a,b],[r.choice(BIN[:10]),b,a],['nth',a]]))
def tweak(r,s):
    t=judge.parse(s); P=[]
    def w(q):
        for i in range(1,len(q)):
            if isinstance(q[i],str): P.append((q,i))
            else: w(q[i])
    w(t); q,i=r.choice(P); q[i]=r.choice(LEAF); return show(t)
def run(L,b,G,C,mode,seed,start=None):
    """mode: REC, META (REC plus learned edit choice), NONREC (never builds on its own inventions), RANDOM (proposals ignore its programs)"""
    r=random.Random(seed); L=L[:]; r.shuffle(L); A,V=L[::2],L[1::2]; used=0; W=dict.fromkeys(MOVES,1.0); hist=[]
    def sol(T,lib,bb):
        nonlocal used; o=solve(T,lib,bb); used+=sum(v[1] for v in o.values()); return o
    score=lambda lib:sum({1:1,0:0,-1:-.25}[v] for v in mark(V,sol(V,lib,b)).values())
    lib=list(start or []); best=score(lib); progs={}; solved=0
    for g in range(1,G+1):
        o=sol(A,[] if mode=='NONREC' else lib,b*g if mode=='NONREC' else b); m=mark(A,o)
        for i,(p,_) in o.items():
            if m[i]==1 and (i not in progs or len(p)<len(progs[i])): progs[i]=p
        pool=pool_of(progs); src=list(pool); wt=[pool[s] for s in src]
        # a control that may not reuse its inventions composes and tweaks only what the starting engine found
        mine=lambda:[s for s,_ in lib] if mode in('REC','META') and lib else src
        cand=[]
        if g==1 and src: cand+=[(abstract(progs,k,c),('add',)) for k in (10,30) for c in (1,2)]
        while len(cand)<C:
            l=list(lib); mv=[]
            for _ in range(r.choice((1,1,2,3,5))):
                k=r.choices(MOVES,[W[x] for x in MOVES])[0]; have={s for s,_ in l}; e=None
                if k in('drop','cost'):
                    if not l: continue
                    i=r.randrange(len(l)); mv.append(k)
                    if k=='drop': l.pop(i)
                    else: l[i]=(l[i][0],3-l[i][1])
                    continue
                if not src: continue
                if k=='add': e=r.choices(src,wt)[0]
                else:
                    s=mine() if r.random()<.5 else src; e=compose(r,s) if k=='compose' else tweak(r,r.choice(s))
                if mode=='RANDOM': e=randlib(r,[(e,1)])[0][0]
                if e in have or len(l)>=CAP or len(e)>200 or size(judge.parse(e))>24 or BAD.search(e): continue
                l.append((e,r.choice((1,2)))); mv.append(k)
            if mv: cand.append((l,tuple(mv)))
        S=[(score(l),-i) for i,(l,_) in enumerate(cand)]; before=best; top,i=max(S)
        if mode=='META':
            for (l,mv),(s,_) in zip(cand,S):
                for k in set(mv): W[k]=min(8,max(.25,W[k]*math.exp(.15*(1 if s>before else -.15 if s<before else 0))))
        if top>best: best=top; lib=cand[-i][0]
        hist.append(dict(g=g,val=best,val_n=len(V),accepted=top>before,lib=list(lib),pool=len(pool),practice=len(progs),used=used,W={k:round(v,2) for k,v in W.items()}))
    return hist
