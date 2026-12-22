#include "json.hpp"

namespace json {

// Constructors for various JSON value types
JsonValue::JsonValue(std::nullptr_t) noexcept : value_(nullptr) {}

JsonValue::JsonValue(bool value) noexcept : value_(value) {}

JsonValue::JsonValue(double value) noexcept : value_(value) {}

JsonValue::JsonValue(std::string value) : value_(std::move(value)) {}

JsonValue::JsonValue(std::string_view value) : value_(std::string(value)) {}

JsonValue::JsonValue(const char *value) : value_(value == nullptr ? Storage(nullptr) : Storage(std::string(value))) {}

JsonValue::JsonValue(Array value) : value_(std::move(value)) {}

JsonValue::JsonValue(Object value) : value_(std::move(value)) {}


// Returns the type of the JSON value as a JsonValue::Type enum.
JsonValue::Type JsonValue::type() const noexcept
{
    switch (value_.index()) {
    case 0:
        return Type::Null;
    case 1:
        return Type::Integer;
    case 2:
        return Type::Float;
    case 3:
        return Type::Boolean;
    case 4:
        return Type::String;
    case 5:
        return Type::Array;
    case 6:
        return Type::Object;
    default:
        return Type::Null;
    }
}

// Checks if the JSON value matches any of the specified types.
bool JsonValue::is(Type types) const noexcept
{
    return (
        static_cast<std::uint8_t>(type()) &
        static_cast<std::uint8_t>(types)
    ) != 0;
}

// Getters for JSON value types
jint *JsonValue::get_integer() noexcept
{
    return std::get_if<jint>(&value_);
}

const jint *JsonValue::get_integer() const noexcept
{
    return std::get_if<jint>(&value_);
}

jfloat *JsonValue::get_float() noexcept
{
    return std::get_if<jfloat>(&value_);
}

const jfloat *JsonValue::get_float() const noexcept
{
    return std::get_if<jfloat>(&value_);
}

jbool *JsonValue::get_boolean() noexcept
{
    return std::get_if<jbool>(&value_);
}

const jbool *JsonValue::get_boolean() const noexcept
{
    return std::get_if<jbool>(&value_);
}

jstring *JsonValue::get_string() noexcept
{
    return std::get_if<jstring>(&value_);
}

const jstring *JsonValue::get_string() const noexcept
{
    return std::get_if<jstring>(&value_);
}

JsonValue::Array *JsonValue::get_array() noexcept
{
    return std::get_if<Array>(&value_);
}

const JsonValue::Array *JsonValue::get_array() const noexcept
{
    return std::get_if<Array>(&value_);
}

JsonValue::Object *JsonValue::get_object() noexcept
{
    return std::get_if<Object>(&value_);
}

const JsonValue::Object *JsonValue::get_object() const noexcept
{
    return std::get_if<Object>(&value_);
}

} // namespace json
