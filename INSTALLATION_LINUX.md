# Linux installation

Install CMake 3.20+, a C++20 compiler, and Python 3.9+ if using Python bindings.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/neurogrid --help
python -m pip install .
```

For GCC/Clang sanitizer runs, use a separate Debug build directory and pass
`-DNEUROGRID_SANITIZERS=ON`.
