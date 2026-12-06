/**
 * @file instr_objetos.hpp
 * @brief Instruções de objetos e métodos: returns, get/put field/static, invokes e new.
 *
 * Estas instruções são finas de propósito: elas só leem os operandos do bytecode,
 * conferem o tipo do valor (nos returns) e delegam ao núcleo (Interpretador), que faz a
 * resolução simbólica no constant pool, a inicialização de classes (&lt;clinit&gt;), o
 * despacho virtual, a simulação da API Java e a troca de frames. Como invocações,
 * retornos, acessos a estáticos e new podem trocar o frame atual, nenhuma delas usa
 * @p frame depois de chamar o núcleo.
 *
 * | Opcode | Classe | Efeito na pilha |
 * |---|---|---|
 * | 0xAC ireturn | Ireturn | ..., value -> [vazia] (value no chamador) |
 * | 0xAD lreturn | Lreturn | ..., value -> [vazia] |
 * | 0xAE freturn | Freturn | ..., value -> [vazia] |
 * | 0xAF dreturn | Dreturn | ..., value -> [vazia] |
 * | 0xB0 areturn | Areturn | ..., objectref -> [vazia] |
 * | 0xB1 return | Return | ... -> [vazia] |
 * | 0xB2 getstatic | Getstatic | ... -> ..., value |
 * | 0xB3 putstatic | Putstatic | ..., value -> ... |
 * | 0xB4 getfield | Getfield | ..., objectref -> ..., value |
 * | 0xB5 putfield | Putfield | ..., objectref, value -> ... |
 * | 0xB6 invokevirtual | Invokevirtual | ..., objectref, [arg1, ...] -> ... [, result] |
 * | 0xB7 invokespecial | Invokespecial | ..., objectref, [arg1, ...] -> ... [, result] |
 * | 0xB8 invokestatic | Invokestatic | ..., [arg1, ...] -> ... [, result] |
 * | 0xB9 invokeinterface | Invokeinterface | ..., objectref, [arg1, ...] -> ... [, result] |
 * | 0xBB new | New | ... -> ..., objectref |
 */
#ifndef JVM_INSTR_OBJETOS_HPP
#define JVM_INSTR_OBJETOS_HPP

#include "instrucao.hpp"
#include "interpretador.hpp"
#include "tipos.hpp"
#include "value.hpp"

namespace jvm {

// ====================================================================== returns

/**
 * @brief Base de ireturn, lreturn, freturn, dreturn e areturn (retorno com valor).
 *
 * @details Guarda o tipo do Value que a instrução espera no topo da pilha.
 */
class InstrucaoRetornoValor : public Instrucao {
public:
    /**
     * @brief Cria a instrução.
     * @param[in] opcode opcode.
     * @param[in] mnemonico mnemônico.
     * @param[in] tipo tipo do valor de retorno (INT, LONG, FLOAT, DOUBLE ou REFERENCE).
     * @details Não aloca memória.
     */
    InstrucaoRetornoValor(u1 opcode, const char* mnemonico, Value::Type tipo);
    /**
     * @brief Desempilha o valor de retorno e encerra o método.
     * @param[in,out] vm interpretador.
     * @param[in,out] frame frame do método que retorna (não é usado depois do retorno).
     * @details Algoritmo: valor = pop(); confere o tipo; vm.retornar(frame, &valor), que
     * desempilha o frame e empilha o valor no chamador (ou o entrega à chamada aninhada
     * feita pela biblioteca simulada).
     * @exception ErroExecucao se o valor do topo não for do tipo da instrução.
     */
    void executar(Interpretador& vm, Frame& frame) const override;

private:
    Value::Type tipo_;  /**< Tipo esperado do valor de retorno. */
};

/** @brief ireturn (0xAC): retorna um int (também boolean, byte, char, short). @details Pilha: ..., value -> [vazia]; value vai para o chamador. */
class Ireturn : public InstrucaoRetornoValor {
public:
    /** @brief Cria a instrução. @details Valor INT. */
    Ireturn();
};

/** @brief lreturn (0xAD): retorna um long. @details Pilha: ..., value -> [vazia]; value (categoria 2) vai para o chamador. */
class Lreturn : public InstrucaoRetornoValor {
public:
    /** @brief Cria a instrução. @details Valor LONG. */
    Lreturn();
};

/** @brief freturn (0xAE): retorna um float. @details Pilha: ..., value -> [vazia]; value vai para o chamador. */
class Freturn : public InstrucaoRetornoValor {
public:
    /** @brief Cria a instrução. @details Valor FLOAT. */
    Freturn();
};

/** @brief dreturn (0xAF): retorna um double. @details Pilha: ..., value -> [vazia]; value (categoria 2) vai para o chamador. */
class Dreturn : public InstrucaoRetornoValor {
public:
    /** @brief Cria a instrução. @details Valor DOUBLE. */
    Dreturn();
};

/** @brief areturn (0xB0): retorna uma referência. @details Pilha: ..., objectref -> [vazia]; objectref vai para o chamador. */
class Areturn : public InstrucaoRetornoValor {
public:
    /** @brief Cria a instrução. @details Valor REFERENCE. */
    Areturn();
};

/**
 * @brief return (0xB1): retorna de um método void.
 * @details Pilha: ... -> [vazia]. Também encerra &lt;init&gt; e &lt;clinit&gt;.
 */
class Return : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0xB1. */
    Return();
    /**
     * @brief Encerra o método sem valor de retorno.
     * @param[in,out] vm interpretador.
     * @param[in,out] frame frame do método que retorna.
     * @details Chama vm.retornar(frame, nullptr), que desempilha o frame.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

// ====================================================================== campos

/**
 * @brief Base de getstatic, putstatic, getfield e putfield.
 *
 * @details Operando: u2 índice de CONSTANT_Fieldref. A resolução do campo (classe dona,
 * slot e descritor), a inicialização da classe nos estáticos, o NullPointerException nos
 * de instância e o caso especial System.out/System.err ficam em
 * Interpretador::acessarCampo().
 */
class InstrucaoCampo : public Instrucao {
public:
    /**
     * @brief Cria a instrução.
     * @param[in] opcode opcode.
     * @param[in] mnemonico mnemônico.
     * @param[in] modo tipo de acesso (GET_STATIC, PUT_STATIC, GET_FIELD ou PUT_FIELD).
     * @details Não aloca memória.
     */
    InstrucaoCampo(u1 opcode, const char* mnemonico, AcessoCampo modo);
    /**
     * @brief Lê o índice do Fieldref e delega o acesso ao núcleo.
     * @param[in,out] vm interpretador.
     * @param[in,out] frame frame atual (não é usado depois da chamada: getstatic e
     *            putstatic podem empilhar frames de &lt;clinit&gt;).
     * @details Algoritmo: indice = readU2(); vm.acessarCampo(frame, indice, modo).
     */
    void executar(Interpretador& vm, Frame& frame) const override;

private:
    AcessoCampo modo_;  /**< Tipo de acesso. */
};

/** @brief getstatic (0xB2): lê um campo estático. @details Operando: u2 índice de Fieldref. Pilha: ... -> ..., value. Inicializa a classe se preciso. */
class Getstatic : public InstrucaoCampo {
public:
    /** @brief Cria a instrução. @details Modo GET_STATIC. */
    Getstatic();
};

/** @brief putstatic (0xB3): grava um campo estático. @details Operando: u2 índice de Fieldref. Pilha: ..., value -> .... Inicializa a classe se preciso. */
class Putstatic : public InstrucaoCampo {
public:
    /** @brief Cria a instrução. @details Modo PUT_STATIC. */
    Putstatic();
};

/** @brief getfield (0xB4): lê um campo de instância. @details Operando: u2 índice de Fieldref. Pilha: ..., objectref -> ..., value. NullPointerException se objectref for null. */
class Getfield : public InstrucaoCampo {
public:
    /** @brief Cria a instrução. @details Modo GET_FIELD. */
    Getfield();
};

/** @brief putfield (0xB5): grava um campo de instância. @details Operando: u2 índice de Fieldref. Pilha: ..., objectref, value -> .... NullPointerException se objectref for null. */
class Putfield : public InstrucaoCampo {
public:
    /** @brief Cria a instrução. @details Modo PUT_FIELD. */
    Putfield();
};

// ====================================================================== invocações

/**
 * @brief Base de invokevirtual, invokespecial e invokestatic.
 *
 * @details Operando: u2 índice de CONSTANT_Methodref (ou InterfaceMethodref). A seleção
 * do método, o NullPointerException, o novo frame e a simulação dos métodos da API ficam
 * em Interpretador::invocar().
 */
class InstrucaoInvocacao : public Instrucao {
public:
    /**
     * @brief Cria a instrução.
     * @param[in] opcode opcode.
     * @param[in] mnemonico mnemônico.
     * @param[in] tipo tipo de invocação.
     * @details Não aloca memória.
     */
    InstrucaoInvocacao(u1 opcode, const char* mnemonico, TipoInvocacao tipo);
    /**
     * @brief Lê o índice do Methodref e delega a invocação ao núcleo.
     * @param[in,out] vm interpretador.
     * @param[in,out] frame frame atual (os argumentos estão no topo da pilha de
     *            operandos; não é usado depois da chamada).
     * @details Algoritmo: indice = readU2(); vm.invocar(frame, indice, tipo).
     */
    void executar(Interpretador& vm, Frame& frame) const override;

protected:
    /**
     * @brief Tipo de invocação desta instrução.
     * @return o TipoInvocacao passado ao construtor.
     * @details Usado por Invokeinterface, que lê operandos extras.
     */
    TipoInvocacao tipo() const;

private:
    TipoInvocacao tipo_;  /**< Tipo de invocação. */
};

/**
 * @brief invokevirtual (0xB6): chama método de instância com despacho pela classe real do objeto.
 * @details Operando: u2 índice de Methodref. Pilha: ..., objectref, [arg1, [arg2 ...]] -> ...
 * (mais o resultado, se o método não for void, quando ele retornar).
 */
class Invokevirtual : public InstrucaoInvocacao {
public:
    /** @brief Cria a instrução. @details Tipo INVOCA_VIRTUAL. */
    Invokevirtual();
};

/**
 * @brief invokespecial (0xB7): chama construtor, método privado ou método da superclasse.
 * @details Operando: u2 índice de Methodref. Pilha: ..., objectref, [arg1, [arg2 ...]] -> ...
 * (sem despacho virtual).
 */
class Invokespecial : public InstrucaoInvocacao {
public:
    /** @brief Cria a instrução. @details Tipo INVOCA_ESPECIAL. */
    Invokespecial();
};

/**
 * @brief invokestatic (0xB8): chama método de classe (static).
 * @details Operando: u2 índice de Methodref. Pilha: ..., [arg1, [arg2 ...]] -> ...
 * Inicializa a classe se preciso.
 */
class Invokestatic : public InstrucaoInvocacao {
public:
    /** @brief Cria a instrução. @details Tipo INVOCA_ESTATICA. */
    Invokestatic();
};

/**
 * @brief invokeinterface (0xB9): chama método de interface.
 * @details Operandos: u2 índice de InterfaceMethodref, u1 count (slots dos argumentos
 * incluindo o objectref, != 0) e u1 zero (sempre 0). Pilha: ..., objectref,
 * [arg1, [arg2 ...]] -> ... (despacho pela classe real do objeto).
 */
class Invokeinterface : public InstrucaoInvocacao {
public:
    /** @brief Cria a instrução. @details Tipo INVOCA_INTERFACE. */
    Invokeinterface();
    /**
     * @brief Lê os três operandos e delega a invocação ao núcleo.
     * @param[in,out] vm interpretador.
     * @param[in,out] frame frame atual (não é usado depois da chamada).
     * @details Algoritmo: indice = readU2(); count = readU1(); zero = readU1();
     * confere count != 0 e zero == 0 (JVMS 6.5.invokeinterface); vm.invocar(frame,
     * indice, INVOCA_INTERFACE). O count é redundante (o núcleo usa o descritor).
     * @exception ErroExecucao se count == 0 ou o quarto byte não for zero.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

// ====================================================================== new

/**
 * @brief new (0xBB): cria um objeto (campos com os valores padrão).
 * @details Operando: u2 índice de CONSTANT_Class. Pilha: ... -> ..., objectref (o
 * construtor é chamado depois, por invokespecial &lt;init&gt;).
 */
class New : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0xBB. */
    New();
    /**
     * @brief Lê o índice da classe e delega a criação ao núcleo.
     * @param[in,out] vm interpretador.
     * @param[in,out] frame frame atual (não é usado depois da chamada: a classe pode
     *            precisar de &lt;clinit&gt;).
     * @details Algoritmo: indice = readU2(); vm.criarObjeto(frame, indice), que inicializa
     * a classe, lança InstantiationError para interfaces e classes abstratas e empilha a
     * referência.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

} // namespace jvm

#endif // JVM_INSTR_OBJETOS_HPP
