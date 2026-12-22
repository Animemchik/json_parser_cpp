#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include "json.hpp"

namespace {

int failures = 0;

void check(bool condition, const char *description)
{
    if (!condition) {
        std::cerr << "FAIL: " << description << '\n';
        ++failures;
    }
}

void test_value_model()
{
    json::JsonValue null_value;
    json::JsonValue integer(42);
    json::JsonValue floating(3.5);
    json::JsonValue boolean(true);
    json::JsonValue string("hello");
    json::JsonValue::Array array{integer, floating};
    json::JsonValue::Object object{{"value", integer}};
    json::JsonValue array_value(std::move(array));
    json::JsonValue object_value(std::move(object));

    check(null_value.is(json::JsonValue::Type::Null), "default value is null");
    check(integer.is(json::JsonValue::Type::Integer |
                     json::JsonValue::Type::Float),
          "type mask matches one of its types");
    check(!integer.is(json::JsonValue::Type::Boolean),
          "type mask rejects unrelated type");
    check(integer.get_integer() != nullptr && *integer.get_integer() == 42,
          "integer getter returns stored value");
    check(floating.get_float() != nullptr && *floating.get_float() == 3.5,
          "float getter returns stored value");
    check(boolean.get_boolean() != nullptr && *boolean.get_boolean(),
          "boolean getter returns stored value");
    check(string.get_string() != nullptr && *string.get_string() == "hello",
          "string getter returns stored value");
    check(array_value.get_array() != nullptr &&
              array_value.get_array()->size() == 2,
          "array getter returns stored values");
    check(object_value.get_object() != nullptr &&
              object_value.get_object()->at("value").get_integer() != nullptr,
          "object getter returns stored values");
    check(integer.get_string() == nullptr,
          "getter for a mismatched type returns null");

    const json::JsonValue const_integer(9);
    check(const_integer.get_integer() != nullptr &&
              *const_integer.get_integer() == 9,
          "const getter reads stored value");

    json::JsonValue original("copy");
    json::JsonValue copied = original;
    *original.get_string() = "changed";
    check(*copied.get_string() == "copy",
          "copying a value produces independent string storage");
}

void test_parser_valid_inputs()
{
    const auto parsed = json::parse_json(
        R"({"integer":-42,"float":1.25e2,"boolean":true,"null":null,"string":"line\n\uD83D\uDE80","array":[0,false,{}]})");
    const auto *object = parsed.get_object();
    check(object != nullptr, "parse nested object");
    if (object == nullptr) {
        return;
    }

    check(*object->at("integer").get_integer() == -42,
          "parse signed integer");
    check(*object->at("float").get_float() == 125.0,
          "parse exponent float");
    check(*object->at("boolean").get_boolean(), "parse true literal");
    check(object->at("null").is(json::JsonValue::Type::Null),
          "parse null literal");
    check(*object->at("string").get_string() ==
              std::string("line\n") + "\xF0\x9F\x9A\x80",
          "decode string escapes and surrogate pair");
    check(object->at("array").get_array() != nullptr &&
              object->at("array").get_array()->size() == 3,
          "parse nested array");

    const auto minimum = json::parse_json("-9223372036854775808");
    const auto maximum = json::parse_json("9223372036854775807");
    check(minimum.get_integer() != nullptr &&
              *minimum.get_integer() == std::numeric_limits<std::int64_t>::min(),
          "parse minimum 64-bit integer");
    check(maximum.get_integer() != nullptr &&
              *maximum.get_integer() == std::numeric_limits<std::int64_t>::max(),
          "parse maximum 64-bit integer");

    const auto overflow = json::parse_json("9223372036854775808");
    check(overflow.get_float() != nullptr,
          "integer outside int64 range is represented as a float");

    const auto duplicate_keys = json::parse_json(R"({"key":1,"key":2})");
    check(*duplicate_keys.get_object()->at("key").get_integer() == 2,
          "last duplicate object key wins");

    std::istringstream stream("[\"stream\", 4]");
    const auto from_stream = json::parse_json(stream);
    check(from_stream.get_array() != nullptr &&
              from_stream.get_array()->size() == 2,
          "parse from generic input stream");
}

void test_parser_invalid_inputs()
{
    const std::vector<std::string> invalid_inputs = {
        "",          "nul",        "True",        "01",
        "-",         "1.",         ".5",          "1e",
        "[1,]",      "{\"a\":}",   "{\"a\" 1}",   "[1 2]",
        "\"unterminated", "\"bad\\xescape\"", "\"bad\ncontrol\"",
        "\"\\uD800\"", "\"\\uDC00\"", "1 2"
    };

    for (const auto &input : invalid_inputs) {
        bool rejected = false;
        try {
            (void)json::parse_json(input);
        } catch (const json::JsonParseError &error) {
            rejected = error.offset() <= input.size() &&
                       std::string(error.what()).find("byte") !=
                           std::string::npos;
        }
        check(rejected, "reject malformed JSON and report byte offset");
    }

    std::string invalid_utf8 = "\"";
    invalid_utf8.push_back(static_cast<char>(0xc0));
    invalid_utf8.push_back('"');
    bool invalid_utf8_rejected = false;
    try {
        (void)json::parse_json(invalid_utf8);
    } catch (const json::JsonParseError &) {
        invalid_utf8_rejected = true;
    }
    check(invalid_utf8_rejected, "reject invalid UTF-8 in a JSON string");
}

void test_serializer()
{
    json::JsonValue::Array values{json::JsonValue(1), json::JsonValue(true),
                                  json::JsonValue(nullptr)};
    json::JsonValue array(std::move(values));

    json::FormatOptions compact_options;
    compact_options.newlines = false;
    check(json::to_json(array, compact_options) == "[1,true,null]",
          "serialize compact JSON");

    json::FormatOptions spaces_options;
    spaces_options.indent_width = 2;
    check(json::to_json(array, spaces_options) == "[\n  1,\n  true,\n  null\n]",
          "serialize with space indentation");

    json::FormatOptions tabs_options;
    tabs_options.indent_style = json::IndentStyle::Tabs;
    tabs_options.indent_width = 1;
    check(json::to_json(array, tabs_options) == "[\n\t1,\n\ttrue,\n\tnull\n]",
          "serialize with tab indentation");

    std::ostringstream stream;
    json::write_json(stream, array, compact_options);
    check(stream.str() == json::to_json(array, compact_options),
          "stream and string serialization agree");

    std::string escaped = "\"\\\b\f\n\r\t";
    escaped.push_back('\x01');
    const json::JsonValue string_value(escaped);
    const std::string escaped_json = json::to_json(string_value);
    check(escaped_json == "\"\\\"\\\\\\b\\f\\n\\r\\t\\u0001\"",
          "escape JSON string characters");
    const auto round_trip = json::parse_json(escaped_json);
    check(*round_trip.get_string() == escaped,
          "round-trip escaped string");

    const auto round_trip_array =
        json::parse_json(json::to_json(array, compact_options));
    check(round_trip_array.get_array() != nullptr &&
              round_trip_array.get_array()->size() == 3 &&
              (*round_trip_array.get_array())[0].get_integer() != nullptr &&
              *(*round_trip_array.get_array())[0].get_integer() == 1,
          "round-trip serialized array");

    bool rejected_nan = false;
    try {
        (void)json::to_json(json::JsonValue(
            std::numeric_limits<double>::quiet_NaN()));
    } catch (const std::invalid_argument &) {
        rejected_nan = true;
    }
    check(rejected_nan, "reject non-finite floating point values");
}

} // namespace

int main()
{
    test_value_model();
    test_parser_valid_inputs();
    test_parser_invalid_inputs();
    test_serializer();

    if (failures != 0) {
        std::cerr << failures << " JSON core test(s) failed\n";
        return 1;
    }
    std::cout << "All JSON core tests passed\n";
    return 0;
}
