/**
 * @file instr_aritmetica.cpp
 * @brief Implementação das instruções aritméticas e lógicas (opcodes 0x60 a 0x83).
 *
 * Regras seguidas (JVMS SE 8, cap. 6, e INSTRUCOES_JVM.md, seção 5.4):
 *  - value2 é desempilhado primeiro e value1 depois; o resultado é value1 op value2;
 *  - int/long: soma, subtração, multiplicação e negação em uint32_t/uint64_t (o estouro com
 *    sinal é indefinido em C++); a volta para o tipo com sinal é feita com memcpy;
 *  - divisão/resto inteiros: divisor 0 lança ArithmeticException; MIN / -1 = MIN e
 *    MIN % -1 = 0 são tratados antes de usar os operadores do C++;
 *  - deslocamentos mascarados com & 0x1F (int) ou & 0x3F (long); o shift aritmético à direita
 *    não depende do >> de negativos do C++;
 *  - float/double seguem o IEEE 754 (sem exceções); frem/drem usam std::fmod.
 */
#include "instr_aritmetica.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>

#include "frame.hpp"
#include "interpretador.hpp"

namespace jvm {

namespace {

/** @brief Mensagem da ArithmeticException de divisão inteira por zero (igual à do Java). */
const char* const MSG_DIVISAO_POR_ZERO = "/ by zero";

/**
 * @brief Reinterpreta 32 bits sem sinal como int32_t (complemento de 2).
 * @param[in] bits valor sem sinal.
 * @return o int32_t com os mesmos bits.
 * @details Usa memcpy: a conversão direta de um uint32_t acima de INT32_MAX é definida pela
 * implementação em C++11.
 */
std::int32_t paraInt(std::uint32_t bits) {
    std::int32_t valor;
    std::memcpy(&valor, &bits, sizeof(valor));
    return valor;
}

/**
 * @brief Reinterpreta 64 bits sem sinal como int64_t (complemento de 2).
 * @param[in] bits valor sem sinal.
 * @return o int64_t com os mesmos bits.
 * @details Usa memcpy, pelo mesmo motivo de paraInt().
 */
std::int64_t paraLong(std::uint64_t bits) {
    std::int64_t valor;
    std::memcpy(&valor, &bits, sizeof(valor));
    return valor;
}

/**
 * @brief Bits de um int32_t como uint32_t.
 * @param[in] v valor com sinal.
 * @return o valor módulo 2^32 (conversão sempre definida em C++).
 * @details Atalho para static_cast<std::uint32_t>.
 */
std::uint32_t bitsInt(std::int32_t v) {
    return static_cast<std::uint32_t>(v);
}

/**
 * @brief Bits de um int64_t como uint64_t.
 * @param[in] v valor com sinal.
 * @return o valor módulo 2^64 (conversão sempre definida em C++).
 * @details Atalho para static_cast<std::uint64_t>.
 */
std::uint64_t bitsLong(std::int64_t v) {
    return static_cast<std::uint64_t>(v);
}

/**
 * @brief Deslocamento aritmético à direita de 32 bits (>> do Java).
 * @param[in] x valor deslocado.
 * @param[in] s quantidade, já mascarada (0 a 31).
 * @return x >> s com extensão de sinal.
 * @details Para x negativo calcula ~((~x) >> s) em uint32_t: ~x é não negativo, então o shift
 * lógico preenche com zeros e o complemento final transforma-os nos uns da extensão de sinal.
 */
std::int32_t shiftAritmeticoInt(std::int32_t x, unsigned s) {
    const std::uint32_t u = bitsInt(x);
    if (x < 0) {
        return paraInt(~((~u) >> s));
    }
    return paraInt(u >> s);
}

/**
 * @brief Deslocamento aritmético à direita de 64 bits (>> do Java para long).
 * @param[in] x valor deslocado.
 * @param[in] s quantidade, já mascarada (0 a 63).
 * @return x >> s com extensão de sinal.
 * @details Mesmo algoritmo de shiftAritmeticoInt(), em uint64_t.
 */
std::int64_t shiftAritmeticoLong(std::int64_t x, unsigned s) {
    const std::uint64_t u = bitsLong(x);
    if (x < 0) {
        return paraLong(~((~u) >> s));
    }
    return paraLong(u >> s);
}

/**
 * @brief Quantidade de deslocamento de int (5 bits baixos de value2).
 * @param[in] v value2 desempilhado.
 * @return v & 0x1F.
 * @details Evita o UB de deslocar por quantidade >= largura do tipo.
 */
unsigned quantidadeInt(std::int32_t v) {
    return static_cast<unsigned>(bitsInt(v) & 0x1Fu);
}

/**
 * @brief Quantidade de deslocamento de long (6 bits baixos de value2, que é int).
 * @param[in] v value2 desempilhado.
 * @return v & 0x3F.
 * @details Evita o UB de deslocar por quantidade >= largura do tipo.
 */
unsigned quantidadeLong(std::int32_t v) {
    return static_cast<unsigned>(bitsInt(v) & 0x3Fu);
}

} // namespace

// ---------------------------------------------------------------- soma

Iadd::Iadd() : Instrucao(0x60, "iadd") {}

void Iadd::executar(Interpretador& /*vm*/, Frame& frame) const {
    const std::int32_t v2 = frame.popInt();
    const std::int32_t v1 = frame.popInt();
    frame.pushInt(paraInt(bitsInt(v1) + bitsInt(v2)));
}

Ladd::Ladd() : Instrucao(0x61, "ladd") {}

void Ladd::executar(Interpretador& /*vm*/, Frame& frame) const {
    const std::int64_t v2 = frame.popLong();
    const std::int64_t v1 = frame.popLong();
    frame.pushLong(paraLong(bitsLong(v1) + bitsLong(v2)));
}

Fadd::Fadd() : Instrucao(0x62, "fadd") {}

void Fadd::executar(Interpretador& /*vm*/, Frame& frame) const {
    const float v2 = frame.popFloat();
    const float v1 = frame.popFloat();
    frame.pushFloat(static_cast<float>(v1 + v2));
}

Dadd::Dadd() : Instrucao(0x63, "dadd") {}

void Dadd::executar(Interpretador& /*vm*/, Frame& frame) const {
    const double v2 = frame.popDouble();
    const double v1 = frame.popDouble();
    frame.pushDouble(v1 + v2);
}

// ---------------------------------------------------------------- subtração

Isub::Isub() : Instrucao(0x64, "isub") {}

void Isub::executar(Interpretador& /*vm*/, Frame& frame) const {
    const std::int32_t v2 = frame.popInt();
    const std::int32_t v1 = frame.popInt();
    frame.pushInt(paraInt(bitsInt(v1) - bitsInt(v2)));
}

Lsub::Lsub() : Instrucao(0x65, "lsub") {}

void Lsub::executar(Interpretador& /*vm*/, Frame& frame) const {
    const std::int64_t v2 = frame.popLong();
    const std::int64_t v1 = frame.popLong();
    frame.pushLong(paraLong(bitsLong(v1) - bitsLong(v2)));
}

Fsub::Fsub() : Instrucao(0x66, "fsub") {}

void Fsub::executar(Interpretador& /*vm*/, Frame& frame) const {
    const float v2 = frame.popFloat();
    const float v1 = frame.popFloat();
    frame.pushFloat(static_cast<float>(v1 - v2));
}

Dsub::Dsub() : Instrucao(0x67, "dsub") {}

void Dsub::executar(Interpretador& /*vm*/, Frame& frame) const {
    const double v2 = frame.popDouble();
    const double v1 = frame.popDouble();
    frame.pushDouble(v1 - v2);
}

// ---------------------------------------------------------------- multiplicação

Imul::Imul() : Instrucao(0x68, "imul") {}

void Imul::executar(Interpretador& /*vm*/, Frame& frame) const {
    const std::int32_t v2 = frame.popInt();
    const std::int32_t v1 = frame.popInt();
    frame.pushInt(paraInt(bitsInt(v1) * bitsInt(v2)));
}

Lmul::Lmul() : Instrucao(0x69, "lmul") {}

void Lmul::executar(Interpretador& /*vm*/, Frame& frame) const {
    const std::int64_t v2 = frame.popLong();
    const std::int64_t v1 = frame.popLong();
    frame.pushLong(paraLong(bitsLong(v1) * bitsLong(v2)));
}

Fmul::Fmul() : Instrucao(0x6A, "fmul") {}

void Fmul::executar(Interpretador& /*vm*/, Frame& frame) const {
    const float v2 = frame.popFloat();
    const float v1 = frame.popFloat();
    frame.pushFloat(static_cast<float>(v1 * v2));
}

Dmul::Dmul() : Instrucao(0x6B, "dmul") {}

void Dmul::executar(Interpretador& /*vm*/, Frame& frame) const {
    const double v2 = frame.popDouble();
    const double v1 = frame.popDouble();
    frame.pushDouble(v1 * v2);
}

// ---------------------------------------------------------------- divisão

Idiv::Idiv() : Instrucao(0x6C, "idiv") {}

void Idiv::executar(Interpretador& vm, Frame& frame) const {
    const std::int32_t v2 = frame.popInt();
    const std::int32_t v1 = frame.popInt();
    if (v2 == 0) {
        vm.lancarExcecao(EXC_ARITMETICA, MSG_DIVISAO_POR_ZERO);
        return;
    }
    if (v2 == -1) {
        frame.pushInt(paraInt(0u - bitsInt(v1)));  // MIN / -1 = MIN, sem UB
        return;
    }
    frame.pushInt(v1 / v2);
}

Ldiv::Ldiv() : Instrucao(0x6D, "ldiv") {}

void Ldiv::executar(Interpretador& vm, Frame& frame) const {
    const std::int64_t v2 = frame.popLong();
    const std::int64_t v1 = frame.popLong();
    if (v2 == 0) {
        vm.lancarExcecao(EXC_ARITMETICA, MSG_DIVISAO_POR_ZERO);
        return;
    }
    if (v2 == -1) {
        frame.pushLong(paraLong(0u - bitsLong(v1)));  // MIN / -1 = MIN, sem UB
        return;
    }
    frame.pushLong(v1 / v2);
}

Fdiv::Fdiv() : Instrucao(0x6E, "fdiv") {}

void Fdiv::executar(Interpretador& /*vm*/, Frame& frame) const {
    const float v2 = frame.popFloat();
    const float v1 = frame.popFloat();
    frame.pushFloat(static_cast<float>(v1 / v2));
}

Ddiv::Ddiv() : Instrucao(0x6F, "ddiv") {}

void Ddiv::executar(Interpretador& /*vm*/, Frame& frame) const {
    const double v2 = frame.popDouble();
    const double v1 = frame.popDouble();
    frame.pushDouble(v1 / v2);
}

// ---------------------------------------------------------------- resto

Irem::Irem() : Instrucao(0x70, "irem") {}

void Irem::executar(Interpretador& vm, Frame& frame) const {
    const std::int32_t v2 = frame.popInt();
    const std::int32_t v1 = frame.popInt();
    if (v2 == 0) {
        vm.lancarExcecao(EXC_ARITMETICA, MSG_DIVISAO_POR_ZERO);
        return;
    }
    if (v2 == -1) {
        frame.pushInt(0);  // x % -1 = 0 (inclusive MIN % -1, que seria SIGFPE)
        return;
    }
    frame.pushInt(v1 % v2);
}

Lrem::Lrem() : Instrucao(0x71, "lrem") {}

void Lrem::executar(Interpretador& vm, Frame& frame) const {
    const std::int64_t v2 = frame.popLong();
    const std::int64_t v1 = frame.popLong();
    if (v2 == 0) {
        vm.lancarExcecao(EXC_ARITMETICA, MSG_DIVISAO_POR_ZERO);
        return;
    }
    if (v2 == -1) {
        frame.pushLong(0);  // x % -1 = 0 (inclusive MIN % -1)
        return;
    }
    frame.pushLong(v1 % v2);
}

Frem::Frem() : Instrucao(0x72, "frem") {}

void Frem::executar(Interpretador& /*vm*/, Frame& frame) const {
    const float v2 = frame.popFloat();
    const float v1 = frame.popFloat();
    frame.pushFloat(std::fmod(v1, v2));
}

Drem::Drem() : Instrucao(0x73, "drem") {}

void Drem::executar(Interpretador& /*vm*/, Frame& frame) const {
    const double v2 = frame.popDouble();
    const double v1 = frame.popDouble();
    frame.pushDouble(std::fmod(v1, v2));
}

// ---------------------------------------------------------------- negação

Ineg::Ineg() : Instrucao(0x74, "ineg") {}

void Ineg::executar(Interpretador& /*vm*/, Frame& frame) const {
    const std::int32_t v = frame.popInt();
    frame.pushInt(paraInt(0u - bitsInt(v)));
}

Lneg::Lneg() : Instrucao(0x75, "lneg") {}

void Lneg::executar(Interpretador& /*vm*/, Frame& frame) const {
    const std::int64_t v = frame.popLong();
    frame.pushLong(paraLong(0u - bitsLong(v)));
}

Fneg::Fneg() : Instrucao(0x76, "fneg") {}

void Fneg::executar(Interpretador& /*vm*/, Frame& frame) const {
    const float v = frame.popFloat();
    frame.pushFloat(-v);
}

Dneg::Dneg() : Instrucao(0x77, "dneg") {}

void Dneg::executar(Interpretador& /*vm*/, Frame& frame) const {
    const double v = frame.popDouble();
    frame.pushDouble(-v);
}

// ---------------------------------------------------------------- deslocamentos

Ishl::Ishl() : Instrucao(0x78, "ishl") {}

void Ishl::executar(Interpretador& /*vm*/, Frame& frame) const {
    const unsigned s = quantidadeInt(frame.popInt());
    const std::int32_t v1 = frame.popInt();
    frame.pushInt(paraInt(bitsInt(v1) << s));
}

Lshl::Lshl() : Instrucao(0x79, "lshl") {}

void Lshl::executar(Interpretador& /*vm*/, Frame& frame) const {
    const unsigned s = quantidadeLong(frame.popInt());
    const std::int64_t v1 = frame.popLong();
    frame.pushLong(paraLong(bitsLong(v1) << s));
}

Ishr::Ishr() : Instrucao(0x7A, "ishr") {}

void Ishr::executar(Interpretador& /*vm*/, Frame& frame) const {
    const unsigned s = quantidadeInt(frame.popInt());
    const std::int32_t v1 = frame.popInt();
    frame.pushInt(shiftAritmeticoInt(v1, s));
}

Lshr::Lshr() : Instrucao(0x7B, "lshr") {}

void Lshr::executar(Interpretador& /*vm*/, Frame& frame) const {
    const unsigned s = quantidadeLong(frame.popInt());
    const std::int64_t v1 = frame.popLong();
    frame.pushLong(shiftAritmeticoLong(v1, s));
}

Iushr::Iushr() : Instrucao(0x7C, "iushr") {}

void Iushr::executar(Interpretador& /*vm*/, Frame& frame) const {
    const unsigned s = quantidadeInt(frame.popInt());
    const std::int32_t v1 = frame.popInt();
    frame.pushInt(paraInt(bitsInt(v1) >> s));
}

Lushr::Lushr() : Instrucao(0x7D, "lushr") {}

void Lushr::executar(Interpretador& /*vm*/, Frame& frame) const {
    const unsigned s = quantidadeLong(frame.popInt());
    const std::int64_t v1 = frame.popLong();
    frame.pushLong(paraLong(bitsLong(v1) >> s));
}

// ---------------------------------------------------------------- operações bit a bit

Iand::Iand() : Instrucao(0x7E, "iand") {}

void Iand::executar(Interpretador& /*vm*/, Frame& frame) const {
    const std::int32_t v2 = frame.popInt();
    const std::int32_t v1 = frame.popInt();
    frame.pushInt(paraInt(bitsInt(v1) & bitsInt(v2)));
}

Land::Land() : Instrucao(0x7F, "land") {}

void Land::executar(Interpretador& /*vm*/, Frame& frame) const {
    const std::int64_t v2 = frame.popLong();
    const std::int64_t v1 = frame.popLong();
    frame.pushLong(paraLong(bitsLong(v1) & bitsLong(v2)));
}

Ior::Ior() : Instrucao(0x80, "ior") {}

void Ior::executar(Interpretador& /*vm*/, Frame& frame) const {
    const std::int32_t v2 = frame.popInt();
    const std::int32_t v1 = frame.popInt();
    frame.pushInt(paraInt(bitsInt(v1) | bitsInt(v2)));
}

Lor::Lor() : Instrucao(0x81, "lor") {}

void Lor::executar(Interpretador& /*vm*/, Frame& frame) const {
    const std::int64_t v2 = frame.popLong();
    const std::int64_t v1 = frame.popLong();
    frame.pushLong(paraLong(bitsLong(v1) | bitsLong(v2)));
}

Ixor::Ixor() : Instrucao(0x82, "ixor") {}

void Ixor::executar(Interpretador& /*vm*/, Frame& frame) const {
    const std::int32_t v2 = frame.popInt();
    const std::int32_t v1 = frame.popInt();
    frame.pushInt(paraInt(bitsInt(v1) ^ bitsInt(v2)));
}

Lxor::Lxor() : Instrucao(0x83, "lxor") {}

void Lxor::executar(Interpretador& /*vm*/, Frame& frame) const {
    const std::int64_t v2 = frame.popLong();
    const std::int64_t v1 = frame.popLong();
    frame.pushLong(paraLong(bitsLong(v1) ^ bitsLong(v2)));
}

// ---------------------------------------------------------------- registro

void registrarAritmetica(TabelaInstrucoes& t) {
    static const Iadd iadd;   t.registrar(iadd);
    static const Ladd ladd;   t.registrar(ladd);
    static const Fadd fadd;   t.registrar(fadd);
    static const Dadd dadd;   t.registrar(dadd);
    static const Isub isub;   t.registrar(isub);
    static const Lsub lsub;   t.registrar(lsub);
    static const Fsub fsub;   t.registrar(fsub);
    static const Dsub dsub;   t.registrar(dsub);
    static const Imul imul;   t.registrar(imul);
    static const Lmul lmul;   t.registrar(lmul);
    static const Fmul fmul;   t.registrar(fmul);
    static const Dmul dmul;   t.registrar(dmul);
    static const Idiv idiv;   t.registrar(idiv);
    static const Ldiv ldiv;   t.registrar(ldiv);
    static const Fdiv fdiv;   t.registrar(fdiv);
    static const Ddiv ddiv;   t.registrar(ddiv);
    static const Irem irem;   t.registrar(irem);
    static const Lrem lrem;   t.registrar(lrem);
    static const Frem frem;   t.registrar(frem);
    static const Drem drem;   t.registrar(drem);
    static const Ineg ineg;   t.registrar(ineg);
    static const Lneg lneg;   t.registrar(lneg);
    static const Fneg fneg;   t.registrar(fneg);
    static const Dneg dneg;   t.registrar(dneg);
    static const Ishl ishl;   t.registrar(ishl);
    static const Lshl lshl;   t.registrar(lshl);
    static const Ishr ishr;   t.registrar(ishr);
    static const Lshr lshr;   t.registrar(lshr);
    static const Iushr iushr; t.registrar(iushr);
    static const Lushr lushr; t.registrar(lushr);
    static const Iand iand;   t.registrar(iand);
    static const Land land;   t.registrar(land);
    static const Ior ior;     t.registrar(ior);
    static const Lor lor;     t.registrar(lor);
    static const Ixor ixor;   t.registrar(ixor);
    static const Lxor lxor;   t.registrar(lxor);
}

} // namespace jvm
