#include <fstream>
#include <iostream>
#include <string_view>

#include "json.hpp"

int main()
{
    try {
        const auto from_string = json::parse_json(
            R"({"source":"string","unicode":"\uD83D\uDE80","values":[7,2.5,true,null]})");
        std::cout << "Parsed from string:\n";
        json::write_json(std::cout, from_string);
        std::cout << "\n\n";

        std::ifstream file("example/sample.json", std::ios::binary);
        if (!file) {
            std::cerr << "Could not open example/sample.json\n";
            return 1;
        }

        const auto from_file_stream = json::parse_json(file);
        std::cout << "Parsed from file stream:\n";
        json::write_json(std::cout, from_file_stream);
        std::cout << '\n';
    } catch (const json::JsonParseError &error) {
        std::cerr << "Invalid JSON at byte " << error.offset() << ": "
                  << error.what() << '\n';
        return 1;
    } catch (const std::exception &error) {
        std::cerr << "Failed to read JSON: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
