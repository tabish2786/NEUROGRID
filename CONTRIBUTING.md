# Contributing

Keep algorithm code in the C++ core, expose stable public types through
`include/neurogrid/neurogrid.hpp`, and keep CLI parsing separate from decisions. A controller
change should include an independent feasibility test and a deterministic regression case. An
optimization claim needs raw benchmark data and a script that regenerates any published chart.

Before a change, run a warnings-as-errors build and CTest. Python changes should also run the
pybind package test. Document assumptions, complexity, guarantee conditions, and known failure
cases in `ALGORITHMS.md` or `LIMITATIONS.md`. Do not present unmeasured values as results.
