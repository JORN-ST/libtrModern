# Static vs alloc benchmark
Run `cargo run --locked --release --example alloc_compare --features alloc > comparison.csv`
then `python3 scripts/plot-alloc.py comparison.csv comparison.svg`.
See [methodology and caveats](../ALLOC.md#benchmark-and-visualization).
The fixed store is an inline capacity-matched reference workload, not the existing
static model/codec. Both runtime modes share that immutable model and codec.
Physical-host results will be added after the independent native run.
