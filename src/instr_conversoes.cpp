/**
 * @file instr_conversoes.cpp
 * @brief Implementação das conversões (0x85-0x93), das comparações (0x94-0x98) e de
 * registrarConversoes().
 *
 * Nenhuma instrução daqui aloca memória nem usa o Interpretador: todas só desempilham,
 * calculam em variáveis locais e empilham o resultado no frame.
 */
#include "instr_conversoes.hpp"

#include <cstdint>
#include <limits>

#include "numeros_java.hpp"

namespace jvm {

namespace {

/**
 * @brief Converte double em int32_t com a semântica de d2i do Java.
 * @param[in] v valor a converter.
 * @return 0 se @p v for NaN; INT32_MAX se @p v >= 2^31; INT32_MIN se @p v <= -2^31;
 * senão @p v truncado em direção a zero.
 * @details Os limites 2147483648.0 e -2147483648.0 são exatos em double. Depois dos
 * testes, o truncamento de @p v cabe em int32_t, então o static_cast é bem definido.
 */
std::int32_t doubleParaInt(double v) {
    if (v != v) {
        return 0;
    }
    if (v >= 2147483648.0) {
        return std::numeric_limits<std::int32_t>::max();
    }
    if (v <= -2147483648.0) {
        return std::numeric_limits<std::int32_t>::min();
    }
    return static_cast<std::int32_t>(v);
}

/**
 * @brief Converte double em int64_t com a semântica de d2l do Java.
 * @param[in] v valor a converter.
 * @return 0 se @p v for NaN; INT64_MAX se @p v >= 2^63; INT64_MIN se @p v <= -2^63;
 * senão @p v truncado em direção a zero.
 * @details Usa 9223372036854775808.0 (2^63, exato em double) como limite superior: o maior
 * double abaixo dele é 2^63 - 1024, que cabe em int64_t. Comparar com (double)INT64_MAX
 * seria errado, pois ele arredonda para 2^63 e o cast de 2^63 é indefinido.
 */
std::int64_t doubleParaLong(double v) {
    if (v != v) {
        return 0;
    }
    if (v >= 9223372036854775808.0) {
        return std::numeric_limits<std::int64_t>::max();
    }
    if (v <= -9223372036854775808.0) {
        return std::numeric_limits<std::int64_t>::min();
    }
    return static_cast<std::int64_t>(v);
}

/**
 * @brief Compara dois valores de ponto flutuante como fcmp\<op\>/dcmp\<op\>.
 * @tparam T float ou double.
 * @param[in] value1 primeiro operando (o mais fundo na pilha).
 * @param[in] value2 segundo operando (o topo).
 * @param[in] resultadoNaN valor devolvido se algum operando for NaN.
 * @return 1, 0 ou -1, ou @p resultadoNaN.
 * @details Primeiro testa NaN (x != x só vale para NaN); depois usa as comparações IEEE 754
 * (> e <), nas quais +0.0 e -0.0 são iguais.
 */
template <typename T>
std::int32_t compararPontoFlutuante(T value1, T value2, std::int32_t resultadoNaN) {
    if (value1 != value1 || value2 != value2) {
        return resultadoNaN;
    }
    if (value1 > value2) {
        return 1;
    }
    if (value1 < value2) {
        return -1;
    }
    return 0;
}

} // namespace

// ---------------------------------------------------------------- conversões a partir de int

I2l::I2l() : Instrucao(0x85, "i2l") {}

void I2l::executar(Interpretador&, Frame& frame) const {
    const std::int32_t v = frame.popInt();
    frame.pushLong(static_cast<std::int64_t>(v));
}

I2f::I2f() : Instrucao(0x86, "i2f") {}

void I2f::executar(Interpretador&, Frame& frame) const {
    const std::int32_t v = frame.popInt();
    frame.pushFloat(static_cast<float>(v));
}

I2d::I2d() : Instrucao(0x87, "i2d") {}

void I2d::executar(Interpretador&, Frame& frame) const {
    const std::int32_t v = frame.popInt();
    frame.pushDouble(static_cast<double>(v));
}

// ---------------------------------------------------------------- conversões a partir de long

L2i::L2i() : Instrucao(0x88, "l2i") {}

void L2i::executar(Interpretador&, Frame& frame) const {
    const std::uint64_t bits = static_cast<std::uint64_t>(frame.popLong());
    frame.pushInt(inteiroDeBits(static_cast<u4>(bits & 0xFFFFFFFFu)));
}

L2f::L2f() : Instrucao(0x89, "l2f") {}

void L2f::executar(Interpretador&, Frame& frame) const {
    const std::int64_t v = frame.popLong();
    frame.pushFloat(static_cast<float>(v));
}

L2d::L2d() : Instrucao(0x8A, "l2d") {}

void L2d::executar(Interpretador&, Frame& frame) const {
    const std::int64_t v = frame.popLong();
    frame.pushDouble(static_cast<double>(v));
}

// ---------------------------------------------------------------- conversões a partir de float

F2i::F2i() : Instrucao(0x8B, "f2i") {}

void F2i::executar(Interpretador&, Frame& frame) const {
    const float v = frame.popFloat();
    frame.pushInt(doubleParaInt(static_cast<double>(v)));
}

F2l::F2l() : Instrucao(0x8C, "f2l") {}

void F2l::executar(Interpretador&, Frame& frame) const {
    const float v = frame.popFloat();
    frame.pushLong(doubleParaLong(static_cast<double>(v)));
}

F2d::F2d() : Instrucao(0x8D, "f2d") {}

void F2d::executar(Interpretador&, Frame& frame) const {
    const float v = frame.popFloat();
    frame.pushDouble(static_cast<double>(v));
}

// ---------------------------------------------------------------- conversões a partir de double

D2i::D2i() : Instrucao(0x8E, "d2i") {}

void D2i::executar(Interpretador&, Frame& frame) const {
    const double v = frame.popDouble();
    frame.pushInt(doubleParaInt(v));
}

D2l::D2l() : Instrucao(0x8F, "d2l") {}

void D2l::executar(Interpretador&, Frame& frame) const {
    const double v = frame.popDouble();
    frame.pushLong(doubleParaLong(v));
}

D2f::D2f() : Instrucao(0x90, "d2f") {}

void D2f::executar(Interpretador&, Frame& frame) const {
    const double v = frame.popDouble();
    frame.pushFloat(static_cast<float>(v));
}

// ---------------------------------------------------------------- estreitamentos de int

I2b::I2b() : Instrucao(0x91, "i2b") {}

void I2b::executar(Interpretador&, Frame& frame) const {
    std::uint32_t b = static_cast<std::uint32_t>(frame.popInt()) & 0xFFu;
    if ((b & 0x80u) != 0u) {
        b |= 0xFFFFFF00u;
    }
    frame.pushInt(inteiroDeBits(b));
}

I2c::I2c() : Instrucao(0x92, "i2c") {}

void I2c::executar(Interpretador&, Frame& frame) const {
    const std::uint32_t c = static_cast<std::uint32_t>(frame.popInt()) & 0xFFFFu;
    frame.pushInt(static_cast<std::int32_t>(c));
}

I2s::I2s() : Instrucao(0x93, "i2s") {}

void I2s::executar(Interpretador&, Frame& frame) const {
    std::uint32_t s = static_cast<std::uint32_t>(frame.popInt()) & 0xFFFFu;
    if ((s & 0x8000u) != 0u) {
        s |= 0xFFFF0000u;
    }
    frame.pushInt(inteiroDeBits(s));
}

// ---------------------------------------------------------------- comparações

Lcmp::Lcmp() : Instrucao(0x94, "lcmp") {}

void Lcmp::executar(Interpretador&, Frame& frame) const {
    const std::int64_t value2 = frame.popLong();
    const std::int64_t value1 = frame.popLong();
    std::int32_t resultado = 0;
    if (value1 > value2) {
        resultado = 1;
    } else if (value1 < value2) {
        resultado = -1;
    }
    frame.pushInt(resultado);
}

ComparacaoFloat::ComparacaoFloat(u1 opcode, const char* mnemonico, std::int32_t resultadoNaN)
    : Instrucao(opcode, mnemonico), resultadoNaN_(resultadoNaN) {}

std::int32_t ComparacaoFloat::resultadoNaN() const {
    return resultadoNaN_;
}

void ComparacaoFloat::executar(Interpretador&, Frame& frame) const {
    const float value2 = frame.popFloat();
    const float value1 = frame.popFloat();
    frame.pushInt(compararPontoFlutuante(value1, value2, resultadoNaN()));
}

Fcmpl::Fcmpl() : ComparacaoFloat(0x95, "fcmpl", -1) {}

Fcmpg::Fcmpg() : ComparacaoFloat(0x96, "fcmpg", 1) {}

ComparacaoDouble::ComparacaoDouble(u1 opcode, const char* mnemonico, std::int32_t resultadoNaN)
    : Instrucao(opcode, mnemonico), resultadoNaN_(resultadoNaN) {}

std::int32_t ComparacaoDouble::resultadoNaN() const {
    return resultadoNaN_;
}

void ComparacaoDouble::executar(Interpretador&, Frame& frame) const {
    const double value2 = frame.popDouble();
    const double value1 = frame.popDouble();
    frame.pushInt(compararPontoFlutuante(value1, value2, resultadoNaN()));
}

Dcmpl::Dcmpl() : ComparacaoDouble(0x97, "dcmpl", -1) {}

Dcmpg::Dcmpg() : ComparacaoDouble(0x98, "dcmpg", 1) {}

// ---------------------------------------------------------------- registro

void registrarConversoes(TabelaInstrucoes& t) {
    static const I2l i2l;
    static const I2f i2f;
    static const I2d i2d;
    static const L2i l2i;
    static const L2f l2f;
    static const L2d l2d;
    static const F2i f2i;
    static const F2l f2l;
    static const F2d f2d;
    static const D2i d2i;
    static const D2l d2l;
    static const D2f d2f;
    static const I2b i2b;
    static const I2c i2c;
    static const I2s i2s;
    static const Lcmp lcmp;
    static const Fcmpl fcmpl;
    static const Fcmpg fcmpg;
    static const Dcmpl dcmpl;
    static const Dcmpg dcmpg;

    t.registrar(i2l);
    t.registrar(i2f);
    t.registrar(i2d);
    t.registrar(l2i);
    t.registrar(l2f);
    t.registrar(l2d);
    t.registrar(f2i);
    t.registrar(f2l);
    t.registrar(f2d);
    t.registrar(d2i);
    t.registrar(d2l);
    t.registrar(d2f);
    t.registrar(i2b);
    t.registrar(i2c);
    t.registrar(i2s);
    t.registrar(lcmp);
    t.registrar(fcmpl);
    t.registrar(fcmpg);
    t.registrar(dcmpl);
    t.registrar(dcmpg);
}

} // namespace jvm
