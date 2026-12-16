"""Separately written interpreter for V12 list programs (compiles to closures; shares no code with judge.py)."""
import functools, operator
LO, HI = -30000, 30000
def c(v): return LO if v < LO else HI if v > HI else v
def get(l, k): return l[k - 1] if 0 < k <= len(l) else 0
def mul(l):
    m = 1
    for v in l: m = c(m * v)
    return m
def tokens(s): return s.replace('(', ' ( ').replace(')', ' ) ').split()
def read(t):
    st = [[]]
    for x in t:
        if x == '(': st.append([])
        elif x == ')': y = st.pop(); st[-1].append(tuple(y))
        else: st[-1].append(x)
    assert len(st) == 1 and len(st[0]) == 1; return st[0][0]
def trunc(a, b):
    if b == 0: return 0
    q = abs(a) // abs(b); return q if (a >= 0) == (b >= 0) else -q
# scalar expressions: f(s, i, j), s = list being walked, i = whole input, j = 1-based position
inside = lambda f: lambda s, i, j: f(s, i, j) if j <= len(s) else 0
A = {'x': lambda s, i, j: get(s, j), 'j': lambda s, i, j: j, 'n': lambda s, i, j: len(s), 'fst': lambda s, i, j: get(s, 1), 'snd': lambda s, i, j: get(s, 2), 'lst': lambda s, i, j: get(s, len(s)),
     'a1': lambda s, i, j: get(i, 1), 'a2': lambda s, i, j: get(i, 2), 'az': lambda s, i, j: get(i, len(i)), 'an': lambda s, i, j: len(i), 'opp': inside(lambda s, i, j: get(s, len(s) + 1 - j)),
     'cin': inside(lambda s, i, j: sum(v == get(s, j) for v in i)), 'ones': lambda s, i, j: abs(get(s, j)) % 10, 'tens': lambda s, i, j: abs(get(s, j)) % 100 // 10,
     'dsum': lambda s, i, j: sum(int(d) for d in str(abs(get(s, j)))), 'dprod': lambda s, i, j: functools.reduce(operator.mul, (int(d) for d in str(abs(get(s, j))))),
     'mx': lambda s, i, j: max(s) if s else 0, 'mn': lambda s, i, j: min(s) if s else 0, 'sum': lambda s, i, j: sum(s), 'uq': lambda s, i, j: len({*s}), 'prv': lambda s, i, j: get(s, j - 1), 'nxt': lambda s, i, j: get(s, j + 1),
     'cnt': inside(lambda s, i, j: sum(v == get(s, j) for v in s)), 'sofar': inside(lambda s, i, j: sum(v == get(s, j) for v in s[:j])), 'cmax': lambda s, i, j: max(s[:j]) if s[:j] else 0, 'cmin': lambda s, i, j: min(s[:j]) if s[:j] else 0,
     'csum': lambda s, i, j: sum(s[:j]), 'cprod': lambda s, i, j: mul(s[:j]), 'rank': inside(lambda s, i, j: len([v for v in s if v < get(s, j)])), 'pmax': lambda s, i, j: max(s[:max(j - 1, 0)]) if s[:max(j - 1, 0)] else LO}
D = {'+': operator.add, '-': operator.sub, '*': operator.mul, '/': trunc, '%': lambda a, b: 0 if b == 0 else a - b * (a // b), 'max': max, 'min': min, 'absd': lambda a, b: abs(a - b),
     '=': lambda a, b: int(a == b), '<': lambda a, b: int(a < b), 'and': lambda a, b: int(a != 0 and b != 0), 'or': lambda a, b: int(a != 0 or b != 0)}
def num(e):
    if isinstance(e, str):
        if e in A: g = A[e]; return lambda s, i, j: c(g(s, i, j))
        k = int(e); return lambda s, i, j: k
    o, r = e[0], [num(q) for q in e[1:]]
    if o == 'if': return lambda s, i, j: r[1](s, i, j) if r[0](s, i, j) else r[2](s, i, j)
    if o == 'not': return lambda s, i, j: 0 if r[0](s, i, j) else 1
    if o == 'nth': return lambda s, i, j: get(s, r[0](s, i, j))
    g = D[o]; return lambda s, i, j: c(g(r[0](s, i, j), r[1](s, i, j)))
def runs(s):
    o, last = [], object()
    for v in s:
        if v == last: o[-1] += 1
        else: o.append(1)
        last = v
    return o
def uniq(s):
    o = []
    for v in s:
        if v not in o: o.append(v)
    return o
Z = {'tail': lambda s: s[1:], 'init': lambda s: s[:-1], 'rev': lambda s: list(reversed(s)), 'sort': sorted, 'uniq': uniq, 'dedup': lambda s: [v for k, v in enumerate(s) if k == 0 or s[k - 1] != v], 'runs': runs,
     'digits': lambda s: [int(d) for v in s for d in str(abs(v))], 'dup': lambda s: s + s, 'mirror': lambda s: s + list(reversed(s)), 'sum': lambda s: [c(sum(s))], 'prod': lambda s: [mul(s)], 'len': lambda s: [len(s)],
     'head': lambda s: [c(v) for v in s[:1]], 'last': lambda s: [c(v) for v in s[-1:]], 'maxl': lambda s: [c(max(s)) if s else 0], 'minl': lambda s: [c(min(s)) if s else 0]}
def first(p): return next((k for k, v in enumerate(p) if v), None)
def final(p): return next((k for k in range(len(p) - 1, -1, -1) if p[k]), None)
def prog(e):
    if e == 'in': return lambda i: list(i)
    o = e[0]
    if o == 'list': r = [num(q) for q in e[1:]]; return lambda i: [f(i, i, 0) for f in r]
    if o == 'cat': r = [prog(q) for q in e[1:]]; return lambda i: [v for f in r for v in f(i)]
    if o == 'app': f, g = prog(e[1]), prog(e[2]); return lambda i: f(g(i))
    if o == 'ifl': t, f, g = num(e[1]), prog(e[2]), prog(e[3]); return lambda i: f(i) if t(i, i, 0) else g(i)
    a = prog(e[1])
    if o in Z: z = Z[o]; return lambda i: z(a(i))
    if o == 'build':
        m, f = num(e[2]), num(e[3])
        def build(i): s = a(i); return [f(s, i, j) for j in range(1, 1 + max(0, min(400, m(i, i, 0))))]
        return build
    fs = [num(q) for q in e[2:]]
    def walk(i):
        s = a(i); w = [[f(s, i, j + 1) for j in range(len(s))] for f in fs]; p = w[0]
        if o == 'map': return p
        if o == 'filter': return [s[k] for k in range(len(s)) if p[k]]
        if o in ('sortby', 'sortdesc'): return [v for _, _, v in sorted((q if o == 'sortby' else -q, k, v) for k, (q, v) in enumerate(zip(p, s)))]
        k = first(p)
        if o == 'before': return s if k is None else s[:k]
        if o == 'from': return [] if k is None else s[k:]
        if o == 'after': return [] if k is None else s[k + 1:]
        if o == 'afterlast': k = final(p); return s if k is None else s[k + 1:]
        q = w[1]
        if o == 'pairs': return [v for z in zip(p, q) for v in z]
        if o == 'repeat': return [v for v, m in zip(p, q) for _ in range(max(0, min(m, 400)))]
        if o == 'ranges': return [v for l, h in zip(p, q) for v in range(l, min(h, l + 400) + 1)]
        if o == 'mapif': return [v for t, v in zip(p, q) if t]
        raise KeyError(o)
    return walk
def load(text): return prog(read(tokens(text)))
