# Benchmarks

Run the headless benchmark with:

```sh
neurogrid benchmark --controller all --scenario morning-peak --seeds 30 --ticks 1000 --output benchmarks/baseline
python scripts/plot_bench.py benchmarks/baseline.csv --output benchmarks/baseline.svg
neurogrid demo --scenario morning-peak --controller max-pressure --ticks 100 --seed 42 --output benchmarks/demo.json
python scripts/render_demo.py benchmarks/demo.json --output benchmarks/demo.svg
```

CSV and JSON preserve every controller/seed run and its status. Elapsed time is wall-clock
microseconds measured around `simulate`. The `estimated_bytes` field estimates result-owned
containers only; it is not process peak RSS. Use a Release build for timing. Seed range and tick
count are recorded in JSON. A failed run is retained as a row instead of being silently dropped.

The first raw baseline is checked in as `benchmarks/baseline.csv` and
`benchmarks/baseline.json`; its regenerated SVG and summary are adjacent. It was measured in a
Release MinGW GCC 16.1 build on Windows with the `morning-peak` scenario, 30 seeds, and 1,000
ticks per seed. This is a local baseline only. Benchmarking is limited to the synthetic
single-intersection model and is not
representative of a city network.
