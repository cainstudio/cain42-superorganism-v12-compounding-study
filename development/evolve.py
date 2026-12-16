"""The recursive loop: solve -> abstract own programs into a library -> solve with it -> ... Uses visible examples only."""
import collections,random,re
from lab import solve
import judge
OPS=dict.fromkeys('+ - * / % max min absd nth = < and or not'.split())
BAD=re.compile(r'-?\d{2,}') # constants of two or more digits are task-specific
def show(t): return t if isinstance(t,str) else '('+' '.join(map(show,t))+')'
def size(t): return 1 if isinstance(t,str) else sum(map(size,t))
def subs(t):
    if isinstance(t,str): return
    if t[0] in OPS: yield t
    for q in t[1:]: yield from subs(q)
def abstract(progs,k,cost):
    """library = the k sub-functions that would save most across distinct tasks"""
    n=collections.Counter(); sz={}
    for p in progs.values():
        for s,z in {show(q):size(q) for q in subs(judge.parse(p))}.items():
            if z<=14 and len(s)<200 and not BAD.search(s): n[s]+=1; sz[s]=z
    r=sorted(n,key=lambda s:(-n[s]*(sz[s]-1),s)); return [(s,cost) for s in r[:k]]
def randlib(rng,like):
    """same sizes and operators as `like`, leaves drawn at random"""
    L='x j n fst lst snd a1 mx mn sum cnt sofar rank cmax 0 1 2 3 4 5'.split()
    def f(t): return rng.choice(L) if isinstance(t,str) else [t[0]]+[f(q) for q in t[1:]]
    return [(show(f(judge.parse(s))),c) for s,c in like]
def recursive(T,budget,G,k,cost,trace=None):
    progs={}; lib=[]; used=0
    for g in range(G):
        o=solve(T,lib,budget); used+=sum(v[1] for v in o.values()); new=0
        for i,(p,_) in o.items():
            if p is not None: new+=i not in progs; progs[i]=p
        lib=abstract(progs,k,cost)
        if trace is not None: trace.append(dict(g=g+1,answered=len(progs),new=new,used=used,lib=lib))
    return lib,used
