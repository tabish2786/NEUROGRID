# Windows installation

Install CMake 3.20 or newer, Python 3.9+ for Python packaging, and a C++20 toolchain. MSVC with
Visual Studio 2022 or MinGW GCC are suitable candidates; this repository's local evidence is from
MinGW GCC.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
build\neurogrid.exe --help
python -m pip install .
```

For Visual Studio, omit `-G Ninja`; build with `cmake --build build --config Release` and run
CTest with `-C Release`.
