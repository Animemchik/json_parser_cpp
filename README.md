# JSON in C++

A small C++17 project scaffold for a JSON parser. The value model uses
`std::variant`, `std::vector`, `std::string`, and `std::unordered_map`.

## Build

Requires CMake 3.16 or later and a C++17 compiler such as GCC, Clang, or MinGW.

```powershell
cmake -S . -B build
cmake --build build
.\build\json_parser_example.exe
```

The example currently verifies that the library and executable are wired up.
See [docs/README.md](docs/README.md) for the project layout.
