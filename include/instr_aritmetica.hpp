/**
 * @file instr_aritmetica.hpp
 * @brief Instruções aritméticas e lógicas da JVM (opcodes 0x60 a 0x83).
 *
 * Uma classe por opcode, todas derivadas de Instrucao: soma, subtração, multiplicação,
 * divisão, resto e negação para int, long, float e double; deslocamentos (shl, shr, ushr)
 * e operações bit a bit (and, or, xor) para int e long.
 *
 * Nas instruções binárias o topo da pilha é value2 (desempilhado primeiro) e logo abaixo
 * está value1; o resultado é sempre value1 op value2. As instruções evitam comportamento
 * indefinido do C++: int/long com estouro são calculados em uint32_t/uint64_t, MIN / -1 e
 * MIN % -1 são tratados à parte, e os deslocamentos são mascarados (& 0x1F ou & 0x3F).
 * Nenhuma instrução desta família aloca memória dinâmica.
 */
#ifndef JVM_INSTR_ARITMETICA_HPP
#define JVM_INSTR_ARITMETICA_HPP

#include "instrucao.hpp"

namespace jvm {

/**
 * @brief iadd: Soma de int (opcode 0x60).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo int.
 * result = value1 + value2, com estouro silencioso em complemento de 2 (soma feita em uint32_t).
 */
class Iadd : public Instrucao {
public:
    /**
     * @brief Cria a instrução iadd.
     * @details Registra o opcode 0x60 e o mnemônico "iadd"; nenhuma memória é alocada.
     */
    Iadd();
    /**
     * @brief Executa iadd sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = value1 + value2, com estouro silencioso em complemento de 2 (soma feita em uint32_t).
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief ladd: Soma de long (opcode 0x61).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo long.
 * result = value1 + value2, com estouro silencioso em complemento de 2 (soma feita em uint64_t).
 */
class Ladd : public Instrucao {
public:
    /**
     * @brief Cria a instrução ladd.
     * @details Registra o opcode 0x61 e o mnemônico "ladd"; nenhuma memória é alocada.
     */
    Ladd();
    /**
     * @brief Executa ladd sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = value1 + value2, com estouro silencioso em complemento de 2 (soma feita em uint64_t).
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief fadd: Soma de float (opcode 0x62).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo float.
 * Soma IEEE 754 em precisão simples (NaN e infinitos seguem o padrão).
 */
class Fadd : public Instrucao {
public:
    /**
     * @brief Cria a instrução fadd.
     * @details Registra o opcode 0x62 e o mnemônico "fadd"; nenhuma memória é alocada.
     */
    Fadd();
    /**
     * @brief Executa fadd sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details Soma IEEE 754 em precisão simples (NaN e infinitos seguem o padrão).
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief dadd: Soma de double (opcode 0x63).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo double.
 * Soma IEEE 754 em precisão dupla.
 */
class Dadd : public Instrucao {
public:
    /**
     * @brief Cria a instrução dadd.
     * @details Registra o opcode 0x63 e o mnemônico "dadd"; nenhuma memória é alocada.
     */
    Dadd();
    /**
     * @brief Executa dadd sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details Soma IEEE 754 em precisão dupla.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief isub: Subtração de int (opcode 0x64).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo int.
 * result = value1 - value2, calculado em uint32_t (estouro silencioso).
 */
class Isub : public Instrucao {
public:
    /**
     * @brief Cria a instrução isub.
     * @details Registra o opcode 0x64 e o mnemônico "isub"; nenhuma memória é alocada.
     */
    Isub();
    /**
     * @brief Executa isub sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = value1 - value2, calculado em uint32_t (estouro silencioso).
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief lsub: Subtração de long (opcode 0x65).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo long.
 * result = value1 - value2, calculado em uint64_t (estouro silencioso).
 */
class Lsub : public Instrucao {
public:
    /**
     * @brief Cria a instrução lsub.
     * @details Registra o opcode 0x65 e o mnemônico "lsub"; nenhuma memória é alocada.
     */
    Lsub();
    /**
     * @brief Executa lsub sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = value1 - value2, calculado em uint64_t (estouro silencioso).
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief fsub: Subtração de float (opcode 0x66).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo float.
 * Subtração IEEE 754 em precisão simples.
 */
class Fsub : public Instrucao {
public:
    /**
     * @brief Cria a instrução fsub.
     * @details Registra o opcode 0x66 e o mnemônico "fsub"; nenhuma memória é alocada.
     */
    Fsub();
    /**
     * @brief Executa fsub sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details Subtração IEEE 754 em precisão simples.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief dsub: Subtração de double (opcode 0x67).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo double.
 * Subtração IEEE 754 em precisão dupla.
 */
class Dsub : public Instrucao {
public:
    /**
     * @brief Cria a instrução dsub.
     * @details Registra o opcode 0x67 e o mnemônico "dsub"; nenhuma memória é alocada.
     */
    Dsub();
    /**
     * @brief Executa dsub sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details Subtração IEEE 754 em precisão dupla.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief imul: Multiplicação de int (opcode 0x68).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo int.
 * result = value1 * value2, calculado em uint32_t (guarda os 32 bits baixos, como o Java).
 */
class Imul : public Instrucao {
public:
    /**
     * @brief Cria a instrução imul.
     * @details Registra o opcode 0x68 e o mnemônico "imul"; nenhuma memória é alocada.
     */
    Imul();
    /**
     * @brief Executa imul sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = value1 * value2, calculado em uint32_t (guarda os 32 bits baixos, como o Java).
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief lmul: Multiplicação de long (opcode 0x69).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo long.
 * result = value1 * value2, calculado em uint64_t (guarda os 64 bits baixos).
 */
class Lmul : public Instrucao {
public:
    /**
     * @brief Cria a instrução lmul.
     * @details Registra o opcode 0x69 e o mnemônico "lmul"; nenhuma memória é alocada.
     */
    Lmul();
    /**
     * @brief Executa lmul sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = value1 * value2, calculado em uint64_t (guarda os 64 bits baixos).
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief fmul: Multiplicação de float (opcode 0x6A).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo float.
 * Multiplicação IEEE 754 em precisão simples.
 */
class Fmul : public Instrucao {
public:
    /**
     * @brief Cria a instrução fmul.
     * @details Registra o opcode 0x6A e o mnemônico "fmul"; nenhuma memória é alocada.
     */
    Fmul();
    /**
     * @brief Executa fmul sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details Multiplicação IEEE 754 em precisão simples.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief dmul: Multiplicação de double (opcode 0x6B).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo double.
 * Multiplicação IEEE 754 em precisão dupla.
 */
class Dmul : public Instrucao {
public:
    /**
     * @brief Cria a instrução dmul.
     * @details Registra o opcode 0x6B e o mnemônico "dmul"; nenhuma memória é alocada.
     */
    Dmul();
    /**
     * @brief Executa dmul sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details Multiplicação IEEE 754 em precisão dupla.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief idiv: Divisão de int (opcode 0x6C).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo int.
 * Divisão truncada em direção a zero. Divisor 0 lança ArithmeticException ("/ by zero"); Integer.MIN_VALUE / -1 resulta em Integer.MIN_VALUE (tratado à parte, pois é UB/SIGFPE em C++).
 * @exception ArithmeticException (Java, via Interpretador::lancarExcecao) se value2 == 0.
 */
class Idiv : public Instrucao {
public:
    /**
     * @brief Cria a instrução idiv.
     * @details Registra o opcode 0x6C e o mnemônico "idiv"; nenhuma memória é alocada.
     */
    Idiv();
    /**
     * @brief Executa idiv sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details Divisão truncada em direção a zero. Divisor 0 lança ArithmeticException ("/ by zero"); Integer.MIN_VALUE / -1 resulta em Integer.MIN_VALUE (tratado à parte, pois é UB/SIGFPE em C++).
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     * @exception ArithmeticException (Java, via Interpretador::lancarExcecao) se value2 == 0.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief ldiv: Divisão de long (opcode 0x6D).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo long.
 * Divisão truncada em direção a zero. Divisor 0 lança ArithmeticException ("/ by zero"); Long.MIN_VALUE / -1 resulta em Long.MIN_VALUE (tratado à parte).
 * @exception ArithmeticException (Java, via Interpretador::lancarExcecao) se value2 == 0.
 */
class Ldiv : public Instrucao {
public:
    /**
     * @brief Cria a instrução ldiv.
     * @details Registra o opcode 0x6D e o mnemônico "ldiv"; nenhuma memória é alocada.
     */
    Ldiv();
    /**
     * @brief Executa ldiv sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details Divisão truncada em direção a zero. Divisor 0 lança ArithmeticException ("/ by zero"); Long.MIN_VALUE / -1 resulta em Long.MIN_VALUE (tratado à parte).
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     * @exception ArithmeticException (Java, via Interpretador::lancarExcecao) se value2 == 0.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief fdiv: Divisão de float (opcode 0x6E).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo float.
 * Divisão IEEE 754 em precisão simples; divisão por zero dá infinito ou NaN, sem exceção.
 */
class Fdiv : public Instrucao {
public:
    /**
     * @brief Cria a instrução fdiv.
     * @details Registra o opcode 0x6E e o mnemônico "fdiv"; nenhuma memória é alocada.
     */
    Fdiv();
    /**
     * @brief Executa fdiv sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details Divisão IEEE 754 em precisão simples; divisão por zero dá infinito ou NaN, sem exceção.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief ddiv: Divisão de double (opcode 0x6F).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo double.
 * Divisão IEEE 754 em precisão dupla; divisão por zero dá infinito ou NaN, sem exceção.
 */
class Ddiv : public Instrucao {
public:
    /**
     * @brief Cria a instrução ddiv.
     * @details Registra o opcode 0x6F e o mnemônico "ddiv"; nenhuma memória é alocada.
     */
    Ddiv();
    /**
     * @brief Executa ddiv sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details Divisão IEEE 754 em precisão dupla; divisão por zero dá infinito ou NaN, sem exceção.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief irem: Resto de int (opcode 0x70).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo int.
 * result = value1 - (value1 / value2) * value2 (sinal do dividendo). Divisor 0 lança ArithmeticException; Integer.MIN_VALUE % -1 resulta em 0 (tratado à parte).
 * @exception ArithmeticException (Java, via Interpretador::lancarExcecao) se value2 == 0.
 */
class Irem : public Instrucao {
public:
    /**
     * @brief Cria a instrução irem.
     * @details Registra o opcode 0x70 e o mnemônico "irem"; nenhuma memória é alocada.
     */
    Irem();
    /**
     * @brief Executa irem sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = value1 - (value1 / value2) * value2 (sinal do dividendo). Divisor 0 lança ArithmeticException; Integer.MIN_VALUE % -1 resulta em 0 (tratado à parte).
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     * @exception ArithmeticException (Java, via Interpretador::lancarExcecao) se value2 == 0.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief lrem: Resto de long (opcode 0x71).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo long.
 * Resto com o sinal do dividendo. Divisor 0 lança ArithmeticException; Long.MIN_VALUE % -1 resulta em 0 (tratado à parte).
 * @exception ArithmeticException (Java, via Interpretador::lancarExcecao) se value2 == 0.
 */
class Lrem : public Instrucao {
public:
    /**
     * @brief Cria a instrução lrem.
     * @details Registra o opcode 0x71 e o mnemônico "lrem"; nenhuma memória é alocada.
     */
    Lrem();
    /**
     * @brief Executa lrem sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details Resto com o sinal do dividendo. Divisor 0 lança ArithmeticException; Long.MIN_VALUE % -1 resulta em 0 (tratado à parte).
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     * @exception ArithmeticException (Java, via Interpretador::lancarExcecao) se value2 == 0.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief frem: Resto de float (opcode 0x72).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo float.
 * std::fmod: resto da divisão truncada, com o sinal do dividendo (igual ao % do Java, não é o IEEE remainder).
 */
class Frem : public Instrucao {
public:
    /**
     * @brief Cria a instrução frem.
     * @details Registra o opcode 0x72 e o mnemônico "frem"; nenhuma memória é alocada.
     */
    Frem();
    /**
     * @brief Executa frem sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details std::fmod: resto da divisão truncada, com o sinal do dividendo (igual ao % do Java, não é o IEEE remainder).
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief drem: Resto de double (opcode 0x73).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo double.
 * std::fmod: resto da divisão truncada, com o sinal do dividendo.
 */
class Drem : public Instrucao {
public:
    /**
     * @brief Cria a instrução drem.
     * @details Registra o opcode 0x73 e o mnemônico "drem"; nenhuma memória é alocada.
     */
    Drem();
    /**
     * @brief Executa drem sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details std::fmod: resto da divisão truncada, com o sinal do dividendo.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief ineg: Negação de int (opcode 0x74).
 *
 * @details Pilha: `..., value -> ..., result`. value e result são do tipo int.
 * result = 0 - value em uint32_t; -Integer.MIN_VALUE == Integer.MIN_VALUE.
 */
class Ineg : public Instrucao {
public:
    /**
     * @brief Cria a instrução ineg.
     * @details Registra o opcode 0x74 e o mnemônico "ineg"; nenhuma memória é alocada.
     */
    Ineg();
    /**
     * @brief Executa ineg sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = 0 - value em uint32_t; -Integer.MIN_VALUE == Integer.MIN_VALUE.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief lneg: Negação de long (opcode 0x75).
 *
 * @details Pilha: `..., value -> ..., result`. value e result são do tipo long.
 * result = 0 - value em uint64_t; -Long.MIN_VALUE == Long.MIN_VALUE.
 */
class Lneg : public Instrucao {
public:
    /**
     * @brief Cria a instrução lneg.
     * @details Registra o opcode 0x75 e o mnemônico "lneg"; nenhuma memória é alocada.
     */
    Lneg();
    /**
     * @brief Executa lneg sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = 0 - value em uint64_t; -Long.MIN_VALUE == Long.MIN_VALUE.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief fneg: Negação de float (opcode 0x76).
 *
 * @details Pilha: `..., value -> ..., result`. value e result são do tipo float.
 * result = -value: inverte o bit de sinal (inclusive de 0.0 e NaN).
 */
class Fneg : public Instrucao {
public:
    /**
     * @brief Cria a instrução fneg.
     * @details Registra o opcode 0x76 e o mnemônico "fneg"; nenhuma memória é alocada.
     */
    Fneg();
    /**
     * @brief Executa fneg sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = -value: inverte o bit de sinal (inclusive de 0.0 e NaN).
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief dneg: Negação de double (opcode 0x77).
 *
 * @details Pilha: `..., value -> ..., result`. value e result são do tipo double.
 * result = -value: inverte o bit de sinal (inclusive de 0.0 e NaN).
 */
class Dneg : public Instrucao {
public:
    /**
     * @brief Cria a instrução dneg.
     * @details Registra o opcode 0x77 e o mnemônico "dneg"; nenhuma memória é alocada.
     */
    Dneg();
    /**
     * @brief Executa dneg sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = -value: inverte o bit de sinal (inclusive de 0.0 e NaN).
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief ishl: Deslocamento à esquerda de int (opcode 0x78).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo int.
 * result = value1 << (value2 & 0x1F), feito em uint32_t.
 */
class Ishl : public Instrucao {
public:
    /**
     * @brief Cria a instrução ishl.
     * @details Registra o opcode 0x78 e o mnemônico "ishl"; nenhuma memória é alocada.
     */
    Ishl();
    /**
     * @brief Executa ishl sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = value1 << (value2 & 0x1F), feito em uint32_t.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief lshl: Deslocamento à esquerda de long (opcode 0x79).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1 é long e value2 (quantidade de deslocamento) é int; result é long.
 * value1 é long e value2 é int; result = value1 << (value2 & 0x3F), feito em uint64_t.
 */
class Lshl : public Instrucao {
public:
    /**
     * @brief Cria a instrução lshl.
     * @details Registra o opcode 0x79 e o mnemônico "lshl"; nenhuma memória é alocada.
     */
    Lshl();
    /**
     * @brief Executa lshl sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details value1 é long e value2 é int; result = value1 << (value2 & 0x3F), feito em uint64_t.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief ishr: Deslocamento aritmético à direita de int (opcode 0x7A).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo int.
 * result = value1 >> (value2 & 0x1F) com extensão de sinal, sem depender do >> de negativos do C++ (para negativo: ~((~x) >> s)).
 */
class Ishr : public Instrucao {
public:
    /**
     * @brief Cria a instrução ishr.
     * @details Registra o opcode 0x7A e o mnemônico "ishr"; nenhuma memória é alocada.
     */
    Ishr();
    /**
     * @brief Executa ishr sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = value1 >> (value2 & 0x1F) com extensão de sinal, sem depender do >> de negativos do C++ (para negativo: ~((~x) >> s)).
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief lshr: Deslocamento aritmético à direita de long (opcode 0x7B).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1 é long e value2 (quantidade de deslocamento) é int; result é long.
 * value1 é long e value2 é int; result = value1 >> (value2 & 0x3F) com extensão de sinal (para negativo: ~((~x) >> s)).
 */
class Lshr : public Instrucao {
public:
    /**
     * @brief Cria a instrução lshr.
     * @details Registra o opcode 0x7B e o mnemônico "lshr"; nenhuma memória é alocada.
     */
    Lshr();
    /**
     * @brief Executa lshr sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details value1 é long e value2 é int; result = value1 >> (value2 & 0x3F) com extensão de sinal (para negativo: ~((~x) >> s)).
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief iushr: Deslocamento lógico à direita de int (opcode 0x7C).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo int.
 * result = value1 >>> (value2 & 0x1F): shift em uint32_t, entra zero à esquerda.
 */
class Iushr : public Instrucao {
public:
    /**
     * @brief Cria a instrução iushr.
     * @details Registra o opcode 0x7C e o mnemônico "iushr"; nenhuma memória é alocada.
     */
    Iushr();
    /**
     * @brief Executa iushr sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = value1 >>> (value2 & 0x1F): shift em uint32_t, entra zero à esquerda.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief lushr: Deslocamento lógico à direita de long (opcode 0x7D).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1 é long e value2 (quantidade de deslocamento) é int; result é long.
 * value1 é long e value2 é int; result = value1 >>> (value2 & 0x3F) em uint64_t.
 */
class Lushr : public Instrucao {
public:
    /**
     * @brief Cria a instrução lushr.
     * @details Registra o opcode 0x7D e o mnemônico "lushr"; nenhuma memória é alocada.
     */
    Lushr();
    /**
     * @brief Executa lushr sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details value1 é long e value2 é int; result = value1 >>> (value2 & 0x3F) em uint64_t.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief iand: E bit a bit de int (opcode 0x7E).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo int.
 * result = value1 & value2.
 */
class Iand : public Instrucao {
public:
    /**
     * @brief Cria a instrução iand.
     * @details Registra o opcode 0x7E e o mnemônico "iand"; nenhuma memória é alocada.
     */
    Iand();
    /**
     * @brief Executa iand sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = value1 & value2.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief land: E bit a bit de long (opcode 0x7F).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo long.
 * result = value1 & value2.
 */
class Land : public Instrucao {
public:
    /**
     * @brief Cria a instrução land.
     * @details Registra o opcode 0x7F e o mnemônico "land"; nenhuma memória é alocada.
     */
    Land();
    /**
     * @brief Executa land sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = value1 & value2.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief ior: OU bit a bit de int (opcode 0x80).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo int.
 * result = value1 | value2.
 */
class Ior : public Instrucao {
public:
    /**
     * @brief Cria a instrução ior.
     * @details Registra o opcode 0x80 e o mnemônico "ior"; nenhuma memória é alocada.
     */
    Ior();
    /**
     * @brief Executa ior sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = value1 | value2.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief lor: OU bit a bit de long (opcode 0x81).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo long.
 * result = value1 | value2.
 */
class Lor : public Instrucao {
public:
    /**
     * @brief Cria a instrução lor.
     * @details Registra o opcode 0x81 e o mnemônico "lor"; nenhuma memória é alocada.
     */
    Lor();
    /**
     * @brief Executa lor sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = value1 | value2.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief ixor: OU exclusivo bit a bit de int (opcode 0x82).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo int.
 * result = value1 ^ value2.
 */
class Ixor : public Instrucao {
public:
    /**
     * @brief Cria a instrução ixor.
     * @details Registra o opcode 0x82 e o mnemônico "ixor"; nenhuma memória é alocada.
     */
    Ixor();
    /**
     * @brief Executa ixor sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = value1 ^ value2.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief lxor: OU exclusivo bit a bit de long (opcode 0x83).
 *
 * @details Pilha: `..., value1, value2 -> ..., result`. value1, value2 e result são do tipo long.
 * result = value1 ^ value2.
 */
class Lxor : public Instrucao {
public:
    /**
     * @brief Cria a instrução lxor.
     * @details Registra o opcode 0x83 e o mnemônico "lxor"; nenhuma memória é alocada.
     */
    Lxor();
    /**
     * @brief Executa lxor sobre a pilha de operandos do frame atual.
     * @param[in,out] vm interpretador (usado para lançar exceções Java).
     * @param[in,out] frame frame atual (pilha de operandos).
     * @details result = value1 ^ value2.
     * @exception ErroExecucao se os tipos da pilha não forem os esperados.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

} // namespace jvm

#endif // JVM_INSTR_ARITMETICA_HPP
