#include <iostream>
#include <utility>

#include "json.hpp"

int main()
{
    json::JsonValue::Array languages;
    languages.emplace_back("C++");
    languages.emplace_back("JSON");

    json::JsonValue::Object user;
    user.emplace("name", "Alex");
    user.emplace("active", true);
    user.emplace("languages", std::move(languages));

    json::JsonValue document(std::move(user));

    json::FormatOptions options;
    options.indent_style = json::IndentStyle::Spaces;
    options.indent_width = 4;

    json::write_json(std::cout, document, options);
    std::cout << '\n';
    return 0;
}
