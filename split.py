"""Splits DreamCoder's list_tasks2.json by task family (the name without its numbers), one random task per family.
Examples 1-7 visible, 8-10 hidden. 40% of families: development. 60%: sealed for confirmation. Prints counts only."""
import hashlib,json,random,re
T=json.load(open('data/list_tasks2.json')); F={}
fl=lambda v:[int(x) for x in v] if isinstance(v,list) else [int(v)]
fam=lambda n:re.sub(r'[^a-z]+','-',re.sub(r'\d+','',n.lower())).strip('-')
for k,t in enumerate(T):
    ex=[[fl(e['i']),fl(e['o'])] for e in t['examples']]
    if max((abs(x) for p in ex for q in p for x in q),default=0)<=30000 and max(len(p[1]) for p in ex)<=64 and len({json.dumps(p[1]) for p in ex[:7]})>1: F.setdefault(fam(t['name']),[]).append((k,ex))
D=[];S=[]
for f in sorted(F):
    h=int(hashlib.sha256(('CAIN42-V12:'+f).encode()).hexdigest(),16); k,ex=F[f][h//7%len(F[f])]
    (D if h%100<40 else S).append(dict(id=f't{k}',fam=f,train=ex[:7],hidden=ex[7:]))
random.Random(12).shuffle(D); random.Random(13).shuffle(S)
json.dump(D,open('data/dev.json','w')); json.dump(S,open('data/sealed.json','w')); print('families',len(F),'dev',len(D),'sealed',len(S))
