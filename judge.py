"""Independent interpreter for V11 programs. Shares no code with lam.c; hidden examples are only ever read here."""
import re
def parse(s):
    t=re.findall(r'\(|\)|[^\s()]+',s); p=[0]
    def r():
        a=t[p[0]]; p[0]+=1
        if a!='(': return a
        o=[]
        while t[p[0]]!=')': o.append(r())
        p[0]+=1; return o
    o=r(); assert p[0]==len(t); return o
cl=lambda v:max(-30000,min(30000,v)); tq=lambda a,b:0 if b==0 else (abs(a)//abs(b))*(1 if (a<0)==(b<0) else -1)
class Env:
    def __init__(s,src,inp,j): s.s,s.i,s.j=src,inp,j
def val(e,E):
    s,i,j=E.s,E.i,E.j; n=len(s); at=lambda l,k:l[k-1] if 1<=k<=len(l) else 0
    if isinstance(e,str):
        if re.fullmatch(r'-?\d+',e): return int(e)
        x=at(s,j); up=s[:j]
        def prod():
            m=1
            for q in up: m=cl(m*q)
            return m
        return cl({'x':lambda:x,'j':lambda:j,'n':lambda:n,'fst':lambda:at(s,1),'snd':lambda:at(s,2),'lst':lambda:at(s,n),'a1':lambda:at(i,1),'a2':lambda:at(i,2),'az':lambda:at(i,len(i)),'an':lambda:len(i),
          'opp':lambda:at(s,n+1-j) if j<=n else 0,'cin':lambda:i.count(x) if j<=n else 0,'ones':lambda:abs(x)%10,'tens':lambda:abs(x)//10%10,'dsum':lambda:sum(map(int,str(abs(x)))),'dprod':lambda:__import__('math').prod(map(int,str(abs(x)))),
          'mx':lambda:max(s,default=0),'mn':lambda:min(s,default=0),'sum':lambda:sum(s),'uq':lambda:len(set(s)),'prv':lambda:at(s,j-1),'nxt':lambda:at(s,j+1),'cnt':lambda:s.count(x) if j<=n else 0,'sofar':lambda:up.count(x) if j<=n else 0,
          'cmax':lambda:max(up,default=0),'cmin':lambda:min(up,default=0),'csum':lambda:sum(up),'cprod':prod,'rank':lambda:sum(q<x for q in s) if j<=n else 0,'pmax':lambda:max(s[:j-1],default=-30000)}[e]())
    o=e[0]
    if o=='if': return val(e[2],E) if val(e[1],E) else val(e[3],E)
    a=val(e[1],E)
    if o=='not': return int(not a)
    if o=='nth': return at(s,a)
    b=val(e[2],E)
    return cl(int({'+':lambda:a+b,'-':lambda:a-b,'*':lambda:a*b,'/':lambda:tq(a,b),'%':lambda:a%b if b else 0,'max':lambda:max(a,b),'min':lambda:min(a,b),'absd':lambda:abs(a-b),'=':lambda:a==b,'<':lambda:a<b,'and':lambda:bool(a and b),'or':lambda:bool(a or b)}[o]()))
def lst(e,i):
    if e=='in': return list(i)
    o=e[0]; L=lambda k:lst(e[k],i)
    if o=='list': return [val(q,Env(i,i,0)) for q in e[1:]]
    if o=='cat': return [v for k in range(1,len(e)) for v in L(k)]
    if o=='app': return lst(e[1],lst(e[2],i)) # V12: a learned function applied to another list
    if o=='ifl': return lst(e[2] if val(e[1],Env(i,i,0)) else e[3],i)
    s=L(1); n=len(s)
    if o in('tail','init','rev','sort','uniq','dedup','runs','digits','dup','mirror'):
        if o=='runs':
            r=[]
            for k,v in enumerate(s):
                if k and v==s[k-1]: r[-1]+=1
                else: r.append(1)
            return r
        return {'tail':lambda:s[1:],'init':lambda:s[:-1],'rev':lambda:s[::-1],'sort':lambda:sorted(s),'uniq':lambda:list(dict.fromkeys(s)),'dedup':lambda:[v for k,v in enumerate(s) if not k or v!=s[k-1]],'digits':lambda:[int(c) for v in s for c in str(abs(v))],'dup':lambda:s+s,'mirror':lambda:s+s[::-1]}[o]()
    if o in('sum','prod','len','head','last','maxl','minl'):
        if o=='prod':
            m=1
            for v in s: m=cl(m*v)
            return [m]
        if o in('head','last') and not s: return []
        return [cl({'sum':lambda:sum(s),'len':lambda:n,'head':lambda:s[0],'last':lambda:s[-1],'maxl':lambda:max(s,default=0),'minl':lambda:min(s,default=0)}[o]())]
    f=lambda k:[val(e[k],Env(s,i,j)) for j in range(1,n+1)]
    if o=='build': m=val(e[2],Env(i,i,0)); return [val(e[3],Env(s,i,j)) for j in range(1,min(max(m,0),400)+1)]
    a=f(2)
    if o=='map': return a
    if o=='filter': return [v for v,p in zip(s,a) if p]
    if o=='sortby': return [s[k] for k in sorted(range(n),key=lambda k:a[k])]
    if o=='sortdesc': return [s[k] for k in sorted(range(n),key=lambda k:-a[k])]
    h=[k for k in range(n) if a[k]]
    if o=='before': return s[:h[0]] if h else s
    if o=='from': return s[h[0]:] if h else []
    if o=='after': return s[h[0]+1:] if h else []
    if o=='afterlast': return s[h[-1]+1:] if h else s
    b=f(3)
    if o=='pairs': return [v for p in zip(a,b) for v in p]
    if o=='repeat': return [v for v,m in zip(a,b) for _ in range(min(m,400))]
    if o=='ranges': return [v for p,q in zip(a,b) for v in range(p,min(q,p+400)+1)]
    if o=='mapif': return [v for p,v in zip(a,b) if p]
    raise ValueError(o)
def run(text,i): return lst(parse(text),list(i))
