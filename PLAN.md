# COMPOUND-12: do CAIN-42's self-improvements compound?

Written 16 December 2026, before any engine ran on the sealed tasks. Standing status, whatever the result: AGI NOT ESTABLISHED, RSI EXPERIMENTAL, LEVEL E NOT ESTABLISHED, independent external replications 0.

## What the system does
Each generation, the organism solves 900 new practice tasks at 100,000 steps each. It splits its correct programs into reusable list functions (its library), prices them by how often they were used, and trains a guide that re-prices them for each task from the visible examples. That organism then teaches the next generation. After 8 generations it is tested at 10,000 steps per task.

## Tasks
`data/list_tasks2.json` of `ellisk42/ec` (DreamCoder, MIT licence, commit in `data/COMMIT`), written outside this project. `split.py` takes one task from each family (its step names without numbers): 10,525 families for development and practice, 15,768 sealed. Examples 1-7 are visible and 8-10 hidden. A test task is solved only if the program is right on all 10. Practice tasks use all 10 examples to decide which programs to learn from.

## Versions (same practice tasks, same step limit per task, same learning code)
| Version | Who solves the practice tasks |
|---|---|
| REC | the newest organism, every generation |
| STOP3 | the newest organism up to generation 3's organism, which then teaches all later generations |
| ONCE | generation 1's organism teaches all later generations |
| NEVER | the starting engine (V11) teaches every generation |
| HAND | like REC, but the library is fixed to functions written by hand |

Also tested: REC after each generation; REC with its guide rows given to the wrong tasks; REC without its guide; the starting engine; the starting engine given REC's whole practice compute on top of its test budget.

## Planned tests
10 lineages. Each has its own random order and choice of 7,200 practice tasks, and 1,500 sealed test tasks that no other lineage uses. The unit is the lineage. Outcome: percentage of test tasks solved.

| Test | Contrast | Smallest gain that counts |
|---|---|---|
| P1: recursion beats improving once | REC - ONCE | 1.0 point |
| P2: gains still compound after generation 3 | REC - STOP3 | 0.5 point |
| P3: recursion beats a teacher that never improves | REC - NEVER | 1.0 point |

**Supported** only if the Holm-corrected exact sign-flip test gives p < 0.05, the 95% t-interval is above 0, and the gain reaches the bar. If REC used more than 1.05 times a control's practice steps, the verdict is VOID. Processor time per version is reported beside the steps.

**Headline rule.** P1 and P2 supported: "compounds past generation 3". P1 only: "helps, then levels off". Otherwise: "no supported recursive gain".

REC and STOP3 are identical through generation 4, because generation 3's organism teaches generation 4 in both. P2 therefore tests the teachers of generations 5-8 only.

**Predictions:** P1 yes (one development run: REC 1,063, ONCE 1,017, NEVER 970 of 2,500). P2 unsure. P3 yes.

Everything else is secondary, with no verdict. That includes transfer to the 250 BIG-bench list tasks, where a loss is possible: a very small trial run lost there. All results are reported, including wrong answers.

## What a positive result would and would not mean
It would mean that, on this task set, improved versions of the system are better teachers of their successors at equal compute. It would not show general intelligence or open-ended self-improvement. An AI agent (Claude) designed the learning code, the guide and the search, and they do not change between generations. Only the library, its prices and the guide's contents do.

## Limits known in advance
- Practice tasks for all lineages come from one pool of 10,525, so lineages share many of them. The sign-flip test treats lineages as independent, so it describes this pool.
- Practice and test tasks chain the same kinds of steps. Only the combinations are new.
- Development used only the 40% split. Its early mechanisms and failures are in `../development`.
- HAND was written after reading the step names in development tasks, so it has an advantage over a typical hand design.
- Compute is counted in engine steps, not time. Training the guide is not counted.

## Review before the freeze
Another AI session (Claude, same project, not an outside reviewer) read the plan and code. It found that the verdict ignored the compute rule, which was fixed. It also suggested the headline rule, the note on P2 and the processor-time report.

## Rules
Each lineage runs once. An interrupted lineage restarts from scratch, because it is deterministic. No scores are read until all 10 finish. `run.py` stops if less than 15 GB of disk is free, and waits while less than 600 MB of memory is free. No tests, bars or versions change after the freeze.
