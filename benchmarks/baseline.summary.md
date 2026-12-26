# Benchmark comparison

Source: `benchmarks/baseline.csv`

| Controller | Runs | Passed | Failed | Mean served | Mean cumulative queue delay (vehicle ticks) | Median runtime (us) |
|---|---:|---:|---:|---:|---:|---:|
| fixed | 30 | 30 | 0 | 798.73 | 37545.63 | 372.0 |
| max-pressure | 30 | 30 | 0 | 798.70 | 6607.73 | 395.5 |
