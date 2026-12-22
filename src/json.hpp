#ifndef JSON_HPP
#define JSON_HPP

#include <cstdint>
#include <cstddef>
#include <iosfwd>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace json {

using jint = std::int64_t;
using jfloat = double;
using jbool = bool;
using jchar = char;
using jstring = std::string;

/**
 * JSON value representation class
 * Represents a JSON value, which can be an integer, float, array, boolean, string, object, or null.
 */
class JsonValue {
public:

    // JSON value types as bit flags for combination using bitwise OR
    enum class Type : std::uint8_t {
        Integer = 1u << 0,
        Float = 1u << 1,
        Array = 1u << 2,
        Boolean = 1u << 3,
        String = 1u << 4,
        Object = 1u << 5,
        Null = 1u << 6
    };

    // Aliases for JSON array and object types
    using Array = std::vector<JsonValue>;
    using Object = std::unordered_map<jstring, JsonValue>;

    // Constructors for various JSON value types
    JsonValue() noexcept = default;
    JsonValue(std::nullptr_t) noexcept;
    JsonValue(jbool value) noexcept;
    JsonValue(jfloat value) noexcept;
    JsonValue(jstring value);

    // Constructor to avoid unnecessary string copies by using string views
    JsonValue(std::string_view value);

    JsonValue(const jchar *value);
    JsonValue(Array value);
    JsonValue(Object value);

    // Constructor for all integral types excluding bool
    // Useful for automatically converting all integral types to JSON integers
    template <typename Integer,
              typename = std::enable_if_t<
                std::is_integral<Integer>::value &&
                !std::is_same<typename std::remove_cv<Integer>::type, bool>::value
              >
            >
    JsonValue(Integer value) noexcept : value_(static_cast<jint>(value)) {}

    // Getter for the type of the JSON value
    Type type() const noexcept;
    // Checks if the JSON value matches any of the specified types
    bool is(Type types) const noexcept;

    // Getters for JSON value types
    jint *get_integer() noexcept;
    const jint *get_integer() const noexcept;
    jfloat *get_float() noexcept;
    const jfloat *get_float() const noexcept;
    jbool *get_boolean() noexcept;
    const jbool *get_boolean() const noexcept;
    jstring *get_string() noexcept;
    const jstring *get_string() const noexcept;
    Array *get_array() noexcept;
    const Array *get_array() const noexcept;
    Object *get_object() noexcept;
    const Object *get_object() const noexcept;

private:
    using Storage = std::variant<std::nullptr_t, jint, jfloat, jbool, jstring,
                                 Array, Object>;
    Storage value_ = nullptr;
};

// Indentation style for JSON formatting
// Specifies whether to use spaces or tabs for indentation
enum class IndentStyle {
    Spaces,
    Tabs
};

// Formatting options for JSON output
// Contains options for controlling the formatting of JSON output, such as indentation style, width, and whether to include newlines.
struct FormatOptions {
    IndentStyle indent_style = IndentStyle::Spaces;
    std::size_t indent_width = 2;
    bool newlines = true;
};

// Exception class for JSON parsing errors
class JsonParseError : public std::runtime_error {
public:
    JsonParseError(const std::string &message, std::size_t offset);
    std::size_t offset() const noexcept;

private:
    std::size_t offset_;
};

// Parses a JSON value from the given input.
JsonValue parse_json(std::string_view input);
JsonValue parse_json(std::istream &input);
JsonValue parse_json_file(const std::string &path);

// Writes the given JSON value to the specified output stream using the provided formatting options.
void write_json(
    std::ostream &output, const JsonValue &value,
    const FormatOptions &options = {}
);

// Converts the given JSON value to a string using the specified formatting options.
std::string to_json(
    const JsonValue &value,
    const FormatOptions &options = {}
);

// Bitwise OR operator for combining JsonValue::Type flags
constexpr JsonValue::Type operator|(JsonValue::Type lhs,
                                    JsonValue::Type rhs) noexcept
{
    return static_cast<JsonValue::Type>(
        static_cast<std::uint8_t>(lhs) | static_cast<std::uint8_t>(rhs));
}

} // namespace json

#endif
