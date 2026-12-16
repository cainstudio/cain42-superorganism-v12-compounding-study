"""Repeats one lineage of the V12 study from scratch and compares it with the published one.

    python3 replicate.py 0              # lineage 0 to 9
    python3 replicate.py 0 --out DIR    # keep the new results in DIR

Needs Linux, Python 3.9 or later (no packages), gcc and a processor with AVX2. The engine is rebuilt from v12.c, not taken from us.
Every number is decided by step counts, not time, so all marks and programs should match exactly.
"""
import argparse,json,os,shutil,subprocess,sys,tempfile
R=os.path.dirname(os.path.abspath(__file__)); a=argparse.ArgumentParser(); a.add_argument('lineage',type=int,choices=range(10)); a.add_argument('--out'); a=a.parse_args()
d=a.out or tempfile.mkdtemp(prefix='v12-replication-'); w=os.path.join(d,'study'); os.makedirs(w+'/runs')
for f in os.listdir(R):
    if f.endswith('.py') or f in('v12.c','CONFIG.json'): shutil.copy(os.path.join(R,f),w)
shutil.copytree(os.path.join(R,'data'),w+'/data')
subprocess.run(['gcc','-O3','-mavx2','-w','-o',w+'/v12',w+'/v12.c'],check=True)
print('engine rebuilt; running lineage',a.lineage,'in',w,flush=True); subprocess.run([sys.executable,'-B',w+'/run.py',str(a.lineage)],check=True)
new=json.load(open(f'{w}/runs/L{a.lineage}.json')); p=f'{R}/runs/L{a.lineage}.json'
for k,v in new['marks'].items(): print(f'{k:30s} solved {v.count(1):4d}  wrong {v.count(-1):4d}  of {len(v)}')
if not os.path.exists(p): print('No published result for this lineage yet. Yours is in',w+'/runs'); sys.exit(0)
old=json.load(open(p)); same=lambda k:new[k]==old[k]
for k in ('tests','marks','answers','library'): print('MATCH' if same(k) else 'DIFFERENT',k)
sys.exit(0 if all(map(same,('tests','marks','answers','library'))) else 1)
