# NEUROGRID

NEUROGRID is a deterministic traffic-routing and signal-control research engine. The native C++20
library is the reference implementation; the CLI and optional pybind11 package call the same core.
This repository is a verified first slice, not yet the complete platform described in the roadmap.

## Current implementation

- Directed road networks, deterministic Dijkstra and A* route planning, emergency delay weights,
  and FIFO time-dependent earliest-arrival routing.
- Fixed-time and Max-Pressure phase selection at a small four-way intersection.
- Schedule construction plus an independent validator for movement conflicts, legal phase changes,
  green bounds, yellow/all-red/pedestrian clearance, downstream storage, emergency priority, and
  certificate lifetime.
- Seeded headless simulation, CLI route/simulation/benchmark commands, and CSV/JSON exports.
- Optional Python bindings via pybind11.
- Static browser page that replays a preserved native decision trace with play/pause, scrubbing,
  phase lights, and a benchmark chart.

Not implemented yet: actuated and spillback-aware controllers as distinct policies, PACE-MPC,
rolling-horizon emergency corridors, independent full-trace validation, live C++/WebAssembly browser
simulation, and a completed cross-platform CI run. See [RESEARCH_GAP.md](RESEARCH_GAP.md).

The browser replay controls below are served from the static site in `web/` and read a saved native
simulation trace. They replay phase and clearance decisions; they do not run the C++ engine in WASM.

![Four-way NEUROGRID signal with the native phase trace and clearance periods.](benchmarks/demo.svg)

## Architecture

```mermaid
flowchart LR
  H[Public C++ headers] --> N[Network model]
  H --> R[Dijkstra / A* / FIFO time-dependent routing]
  H --> S[Fixed-time / Max-Pressure]
  S --> P[Schedule builder]
  P --> V[Independent schedule validator]
  S --> SIM[Seeded simulation]
  N --> CLI[Headless neurogrid CLI]
  R --> CLI
  SIM --> CLI
  V --> CLI
  H --> PY[Optional pybind11 module]
  CLI --> BENCH[Raw CSV / JSON benchmark records]
```

## Build and run

Requires CMake 3.20+ and a C++20 compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
build/neurogrid route --algorithm astar --start 0 --goal 8 --json
build/neurogrid network generate --rows 3 --columns 3 --seed 42 --output benchmarks/grid.json
build/neurogrid simulate --controller max-pressure --ticks 1000 --seed 42
build/neurogrid benchmark --controller all --scenario morning-peak --seeds 30 --output benchmarks/baseline
```

On Windows, use `build\\neurogrid.exe` and the same CMake/CTest commands. Full platform-specific
steps are in [INSTALLATION_WINDOWS.md](INSTALLATION_WINDOWS.md) and
[INSTALLATION_LINUX.md](INSTALLATION_LINUX.md).

## Python

```python
import neurogrid as ng

network = ng.create_grid(rows=3, columns=3, seed=42)
route = ng.plan_route(network, 0, 8, ng.RouteAlgorithm.ASTAR)
simulation = ng.Simulation(ng.MaxPressureController())
result = simulation.run(steps=1000, seed=42)
print(route.nodes, result.summary())
```

Pass `scenario=ng.Scenario.MORNING_PEAK` to `run` for the deterministic directional demand profile.

Install from this project with `python -m pip install .`. The current Python simulation wraps the
four-way intersection model; grid generation and route planning use the supplied network.

## Benchmarks and results

The benchmark command runs without a dashboard and preserves one record per controller/seed. It
stores configuration, software/schema versions, throughput counters, elapsed microseconds, an
explicitly approximate in-process memory estimate, and failed-run status. The checked-in
[baseline CSV](benchmarks/baseline.csv), [JSON](benchmarks/baseline.json), [chart](benchmarks/baseline.svg),
and [generated comparison](benchmarks/baseline.summary.md) come from a Release MinGW GCC 16.1 run
on Windows, 30 seeds, and 1,000 ticks per seed:

| Controller | Passed | Mean served | Mean cumulative queue delay (vehicle ticks) | Median runtime |
|---|---:|---:|---:|---:|
| Fixed-time | 30/30 | 798.73 | 37,545.63 | 372.0 µs |
| Max-Pressure | 30/30 | 798.70 | 6,607.73 | 395.5 µs |

These values describe only the synthetic four-way model and this machine. `scripts/plot_bench.py`
regenerates the SVG and table from the raw CSV. Max-Pressure lowered cumulative queue delay in this
configuration while serving a similar number of vehicles; this small synthetic run is not evidence
of a general policy advantage.

## Tests

The native test executable compares route costs, checks deterministic ties and seed replay, tests
FIFO rejection, and mutates schedules to exercise the independent safety validator. Python tests
cover the built extension when installed. See [TESTING.md](TESTING.md).

## Limitations

This is a discrete toy model: one signalized intersection, integer ticks, synthetic arrivals, and
no calibrated vehicle dynamics, real map ingestion, lane-changing, or field safety certification.
The validator covers the schedule schema implemented here; it does not prove real-world traffic
safety. Details are in [LIMITATIONS.md](LIMITATIONS.md).
