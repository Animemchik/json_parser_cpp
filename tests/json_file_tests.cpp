#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "json.hpp"

namespace {

bool check(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
    }
    return condition;
}

bool has_expected_file_values(const json::JsonValue &value)
{
    const auto *object = value.get_object();
    if (object == nullptr) {
        return false;
    }

    const auto name = object->find("name");
    const auto count = object->find("count");
    const auto rocket = object->find("rocket");
    const auto items = object->find("items");
    if (name == object->end() || count == object->end() ||
        rocket == object->end() || items == object->end()) {
        return false;
    }

    const auto *name_value = name->second.get_string();
    const auto *count_value = count->second.get_integer();
    const auto *rocket_value = rocket->second.get_string();
    const auto *item_values = items->second.get_array();
    return name_value != nullptr && *name_value == "from-file" &&
           count_value != nullptr && *count_value == 3 &&
           rocket_value != nullptr && *rocket_value == "\xF0\x9F\x9A\x80" &&
           item_values != nullptr && item_values->size() == 2 &&
           (*item_values)[0].is(json::JsonValue::Type::Null) &&
           (*item_values)[1].get_float() != nullptr &&
           *(*item_values)[1].get_float() == 2.5;
}

} // namespace

int main()
{
    const auto unique_part =
        std::chrono::steady_clock::now().time_since_epoch().count();
    const auto path = std::filesystem::temp_directory_path() /
                      ("json_file_test_" + std::to_string(unique_part) + ".json");
    struct RemoveTemporaryFile {
        std::filesystem::path path;
        ~RemoveTemporaryFile()
        {
            std::error_code error;
            std::filesystem::remove(path, error);
        }
    } cleanup{path};

    const std::string valid_json =
        R"({"name":"from-file","count":3,"rocket":"\uD83D\uDE80","items":[null,2.5]})";
    {
        std::ofstream output(path, std::ios::binary);
        if (!check(static_cast<bool>(output), "create temporary JSON file")) {
            return 1;
        }
        output << valid_json;
        if (!check(static_cast<bool>(output), "write temporary JSON file")) {
            return 1;
        }
    }

    bool passed = true;
    passed &= check(has_expected_file_values(json::parse_json_file(path.string())),
                    "parse_json_file reads and decodes JSON");

    {
        std::ifstream input(path, std::ios::binary);
        passed &= check(static_cast<bool>(input), "open JSON file stream");
        if (input) {
            passed &= check(has_expected_file_values(json::parse_json(input)),
                            "parse_json reads from an ifstream");
        }
    }

    {
        std::ofstream output(path, std::ios::binary | std::ios::trunc);
        output << R"({"invalid": })";
    }
    bool invalid_json_rejected = false;
    try {
        (void)json::parse_json_file(path.string());
    } catch (const json::JsonParseError &error) {
        invalid_json_rejected = error.offset() > 0;
    }
    passed &= check(invalid_json_rejected,
                    "invalid file contents report a parse error offset");

    std::error_code remove_error;
    std::filesystem::remove(path, remove_error);
    bool missing_file_rejected = false;
    try {
        (void)json::parse_json_file(path.string());
    } catch (const std::runtime_error &) {
        missing_file_rejected = true;
    }
    passed &= check(missing_file_rejected,
                    "missing file reports an error");

    if (passed) {
        std::cout << "All JSON file tests passed\n";
        return 0;
    }
    return 1;
}
