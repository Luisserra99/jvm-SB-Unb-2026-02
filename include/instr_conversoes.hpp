/**
 * @file instr_conversoes.hpp
 * @brief Instruções de conversão de tipos (0x85-0x93) e de comparação (0x94-0x98).
 *
 * Família "conversões e comparações" do interpretador (JVMS SE 8, cap. 6):
 *
 * | Opcode | Mnemônico | Classe | Pilha |
 * |---|---|---|---|
 * | 0x85 | i2l | I2l | ..., int -> ..., long |
 * | 0x86 | i2f | I2f | ..., int -> ..., float |
 * | 0x87 | i2d | I2d | ..., int -> ..., double |
 * | 0x88 | l2i | L2i | ..., long -> ..., int |
 * | 0x89 | l2f | L2f | ..., long -> ..., float |
 * | 0x8A | l2d | L2d | ..., long -> ..., double |
 * | 0x8B | f2i | F2i | ..., float -> ..., int |
 * | 0x8C | f2l | F2l | ..., float -> ..., long |
 * | 0x8D | f2d | F2d | ..., float -> ..., double |
 * | 0x8E | d2i | D2i | ..., double -> ..., int |
 * | 0x8F | d2l | D2l | ..., double -> ..., long |
 * | 0x90 | d2f | D2f | ..., double -> ..., float |
 * | 0x91 | i2b | I2b | ..., int -> ..., int (byte) |
 * | 0x92 | i2c | I2c | ..., int -> ..., int (char) |
 * | 0x93 | i2s | I2s | ..., int -> ..., int (short) |
 * | 0x94 | lcmp | Lcmp | ..., long1, long2 -> ..., int |
 * | 0x95 | fcmpl | Fcmpl | ..., float1, float2 -> ..., int |
 * | 0x96 | fcmpg | Fcmpg | ..., float1, float2 -> ..., int |
 * | 0x97 | dcmpl | Dcmpl | ..., double1, double2 -> ..., int |
 * | 0x98 | dcmpg | Dcmpg | ..., double1, double2 -> ..., int |
 *
 * Nenhuma dessas instruções tem operandos no bytecode nem lança exceções Java. Todas as
 * conversões são escritas sem comportamento indefinido do C++: conversões de ponto
 * flutuante para inteiro saturam antes do cast, e reduções de largura passam por
 * aritmética sem sinal e reinterpretação de bits (std::memcpy).
 */
#ifndef JVM_INSTR_CONVERSOES_HPP
#define JVM_INSTR_CONVERSOES_HPP

#include <cstdint>

#include "instrucao.hpp"

namespace jvm {

/**
 * @brief i2l (0x85): converte int em long.
 * @details Pilha: ..., value -> ..., result. Extensão de sinal (conversão de alargamento exata).
 */
class I2l : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0x85, mnemônico "i2l". */
    I2l();
    /**
     * @brief Desempilha um int e empilha o long equivalente.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details result = (int64_t) value.
     * @exception ErroExecucao se o topo não for um int.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief i2f (0x86): converte int em float.
 * @details Pilha: ..., value -> ..., result. Arredondamento IEEE 754 para o mais próximo
 * (pode perder precisão para |value| > 2^24).
 */
class I2f : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0x86, mnemônico "i2f". */
    I2f();
    /**
     * @brief Desempilha um int e empilha o float mais próximo.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details result = static_cast<float>(value) (round to nearest).
     * @exception ErroExecucao se o topo não for um int.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief i2d (0x87): converte int em double.
 * @details Pilha: ..., value -> ..., result. Conversão exata (double tem 53 bits de mantissa).
 */
class I2d : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0x87, mnemônico "i2d". */
    I2d();
    /**
     * @brief Desempilha um int e empilha o double equivalente.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details result = static_cast<double>(value).
     * @exception ErroExecucao se o topo não for um int.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief l2i (0x88): converte long em int.
 * @details Pilha: ..., value -> ..., result. Mantém os 32 bits de baixo (pode trocar o sinal).
 */
class L2i : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0x88, mnemônico "l2i". */
    L2i();
    /**
     * @brief Desempilha um long e empilha seus 32 bits de baixo como int.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Converte para uint64_t, trunca para uint32_t (bem definido) e reinterpreta os
     * bits como int32_t com inteiroDeBits().
     * @exception ErroExecucao se o topo não for um long.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief l2f (0x89): converte long em float.
 * @details Pilha: ..., value -> ..., result. Arredondamento IEEE 754 para o mais próximo.
 */
class L2f : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0x89, mnemônico "l2f". */
    L2f();
    /**
     * @brief Desempilha um long e empilha o float mais próximo.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details result = static_cast<float>(value).
     * @exception ErroExecucao se o topo não for um long.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief l2d (0x8A): converte long em double.
 * @details Pilha: ..., value -> ..., result. Arredondamento IEEE 754 para o mais próximo.
 */
class L2d : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0x8A, mnemônico "l2d". */
    L2d();
    /**
     * @brief Desempilha um long e empilha o double mais próximo.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details result = static_cast<double>(value).
     * @exception ErroExecucao se o topo não for um long.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief f2i (0x8B): converte float em int.
 * @details Pilha: ..., value -> ..., result. NaN vira 0; valores >= 2^31 (inclusive +inf)
 * viram Integer.MAX_VALUE; valores <= -2^31 (inclusive -inf) viram Integer.MIN_VALUE; os
 * demais são truncados em direção a zero.
 */
class F2i : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0x8B, mnemônico "f2i". */
    F2i();
    /**
     * @brief Desempilha um float e empilha o int saturado/truncado.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Promove o float para double (exato) e aplica a mesma regra de d2i, com a
     * saturação feita antes do cast (cast fora da faixa seria indefinido em C++).
     * @exception ErroExecucao se o topo não for um float.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief f2l (0x8C): converte float em long.
 * @details Pilha: ..., value -> ..., result. NaN vira 0; valores >= 2^63 viram
 * Long.MAX_VALUE; valores <= -2^63 viram Long.MIN_VALUE; os demais são truncados em direção
 * a zero.
 */
class F2l : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0x8C, mnemônico "f2l". */
    F2l();
    /**
     * @brief Desempilha um float e empilha o long saturado/truncado.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Promove o float para double (exato) e aplica a mesma regra de d2l.
     * @exception ErroExecucao se o topo não for um float.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief f2d (0x8D): converte float em double.
 * @details Pilha: ..., value -> ..., result. Conversão exata (preserva NaN, infinitos e -0.0).
 */
class F2d : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0x8D, mnemônico "f2d". */
    F2d();
    /**
     * @brief Desempilha um float e empilha o double equivalente.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details result = static_cast<double>(value).
     * @exception ErroExecucao se o topo não for um float.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief d2i (0x8E): converte double em int.
 * @details Pilha: ..., value -> ..., result. NaN vira 0; valores >= 2^31 viram
 * Integer.MAX_VALUE; valores <= -2^31 viram Integer.MIN_VALUE; os demais são truncados em
 * direção a zero.
 */
class D2i : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0x8E, mnemônico "d2i". */
    D2i();
    /**
     * @brief Desempilha um double e empilha o int saturado/truncado.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Testa NaN (v != v), depois os limites 2147483648.0 e -2147483648.0 (exatos
     * em double); só então faz o static_cast, que trunca em direção a zero.
     * @exception ErroExecucao se o topo não for um double.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief d2l (0x8F): converte double em long.
 * @details Pilha: ..., value -> ..., result. NaN vira 0; valores >= 2^63 viram
 * Long.MAX_VALUE; valores <= -2^63 viram Long.MIN_VALUE; os demais são truncados em direção
 * a zero.
 */
class D2l : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0x8F, mnemônico "d2l". */
    D2l();
    /**
     * @brief Desempilha um double e empilha o long saturado/truncado.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Testa NaN, depois os limites 9223372036854775808.0 (2^63) e
     * -9223372036854775808.0 (-2^63), ambos exatos em double. Não se usa
     * (double)INT64_MAX como limite porque ele arredonda para 2^63, e o cast de 2^63 para
     * int64_t seria indefinido.
     * @exception ErroExecucao se o topo não for um double.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief d2f (0x90): converte double em float.
 * @details Pilha: ..., value -> ..., result. Arredondamento IEEE 754 para o mais próximo;
 * valores grandes demais viram infinito, pequenos demais viram zero com o mesmo sinal, e
 * NaN continua NaN.
 */
class D2f : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0x90, mnemônico "d2f". */
    D2f();
    /**
     * @brief Desempilha um double e empilha o float mais próximo.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details result = static_cast<float>(value) (bem definido para qualquer valor IEEE
     * 754, pois float tem infinitos).
     * @exception ErroExecucao se o topo não for um double.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief i2b (0x91): trunca um int para byte.
 * @details Pilha: ..., value -> ..., result. Mantém os 8 bits de baixo com extensão de sinal
 * (resultado em [-128, 127]).
 */
class I2b : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0x91, mnemônico "i2b". */
    I2b();
    /**
     * @brief Desempilha um int e empilha o byte com sinal correspondente.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Em uint32_t: b = value & 0xFF; se o bit 7 estiver ligado, b |= 0xFFFFFF00;
     * reinterpreta com inteiroDeBits().
     * @exception ErroExecucao se o topo não for um int.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief i2c (0x92): trunca um int para char.
 * @details Pilha: ..., value -> ..., result. Mantém os 16 bits de baixo SEM sinal (resultado
 * em [0, 65535]).
 */
class I2c : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0x92, mnemônico "i2c". */
    I2c();
    /**
     * @brief Desempilha um int e empilha o char (zero-extend) correspondente.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Em uint32_t: c = value & 0xFFFF; como c < 2^31, a conversão para int32_t é exata.
     * @exception ErroExecucao se o topo não for um int.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief i2s (0x93): trunca um int para short.
 * @details Pilha: ..., value -> ..., result. Mantém os 16 bits de baixo com extensão de sinal
 * (resultado em [-32768, 32767]).
 */
class I2s : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0x93, mnemônico "i2s". */
    I2s();
    /**
     * @brief Desempilha um int e empilha o short com sinal correspondente.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Em uint32_t: s = value & 0xFFFF; se o bit 15 estiver ligado, s |= 0xFFFF0000;
     * reinterpreta com inteiroDeBits().
     * @exception ErroExecucao se o topo não for um int.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief lcmp (0x94): compara dois longs.
 * @details Pilha: ..., value1, value2 -> ..., result. result = 1 se value1 > value2,
 * 0 se iguais, -1 se value1 < value2.
 */
class Lcmp : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0x94, mnemônico "lcmp". */
    Lcmp();
    /**
     * @brief Desempilha dois longs e empilha o resultado da comparação (int).
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Desempilha value2 (topo) e depois value1; compara value1 com value2.
     * @exception ErroExecucao se algum dos operandos não for um long.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief Base comum de fcmpl e fcmpg.
 * @details Pilha: ..., value1, value2 -> ..., result. result = 1 se value1 > value2,
 * 0 se iguais (+0.0 == -0.0), -1 se value1 < value2; se algum for NaN, result é o valor
 * guardado em resultadoNaN() (-1 para fcmpl, 1 para fcmpg).
 */
class ComparacaoFloat : public Instrucao {
public:
    /**
     * @brief Cria a instrução.
     * @param[in] opcode opcode (0x95 ou 0x96).
     * @param[in] mnemonico "fcmpl" ou "fcmpg".
     * @param[in] resultadoNaN valor empilhado quando algum operando é NaN.
     * @details Usado apenas pelas classes Fcmpl e Fcmpg.
     */
    ComparacaoFloat(u1 opcode, const char* mnemonico, std::int32_t resultadoNaN);
    /**
     * @brief Valor empilhado quando algum operando é NaN.
     * @return -1 (fcmpl) ou 1 (fcmpg).
     * @details Distingue as variantes "l" (less) e "g" (greater).
     */
    std::int32_t resultadoNaN() const;
    /**
     * @brief Desempilha dois floats e empilha o resultado da comparação (int).
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Desempilha value2 (topo) e depois value1. Se algum for NaN empilha
     * resultadoNaN(); senão empilha 1 se value1 > value2, -1 se value1 < value2 e 0 caso
     * contrário.
     * @exception ErroExecucao se algum dos operandos não for um float.
     */
    void executar(Interpretador& vm, Frame& frame) const override;

private:
    std::int32_t resultadoNaN_;  /**< Resultado quando há NaN. */
};

/**
 * @brief fcmpl (0x95): compara dois floats; NaN dá -1.
 * @details Pilha: ..., value1, value2 -> ..., result. Ver ComparacaoFloat.
 */
class Fcmpl : public ComparacaoFloat {
public:
    /** @brief Cria a instrução. @details Opcode 0x95, mnemônico "fcmpl", NaN -> -1. */
    Fcmpl();
};

/**
 * @brief fcmpg (0x96): compara dois floats; NaN dá 1.
 * @details Pilha: ..., value1, value2 -> ..., result. Ver ComparacaoFloat.
 */
class Fcmpg : public ComparacaoFloat {
public:
    /** @brief Cria a instrução. @details Opcode 0x96, mnemônico "fcmpg", NaN -> 1. */
    Fcmpg();
};

/**
 * @brief Base comum de dcmpl e dcmpg.
 * @details Pilha: ..., value1, value2 -> ..., result. Mesma regra de ComparacaoFloat, com
 * operandos double: 1, 0 ou -1, e resultadoNaN() (-1 para dcmpl, 1 para dcmpg) se algum
 * operando for NaN.
 */
class ComparacaoDouble : public Instrucao {
public:
    /**
     * @brief Cria a instrução.
     * @param[in] opcode opcode (0x97 ou 0x98).
     * @param[in] mnemonico "dcmpl" ou "dcmpg".
     * @param[in] resultadoNaN valor empilhado quando algum operando é NaN.
     * @details Usado apenas pelas classes Dcmpl e Dcmpg.
     */
    ComparacaoDouble(u1 opcode, const char* mnemonico, std::int32_t resultadoNaN);
    /**
     * @brief Valor empilhado quando algum operando é NaN.
     * @return -1 (dcmpl) ou 1 (dcmpg).
     * @details Distingue as variantes "l" (less) e "g" (greater).
     */
    std::int32_t resultadoNaN() const;
    /**
     * @brief Desempilha dois doubles e empilha o resultado da comparação (int).
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Desempilha value2 (topo) e depois value1. Se algum for NaN empilha
     * resultadoNaN(); senão empilha 1 se value1 > value2, -1 se value1 < value2 e 0 caso
     * contrário.
     * @exception ErroExecucao se algum dos operandos não for um double.
     */
    void executar(Interpretador& vm, Frame& frame) const override;

private:
    std::int32_t resultadoNaN_;  /**< Resultado quando há NaN. */
};

/**
 * @brief dcmpl (0x97): compara dois doubles; NaN dá -1.
 * @details Pilha: ..., value1, value2 -> ..., result. Ver ComparacaoDouble.
 */
class Dcmpl : public ComparacaoDouble {
public:
    /** @brief Cria a instrução. @details Opcode 0x97, mnemônico "dcmpl", NaN -> -1. */
    Dcmpl();
};

/**
 * @brief dcmpg (0x98): compara dois doubles; NaN dá 1.
 * @details Pilha: ..., value1, value2 -> ..., result. Ver ComparacaoDouble.
 */
class Dcmpg : public ComparacaoDouble {
public:
    /** @brief Cria a instrução. @details Opcode 0x98, mnemônico "dcmpg", NaN -> 1. */
    Dcmpg();
};

} // namespace jvm

#endif // JVM_INSTR_CONVERSOES_HPP
