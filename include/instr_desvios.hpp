/**
 * @file instr_desvios.hpp
 * @brief Instruções de desvio e controle: if*, if_icmp*, if_acmp*, goto, jsr, ret,
 *        tableswitch, lookupswitch, ifnull, ifnonnull, goto_w e jsr_w.
 *
 * Todos os offsets de desvio são relativos ao opcode da instrução (JVMS 6.5) e são
 * aplicados com Frame::desviar(). Quando um desvio condicional não é tomado, nada mais
 * precisa ser feito: depois de ler o operando o pc já aponta para a próxima instrução.
 *
 * Hierarquia:
 *  - DesvioIntZero: compara um int com zero (ifeq, ifne, iflt, ifge, ifgt, ifle);
 *  - DesvioIntCmp: compara dois ints (if_icmpeq ... if_icmple);
 *  - DesvioRefCmp: compara duas referências (if_acmpeq, if_acmpne);
 *  - DesvioRefNulo: compara uma referência com null (ifnull, ifnonnull);
 *  - classes concretas diretas de Instrucao: Goto, GotoW, Jsr, JsrW, Ret, Tableswitch,
 *    Lookupswitch.
 */
#ifndef JVM_INSTR_DESVIOS_HPP
#define JVM_INSTR_DESVIOS_HPP

#include <cstdint>

#include "frame.hpp"
#include "instrucao.hpp"
#include "value.hpp"

namespace jvm {

class Interpretador;

// ---------------------------------------------------------------------------------------
// if<cond>: compara um int com zero
// ---------------------------------------------------------------------------------------

/**
 * @brief Base dos desvios que comparam um int com zero (ifeq, ifne, iflt, ifge, ifgt, ifle).
 *
 * @details Formato: opcode, branchbyte1, branchbyte2. Pilha: ..., value -> ...
 */
class DesvioIntZero : public Instrucao {
public:
    /**
     * @brief Cria a instrução.
     * @param[in] opcode opcode (0x99 a 0x9E).
     * @param[in] mnemonico mnemônico oficial.
     * @details Só repassa para Instrucao.
     */
    DesvioIntZero(u1 opcode, const char* mnemonico);
    /**
     * @brief Executa o desvio condicional.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Algoritmo: lê o offset s2; desempilha o int @c value; se condicao(value)
     * for verdadeira, chama frame.desviar(offset); senão o pc já está na próxima instrução.
     * @exception ErroExecucao se o topo não for int, o operando estiver truncado ou o
     *            destino do desvio sair do code[].
     */
    void executar(Interpretador& vm, Frame& frame) const override;

protected:
    /**
     * @brief Condição do desvio.
     * @param[in] valor int desempilhado.
     * @return true se o desvio deve ser tomado.
     * @details Implementada por cada opcode concreto.
     */
    virtual bool condicao(s4 valor) const = 0;
};

/**
 * @brief ifeq (0x99): desvia se value == 0.
 * @details Pilha: ..., value -> ...
 */
class Ifeq : public DesvioIntZero {
public:
    /** @brief Cria a instrução. @details Opcode 0x99. */
    Ifeq();

protected:
    /** @brief Testa value == 0. @param[in] valor int. @return true se igual a zero. @details Comparação com sinal. */
    bool condicao(s4 valor) const override;
};

/**
 * @brief ifne (0x9A): desvia se value != 0.
 * @details Pilha: ..., value -> ...
 */
class Ifne : public DesvioIntZero {
public:
    /** @brief Cria a instrução. @details Opcode 0x9A. */
    Ifne();

protected:
    /** @brief Testa value != 0. @param[in] valor int. @return true se diferente de zero. @details Comparação com sinal. */
    bool condicao(s4 valor) const override;
};

/**
 * @brief iflt (0x9B): desvia se value < 0.
 * @details Pilha: ..., value -> ...
 */
class Iflt : public DesvioIntZero {
public:
    /** @brief Cria a instrução. @details Opcode 0x9B. */
    Iflt();

protected:
    /** @brief Testa value < 0. @param[in] valor int. @return true se negativo. @details Comparação com sinal. */
    bool condicao(s4 valor) const override;
};

/**
 * @brief ifge (0x9C): desvia se value >= 0.
 * @details Pilha: ..., value -> ...
 */
class Ifge : public DesvioIntZero {
public:
    /** @brief Cria a instrução. @details Opcode 0x9C. */
    Ifge();

protected:
    /** @brief Testa value >= 0. @param[in] valor int. @return true se não negativo. @details Comparação com sinal. */
    bool condicao(s4 valor) const override;
};

/**
 * @brief ifgt (0x9D): desvia se value > 0.
 * @details Pilha: ..., value -> ...
 */
class Ifgt : public DesvioIntZero {
public:
    /** @brief Cria a instrução. @details Opcode 0x9D. */
    Ifgt();

protected:
    /** @brief Testa value > 0. @param[in] valor int. @return true se positivo. @details Comparação com sinal. */
    bool condicao(s4 valor) const override;
};

/**
 * @brief ifle (0x9E): desvia se value <= 0.
 * @details Pilha: ..., value -> ...
 */
class Ifle : public DesvioIntZero {
public:
    /** @brief Cria a instrução. @details Opcode 0x9E. */
    Ifle();

protected:
    /** @brief Testa value <= 0. @param[in] valor int. @return true se não positivo. @details Comparação com sinal. */
    bool condicao(s4 valor) const override;
};

// ---------------------------------------------------------------------------------------
// if_icmp<cond>: compara dois ints
// ---------------------------------------------------------------------------------------

/**
 * @brief Base dos desvios que comparam dois ints (if_icmpeq ... if_icmple).
 *
 * @details Formato: opcode, branchbyte1, branchbyte2. Pilha: ..., value1, value2 -> ...
 */
class DesvioIntCmp : public Instrucao {
public:
    /**
     * @brief Cria a instrução.
     * @param[in] opcode opcode (0x9F a 0xA4).
     * @param[in] mnemonico mnemônico oficial.
     * @details Só repassa para Instrucao.
     */
    DesvioIntCmp(u1 opcode, const char* mnemonico);
    /**
     * @brief Executa o desvio condicional.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Algoritmo: lê o offset s2; desempilha value2 e depois value1 (ints); se
     * condicao(value1, value2) for verdadeira, chama frame.desviar(offset).
     * @exception ErroExecucao se os operandos não forem int, o operando estiver truncado
     *            ou o destino sair do code[].
     */
    void executar(Interpretador& vm, Frame& frame) const override;

protected:
    /**
     * @brief Condição do desvio.
     * @param[in] v1 value1 (o mais fundo na pilha).
     * @param[in] v2 value2 (o topo).
     * @return true se o desvio deve ser tomado.
     * @details Implementada por cada opcode concreto.
     */
    virtual bool condicao(s4 v1, s4 v2) const = 0;
};

/**
 * @brief if_icmpeq (0x9F): desvia se value1 == value2.
 * @details Pilha: ..., value1, value2 -> ...
 */
class IfIcmpeq : public DesvioIntCmp {
public:
    /** @brief Cria a instrução. @details Opcode 0x9F. */
    IfIcmpeq();

protected:
    /** @brief Testa v1 == v2. @param[in] v1 value1. @param[in] v2 value2. @return resultado. @details Comparação com sinal. */
    bool condicao(s4 v1, s4 v2) const override;
};

/**
 * @brief if_icmpne (0xA0): desvia se value1 != value2.
 * @details Pilha: ..., value1, value2 -> ...
 */
class IfIcmpne : public DesvioIntCmp {
public:
    /** @brief Cria a instrução. @details Opcode 0xA0. */
    IfIcmpne();

protected:
    /** @brief Testa v1 != v2. @param[in] v1 value1. @param[in] v2 value2. @return resultado. @details Comparação com sinal. */
    bool condicao(s4 v1, s4 v2) const override;
};

/**
 * @brief if_icmplt (0xA1): desvia se value1 < value2.
 * @details Pilha: ..., value1, value2 -> ...
 */
class IfIcmplt : public DesvioIntCmp {
public:
    /** @brief Cria a instrução. @details Opcode 0xA1. */
    IfIcmplt();

protected:
    /** @brief Testa v1 < v2. @param[in] v1 value1. @param[in] v2 value2. @return resultado. @details Comparação com sinal. */
    bool condicao(s4 v1, s4 v2) const override;
};

/**
 * @brief if_icmpge (0xA2): desvia se value1 >= value2.
 * @details Pilha: ..., value1, value2 -> ...
 */
class IfIcmpge : public DesvioIntCmp {
public:
    /** @brief Cria a instrução. @details Opcode 0xA2. */
    IfIcmpge();

protected:
    /** @brief Testa v1 >= v2. @param[in] v1 value1. @param[in] v2 value2. @return resultado. @details Comparação com sinal. */
    bool condicao(s4 v1, s4 v2) const override;
};

/**
 * @brief if_icmpgt (0xA3): desvia se value1 > value2.
 * @details Pilha: ..., value1, value2 -> ...
 */
class IfIcmpgt : public DesvioIntCmp {
public:
    /** @brief Cria a instrução. @details Opcode 0xA3. */
    IfIcmpgt();

protected:
    /** @brief Testa v1 > v2. @param[in] v1 value1. @param[in] v2 value2. @return resultado. @details Comparação com sinal. */
    bool condicao(s4 v1, s4 v2) const override;
};

/**
 * @brief if_icmple (0xA4): desvia se value1 <= value2.
 * @details Pilha: ..., value1, value2 -> ...
 */
class IfIcmple : public DesvioIntCmp {
public:
    /** @brief Cria a instrução. @details Opcode 0xA4. */
    IfIcmple();

protected:
    /** @brief Testa v1 <= v2. @param[in] v1 value1. @param[in] v2 value2. @return resultado. @details Comparação com sinal. */
    bool condicao(s4 v1, s4 v2) const override;
};

// ---------------------------------------------------------------------------------------
// if_acmp<cond>: compara duas referências
// ---------------------------------------------------------------------------------------

/**
 * @brief Base dos desvios que comparam duas referências (if_acmpeq, if_acmpne).
 *
 * @details Formato: opcode, branchbyte1, branchbyte2. Pilha: ..., value1, value2 -> ...
 * As referências são ids da área de objetos (0 = null); igualdade de referência é
 * igualdade de id.
 */
class DesvioRefCmp : public Instrucao {
public:
    /**
     * @brief Cria a instrução.
     * @param[in] opcode opcode (0xA5 ou 0xA6).
     * @param[in] mnemonico mnemônico oficial.
     * @details Só repassa para Instrucao.
     */
    DesvioRefCmp(u1 opcode, const char* mnemonico);
    /**
     * @brief Executa o desvio condicional.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Algoritmo: lê o offset s2; desempilha value2 e value1 (referências); se
     * condicao(value1 == value2) for verdadeira, chama frame.desviar(offset).
     * @exception ErroExecucao se os operandos não forem referências, o operando estiver
     *            truncado ou o destino sair do code[].
     */
    void executar(Interpretador& vm, Frame& frame) const override;

protected:
    /**
     * @brief Condição do desvio.
     * @param[in] iguais true se value1 e value2 são a mesma referência.
     * @return true se o desvio deve ser tomado.
     * @details Implementada por cada opcode concreto.
     */
    virtual bool condicao(bool iguais) const = 0;
};

/**
 * @brief if_acmpeq (0xA5): desvia se value1 e value2 são a mesma referência.
 * @details Pilha: ..., value1, value2 -> ...
 */
class IfAcmpeq : public DesvioRefCmp {
public:
    /** @brief Cria a instrução. @details Opcode 0xA5. */
    IfAcmpeq();

protected:
    /** @brief Desvia se iguais. @param[in] iguais resultado da comparação. @return @p iguais. @details Igualdade de id. */
    bool condicao(bool iguais) const override;
};

/**
 * @brief if_acmpne (0xA6): desvia se value1 e value2 são referências diferentes.
 * @details Pilha: ..., value1, value2 -> ...
 */
class IfAcmpne : public DesvioRefCmp {
public:
    /** @brief Cria a instrução. @details Opcode 0xA6. */
    IfAcmpne();

protected:
    /** @brief Desvia se diferentes. @param[in] iguais resultado da comparação. @return !@p iguais. @details Igualdade de id. */
    bool condicao(bool iguais) const override;
};

// ---------------------------------------------------------------------------------------
// ifnull / ifnonnull
// ---------------------------------------------------------------------------------------

/**
 * @brief Base dos desvios que comparam uma referência com null (ifnull, ifnonnull).
 *
 * @details Formato: opcode, branchbyte1, branchbyte2. Pilha: ..., value -> ...
 */
class DesvioRefNulo : public Instrucao {
public:
    /**
     * @brief Cria a instrução.
     * @param[in] opcode opcode (0xC6 ou 0xC7).
     * @param[in] mnemonico mnemônico oficial.
     * @details Só repassa para Instrucao.
     */
    DesvioRefNulo(u1 opcode, const char* mnemonico);
    /**
     * @brief Executa o desvio condicional.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Algoritmo: lê o offset s2; desempilha a referência; se
     * condicao(ref == 0) for verdadeira, chama frame.desviar(offset).
     * @exception ErroExecucao se o topo não for referência, o operando estiver truncado
     *            ou o destino sair do code[].
     */
    void executar(Interpretador& vm, Frame& frame) const override;

protected:
    /**
     * @brief Condição do desvio.
     * @param[in] nulo true se a referência é null.
     * @return true se o desvio deve ser tomado.
     * @details Implementada por cada opcode concreto.
     */
    virtual bool condicao(bool nulo) const = 0;
};

/**
 * @brief ifnull (0xC6): desvia se value é null.
 * @details Pilha: ..., value -> ...
 */
class Ifnull : public DesvioRefNulo {
public:
    /** @brief Cria a instrução. @details Opcode 0xC6. */
    Ifnull();

protected:
    /** @brief Desvia se null. @param[in] nulo referência é null. @return @p nulo. @details null é o id 0. */
    bool condicao(bool nulo) const override;
};

/**
 * @brief ifnonnull (0xC7): desvia se value não é null.
 * @details Pilha: ..., value -> ...
 */
class Ifnonnull : public DesvioRefNulo {
public:
    /** @brief Cria a instrução. @details Opcode 0xC7. */
    Ifnonnull();

protected:
    /** @brief Desvia se não null. @param[in] nulo referência é null. @return !@p nulo. @details null é o id 0. */
    bool condicao(bool nulo) const override;
};

// ---------------------------------------------------------------------------------------
// Desvios incondicionais, sub-rotinas e switches
// ---------------------------------------------------------------------------------------

/**
 * @brief goto (0xA7): desvio incondicional com offset de 16 bits.
 * @details Formato: opcode, branchbyte1, branchbyte2. Pilha: sem alteração.
 */
class Goto : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0xA7. */
    Goto();
    /**
     * @brief Executa o goto.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Lê o offset s2 e chama frame.desviar(offset).
     * @exception ErroExecucao se o operando estiver truncado ou o destino sair do code[].
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief goto_w (0xC8): desvio incondicional com offset de 32 bits.
 * @details Formato: opcode, branchbyte1..4. Pilha: sem alteração.
 */
class GotoW : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0xC8. */
    GotoW();
    /**
     * @brief Executa o goto_w.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Lê o offset s4 e chama frame.desviar(offset).
     * @exception ErroExecucao se o operando estiver truncado ou o destino sair do code[].
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief jsr (0xA8): salta para uma sub-rotina, empilhando o endereço de retorno.
 * @details Formato: opcode, branchbyte1, branchbyte2. Pilha: ... -> ..., address
 */
class Jsr : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0xA8. */
    Jsr();
    /**
     * @brief Executa o jsr.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Lê o offset s2; empilha Value::fromReturnAddress(pc), em que pc (já depois
     * do operando) é o endereço da instrução seguinte ao jsr; chama frame.desviar(offset).
     * @exception ErroExecucao se o operando estiver truncado, a pilha estourar ou o
     *            destino sair do code[].
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief jsr_w (0xC9): como jsr, com offset de 32 bits.
 * @details Formato: opcode, branchbyte1..4. Pilha: ... -> ..., address
 */
class JsrW : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0xC9. */
    JsrW();
    /**
     * @brief Executa o jsr_w.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Lê o offset s4; empilha o returnAddress da instrução seguinte; chama
     * frame.desviar(offset).
     * @exception ErroExecucao se o operando estiver truncado, a pilha estourar ou o
     *            destino sair do code[].
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief ret (0xA9): retorna de uma sub-rotina para o endereço guardado numa local.
 * @details Formato: opcode, index (u1). Pilha: sem alteração. A forma "wide ret"
 * (índice u2) é tratada pela instrução wide, na família de variáveis locais.
 */
class Ret : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0xA9. */
    Ret();
    /**
     * @brief Executa o ret.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Lê o índice u1; lê a local (que deve ser um returnAddress) e faz
     * frame.setPc(endereço) (desvio absoluto).
     * @exception ErroExecucao se a local não existir, não for returnAddress ou o endereço
     *            sair do code[].
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief tableswitch (0xAA): desvio por tabela de índices contíguos.
 * @details Formato: opcode, 0-3 bytes de alinhamento, default (s4), low (s4), high (s4),
 * (high - low + 1) offsets s4. Pilha: ..., index -> ...
 */
class Tableswitch : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0xAA. */
    Tableswitch();
    /**
     * @brief Executa o tableswitch.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Algoritmo: frame.alinhar4(); lê default, low e high; confere low <= high e
     * que a tabela cabe no code[]; desempilha o int @c index. Se index < low ou
     * index > high desvia para default; senão posiciona o pc em
     * inicioTabela + 4 * (index - low) (calculado em 64 bits, sem overflow), lê esse
     * offset e desvia para ele. Nenhuma memória é alocada.
     * @exception ErroExecucao se low > high, a tabela estiver truncada, o topo não for int
     *            ou o destino sair do code[].
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief lookupswitch (0xAB): desvio por pares (chave, offset).
 * @details Formato: opcode, 0-3 bytes de alinhamento, default (s4), npairs (s4),
 * npairs pares (match s4, offset s4). Pilha: ..., key -> ...
 */
class Lookupswitch : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0xAB. */
    Lookupswitch();
    /**
     * @brief Executa o lookupswitch.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Algoritmo: frame.alinhar4(); lê default e npairs; confere npairs >= 0 e que
     * os pares cabem no code[]; desempilha o int @c key; percorre os pares em sequência
     * (busca linear, lendo cada par com readS4) até achar match == key e desvia para o
     * offset correspondente; se nenhum par casar, desvia para default.
     * @exception ErroExecucao se npairs < 0, os pares estiverem truncados, o topo não for
     *            int ou o destino sair do code[].
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

} // namespace jvm

#endif // JVM_INSTR_DESVIOS_HPP
