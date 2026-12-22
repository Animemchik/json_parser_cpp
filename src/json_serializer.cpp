#include "json.hpp"

#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <ostream>
#include <sstream>
#include <stdexcept>

namespace json {
namespace {

void write_text(std::ostream &output, const std::string &text)
{
    output.write(text.data(), static_cast<std::streamsize>(text.size()));
}

void write_indent(std::ostream &output, std::size_t depth,
                  const FormatOptions &options)
{
    if (!options.newlines) {
        return;
    }

    const char character =
        options.indent_style == IndentStyle::Tabs ? '\t' : ' ';
    for (std::size_t i = 0; i < depth * options.indent_width; ++i) {
        output.put(character);
    }
}

void write_string(std::ostream &output, const std::string &value)
{
    static const char hex_digits[] = "0123456789abcdef";

    output.put('"');
    for (unsigned char character : value) {
        switch (character) {
        case '"':
            write_text(output, "\\\"");
            break;
        case '\\':
            write_text(output, "\\\\");
            break;
        case '\b':
            write_text(output, "\\b");
            break;
        case '\f':
            write_text(output, "\\f");
            break;
        case '\n':
            write_text(output, "\\n");
            break;
        case '\r':
            write_text(output, "\\r");
            break;
        case '\t':
            write_text(output, "\\t");
            break;
        default:
            if (character < 0x20) {
                write_text(output, "\\u00");
                output.put(hex_digits[character >> 4]);
                output.put(hex_digits[character & 0x0f]);
            } else {
                output.put(static_cast<char>(character));
            }
            break;
        }
    }
    output.put('"');
}

void write_value(std::ostream &output, const JsonValue &value,
                 const FormatOptions &options, std::size_t depth)
{
    if (const auto *integer = value.get_integer()) {
        write_text(output, std::to_string(*integer));
    } else if (const auto *number = value.get_float()) {
        if (!std::isfinite(*number)) {
            throw std::invalid_argument("JSON cannot represent non-finite numbers");
        }

        std::ostringstream stream;
        stream.imbue(std::locale::classic());
        stream << std::setprecision(std::numeric_limits<double>::max_digits10)
               << *number;
        std::string formatted = stream.str();
        if (formatted.find_first_of(".eE") == std::string::npos) {
            formatted += ".0";
        }
        write_text(output, formatted);
    } else if (const auto *boolean = value.get_boolean()) {
        write_text(output, *boolean ? "true" : "false");
    } else if (const auto *string = value.get_string()) {
        write_string(output, *string);
    } else if (const auto *array = value.get_array()) {
        output.put('[');
        for (std::size_t i = 0; i < array->size(); ++i) {
            if (i != 0) {
                output.put(',');
            }
            if (options.newlines) {
                output.put('\n');
                write_indent(output, depth + 1, options);
            }
            write_value(output, (*array)[i], options, depth + 1);
        }
        if (!array->empty() && options.newlines) {
            output.put('\n');
            write_indent(output, depth, options);
        }
        output.put(']');
    } else if (const auto *object = value.get_object()) {
        output.put('{');
        std::size_t index = 0;
        for (const auto &entry : *object) {
            if (index++ != 0) {
                output.put(',');
            }
            if (options.newlines) {
                output.put('\n');
                write_indent(output, depth + 1, options);
            }
            write_string(output, entry.first);
            output.put(':');
            if (options.newlines) {
                output.put(' ');
            }
            write_value(output, entry.second, options, depth + 1);
        }
        if (!object->empty() && options.newlines) {
            output.put('\n');
            write_indent(output, depth, options);
        }
        output.put('}');
    } else {
        write_text(output, "null");
    }
}

} // namespace

void write_json(std::ostream &output, const JsonValue &value,
                const FormatOptions &options)
{
    write_value(output, value, options, 0);
}

std::string to_json(const JsonValue &value, const FormatOptions &options)
{
    std::ostringstream output;
    write_json(output, value, options);
    return output.str();
}

} // namespace json
