# Project layout

- `src/` — public header and implementation for the C++ parser library.
- `example/` — executable examples and sample JSON input.
- `CMakeLists.txt` — C++17 build configuration for the `json` library and example.

## Node model

`json::JsonValue` in `src/json.hpp` stores JSON null, signed 64-bit integers,
floating-point numbers, booleans, strings, arrays, and objects in a
`std::variant`. Arrays are `std::vector<json::JsonValue>` and objects are
`std::unordered_map<json::jstring, json::JsonValue>`. The public aliases
`json::jint`, `json::jfloat`, `json::jbool`, `json::jchar`, and `json::jstring`
name the JSON scalar/string types. Standard C++ value semantics handle copying
and lifetime; no manual destroy function is needed.

Construct a value directly from a scalar, string, array, or object. Use
`is()` to check its type (including masks such as
`json::JsonValue::Type::Integer | json::JsonValue::Type::Float`) and `get_integer()`,
`get_string()`, `get_array()`, and related getters to access it safely. Getters
return null pointers when the value has a different type.

`json::write_json(stream, value, options)` serializes directly to any
`std::ostream`, including `std::ofstream` for files and `std::ostringstream`
for strings. `json::to_json(value, options)` is a convenience wrapper that
returns a `std::string`. `FormatOptions` selects spaces or tabs, the number of
indentation characters per level, and whether formatted output uses newlines.
Set `newlines` to `false` for compact JSON.

Build and run the output example with `cmake --build build --target
json_output_example`, then run `.\build\json_output_example.exe`.

Parse JSON with `json::parse_json(std::string_view)` or pass an input stream
such as `std::ifstream` to `json::parse_json(std::istream&)`. The
`json::parse_json_file(path)` helper opens a file by path. Syntax errors throw
`JsonParseError`, which reports the byte offset; duplicate object keys keep
the last value.

Build and run the parsing example with `cmake --build build --target
json_input_example`, then run `.\build\json_input_example.exe` from the
project directory.

Build and run all unit tests with `cmake --build build` followed by
`ctest --test-dir build --output-on-failure`. Coverage includes value types and
getters, valid/invalid parsing, Unicode and number boundaries, serialization
and formatting, stream input, and file input/errors.
