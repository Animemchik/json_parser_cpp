# JSON in C++

A C++17 JSON value library with parsing from strings and streams, serialization
to strings and streams, and configurable output formatting.

## Build

Requires CMake 3.16 or later and a C++17 compiler such as GCC, Clang, or MinGW.

```powershell
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Create and write JSON

Build values with `JsonValue`, `JsonValue::Array`, and `JsonValue::Object`.
`write_json` writes directly to a stream; `to_json` returns a `std::string`.

```cpp
#include <fstream>
#include <iostream>
#include <utility>

#include "json.hpp"

int main()
{
    json::JsonValue::Array languages{"C++", "JSON"};

    json::JsonValue::Object user;
    user.emplace("name", "Ada");
    user.emplace("active", true);
    user.emplace("languages", std::move(languages));

    json::JsonValue document(std::move(user));

    json::FormatOptions options;
    options.indent_style = json::IndentStyle::Spaces;
    options.indent_width = 4;

    std::ofstream file("user.json", std::ios::binary);
    if (!file) {
        return 1;
    }

    json::write_json(file, document, options);
    if (!file) {
        return 1;
    }

    std::cout << json::to_json(document, options) << '\n';
}
```

Set `options.indent_style` to `json::IndentStyle::Tabs` to indent with tabs.
Set `options.newlines` to `false` for compact JSON.

## Read JSON

Parse a string with `parse_json`, or pass an input stream such as `std::ifstream`.
`parse_json_file` is a convenience function that opens a file by path.
Type-specific getters return null pointers if the value has a different type.

```cpp
#include <fstream>
#include <iostream>
#include <string>

#include "json.hpp"

int main()
{
    try {
        json::JsonValue document =
            json::parse_json(R"({"name":"Ada","active":true})");

        const auto *object = document.get_object();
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
        std::cout << "Hello, " << *name << '\n';

        json::JsonValue from_file = json::parse_json_file("user.json");
        (void)from_file;

        std::ifstream stream("user.json", std::ios::binary);
        if (!stream) {
            return 1;
        }
        json::JsonValue from_stream = json::parse_json(stream);
        (void)from_stream;
    } catch (const json::JsonParseError &error) {
        std::cerr << "Invalid JSON at byte " << error.offset()
                  << ": " << error.what() << '\n';
        return 1;
    } catch (const std::exception &error) {
        std::cerr << "Could not read JSON: " << error.what() << '\n';
        return 1;
    }
}
```

## Included examples

From the project directory, run:

```powershell
.\build\json_output_example.exe
.\build\json_input_example.exe
```

See [docs/README.md](docs/README.md) for API details and test coverage.
