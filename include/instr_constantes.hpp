/**
 * @file instr_constantes.hpp
 * @brief Família "constantes e pilha": nop, constantes, bipush/sipush, ldc* e operações de pilha.
 *
 * Opcodes desta família (JVMS SE 8, cap. 6):
 *
 * | Opcode | Mnemônico | Classe | Pilha |
 * |---|---|---|---|
 * | 0x00 | nop | Nop | sem mudança |
 * | 0x01 | aconst_null | AconstNull | ... -> ..., null |
 * | 0x02-0x08 | iconst_m1..iconst_5 | IconstM1, Iconst0..Iconst5 | ... -> ..., int |
 * | 0x09-0x0A | lconst_0, lconst_1 | Lconst0, Lconst1 | ... -> ..., long |
 * | 0x0B-0x0D | fconst_0..fconst_2 | Fconst0, Fconst1, Fconst2 | ... -> ..., float |
 * | 0x0E-0x0F | dconst_0, dconst_1 | Dconst0, Dconst1 | ... -> ..., double |
 * | 0x10 | bipush | Bipush | ... -> ..., int |
 * | 0x11 | sipush | Sipush | ... -> ..., int |
 * | 0x12 | ldc | Ldc | ... -> ..., value |
 * | 0x13 | ldc_w | LdcW | ... -> ..., value |
 * | 0x14 | ldc2_w | Ldc2W | ... -> ..., value (long/double) |
 * | 0x57 | pop | Pop | ..., value -> ... |
 * | 0x58 | pop2 | Pop2 | descarta dois slots |
 * | 0x59 | dup | Dup | ..., value -> ..., value, value |
 * | 0x5A-0x5B | dup_x1, dup_x2 | DupX1, DupX2 | duplica e insere abaixo |
 * | 0x5C | dup2 | Dup2 | ver a classe |
 * | 0x5D-0x5E | dup2_x1, dup2_x2 | Dup2X1, Dup2X2 | duplica dois slots e insere abaixo |
 * | 0x5F | swap | Swap | troca dois valores de categoria 1 |
 *
 * As constantes implícitas de cada tipo compartilham uma classe-base intermediária
 * (InstrucaoConstanteInt, InstrucaoConstanteLong, InstrucaoConstanteFloat,
 * InstrucaoConstanteDouble) que guarda o valor a empilhar; cada opcode continua sendo uma
 * classe concreta própria. As operações de pilha respeitam as categorias dos valores.
 */
#ifndef JVM_INSTR_CONSTANTES_HPP
#define JVM_INSTR_CONSTANTES_HPP

#include <cstdint>

#include "instrucao.hpp"
#include "value.hpp"

namespace jvm {

// ====================================================================== nop / aconst_null

/**
 * @brief nop (0x00): não faz nada.
 * @details Pilha: sem mudança. Sem operandos.
 */
class Nop : public Instrucao {
public:
    /** @brief Cria a instrução nop. @details Opcode 0x00. */
    Nop();
    /**
     * @brief Executa nop.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual (não usado).
     * @details Não altera pilha, locais nem pc (o pc já aponta para a próxima instrução).
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief aconst_null (0x01): empilha a referência null.
 * @details Pilha: ... -> ..., null. Sem operandos.
 */
class AconstNull : public Instrucao {
public:
    /** @brief Cria a instrução aconst_null. @details Opcode 0x01. */
    AconstNull();
    /**
     * @brief Executa aconst_null.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Empilha uma referência com valor REFERENCIA_NULA.
     * @exception ErroExecucao se max_stack for excedido.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

// ====================================================================== iconst_*

/**
 * @brief Base das instruções iconst_\<i\>: empilha um int fixo.
 * @details Pilha: ... -> ..., valor. Sem operandos. O valor é guardado na instância
 * (definido pela classe concreta).
 */
class InstrucaoConstanteInt : public Instrucao {
public:
    /**
     * @brief Executa iconst_\<i\>.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Empilha o int guardado em valor_.
     * @exception ErroExecucao se max_stack for excedido.
     */
    void executar(Interpretador& vm, Frame& frame) const override;

protected:
    /**
     * @brief Cria a instrução.
     * @param[in] opcode opcode (0x02 a 0x08).
     * @param[in] mnemonico mnemônico oficial.
     * @param[in] valor int a empilhar (-1 a 5).
     * @details Usado só pelas classes concretas.
     */
    InstrucaoConstanteInt(u1 opcode, const char* mnemonico, s4 valor);

private:
    s4 valor_;  /**< Valor empilhado. */
};

/** @brief iconst_m1 (0x02): empilha o int -1. @details Pilha: ... -> ..., -1. */
class IconstM1 : public InstrucaoConstanteInt {
public:
    /** @brief Cria a instrução iconst_m1. @details Opcode 0x02, valor -1. */
    IconstM1();
};

/** @brief iconst_0 (0x03): empilha o int 0. @details Pilha: ... -> ..., 0. */
class Iconst0 : public InstrucaoConstanteInt {
public:
    /** @brief Cria a instrução iconst_0. @details Opcode 0x03, valor 0. */
    Iconst0();
};

/** @brief iconst_1 (0x04): empilha o int 1. @details Pilha: ... -> ..., 1. */
class Iconst1 : public InstrucaoConstanteInt {
public:
    /** @brief Cria a instrução iconst_1. @details Opcode 0x04, valor 1. */
    Iconst1();
};

/** @brief iconst_2 (0x05): empilha o int 2. @details Pilha: ... -> ..., 2. */
class Iconst2 : public InstrucaoConstanteInt {
public:
    /** @brief Cria a instrução iconst_2. @details Opcode 0x05, valor 2. */
    Iconst2();
};

/** @brief iconst_3 (0x06): empilha o int 3. @details Pilha: ... -> ..., 3. */
class Iconst3 : public InstrucaoConstanteInt {
public:
    /** @brief Cria a instrução iconst_3. @details Opcode 0x06, valor 3. */
    Iconst3();
};

/** @brief iconst_4 (0x07): empilha o int 4. @details Pilha: ... -> ..., 4. */
class Iconst4 : public InstrucaoConstanteInt {
public:
    /** @brief Cria a instrução iconst_4. @details Opcode 0x07, valor 4. */
    Iconst4();
};

/** @brief iconst_5 (0x08): empilha o int 5. @details Pilha: ... -> ..., 5. */
class Iconst5 : public InstrucaoConstanteInt {
public:
    /** @brief Cria a instrução iconst_5. @details Opcode 0x08, valor 5. */
    Iconst5();
};

// ====================================================================== lconst_*

/**
 * @brief Base das instruções lconst_<l>: empilha um long fixo.
 * @details Pilha: ... -> ..., valor (ocupa 2 slots). Sem operandos.
 */
class InstrucaoConstanteLong : public Instrucao {
public:
    /**
     * @brief Executa lconst_<l>.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Empilha o long guardado em valor_.
     * @exception ErroExecucao se max_stack for excedido.
     */
    void executar(Interpretador& vm, Frame& frame) const override;

protected:
    /**
     * @brief Cria a instrução.
     * @param[in] opcode opcode (0x09 ou 0x0A).
     * @param[in] mnemonico mnemônico oficial.
     * @param[in] valor long a empilhar (0 ou 1).
     * @details Usado só pelas classes concretas.
     */
    InstrucaoConstanteLong(u1 opcode, const char* mnemonico, std::int64_t valor);

private:
    std::int64_t valor_;  /**< Valor empilhado. */
};

/** @brief lconst_0 (0x09): empilha o long 0. @details Pilha: ... -> ..., 0L. */
class Lconst0 : public InstrucaoConstanteLong {
public:
    /** @brief Cria a instrução lconst_0. @details Opcode 0x09, valor 0L. */
    Lconst0();
};

/** @brief lconst_1 (0x0A): empilha o long 1. @details Pilha: ... -> ..., 1L. */
class Lconst1 : public InstrucaoConstanteLong {
public:
    /** @brief Cria a instrução lconst_1. @details Opcode 0x0A, valor 1L. */
    Lconst1();
};

// ====================================================================== fconst_*

/**
 * @brief Base das instruções fconst_<f>: empilha um float fixo.
 * @details Pilha: ... -> ..., valor. Sem operandos.
 */
class InstrucaoConstanteFloat : public Instrucao {
public:
    /**
     * @brief Executa fconst_<f>.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Empilha o float guardado em valor_.
     * @exception ErroExecucao se max_stack for excedido.
     */
    void executar(Interpretador& vm, Frame& frame) const override;

protected:
    /**
     * @brief Cria a instrução.
     * @param[in] opcode opcode (0x0B a 0x0D).
     * @param[in] mnemonico mnemônico oficial.
     * @param[in] valor float a empilhar (0.0f, 1.0f ou 2.0f).
     * @details Usado só pelas classes concretas.
     */
    InstrucaoConstanteFloat(u1 opcode, const char* mnemonico, float valor);

private:
    float valor_;  /**< Valor empilhado. */
};

/** @brief fconst_0 (0x0B): empilha o float 0.0. @details Pilha: ... -> ..., 0.0f. */
class Fconst0 : public InstrucaoConstanteFloat {
public:
    /** @brief Cria a instrução fconst_0. @details Opcode 0x0B, valor +0.0f. */
    Fconst0();
};

/** @brief fconst_1 (0x0C): empilha o float 1.0. @details Pilha: ... -> ..., 1.0f. */
class Fconst1 : public InstrucaoConstanteFloat {
public:
    /** @brief Cria a instrução fconst_1. @details Opcode 0x0C, valor 1.0f. */
    Fconst1();
};

/** @brief fconst_2 (0x0D): empilha o float 2.0. @details Pilha: ... -> ..., 2.0f. */
class Fconst2 : public InstrucaoConstanteFloat {
public:
    /** @brief Cria a instrução fconst_2. @details Opcode 0x0D, valor 2.0f. */
    Fconst2();
};

// ====================================================================== dconst_*

/**
 * @brief Base das instruções dconst_<d>: empilha um double fixo.
 * @details Pilha: ... -> ..., valor (ocupa 2 slots). Sem operandos.
 */
class InstrucaoConstanteDouble : public Instrucao {
public:
    /**
     * @brief Executa dconst_<d>.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Empilha o double guardado em valor_.
     * @exception ErroExecucao se max_stack for excedido.
     */
    void executar(Interpretador& vm, Frame& frame) const override;

protected:
    /**
     * @brief Cria a instrução.
     * @param[in] opcode opcode (0x0E ou 0x0F).
     * @param[in] mnemonico mnemônico oficial.
     * @param[in] valor double a empilhar (0.0 ou 1.0).
     * @details Usado só pelas classes concretas.
     */
    InstrucaoConstanteDouble(u1 opcode, const char* mnemonico, double valor);

private:
    double valor_;  /**< Valor empilhado. */
};

/** @brief dconst_0 (0x0E): empilha o double 0.0. @details Pilha: ... -> ..., 0.0. */
class Dconst0 : public InstrucaoConstanteDouble {
public:
    /** @brief Cria a instrução dconst_0. @details Opcode 0x0E, valor +0.0. */
    Dconst0();
};

/** @brief dconst_1 (0x0F): empilha o double 1.0. @details Pilha: ... -> ..., 1.0. */
class Dconst1 : public InstrucaoConstanteDouble {
public:
    /** @brief Cria a instrução dconst_1. @details Opcode 0x0F, valor 1.0. */
    Dconst1();
};

// ====================================================================== bipush / sipush

/**
 * @brief bipush (0x10): empilha um byte imediato estendido para int.
 * @details Formato: bipush byte. Pilha: ... -> ..., value.
 */
class Bipush : public Instrucao {
public:
    /** @brief Cria a instrução bipush. @details Opcode 0x10. */
    Bipush();
    /**
     * @brief Executa bipush.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Lê o operando com readS1() (s1, com sinal) e empilha o valor estendido com
     * sinal para int (por exemplo 0xFF vira -1).
     * @exception ErroExecucao se o code[] acabar ou max_stack for excedido.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief sipush (0x11): empilha um short imediato estendido para int.
 * @details Formato: sipush byte1 byte2. Pilha: ... -> ..., value.
 */
class Sipush : public Instrucao {
public:
    /** @brief Cria a instrução sipush. @details Opcode 0x11. */
    Sipush();
    /**
     * @brief Executa sipush.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Lê o operando com readS2() ((byte1 << 8) | byte2, com sinal) e empilha o
     * valor estendido com sinal para int.
     * @exception ErroExecucao se o code[] acabar ou max_stack for excedido.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

// ====================================================================== ldc / ldc_w / ldc2_w

/**
 * @brief ldc (0x12): empilha uma constante de categoria 1 do constant pool (índice u1).
 * @details Formato: ldc index. Pilha: ... -> ..., value. A constante pode ser
 * CONSTANT_Integer, CONSTANT_Float ou CONSTANT_String.
 */
class Ldc : public Instrucao {
public:
    /** @brief Cria a instrução ldc. @details Opcode 0x12. */
    Ldc();
    /**
     * @brief Executa ldc.
     * @param[in,out] vm interpretador (resolve a constante).
     * @param[in,out] frame frame atual.
     * @details Lê o índice (u1) e chama vm.carregarConstante(frame, indice, false), que
     * empilha o int, o float ou a referência para a String internada.
     * @exception ErroExecucao se o code[] acabar ou a constante não for de categoria 1 suportada.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief ldc_w (0x13): como ldc, com índice largo (u2).
 * @details Formato: ldc_w indexbyte1 indexbyte2. Pilha: ... -> ..., value.
 */
class LdcW : public Instrucao {
public:
    /** @brief Cria a instrução ldc_w. @details Opcode 0x13. */
    LdcW();
    /**
     * @brief Executa ldc_w.
     * @param[in,out] vm interpretador (resolve a constante).
     * @param[in,out] frame frame atual.
     * @details Lê o índice (u2) e chama vm.carregarConstante(frame, indice, false).
     * @exception ErroExecucao se o code[] acabar ou a constante não for de categoria 1 suportada.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief ldc2_w (0x14): empilha um long ou double do constant pool (índice u2).
 * @details Formato: ldc2_w indexbyte1 indexbyte2. Pilha: ... -> ..., value (2 slots).
 * A constante deve ser CONSTANT_Long ou CONSTANT_Double.
 */
class Ldc2W : public Instrucao {
public:
    /** @brief Cria a instrução ldc2_w. @details Opcode 0x14. */
    Ldc2W();
    /**
     * @brief Executa ldc2_w.
     * @param[in,out] vm interpretador (resolve a constante).
     * @param[in,out] frame frame atual.
     * @details Lê o índice (u2) e chama vm.carregarConstante(frame, indice, true).
     * @exception ErroExecucao se o code[] acabar ou a constante não for Long/Double.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

// ====================================================================== pop / dup / dup2

/**
 * @brief pop (0x57): descarta o valor de categoria 1 do topo.
 * @details Pilha: ..., value -> ... (value não pode ser long/double).
 */
class Pop : public Instrucao {
public:
    /** @brief Cria a instrução pop. @details Opcode 0x57. */
    Pop();
    /**
     * @brief Executa pop.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Confere com topIsCategory2() que o topo é de categoria 1 e desempilha.
     * @exception ErroExecucao se a pilha estiver vazia ou o topo for long/double
     *            (bytecode inválido: o compilador usaria pop2).
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/** @brief pop2 (0x58): remove um valor de categoria 2 ou dois de categoria 1. */
class Pop2 : public Instrucao {
public:
    Pop2();
    void executar(Interpretador& vm, Frame& frame) const override;
};

/** @brief dup_x1 (0x5A): duplica o topo de categoria 1 abaixo de outro valor de categoria 1. */
class DupX1 : public Instrucao {
public:
    DupX1();
    void executar(Interpretador& vm, Frame& frame) const override;
};

/** @brief dup_x2 (0x5B): duplica o topo de categoria 1 abaixo de dois slots válidos. */
class DupX2 : public Instrucao {
public:
    DupX2();
    void executar(Interpretador& vm, Frame& frame) const override;
};

/** @brief dup2_x1 (0x5D): duplica os dois slots do topo abaixo de um valor de categoria 1. */
class Dup2X1 : public Instrucao {
public:
    Dup2X1();
    void executar(Interpretador& vm, Frame& frame) const override;
};

/** @brief dup2_x2 (0x5E): duplica os dois slots do topo abaixo de outros dois slots válidos. */
class Dup2X2 : public Instrucao {
public:
    Dup2X2();
    void executar(Interpretador& vm, Frame& frame) const override;
};

/** @brief swap (0x5F): troca os dois valores de categoria 1 do topo. */
class Swap : public Instrucao {
public:
    Swap();
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief dup (0x59): duplica o valor de categoria 1 do topo.
 * @details Pilha: ..., value -> ..., value, value (value não pode ser long/double).
 */
class Dup : public Instrucao {
public:
    /** @brief Cria a instrução dup. @details Opcode 0x59. */
    Dup();
    /**
     * @brief Executa dup.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Confere que o topo é de categoria 1, lê-o com peek() e empilha uma cópia.
     * @exception ErroExecucao se a pilha estiver vazia, o topo for long/double ou
     *            max_stack for excedido.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief dup2 (0x5C): duplica os dois slots do topo.
 * @details Duas formas (JVMS 6.5 dup2):
 *  - forma 1 (dois valores de categoria 1): ..., value2, value1 -> ..., value2, value1, value2, value1;
 *  - forma 2 (um valor de categoria 2):     ..., value -> ..., value, value.
 */
class Dup2 : public Instrucao {
public:
    /** @brief Cria a instrução dup2. @details Opcode 0x5C. */
    Dup2();
    /**
     * @brief Executa dup2.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Algoritmo:
     *  1. se topIsCategory2(), forma 2: lê o long/double com peek() e o empilha de novo;
     *  2. senão, forma 1: desempilha value1; se o novo topo for de categoria 2 o bytecode é
     *     inválido (value1 e metade de um long/double); senão desempilha value2 e empilha
     *     value2, value1, value2, value1.
     * @exception ErroExecucao se faltarem valores na pilha, se a forma 1 encontrar um valor de
     *            categoria 2 em value2 ou se max_stack for excedido.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

} // namespace jvm

#endif // JVM_INSTR_CONSTANTES_HPP
