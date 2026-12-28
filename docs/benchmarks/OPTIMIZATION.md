# Allocation-reuse optimization (issue #21)

Same-size replacements no longer allocate a new String; growing replacements
reserve required capacity fallibly before mutation. Peak capacities are retained
until removal/drop or store clear. Logical payload budgets still count live
lengths, not reservations. See [allocation architecture](../ALLOC.md).

Repeat the before/after comparison with the same compiler, host and workload:
```bash
bash scripts/benchmark-alloc-revisions.sh 220eaee <optimized-commit> comparison-runs
python3 scripts/plot-alloc-optimization.py comparison-runs --subtitle "Your physical CPU"
```

The script independently builds the exact revisions (no working tree changes),
then alternates execution order over three rounds. Each benchmark process
measures seven batches of 100,000 update/get pairs; the aggregate takes the
median of three per-process medians. Inputs are unchanged: 64-slot maximum,
16/128-byte values and 1/8/16/32/64 resident entries; the fixed-capacity
reference is illustrative, not the prior production API. No performance
threshold on shared CI runners. The same-size workload measures steady-state
capacity reuse, not growth/shrink churn or allocator fragmentation.
Physical results will be published after the measured run.
