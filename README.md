# CAIN-42 V12: do self-improvements compound?

AGI: NOT ESTABLISHED · RSI: EXPERIMENTAL · LEVEL E: NOT ESTABLISHED · Independent external scientific replications: 0

**Status: the plan and code are frozen and the study is running. There are no results yet.** Whatever comes out will be published here.

V12 turns its own solved programs into new list functions, learns which ones suit which task, and uses each improved version to teach the next. The study asks whether that recursion beats improving just once, at equal compute, on tasks written outside this project.

- [PLAN.md](PLAN.md): the planned tests, pass marks and predictions
- [FROZEN.sha256](FROZEN.sha256) and [FROZEN_AT](FROZEN_AT): frozen files and time; `FROZEN.sha256.tsr` is an outside timestamp (Sectigo)
- `development/`: the earlier mechanisms and pilots, including those that failed

## Repeat it yourself
```
python3 replicate.py 0     # any lineage, 0 to 9
```
It rebuilds the engine from source, reruns that lineage and, once our results are published, compares every answer with ours. It needs Linux, Python 3, gcc and an AVX2 processor. It was added after the freeze and changes no frozen file.

Task licences: [NOTICE](NOTICE). Earlier: [V11](https://github.com/cainstudio/cain42-superorganism-v11-unseen-test).
