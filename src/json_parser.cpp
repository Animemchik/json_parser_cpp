#include "json.hpp"

#include <charconv>
#include <cmath>
#include <fstream>
#include <iterator>
#include <system_error>

namespace json {
namespace {

// JSON parser implementation
// Provides functionality to parse JSON input into JsonValue objects.
class Parser {
public:
    explicit Parser(std::string_view input) : input_(input) {}

    // Parses the input and returns the resulting JsonValue object.
    JsonValue parse()
    {
        skip_whitespace();
        JsonValue value = parse_value();
        skip_whitespace();
        if (position_ != input_.size()) {
            fail("Unexpected trailing characters");
        }
        return value;
    }

private:
    std::string_view input_;
    std::size_t position_ = 0;

    // Throws a JsonParseError with the given message and the current position.
    [[noreturn]] void fail(const std::string &message) const
    {
        throw JsonParseError(message, position_);
    }

    // Returns the current character without advancing the position.
    // Returns '\0' if the end of input is reached.
    char peek() const
    {
        return position_ < input_.size() ? input_[position_] : '\0';
    }

    // Consumes the expected character if it matches the current character.
    // Returns true if the character was consumed, false otherwise.
    bool consume(char expected)
    {
        if (peek() != expected) {
            return false;
        }
        ++position_;
        return true;
    }

    // Expects the given character and consumes it.
    // Throws a JsonParseError if the character does not match.
    void expect(char expected)
    {
        if (!consume(expected)) {
            fail(std::string("Expected '") + expected + "'");
        }
    }

    // Skips over any whitespace characters in the input.
    void skip_whitespace()
    {
        while (peek() == ' ' || peek() == '\t' || peek() == '\n' ||
               peek() == '\r') {
            ++position_;
        }
    }

    // Parses a JSON value from the input based on the current character.
    JsonValue parse_value()
    {
        switch (peek()) {
        case 'n':
            parse_literal("null");
            return nullptr;
        case 't':
            parse_literal("true");
            return true;
        case 'f':
            parse_literal("false");
            return false;
        case '"':
            return parse_string();
        case '[':
            return parse_array();
        case '{':
            return parse_object();
        default:
            if (peek() == '-' || (peek() >= '0' && peek() <= '9')) {
                return parse_number();
            }
            fail("Expected a JSON value");
        }
    }

    // Parses a specific JSON literal (e.g., "null", "true", "false") from the input.
    void parse_literal(std::string_view literal)
    {
        if (input_.substr(position_, literal.size()) != literal) {
            fail("Invalid JSON literal");
        }
        position_ += literal.size();
    }

    // Appends the given Unicode codepoint to the output string as UTF-8.
    static void append_codepoint(std::string &output, std::uint32_t codepoint)
    {
        if (codepoint <= 0x7f) {
            output.push_back(static_cast<char>(codepoint));
        } else if (codepoint <= 0x7ff) {
            output.push_back(static_cast<char>(0xc0 | (codepoint >> 6)));
            output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
        } else if (codepoint <= 0xffff) {
            output.push_back(static_cast<char>(0xe0 | (codepoint >> 12)));
            output.push_back(
                static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
            output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
        } else {
            output.push_back(static_cast<char>(0xf0 | (codepoint >> 18)));
            output.push_back(
                static_cast<char>(0x80 | ((codepoint >> 12) & 0x3f)));
            output.push_back(
                static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
            output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
        }
    }

    // Parses a 4-digit hexadecimal number representing a Unicode codepoint.
    std::uint16_t parse_hex_quad()
    {
        std::uint16_t value = 0;
        for (int i = 0; i < 4; ++i) {
            if (position_ == input_.size()) {
                fail("Incomplete Unicode escape");
            }

            const char digit = input_[position_++];
            value = static_cast<std::uint16_t>(value << 4);
            if (digit >= '0' && digit <= '9') {
                value = static_cast<std::uint16_t>(value + digit - '0');
            } else if (digit >= 'a' && digit <= 'f') {
                value = static_cast<std::uint16_t>(value + digit - 'a' + 10);
            } else if (digit >= 'A' && digit <= 'F') {
                value = static_cast<std::uint16_t>(value + digit - 'A' + 10);
            } else {
                fail("Invalid hexadecimal digit in Unicode escape");
            }
        }
        return value;
    }

    // Parses a Unicode escape sequence (e.g., "\uXXXX") and appends the resulting UTF-8 characters to the output string.
    void parse_unicode_escape(std::string &output)
    {
        std::uint32_t codepoint = parse_hex_quad();
        if (codepoint >= 0xd800 && codepoint <= 0xdbff) {
            if (position_ + 2 > input_.size() || input_[position_] != '\\' ||
                input_[position_ + 1] != 'u') {
                fail("High surrogate must be followed by a low surrogate");
            }
            position_ += 2;
            const std::uint32_t low = parse_hex_quad();
            if (low < 0xdc00 || low > 0xdfff) {
                fail("Invalid low surrogate");
            }
            codepoint = 0x10000 + ((codepoint - 0xd800) << 10) +
                        (low - 0xdc00);
        } else if (codepoint >= 0xdc00 && codepoint <= 0xdfff) {
            fail("Unexpected low surrogate");
        }
        append_codepoint(output, codepoint);
    }

    // Appends the raw UTF-8 sequence starting at the current position to the output string.
    // Validates the UTF-8 sequence and throws a JsonParseError if it is invalid.
    void append_raw_utf8(std::string &output)
    {
        const std::size_t start = position_;
        const auto first = static_cast<unsigned char>(input_[position_]);
        std::uint32_t codepoint;
        std::size_t continuation_count;
        std::uint32_t minimum;

        if (first >= 0xc2 && first <= 0xdf) {
            codepoint = first & 0x1f;
            continuation_count = 1;
            minimum = 0x80;
        } else if (first >= 0xe0 && first <= 0xef) {
            codepoint = first & 0x0f;
            continuation_count = 2;
            minimum = 0x800;
        } else if (first >= 0xf0 && first <= 0xf4) {
            codepoint = first & 0x07;
            continuation_count = 3;
            minimum = 0x10000;
        } else {
            fail("Invalid UTF-8 in string");
        }

        ++position_;
        for (std::size_t i = 0; i < continuation_count; ++i) {
            if (position_ == input_.size()) {
                fail("Incomplete UTF-8 sequence in string");
            }
            const auto next = static_cast<unsigned char>(input_[position_++]);
            if ((next & 0xc0) != 0x80) {
                fail("Invalid UTF-8 continuation byte in string");
            }
            codepoint = (codepoint << 6) | (next & 0x3f);
        }

        if (codepoint < minimum || codepoint > 0x10ffff ||
            (codepoint >= 0xd800 && codepoint <= 0xdfff)) {
            fail("Invalid UTF-8 code point in string");
        }

        output.append(input_.data() + start, position_ - start);
    }

    // Parses a JSON string from the input, handling escape sequences and UTF-8 characters.
    JsonValue parse_string()
    {
        expect('"');
        std::string value;

        while (position_ < input_.size()) {
            const auto character =
                static_cast<unsigned char>(input_[position_++]);
            if (character == '"') {
                return value;
            }
            if (character < 0x20) {
                fail("Unescaped control character in string");
            }

            if (character == '\\') {
                if (position_ == input_.size()) {
                    fail("Incomplete escape sequence");
                }
                const char escape = input_[position_++];
                switch (escape) {
                case '"': value.push_back('"'); break;
                case '\\': value.push_back('\\'); break;
                case '/': value.push_back('/'); break;
                case 'b': value.push_back('\b'); break;
                case 'f': value.push_back('\f'); break;
                case 'n': value.push_back('\n'); break;
                case 'r': value.push_back('\r'); break;
                case 't': value.push_back('\t'); break;
                case 'u': parse_unicode_escape(value); break;
                default: fail("Invalid escape sequence");
                }
            } else if (character < 0x80) {
                value.push_back(static_cast<char>(character));
            } else {
                --position_;
                append_raw_utf8(value);
            }
        }

        fail("Unterminated string");
    }

    // Parses a JSON array from the input, handling nested values and commas.
    JsonValue parse_array()
    {
        expect('[');
        skip_whitespace();
        JsonValue::Array values;
        if (consume(']')) {
            return values;
        }

        while (true) {
            skip_whitespace();
            values.push_back(parse_value());
            skip_whitespace();
            if (consume(']')) {
                return values;
            }
            expect(',');
        }
    }

    // Parses a JSON object from the input, handling key-value pairs and commas.
    JsonValue parse_object()
    {
        expect('{');
        skip_whitespace();
        JsonValue::Object values;
        if (consume('}')) {
            return values;
        }

        while (true) {
            skip_whitespace();
            if (peek() != '"') {
                fail("Expected a string key in object");
            }
            JsonValue key_value = parse_string();
            std::string key = *key_value.get_string();
            skip_whitespace();
            expect(':');
            skip_whitespace();
            values.insert_or_assign(std::move(key), parse_value());
            skip_whitespace();
            if (consume('}')) {
                return values;
            }
            expect(',');
        }
    }

    // Parses a JSON number from the input, handling integers, floats, and scientific notation.
    JsonValue parse_number()
    {
        const std::size_t start = position_;
        consume('-');
        if (consume('0')) {
            if (peek() >= '0' && peek() <= '9') {
                fail("Leading zero in number");
            }
        } else {
            if (peek() < '1' || peek() > '9') {
                fail("Invalid number");
            }
            while (peek() >= '0' && peek() <= '9') {
                ++position_;
            }
        }

        bool is_integer = true;
        if (consume('.')) {
            is_integer = false;
            if (peek() < '0' || peek() > '9') {
                fail("Expected digit after decimal point");
            }
            while (peek() >= '0' && peek() <= '9') {
                ++position_;
            }
        }

        if (peek() == 'e' || peek() == 'E') {
            is_integer = false;
            ++position_;
            if (peek() == '+' || peek() == '-') {
                ++position_;
            }
            if (peek() < '0' || peek() > '9') {
                fail("Expected digit in exponent");
            }
            while (peek() >= '0' && peek() <= '9') {
                ++position_;
            }
        }

        const char *begin = input_.data() + start;
        const char *end = input_.data() + position_;
        if (is_integer) {
            jint integer = 0;
            const auto result = std::from_chars(begin, end, integer);
            if (result.ec == std::errc{} && result.ptr == end) {
                return integer;
            }
        }

        jfloat number = 0;
        const auto result = std::from_chars(begin, end, number,
                                            std::chars_format::general);
        if (result.ec != std::errc{} || result.ptr != end ||
            !std::isfinite(number)) {
            fail("Number is outside the supported range");
        }
        return number;
    }
};

} // namespace

// Constructs a JsonParseError with the given message and byte offset.
JsonParseError::JsonParseError(const std::string &message, std::size_t offset)
    : std::runtime_error(message + " at byte " + std::to_string(offset)),
      offset_(offset) {}

// Returns the byte offset in the input where the error occurred.
std::size_t JsonParseError::offset() const noexcept
{
    return offset_;
}

// Parses a JSON value from the given input string.
JsonValue parse_json(std::string_view input)
{
    return Parser(input).parse();
}

// Parses a JSON value from the given input stream.
JsonValue parse_json(std::istream &input)
{
    const std::string contents((std::istreambuf_iterator<char>(input)),
                               std::istreambuf_iterator<char>());
    if (input.bad()) {
        throw std::runtime_error("Failed to read JSON input stream");
    }
    return parse_json(contents);
}

// Parses a JSON value from the file at the given path.
JsonValue parse_json_file(const std::string &path)
{
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Failed to open JSON file: " + path);
    }
    return parse_json(input);
}

} // namespace json
