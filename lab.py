"""Runs the engine on tasks with a library, marks answers with the independent interpreter."""
import json,os,re,subprocess,sys,tempfile,resource
R=os.path.dirname(os.path.abspath(__file__))+'/'; sys.path.insert(0,R)
import judge
def solve(T,lib,budget,stages=4,share=.5,light=40,explore=0,guide=None):
    """visible examples only. returns {id:(program or None, evals)}"""
    with tempfile.NamedTemporaryFile('w',dir=R,suffix='.lib',delete=False) as f: f.write(''.join(f'{k} {c} {e}\n' for k,e,c in lib))
    gp=f.name+'.g'
    if guide is not None: open(gp,'wb').write(guide.tobytes()) # one row of function costs per task
    inp=''.join(f"{t['id']} {len(t['train'])} "+' '.join('| '+' '.join(map(str,a))+' | '+' '.join(map(str,b)) for a,b in t['train'])+'\n' for t in T)
    r=subprocess.run(['nice',R+'v12',str(stages),str(int(budget)),f.name,str(share),str(light),str(explore)]+([gp] if guide is not None else []),input=inp,capture_output=True,text=True); os.unlink(f.name); guide is not None and os.unlink(gp)
    o={}
    for l in r.stdout.splitlines():
        i,c,e,p=l.split('\t'); o[i]=(p if c!='-1' else None,int(e))
    assert r.returncode==0 and not r.stderr,(r.returncode,r.stderr[:300])
    assert r.returncode==0 and len(o)==len(T),(r.returncode,len(o),len(T)); return o
def ok(p,ex):
    try: return all(judge.run(p,a)==b for a,b in ex)
    except Exception: return False
def mark(T,o): return {t['id']:0 if o[t['id']][0] is None else 1 if ok(o[t['id']][0],t['train']+t['hidden']) else -1 for t in T}
