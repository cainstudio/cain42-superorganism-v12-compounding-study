"""Offline check: frozen hashes, every mark recomputed from the saved programs, and the planned analysis. Run: python3 -I -B verify.py"""
import glob,hashlib,itertools,json,math,os,sys
R=os.path.dirname(os.path.abspath(__file__))+'/'; sys.path.insert(0,R); import judge
bad=0
def check(n,ok):
    global bad; bad+=not ok; print('PASS' if ok else 'FAIL',n,flush=True)
F=[l.split() for l in open(R+'FROZEN.sha256')]; check(f'{len(F)} frozen files unchanged',all(hashlib.sha256(open(R+p,'rb').read()).hexdigest()==h for h,p in F))
C=json.load(open(R+'CONFIG.json')); S=json.load(open(R+'data/sealed.json')); X=json.load(open(R+'data/transfer.json')); D={t['id']:t for t in S+X}; dev=json.load(open(R+'data/dev.json'))
check('no family is in both the practice and the sealed set',not {t['fam'] for t in dev}&{t['fam'] for t in S})
L=[json.load(open(f)) for f in sorted(glob.glob(R+'runs/L*.json'))]; n=C['tests_per_lineage']; check('10 complete lineages on their planned tasks',len(L)==10 and all(l['tests']==[t['id'] for t in S[l['lineage']*n:(l['lineage']+1)*n]] for l in L))
def mark(p,t):
    if p is None: return 0
    try: return 1 if all(judge.run(p,a)==b for a,b in t['train']+t['hidden']) else -1
    except Exception: return -1
check('every mark recomputes from the saved programs',all(l['marks'][a][i]==mark(p,D[t]) for l in L for a in l['marks'] for i,(t,p) in enumerate(zip(l['transfer'] if a.endswith('_transfer') else l['tests'],l['answers'][a]))))
Z=json.load(open(R+'RESULTS.json')); ok=True; ps=[]
for k,b in (('P1_recursive_beats_improved_once','ONCE_g8'),('P2_still_compounds_after_generation_3','STOP3_g8'),('P3_recursive_beats_never_improved','NEVER_g8')):
    d=[l['marks']['REC_g8'].count(1)-l['marks'][b].count(1) for l in L]; s=sum(d); p=sum(abs(sum(x*y for x,y in zip(d,q)))>=abs(s) for q in itertools.product((1,-1),repeat=10))/1024
    z=Z['primary'][k]; u=100/n; m=s/10; e=2.262157*math.sqrt(sum((x-m)**2 for x in d)/90); ok&=abs(z['diff']-m*u)<1e-6 and abs(z['p']-p)<1e-9 and abs(z['lo']-(m-e)*u)<1e-6 and abs(z['hi']-(m+e)*u)<1e-6; ps.append((p,k))
h=0
for i,(p,k) in enumerate(sorted(ps)): h=max(h,min(1,p*(3-i))); z=Z['primary'][k]; ok&=abs(z['p_holm']-h)<1e-9 and (z['verdict']=='SUPPORTED')==(h<.05 and z['lo']>0 and z['diff']>=z['bar'] and sum(l['info']['REC'][-1]['used'] for l in L)<=1.05*sum(l['info'][{'P1':'ONCE','P2':'STOP3','P3':'NEVER'}[k[:2]]][-1]['used'] for l in L))
check('planned tests recompute',ok); print('ALL PASS' if not bad else f'{bad} FAILED'); sys.exit(bool(bad))
