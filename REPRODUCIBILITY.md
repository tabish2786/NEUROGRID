# Reproducibility

Every simulation and benchmark takes an explicit 64-bit seed and a named demand scenario. The C++ simulation uses the
xorshift64* state transition in `simulation.cpp` and reduces the upper 32 output bits modulo the
arrival bound; it does not use `std::uniform_int_distribution`. Graph objects and tie-breaks use
ordered IDs. The regression suite pins a short phase-decision sequence.

For a benchmark, retain the command line, seed range, scenario name, tick count, software/schema
version, raw CSV, raw JSON, and generated chart. Timing and memory estimates are machine-specific.
Current route and signal decisions use integer costs and deterministic ordering. A* computes its
coordinate lower bound with integer ratios. Cross-platform identity remains a CI goal until verified
on the declared matrix. Any future floating-point optimizer or AI inference path needs a separate
numerical reproducibility statement.
