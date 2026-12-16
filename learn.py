"""Turns solved programs into list functions: every closed sub-program, and every single layer with its input replaced by `in`."""
import collections,math
import judge
from evolve import show,size
LIST1={'tail','init','rev','sort','uniq','dedup','runs','digits','dup','mirror','sum','prod','len','head','last','maxl','minl','map','filter','sortby','sortdesc','before','from','after','afterlast','pairs','repeat','ranges','mapif','build'}
def layers(t):
    """the chain of functions, innermost first, that a program applies"""
    if t=='in': return []
    if t[0]=='app': return layers(t[2])+layers(t[1])
    if t[0]=='cat':
        i=next((k for k in range(1,len(t)) if t[k]=='in' or t[k][0]!='list'),None)
        return [t] if i is None else layers(t[i])+[t[:i]+['in']+t[i+1:]]
    if t[0] in LIST1: return layers(t[1])+[[t[0],'in']+t[2:]]
    return [t] # list, ifl
def functions(progs,K,maxsize=26,whole=True):
    """K most used functions; cost = rounded bits of surprise under its own usage counts"""
    n=collections.Counter()
    for p in progs.values():
        t=judge.parse(p); L=layers(t); c={show(x) for x in L}
        if whole and len(L)>1 and t[0]!='app': c.add(p)
        for s in c: n[s]+=1
    n={s:v for s,v in n.items() if len(s)<290 and size(judge.parse(s))<=maxsize}
    top=sorted(n,key=lambda s:(-n[s],size(judge.parse(s)),s))[:K]; N=sum(n[s] for s in top)
    return [('F',s,max(1,min(30,round(math.log2(N/n[s]))))) for s in top]
