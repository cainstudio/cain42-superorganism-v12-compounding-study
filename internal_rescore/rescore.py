"""Internal rescore by a second Claude session, computed before the study's own analysis was opened. Reads data/ and runs/ only. Run: python3 -B internal_rescore/rescore.py"""
import json, itertools, os, statistics as st, sys
from lists import load
S = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + '/'
Z = {t['id']: t for f in ('sealed', 'transfer') for t in json.load(open(f'{S}data/{f}.json'))}; L = [json.load(open(f'{S}runs/L{k}.json')) for k in range(10)]
seen = [t for r in L for t in r['tests']]; print('lineages', len(L), 'sealed tests', len(seen), 'distinct', len(set(seen))); memo = {}; FN = {}
def right(i, p):
    if (i, p) not in memo:
        try:
            f = FN.get(p) or FN.setdefault(p, load(p)); t = Z[i]; tr = all(f(a) == b for a, b in t['train']); memo[i, p] = (tr, tr and all(f(a) == b for a, b in t['hidden']))
        except Exception as e: memo[i, p] = (False, repr(e))
    return memo[i, p]
n = bad = unfit = err = 0; R = {}; W = {}
for k, r in enumerate(L):
    for a, ans in r['answers'].items():
        ids = r['transfer'] if a.endswith('_transfer') else r['tests']; ok = wr = 0
        for i, p, m in zip(ids, ans, r['marks'][a], strict=True):
            if p is None: bad += m != 0; continue
            n += 1; tr, h = right(i, p); err += isinstance(h, str); unfit += not tr; mine = 1 if h is True else -1; bad += mine != m; ok += mine == 1; wr += mine == -1
        R[a, k] = 100 * ok / len(ids); W[a, k] = 100 * wr / len(ids)
print(n, 'answers rerun,', len(memo), 'distinct,', bad, 'verdict mismatches,', unfit, 'that do not fit the visible examples,', err, 'errors')
for a in L[0]['answers']: print(f'{a:28s} solved {st.mean(R[a, k] for k in range(10)):6.2f}%  wrong {st.mean(W[a, k] for k in range(10)):5.2f}%')
def con(a, b):
    d = [R[a, k] - R[b, k] for k in range(10)]; m = st.mean(d); h = 2.2622 * st.stdev(d) / 10 ** .5; o = abs(sum(d)); p = sum(abs(sum(s * v for s, v in zip(q, d))) >= o - 1e-9 for q in itertools.product((1, -1), repeat=10)) / 1024
    return m, m - h, m + h, sum(v > 0 for v in d), sum(v < 0 for v in d), p
P = [('P1', 'ONCE', 1.), ('P2', 'STOP3', .5), ('P3', 'NEVER', 1.)]; Q = [con('REC_g8', b + '_g8') for _, b, _ in P]; o = sorted(range(3), key=lambda i: Q[i][5]); mx = 0; hp = {}
for r, i in enumerate(o): mx = max(mx, min(1, Q[i][5] * (3 - r))); hp[i] = mx
u = lambda a: sum(r['info'][a][-1]['used'] for r in L); V = {}
for i, (t, b, bar) in enumerate(P):
    m, lo, hi, w, l, p = Q[i]; q = u('REC') / u(b); V[t] = 'VOID' if q > 1.05 else 'SUPPORTED' if hp[i] < .05 and lo > 0 and m >= bar else 'NOT SUPPORTED'
    print(f"{t} REC - {b}: {m:+.3f} points [{lo:+.3f}, {hi:+.3f}] lineages {w} up {l} down, p {p:.4f} Holm {hp[i]:.4f}, practice steps {q:.3f}x (worst lineage {max(r['info']['REC'][-1]['used'] / r['info'][b][-1]['used'] for r in L):.3f}x) => {V[t]}")
print('headline:', 'compounds past generation 3' if V['P1'] == V['P2'] == 'SUPPORTED' else 'helps, then levels off' if V['P1'] == 'SUPPORTED' else 'no supported recursive gain')
print('secondary')
for a, b in [('REC_g8', 'HAND_g8'), ('REC_g8', 'START'), ('REC_g8', 'START_plus_practice_compute'), ('REC_g8', 'REC_shuffled_guide'), ('REC_g8', 'REC_no_guide'), ('REC_transfer', 'START_transfer'), ('REC_transfer', 'ONCE_transfer'), ('REC_transfer', 'HAND_transfer')] + [(f'REC_g{g+1}', f'REC_g{g}') for g in range(1, 8)]:
    m, lo, hi, w, l, p = con(a, b); print(f'  {a} - {b}: {m:+.2f} [{lo:+.2f}, {hi:+.2f}] {w} up {l} down, p {p:.4f}')
tot = lambda a, e: sum((r['info'][a][-1]['used'] if a else 0) + r['info']['evals'][e] for r in L)
print(f"  total steps, practice and test: REC {tot('REC', 'REC_g8'):.4g}, START with practice compute {tot(None, 'START_plus_practice_compute'):.4g}"); print('  processor seconds', {a: round(st.mean(r['info'][a + '_cpu'] for r in L)) for a in ('REC', 'STOP3', 'ONCE', 'NEVER', 'HAND')})
one = tot_ = 0
for r in L:
    F = [x[1] for x in r['library']['REC'] if x[0] == 'F']
    for i, p in zip(r['tests'], r['answers']['REC_g8']):
        if p and right(i, p)[1] is True: tot_ += 1; one += any(right(i, f)[1] is True for f in F)
print(f"  REC's solved sealed tasks that a single function from its library already solves: {one} of {tot_} ({one/tot_:.1%})")
