# Research and implementation gap

## Implemented and locally exercised

- Standalone C++20 core, public header, CMake build, CLI, and native tests.
- Dijkstra, A*, FIFO time-dependent route search.
- Fixed-time and Max-Pressure phase selection.
- Independent validation of the current schedule representation.
- Seeded discrete simulation and raw CSV/JSON benchmark export.
- Optional pybind11 package build definition and API tests.

## Not complete

- Actuated, spillback-aware, green-wave, PACE-MPC, and rolling-horizon emergency corridor methods.
- Full network vehicle simulation, trace replay validator, certificate signatures, and independent
  reference enumerators for schedule optimization.
- A saved-trace browser replay exists, but live C++/WebAssembly browser simulation is not built.
- Route-planning latency sweeps, process peak-memory measurement, Python binding overhead
  benchmarks, and broader scenario coverage.
- Passing Windows MSVC, Linux Clang, and macOS CI evidence; only local MinGW GCC is exercised.
- Research evaluation against external calibrated traffic data and a literature-backed prior-art
  review; the current prior-art document is only an initial engineering comparison.

These gaps prevent a complete release claim. The priority is to close them with tested modules and
traceable measurements rather than expand the file count.
