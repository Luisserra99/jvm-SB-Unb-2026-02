/**
 * @file value.cpp
 * @brief Implementação de Value (baseada no protótipo de Henrique França).
 */
#include "value.hpp"

#include <cstring>
#include <string>

namespace jvm {

Value::Value() : type_(TOP), bits_(0u) {}

Value::Value(Type type, std::uint64_t bits) : type_(type), bits_(bits) {}

Value Value::fromInt(std::int32_t value) {
    return Value(INT, static_cast<std::uint64_t>(static_cast<std::uint32_t>(value)));
}

Value Value::fromLong(std::int64_t value) {
    return Value(LONG, static_cast<std::uint64_t>(value));
}

Value Value::fromFloat(float value) {
    std::uint32_t b = 0u;
    std::memcpy(&b, &value, sizeof(b));
    return Value(FLOAT, static_cast<std::uint64_t>(b));
}

Value Value::fromDouble(double value) {
    std::uint64_t b = 0u;
    std::memcpy(&b, &value, sizeof(b));
    return Value(DOUBLE, b);
}

Value Value::fromReference(std::uint32_t id) {
    return Value(REFERENCE, static_cast<std::uint64_t>(id));
}

Value Value::fromReturnAddress(std::uint32_t pc) {
    return Value(RETURN_ADDRESS, static_cast<std::uint64_t>(pc));
}

Value Value::fromBits(Type type, std::uint64_t bits) {
    if (type != LONG && type != DOUBLE) {
        bits &= 0xFFFFFFFFu;
    }
    return Value(type, bits);
}

Value::Type Value::type() const {
    return type_;
}

std::size_t Value::slots() const {
    return (type_ == LONG || type_ == DOUBLE) ? 2u : (type_ == TOP ? 0u : 1u);
}

bool Value::isCategory2() const {
    return type_ == LONG || type_ == DOUBLE;
}

std::uint64_t Value::bits() const {
    return bits_;
}

const char* Value::typeName(Type type) {
    switch (type) {
    case TOP: return "top";
    case INT: return "int";
    case LONG: return "long";
    case FLOAT: return "float";
    case DOUBLE: return "double";
    case REFERENCE: return "reference";
    case RETURN_ADDRESS: return "returnAddress";
    }
    return "?";
}

void Value::tipoInvalido(Type esperado) const {
    throw ErroExecucao(std::string("valor do tipo ") + typeName(type_) + " usado como " +
                       typeName(esperado));
}

std::int32_t Value::asInt() const {
    if (type_ != INT) tipoInvalido(INT);
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(bits_));
}

std::int64_t Value::asLong() const {
    if (type_ != LONG) tipoInvalido(LONG);
    return static_cast<std::int64_t>(bits_);
}

float Value::asFloat() const {
    if (type_ != FLOAT) tipoInvalido(FLOAT);
    const std::uint32_t b = static_cast<std::uint32_t>(bits_);
    float f = 0.0f;
    std::memcpy(&f, &b, sizeof(f));
    return f;
}

double Value::asDouble() const {
    if (type_ != DOUBLE) tipoInvalido(DOUBLE);
    double d = 0.0;
    std::memcpy(&d, &bits_, sizeof(d));
    return d;
}

std::uint32_t Value::asReference() const {
    if (type_ != REFERENCE) tipoInvalido(REFERENCE);
    return static_cast<std::uint32_t>(bits_);
}

std::uint32_t Value::asReturnAddress() const {
    if (type_ != RETURN_ADDRESS) tipoInvalido(RETURN_ADDRESS);
    return static_cast<std::uint32_t>(bits_);
}

} // namespace jvm
