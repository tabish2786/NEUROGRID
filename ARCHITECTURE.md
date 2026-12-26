# Architecture

## Module boundaries

`include/neurogrid/neurogrid.hpp` is the public API. `network.cpp` owns graph and intersection
invariants, `routing.cpp` implements route searches, `signals.cpp` constructs schedules,
`validator.cpp` independently checks emitted intervals, and `simulation.cpp` implements the portable seeded traffic loop. `main.cpp` is
only CLI parsing, orchestration, and export; it does not own algorithm implementations.

The library has no mandatory runtime dependency. Python is an optional pybind11 consumer. Native
execution remains the reference behavior.

## Deterministic data flow

Nodes, edges, phases, and movements are stored in ordered containers. Edges have a stable sort key;
priority queues use explicit lexicographic tie-breaking. Simulation randomness uses a specified
64-bit xorshift transition rather than a standard-library distribution.

## Trust boundary

Schedule generation selects phases and emits an interval sequence. Validation reads the completed
sequence and public intersection/queue data; it does not call `choose_phase` or trust generator
state. This boundary is intentionally small and is not yet an independent full-trace replay engine.

## Extension points

New route costs belong behind route query APIs. New controllers should implement a phase decision
policy and be tested against the independent validator. Benchmark records must include algorithm,
scenario, seed, configuration, result status, timing, and memory methodology before a result is
reported.
