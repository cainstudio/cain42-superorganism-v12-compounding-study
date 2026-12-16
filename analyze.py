"""The planned analysis. Unit: lineage. Exact sign-flip test over lineages, 95% t-interval, Holm correction."""
import glob,itertools,json,math,os
R=os.path.dirname(os.path.abspath(__file__))+'/'; L=[json.load(open(f)) for f in sorted(glob.glob(R+'runs/L*.json'))]; C=json.load(open(R+'CONFIG.json'))
assert len(L)==C['lineages'] and len({i for l in L for i in l['tests']})==C['lineages']*C['tests_per_lineage'],'incomplete'
rate=lambda l,a:100*sum(v==1 for v in l['marks'][a])/len(l['marks'][a]); bad=lambda l,a:100*sum(v==-1 for v in l['marks'][a])/len(l['marks'][a]); T975=2.262157 # 9 degrees of freedom
def con(a,b):
    d=[rate(l,a)-rate(l,b) for l in L]; n=len(d); m=sum(d)/n; s=math.sqrt(sum((x-m)**2 for x in d)/(n-1)/n); o=abs(sum(d))-1e-9
    return dict(diff=m,lo=m-T975*s,hi=m+T975*s,p=sum(abs(sum(x*y for x,y in zip(d,q)))>=o for q in itertools.product((1,-1),repeat=n))/2**n,wins=sum(x>0 for x in d),per_lineage=[round(x,2) for x in d])
use={a:sum(l['info'][a][-1]['used'] for l in L)/1e6 for a in ('REC','STOP3','ONCE','NEVER','HAND')}
k2={'P1_recursive_beats_improved_once':'ONCE','P2_still_compounds_after_generation_3':'STOP3','P3_recursive_beats_never_improved':'NEVER'}
P={k:dict(con(a,b),bar=m) for k,(a,b,m) in {'P1_recursive_beats_improved_once':('REC_g8','ONCE_g8',1.),'P2_still_compounds_after_generation_3':('REC_g8','STOP3_g8',.5),'P3_recursive_beats_never_improved':('REC_g8','NEVER_g8',1.)}.items()}; h=0
for i,(k,v) in enumerate(sorted(P.items(),key=lambda x:x[1]['p'])): h=max(h,min(1,v['p']*(3-i))); v['p_holm']=h; v['verdict']='VOID: not equal compute' if use['REC']>1.05*use[k2[k]] else 'SUPPORTED' if h<.05 and v['lo']>0 and v['diff']>=v['bar'] else 'NOT SUPPORTED'
S=lambda k:P[k]['verdict']=='SUPPORTED'; p1,p2,_=P
out=dict(primary=P,headline='compounds past generation 3' if S(p1) and S(p2) else 'helps, then levels off' if S(p1) else 'no supported recursive gain',teaching_cpu_s={a:sum(l['info'][a+'_cpu'] for l in L) for a in use},practice_compute_M=use,compute_rule_ok={a:use['REC']<=1.05*use[a] for a in ('STOP3','ONCE','NEVER')},solved_pct={a:sum(rate(l,a) for l in L)/len(L) for a in L[0]['marks']},wrong_pct={a:sum(bad(l,a) for l in L)/len(L) for a in L[0]['marks']},
 secondary={f'{a} - {b}':con(a,b) for a,b in [(f'REC_g{g+1}',f'REC_g{g}') for g in range(1,8)]+[('REC_g8','START'),('REC_g8','START_plus_practice_compute'),('REC_g8','HAND_g8'),('REC_transfer','HAND_transfer'),('REC_g8','REC_shuffled_guide'),('REC_g8','REC_no_guide'),('REC_transfer','START_transfer'),('REC_transfer','ONCE_transfer'),('REC_transfer','NEVER_transfer')]},
 practice={a:{q:[sum(l['info'][a][g][q] for l in L)/len(L) for g in range(8)] for q in ('solved','funcs')} for a in use})
json.dump(out,open(R+'RESULTS.json','w'),indent=1)
for k,v in P.items(): print(k,f"{v['diff']:+.2f} [{v['lo']:+.2f}, {v['hi']:+.2f}] p={v['p']:.4f} Holm={v['p_holm']:.4f} wins {v['wins']}/10 bar {v['bar']} {v['verdict']}")
for k,v in out['secondary'].items(): print('  ',k,f"{v['diff']:+.2f} [{v['lo']:+.2f}, {v['hi']:+.2f}] wins {v['wins']}/10")
print({k:round(v,2) for k,v in out['solved_pct'].items()}); print('HEADLINE:',out['headline']); print('CPU seconds, teaching and testing',out['teaching_cpu_s']); print(out['practice_compute_M'],out['compute_rule_ok']); print(out['practice'])
