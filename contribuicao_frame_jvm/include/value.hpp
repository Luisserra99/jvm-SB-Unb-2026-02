/**
 * @file value.hpp
 * @brief Representacao inicial dos valores da pilha da JVM.
 *
 * Modulo-prototipo para a etapa de interpretacao. Um Value representa um
 * valor logico da JVM; long e double ocupam dois slots, embora sejam um
 * unico elemento na pilha de operandos.
 */
#ifndef JVM_VALUE_HPP
#define JVM_VALUE_HPP

#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace jvm {

class Value {
public:
    enum Type { TOP, INT, LONG, FLOAT, DOUBLE, REFERENCE };

    Value();

    static Value fromInt(std::int32_t value);
    static Value fromLong(std::int64_t value);
    static Value fromFloat(float value);
    static Value fromDouble(double value);
    static Value fromReference(std::uint32_t id);

    Type type() const;
    std::size_t slots() const;

    std::int32_t asInt() const;
    std::int64_t asLong() const;
    float asFloat() const;
    double asDouble() const;
    std::uint32_t asReference() const;

private:
    explicit Value(Type type);

    Type type_;
    std::int32_t intValue_;
    std::int64_t longValue_;
    float floatValue_;
    double doubleValue_;
    std::uint32_t referenceValue_;
};

} // namespace jvm

#endif // JVM_VALUE_HPP
