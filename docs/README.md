# JSON library documentation

This document describes the public C++17 API in `src/json.hpp`.

## Contents

- [Requirements and build](#requirements-and-build)
- [JSON value model](#json-value-model)
- [Creating and inspecting values](#creating-and-inspecting-values)
- [Parsing JSON](#parsing-json)
- [Writing JSON](#writing-json)
- [Errors and behavior](#errors-and-behavior)
- [Tests and examples](#tests-and-examples)

## Requirements and build

Requirements:

- CMake 3.16 or later
- A C++17 compiler (GCC, Clang, or MinGW)

Configure and build from the repository root:

```powershell
cmake -S . -B build
cmake --build build
```

The static library target is named `json`; its public header is `json.hpp`.
Consumers should link the `json` CMake target and include the header:

```cpp
#include "json.hpp"
```

## JSON value model

All public API types are in the `json` namespace. `json::JsonValue` holds one
of these JSON values:

| JSON kind | C++ storage | `JsonValue::Type` |
|---|---|---|
| null | `std::nullptr_t` | `Null` |
| integer | `json::jint` (`std::int64_t`) | `Integer` |
| number | `json::jfloat` (`double`) | `Float` |
| boolean | `json::jbool` (`bool`) | `Boolean` |
| string | `json::jstring` (`std::string`) | `String` |
| array | `JsonValue::Array` (`std::vector<JsonValue>`) | `Array` |
| object | `JsonValue::Object` (`std::unordered_map<jstring, JsonValue>`) | `Object` |

`json::jchar` is an alias for `char`. Strings are stored as UTF-8 byte
sequences. `JsonValue` uses standard C++ value semantics: it owns its data,
copies values independently, and releases memory automatically.

## Creating and inspecting values

Construct a value directly from a scalar, string, array, object, or `nullptr`.
The default constructor creates JSON null.

```cpp
#include <iostream>
#include <utility>

#include "json.hpp"

int main()
{
    json::JsonValue::Array scores{98, 100, 95};

    json::JsonValue::Object person;
    person.emplace("name", "Ada");
    person.emplace("active", true);
    person.emplace("scores", std::move(scores));

    json::JsonValue value(std::move(person));
    if (!value.is(json::JsonValue::Type::Object)) {
        return 1;
    }

    const auto *object = value.get_object();
    if (object == nullptr) {
        return 1;
    }

    const auto name_entry = object->find("name");
    if (name_entry == object->end()) {
        return 1;
    }

    const auto *name = name_entry->second.get_string();
    if (name == nullptr) {
        return 1;
    }
    std::cout << *name << '\n';
}
```

The getters `get_integer()`, `get_float()`, `get_boolean()`, `get_string()`,
`get_array()`, and `get_object()` return pointers to the stored value. They
return `nullptr` when the `JsonValue` contains a different type. Each getter
has a `const` overload, which returns a pointer to read-only data when called
on a const value. Returned pointers are only valid while the owning value
remains alive and is not modified in a way that invalidates its storage.

`is()` accepts a single type or a bitwise combination of types:

```cpp
if (value.is(json::JsonValue::Type::Integer |
             json::JsonValue::Type::Float)) {
    // The value is numeric.
}
```

## Parsing JSON

The parser accepts a string view, an input stream, or a file path:

```cpp
#include <fstream>
#include <string_view>

#include "json.hpp"

json::JsonValue from_text =
    json::parse_json(std::string_view(R"({"ok":true})"));

std::ifstream input("data.json", std::ios::binary);
json::JsonValue from_stream = json::parse_json(input);

json::JsonValue from_file = json::parse_json_file("data.json");
```

`parse_json(std::istream&)` reads the stream contents before parsing; it is
convenient for files and string streams, but is not an incremental/constant
memory streaming parser. Check that a file stream opened successfully before
passing it to the parser.

The parser validates JSON structure, number syntax, escape sequences, UTF-8
strings, and Unicode surrogate pairs. A valid JSON integer that does not fit
in `jint` is represented as a `double` if it is within the supported floating
point range. Fractions and exponent notation are stored as `double`.

## Writing JSON

`write_json()` serializes directly to any output stream. `to_json()` returns
the serialized text as a `std::string`.

```cpp
#include <fstream>
#include <iostream>

#include "json.hpp"

void save(const json::JsonValue &value)
{
    json::FormatOptions options;
    options.indent_style = json::IndentStyle::Spaces;
    options.indent_width = 4;
    options.newlines = true;

    std::ofstream output("data.json", std::ios::binary);
    if (!output) {
        throw std::runtime_error("Could not open data.json");
    }
    json::write_json(output, value, options);
    if (!output) {
        throw std::runtime_error("Could not write data.json");
    }

    std::cout << json::to_json(value, options) << '\n';
}
```

`FormatOptions` fields:

| Field | Default | Meaning |
|---|---|---|
| `indent_style` | `IndentStyle::Spaces` | Use spaces or tabs for indentation |
| `indent_width` | `2` | Number of chosen indentation characters per nesting level |
| `newlines` | `true` | Add line breaks and indentation around non-empty arrays and objects |

Set `newlines` to `false` for compact output. In compact mode no optional
whitespace is emitted. The serializer does not append a final newline.

## Errors and behavior

- Invalid JSON throws `json::JsonParseError`, derived from
  `std::runtime_error`. `error.offset()` returns a zero-based byte offset into
  the input.
- File-open and input-stream failures throw `std::runtime_error`.
- Serializing a non-finite floating-point value (`NaN` or infinity) throws
  `std::invalid_argument`, because JSON has no representation for it.
- Duplicate object keys are accepted; the last value replaces earlier values.
- Objects use `std::unordered_map`, so key iteration and serialized key order
  are unspecified.
- Parsed strings are checked for valid UTF-8. Strings constructed by callers
  should also contain valid UTF-8; the serializer writes their UTF-8 bytes.
- The parser currently has no configurable input-size or nesting-depth limits.

## Tests and examples

Build and run all tests:

```powershell
cmake --build build
ctest --test-dir build --output-on-failure
```

`json_core_tests` covers value construction/getters, parsing valid and invalid
inputs, Unicode, numeric boundaries, serialization, formatting, and
round-tripping. `json_file_tests` covers file-path parsing, `ifstream` parsing,
malformed file contents, and missing files.

Runnable examples, launched from the repository root after building:

```powershell
.\build\json_output_example.exe
.\build\json_input_example.exe
```
