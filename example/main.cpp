#include <iostream>
#include <sstream>

#include "json.hpp"

int main()
{
    json::JsonValue::Array items;
    items.emplace_back(42);
    items.emplace_back(3.14);
    items.emplace_back(true);

    json::JsonValue::Object document;
    document.emplace("name", "json");
    document.emplace("items", std::move(items));
    document.emplace("optional", nullptr);

    json::JsonValue root(std::move(document));
    if (!root.is(json::JsonValue::Type::Object | json::JsonValue::Type::Array)) {
        return 1;
    }

    json::FormatOptions compact_options;
    compact_options.newlines = false;
    const std::string compact = json::to_json(root, compact_options);
    if (compact.find('\n') != std::string::npos ||
        compact.find('\t') != std::string::npos) {
        return 1;
    }
    std::ostringstream streamed_output;
    json::write_json(streamed_output, root, compact_options);
    if (streamed_output.str() != compact) {
        return 1;
    }

    json::FormatOptions tab_options;
    tab_options.indent_style = json::IndentStyle::Tabs;
    tab_options.indent_width = 1;
    const std::string formatted = json::to_json(root, tab_options);
    if (formatted.find('\n') == std::string::npos ||
        formatted.find("\t\"") == std::string::npos) {
        return 1;
    }

    const auto *object = root.get_object();
    if (object == nullptr) {
        return 1;
    }

    const auto *name = object->at("name").get_string();
    const auto *values = object->at("items").get_array();
    if (name == nullptr || *name != "json" || values == nullptr ||
        values->size() != 3) {
        return 1;
    }

    const auto *integer = (*values)[0].get_integer();
    if (integer == nullptr || *integer != 42) {
        return 1;
    }

    std::cout << "JSON C++ scaffold: " << *name << '\n';
    return 0;
}
