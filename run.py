"""One lineage. Usage: run.py <lineage>. Writes runs/L<lineage>.json once and never overwrites it."""
import os,random,shutil,sys,time
from arms import *
k=int(sys.argv[1]); out=f'{R}runs/L{k}.json'; assert not os.path.exists(out),'already run'
C=json.load(open(R+'CONFIG.json')); G,N,BT,B=C['generations'],C['practice_per_generation'],C['practice_budget'],C['test_budget']
mem=lambda:next(int(l.split()[1]) for l in open('/proc/meminfo') if l.startswith('MemAvailable'))/1024
if shutil.disk_usage('/').free<15*2**30: sys.exit('STOP low disk')
while mem()<600: print('waiting for memory',flush=True); time.sleep(60)
P=json.load(open(R+'data/dev.json')); random.Random(1000+k).shuffle(P); P=P[:G*N]; Z=json.load(open(R+'data/sealed.json'))[k*C['tests_per_lineage']:(k+1)*C['tests_per_lineage']]
X=json.load(open(R+'data/transfer.json')); F={t['id']:feats(t) for t in P+Z+X}; BA=[P[i*N:(i+1)*N] for i in range(G)]; res={}; info={}; ans={}
def test(name,T,o): m=mark(T,o); res[name]=[m[t['id']] for t in T]; ans[name]=[o[t['id']][0] for t in T]; info.setdefault('evals',{})[name]=sum(v[1] for v in o.values())
H={}
for a in ('REC','STOP3','ONCE','NEVER','HAND'):
    t=time.process_time()+os.times().children_user; H[a]=teach(a,BA,BT,C['library'],F,tk=dict(share=C['practice_share'],explore=C['practice_explore']))
    info[a]=[{q:h[q] for q in ('g','solved','of','ever','used','funcs','new')} for h in H[a]]; info[a+'_cpu']=round(time.process_time()+os.times().children_user-t)
    for h in (H[a] if a=='REC' else H[a][-1:]): test(f"{a}_g{h['g']}",Z,h['org'].solve(Z,B,F))
    test(a+'_transfer',X,H[a][-1]['org'].solve(X,B,F))
    print(k,a,'done',flush=True)
last=H['REC'][-1]['org']; test('REC_shuffled_guide',Z,last.solve(Z,B,F,shuffle=k)); test('REC_no_guide',Z,Org(last.lib).solve(Z,B,F))
test('START',Z,solve(Z,[],B)); test('START_transfer',X,solve(X,[],B))
test('START_plus_practice_compute',Z,solve(Z,[],B+H['REC'][-1]['used']/len(Z)))
json.dump(dict(lineage=k,tests=[t['id'] for t in Z],marks=res,answers=ans,transfer=[t['id'] for t in X],info=info,library={a:H[a][-1]['org'].lib for a in H}),open(out+'.tmp','w')); os.rename(out+'.tmp',out)
