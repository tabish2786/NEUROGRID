# Testing

## Native

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DNEUROGRID_WARNINGS_AS_ERRORS=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

Tests cover route correctness on a small grid, deterministic route tie-breaking, FIFO checks,
schedule acceptance/rejection, storage and certificate failures, emergency phase ordering, and
seeded simulation replay. Route references are explicit small-instance expectations; a full
brute-force time-dependent reference suite is still a gap.

## Sanitizers

On GCC or Clang, configure with `-DNEUROGRID_SANITIZERS=ON`; run the same build and CTest commands.
MSVC sanitizer support is not claimed here.

## Python

```sh
python -m pip install . pytest
python -m pytest tests/test_python.py
```

## Current evidence

Local Release and Debug builds use MinGW GCC 16.1, CMake 4.3.4, and warnings-as-errors; both CTest
runs pass. The local Windows pybind11 wheel builds and `tests/test_python.py` passes. CI is configured
for additional platforms, but platform support is only established after those workflow jobs pass.
