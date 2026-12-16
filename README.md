# CAIN-42 V12: do self-improvements compound?

AGI: NOT ESTABLISHED · RSI: EXPERIMENTAL · LEVEL E: NOT ESTABLISHED

## Result, 16 December 2026: recursion helps, then levels off
Teaching each new version with the newest one solved **1.06 more tasks per 100** than improving only once. Continuing past generation 3 added **nothing measurable**. All three planned verdicts use 10 lineages and 15,000 sealed tasks, each tested once.

| Planned test | Gain in points [95% interval] | Lineages won | Corrected p | Verdict |
|---|---|---|---|---|
| P1: recursion beats improving once | +1.06 [+0.76, +1.36] | 10 of 10 | 0.006 | **Supported**, just over the 1.0 bar |
| P2: gains still compound after generation 3 | +0.07 [-0.17, +0.31] | 6 of 10 | 0.58 | **Not supported** |
| P3: recursion beats a teacher that never improves | +3.16 [+2.44, +3.88] | 10 of 10 | 0.006 | **Supported** |

The recursive version used no more practice steps than any control (0.92, 0.98 and 0.60 times theirs).

Read these limits with the headline:
1. **Spending the compute directly solved more.** The starting engine, given the recursive version's whole practice compute on top of its test budget, solved 43.3% against 41.8% (it won all 10 lineages). It also gave about twice as many wrong answers (18.0% against 9.3%). So over this many tasks, learning did not repay its cost in tasks solved.
2. **A handwritten library did better:** 43.6% against 41.8% on the sealed tasks, and 48.8% against 47.1% on the BIG-bench tasks.
3. **The gain did not carry over clearly.** On 250 BIG-bench list tasks, the recursive version beat the starting engine (+1.1) and improving once (+0.8), but lost to the version taught by a never-improving teacher (-0.8).
4. **Scores rose every generation, but that alone is not compounding.** STOP3, whose teacher was frozen at generation 3, rose as well and ended level (41.7% against 41.8%). The later gains came from more practice, not from better teachers.
5. **Much of this is recall of learned functions.** In 57% of the sealed tasks it solved, a single function from its library was already a full answer.
6. **The learning method never changed.** An AI agent (Claude) designed it. Only the library, its prices and the guide improved.

## Scores
Averages over 10 lineages. Budget: 10,000 steps per test task, except the last row.

| Version | Solved | Wrong | BIG-bench solved |
|---|---:|---:|---:|
| REC: recursive, 8 generations | 41.75% | 9.30% | 47.12% |
| STOP3: teacher frozen after generation 3 | 41.69% | 9.27% | 47.00% |
| ONCE: teacher improved once | 40.69% | 9.13% | 46.32% |
| NEVER: teacher never improves | 38.59% | 9.24% | 47.92% |
| HAND: handwritten library | 43.57% | 9.89% | 48.84% |
| REC, guide given to the wrong tasks | 31.13% | 10.17% | |
| REC without its guide | 35.83% | 8.16% | |
| Starting engine | 29.91% | 10.28% | 46.00% |
| Starting engine plus REC's practice compute | 43.25% | 17.99% | |

REC by generation: 35.8, 38.1, 39.7, 40.2, 40.6, 41.0, 41.5, 41.8.

Predictions written before the runs: P1 yes (right), P2 unsure, P3 yes (right).

## What was tested
V12 turns its own solved programs into new list functions, learns which ones suit which task, and uses each improved version to teach the next. The study asks whether that recursion beats improving just once, at equal compute, on tasks written outside this project.

- [RESULTS.json](RESULTS.json), [go.log](go.log), `runs/`: every answer, mark and learned library from all 10 lineages
- `internal_rescore/`: all 124,470 answers rerun with a separately written interpreter, and the statistics recomputed, before the study's own analysis was opened. 0 mismatches. This was done by a second Claude session in the same project, so it is an internal check.
- [PLAN.md](PLAN.md): the planned tests, pass marks and predictions
- [FROZEN.sha256](FROZEN.sha256) and [FROZEN_AT](FROZEN_AT): frozen files and time; `FROZEN.sha256.tsr` is an outside timestamp (Sectigo)
- `development/`: the earlier mechanisms and pilots, including those that failed

## Check or repeat it yourself
```
python3 -I -B verify.py                      # frozen files, every mark, planned tests
python3 -B internal_rescore/rescore.py       # the second implementation
sha256sum -c RESULTS.sha256                  # result files
```
To rerun the study itself:
```
python3 replicate.py 0     # any lineage, 0 to 9
```
It rebuilds the engine from source, reruns that lineage and compares every answer with ours. It needs Linux, Python 3, gcc and an AVX2 processor. It was added after the freeze and changes no frozen file.

Task licences: [NOTICE](NOTICE). Earlier: [V11](https://github.com/cainstudio/cain42-superorganism-v11-unseen-test).

## External verification of CAIN-42
[Amanda](https://github.com/cainstudio/cain-42-external-review-ledger) signed a paid offline review of 100 public repositories (165 checks, 8 December 2026). [Darla Brown](https://zenodo.org/records/25246277) signed a reproduction of the frozen KSR-81R engine (15 December 2026; raw output not public yet). Neither covered this repository, which is an internal study.
