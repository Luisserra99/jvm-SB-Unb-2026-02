/**
 * @file instr_locais.hpp
 * @brief Instruções de variáveis locais: loads, stores, iinc e wide.
 *
 * Família "variáveis locais" (ver a tabela em instrucao.hpp):
 *  - loads com índice u1 (iload, lload, fload, dload, aload: 0x15-0x19) e implícitos
 *    (xload_0..xload_3: 0x1A-0x2D);
 *  - stores com índice u1 (istore, lstore, fstore, dstore, astore: 0x36-0x3A) e implícitos
 *    (xstore_0..xstore_3: 0x3B-0x4E);
 *  - iinc (0x84) e o prefixo wide (0xC4), que estende o índice para u2 (e a constante do iinc
 *    para s2).
 *
 * Cada opcode é uma classe concreta. O código comum fica em quatro classes-base:
 * InstrucaoCarregaLocal / InstrucaoCarregaLocalFixa (loads com índice lido do bytecode ou
 * fixo no opcode) e InstrucaoGuardaLocal / InstrucaoGuardaLocalFixa (stores). As classes
 * concretas só escolhem o opcode, o mnemônico, o tipo esperado e, nas formas implícitas, o
 * índice. A forma wide reaproveita as mesmas funções auxiliares (instr_locais.cpp).
 *
 * Os tipos são conferidos em tempo de execução: carregar uma local de tipo diferente do
 * esperado pelo opcode (por exemplo iload de uma local float) ou desempilhar um valor do tipo
 * errado num store lança ErroExecucao (bytecode inconsistente). Long e double ocupam duas
 * locais (n e n + 1), como em JVMS 2.6.1; isso é tratado por Frame::storeLocal/loadLocal.
 */
#ifndef JVM_INSTR_LOCAIS_HPP
#define JVM_INSTR_LOCAIS_HPP

#include <cstddef>

#include "instrucao.hpp"
#include "value.hpp"

namespace jvm {

/**
 * @brief Base dos loads com índice u1 lido do bytecode (iload, lload, fload, dload, aload).
 * @details Guarda o tipo que a local precisa ter. executar() lê o índice e empilha a local.
 */
class InstrucaoCarregaLocal : public Instrucao {
public:
    /**
     * @brief Cria o load.
     * @param[in] opcode opcode (0x15 a 0x19).
     * @param[in] mnemonico mnemônico (literal).
     * @param[in] tipo tipo que a local precisa conter.
     * @details Só repassa opcode/mnemônico à Instrucao e guarda o tipo.
     */
    InstrucaoCarregaLocal(u1 opcode, const char* mnemonico, Value::Type tipo);
    /**
     * @brief Executa o load: ... -> ..., value.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Algoritmo: lê o índice (u1) com frame.readU1(); lê local[índice] com
     * Frame::loadLocal(); confere se o tipo é o esperado; empilha o valor (long/double
     * ocupam 2 slots na pilha).
     * @exception ErroExecucao se o índice for inválido, a local não estiver inicializada ou
     *            tiver outro tipo.
     */
    void executar(Interpretador& vm, Frame& frame) const override;

private:
    Value::Type tipo_;  /**< Tipo esperado da local. */
};

/**
 * @brief Base dos loads com índice fixo no opcode (xload_0 a xload_3).
 * @details Guarda o tipo e o índice; executar() não lê operandos.
 */
class InstrucaoCarregaLocalFixa : public Instrucao {
public:
    /**
     * @brief Cria o load implícito.
     * @param[in] opcode opcode (0x1A a 0x2D).
     * @param[in] mnemonico mnemônico (literal).
     * @param[in] tipo tipo que a local precisa conter.
     * @param[in] indice índice da local (0 a 3).
     * @details Só guarda os parâmetros.
     */
    InstrucaoCarregaLocalFixa(u1 opcode, const char* mnemonico, Value::Type tipo, u1 indice);
    /**
     * @brief Executa o load: ... -> ..., value.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Algoritmo: lê local[indice] com Frame::loadLocal(); confere o tipo; empilha.
     * @exception ErroExecucao se a local não existir, não estiver inicializada ou tiver outro tipo.
     */
    void executar(Interpretador& vm, Frame& frame) const override;

private:
    Value::Type tipo_;  /**< Tipo esperado da local. */
    u1 indice_;         /**< Índice da local (0 a 3). */
};

/**
 * @brief Base dos stores com índice u1 lido do bytecode (istore, lstore, fstore, dstore, astore).
 * @details Guarda o tipo que o valor do topo precisa ter (REFERENCE aceita também
 * RETURN_ADDRESS, por causa de jsr/ret).
 */
class InstrucaoGuardaLocal : public Instrucao {
public:
    /**
     * @brief Cria o store.
     * @param[in] opcode opcode (0x36 a 0x3A).
     * @param[in] mnemonico mnemônico (literal).
     * @param[in] tipo tipo do valor a desempilhar.
     * @details Só guarda os parâmetros.
     */
    InstrucaoGuardaLocal(u1 opcode, const char* mnemonico, Value::Type tipo);
    /**
     * @brief Executa o store: ..., value -> ....
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Algoritmo: lê o índice (u1); desempilha o valor do topo com Frame::pop();
     * confere o tipo; grava com Frame::storeLocal() (long/double gravam índice e índice + 1;
     * a metade de um long/double antigo que for sobreposta é invalidada pelo Frame).
     * @exception ErroExecucao se a pilha estiver vazia, o valor tiver outro tipo ou o índice
     *            for inválido.
     */
    void executar(Interpretador& vm, Frame& frame) const override;

private:
    Value::Type tipo_;  /**< Tipo esperado do valor desempilhado. */
};

/**
 * @brief Base dos stores com índice fixo no opcode (xstore_0 a xstore_3).
 * @details Guarda o tipo e o índice; executar() não lê operandos.
 */
class InstrucaoGuardaLocalFixa : public Instrucao {
public:
    /**
     * @brief Cria o store implícito.
     * @param[in] opcode opcode (0x3B a 0x4E).
     * @param[in] mnemonico mnemônico (literal).
     * @param[in] tipo tipo do valor a desempilhar.
     * @param[in] indice índice da local (0 a 3).
     * @details Só guarda os parâmetros.
     */
    InstrucaoGuardaLocalFixa(u1 opcode, const char* mnemonico, Value::Type tipo, u1 indice);
    /**
     * @brief Executa o store: ..., value -> ....
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Algoritmo: desempilha o valor; confere o tipo; grava em local[indice].
     * @exception ErroExecucao se a pilha estiver vazia, o valor tiver outro tipo ou a local
     *            não existir.
     */
    void executar(Interpretador& vm, Frame& frame) const override;

private:
    Value::Type tipo_;  /**< Tipo esperado do valor desempilhado. */
    u1 indice_;         /**< Índice da local (0 a 3). */
};


/**
 * @brief iload (0x15): empilha a variável local[índice] (int).
 * @details Operando: u1 índice (u2 com wide). Pilha: ... -> ..., value (int). A local precisa conter um valor do tipo int.
 */
class Iload : public InstrucaoCarregaLocal {
public:
    /** @brief Cria a instrução iload. @details Opcode 0x15; o comportamento está em InstrucaoCarregaLocal::executar(). */
    Iload();
};

/**
 * @brief iload_0 (0x1A): empilha a variável local 0 (int).
 * @details Sem operandos. Pilha: ... -> ..., value (int). A local 0 precisa conter um valor do tipo int.
 */
class Iload0 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução iload_0. @details Opcode 0x1A; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Iload0();
};

/**
 * @brief iload_1 (0x1B): empilha a variável local 1 (int).
 * @details Sem operandos. Pilha: ... -> ..., value (int). A local 1 precisa conter um valor do tipo int.
 */
class Iload1 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução iload_1. @details Opcode 0x1B; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Iload1();
};

/**
 * @brief iload_2 (0x1C): empilha a variável local 2 (int).
 * @details Sem operandos. Pilha: ... -> ..., value (int). A local 2 precisa conter um valor do tipo int.
 */
class Iload2 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução iload_2. @details Opcode 0x1C; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Iload2();
};

/**
 * @brief iload_3 (0x1D): empilha a variável local 3 (int).
 * @details Sem operandos. Pilha: ... -> ..., value (int). A local 3 precisa conter um valor do tipo int.
 */
class Iload3 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução iload_3. @details Opcode 0x1D; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Iload3();
};

/**
 * @brief lload (0x16): empilha a variável local[índice] (long).
 * @details Operando: u1 índice (u2 com wide). Pilha: ... -> ..., value (long, 2 slots). A local precisa conter um valor do tipo long. Ocupa as locais índice e índice + 1.
 */
class Lload : public InstrucaoCarregaLocal {
public:
    /** @brief Cria a instrução lload. @details Opcode 0x16; o comportamento está em InstrucaoCarregaLocal::executar(). */
    Lload();
};

/**
 * @brief lload_0 (0x1E): empilha a variável local 0 (long).
 * @details Sem operandos. Pilha: ... -> ..., value (long, 2 slots). A local 0 precisa conter um valor do tipo long. Ocupa as locais 0 e 0 + 1.
 */
class Lload0 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução lload_0. @details Opcode 0x1E; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Lload0();
};

/**
 * @brief lload_1 (0x1F): empilha a variável local 1 (long).
 * @details Sem operandos. Pilha: ... -> ..., value (long, 2 slots). A local 1 precisa conter um valor do tipo long. Ocupa as locais 1 e 1 + 1.
 */
class Lload1 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução lload_1. @details Opcode 0x1F; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Lload1();
};

/**
 * @brief lload_2 (0x20): empilha a variável local 2 (long).
 * @details Sem operandos. Pilha: ... -> ..., value (long, 2 slots). A local 2 precisa conter um valor do tipo long. Ocupa as locais 2 e 2 + 1.
 */
class Lload2 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução lload_2. @details Opcode 0x20; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Lload2();
};

/**
 * @brief lload_3 (0x21): empilha a variável local 3 (long).
 * @details Sem operandos. Pilha: ... -> ..., value (long, 2 slots). A local 3 precisa conter um valor do tipo long. Ocupa as locais 3 e 3 + 1.
 */
class Lload3 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução lload_3. @details Opcode 0x21; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Lload3();
};

/**
 * @brief fload (0x17): empilha a variável local[índice] (float).
 * @details Operando: u1 índice (u2 com wide). Pilha: ... -> ..., value (float). A local precisa conter um valor do tipo float.
 */
class Fload : public InstrucaoCarregaLocal {
public:
    /** @brief Cria a instrução fload. @details Opcode 0x17; o comportamento está em InstrucaoCarregaLocal::executar(). */
    Fload();
};

/**
 * @brief fload_0 (0x22): empilha a variável local 0 (float).
 * @details Sem operandos. Pilha: ... -> ..., value (float). A local 0 precisa conter um valor do tipo float.
 */
class Fload0 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução fload_0. @details Opcode 0x22; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Fload0();
};

/**
 * @brief fload_1 (0x23): empilha a variável local 1 (float).
 * @details Sem operandos. Pilha: ... -> ..., value (float). A local 1 precisa conter um valor do tipo float.
 */
class Fload1 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução fload_1. @details Opcode 0x23; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Fload1();
};

/**
 * @brief fload_2 (0x24): empilha a variável local 2 (float).
 * @details Sem operandos. Pilha: ... -> ..., value (float). A local 2 precisa conter um valor do tipo float.
 */
class Fload2 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução fload_2. @details Opcode 0x24; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Fload2();
};

/**
 * @brief fload_3 (0x25): empilha a variável local 3 (float).
 * @details Sem operandos. Pilha: ... -> ..., value (float). A local 3 precisa conter um valor do tipo float.
 */
class Fload3 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução fload_3. @details Opcode 0x25; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Fload3();
};

/**
 * @brief dload (0x18): empilha a variável local[índice] (double).
 * @details Operando: u1 índice (u2 com wide). Pilha: ... -> ..., value (double, 2 slots). A local precisa conter um valor do tipo double. Ocupa as locais índice e índice + 1.
 */
class Dload : public InstrucaoCarregaLocal {
public:
    /** @brief Cria a instrução dload. @details Opcode 0x18; o comportamento está em InstrucaoCarregaLocal::executar(). */
    Dload();
};

/**
 * @brief dload_0 (0x26): empilha a variável local 0 (double).
 * @details Sem operandos. Pilha: ... -> ..., value (double, 2 slots). A local 0 precisa conter um valor do tipo double. Ocupa as locais 0 e 0 + 1.
 */
class Dload0 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução dload_0. @details Opcode 0x26; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Dload0();
};

/**
 * @brief dload_1 (0x27): empilha a variável local 1 (double).
 * @details Sem operandos. Pilha: ... -> ..., value (double, 2 slots). A local 1 precisa conter um valor do tipo double. Ocupa as locais 1 e 1 + 1.
 */
class Dload1 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução dload_1. @details Opcode 0x27; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Dload1();
};

/**
 * @brief dload_2 (0x28): empilha a variável local 2 (double).
 * @details Sem operandos. Pilha: ... -> ..., value (double, 2 slots). A local 2 precisa conter um valor do tipo double. Ocupa as locais 2 e 2 + 1.
 */
class Dload2 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução dload_2. @details Opcode 0x28; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Dload2();
};

/**
 * @brief dload_3 (0x29): empilha a variável local 3 (double).
 * @details Sem operandos. Pilha: ... -> ..., value (double, 2 slots). A local 3 precisa conter um valor do tipo double. Ocupa as locais 3 e 3 + 1.
 */
class Dload3 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução dload_3. @details Opcode 0x29; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Dload3();
};

/**
 * @brief aload (0x19): empilha a variável local[índice] (referência).
 * @details Operando: u1 índice (u2 com wide). Pilha: ... -> ..., objectref. A local precisa conter um valor do tipo referência. Não carrega returnAddress (JVMS 6.5 aload).
 */
class Aload : public InstrucaoCarregaLocal {
public:
    /** @brief Cria a instrução aload. @details Opcode 0x19; o comportamento está em InstrucaoCarregaLocal::executar(). */
    Aload();
};

/**
 * @brief aload_0 (0x2A): empilha a variável local 0 (referência).
 * @details Sem operandos. Pilha: ... -> ..., objectref. A local 0 precisa conter um valor do tipo referência.
 */
class Aload0 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução aload_0. @details Opcode 0x2A; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Aload0();
};

/**
 * @brief aload_1 (0x2B): empilha a variável local 1 (referência).
 * @details Sem operandos. Pilha: ... -> ..., objectref. A local 1 precisa conter um valor do tipo referência.
 */
class Aload1 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução aload_1. @details Opcode 0x2B; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Aload1();
};

/**
 * @brief aload_2 (0x2C): empilha a variável local 2 (referência).
 * @details Sem operandos. Pilha: ... -> ..., objectref. A local 2 precisa conter um valor do tipo referência.
 */
class Aload2 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução aload_2. @details Opcode 0x2C; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Aload2();
};

/**
 * @brief aload_3 (0x2D): empilha a variável local 3 (referência).
 * @details Sem operandos. Pilha: ... -> ..., objectref. A local 3 precisa conter um valor do tipo referência.
 */
class Aload3 : public InstrucaoCarregaLocalFixa {
public:
    /** @brief Cria a instrução aload_3. @details Opcode 0x2D; o comportamento está em InstrucaoCarregaLocalFixa::executar(). */
    Aload3();
};

/**
 * @brief istore (0x36): desempilha um valor do tipo int e grava em local[índice].
 * @details Operando: u1 índice (u2 com wide). Pilha: ..., value (int) -> ... . Desempilha um valor do tipo int e grava em local[índice].
 */
class Istore : public InstrucaoGuardaLocal {
public:
    /** @brief Cria a instrução istore. @details Opcode 0x36; o comportamento está em InstrucaoGuardaLocal::executar(). */
    Istore();
};

/**
 * @brief istore_0 (0x3B): desempilha um valor do tipo int e grava na local 0.
 * @details Sem operandos. Pilha: ..., value (int) -> ... . Grava o valor na local 0.
 */
class Istore0 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução istore_0. @details Opcode 0x3B; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Istore0();
};

/**
 * @brief istore_1 (0x3C): desempilha um valor do tipo int e grava na local 1.
 * @details Sem operandos. Pilha: ..., value (int) -> ... . Grava o valor na local 1.
 */
class Istore1 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução istore_1. @details Opcode 0x3C; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Istore1();
};

/**
 * @brief istore_2 (0x3D): desempilha um valor do tipo int e grava na local 2.
 * @details Sem operandos. Pilha: ..., value (int) -> ... . Grava o valor na local 2.
 */
class Istore2 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução istore_2. @details Opcode 0x3D; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Istore2();
};

/**
 * @brief istore_3 (0x3E): desempilha um valor do tipo int e grava na local 3.
 * @details Sem operandos. Pilha: ..., value (int) -> ... . Grava o valor na local 3.
 */
class Istore3 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução istore_3. @details Opcode 0x3E; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Istore3();
};

/**
 * @brief lstore (0x37): desempilha um valor do tipo long e grava em local[índice].
 * @details Operando: u1 índice (u2 com wide). Pilha: ..., value (long, 2 slots) -> ... . Desempilha um valor do tipo long e grava em local[índice]. Ocupa as locais índice e índice + 1.
 */
class Lstore : public InstrucaoGuardaLocal {
public:
    /** @brief Cria a instrução lstore. @details Opcode 0x37; o comportamento está em InstrucaoGuardaLocal::executar(). */
    Lstore();
};

/**
 * @brief lstore_0 (0x3F): desempilha um valor do tipo long e grava na local 0.
 * @details Sem operandos. Pilha: ..., value (long, 2 slots) -> ... . Grava o valor na local 0. Ocupa as locais 0 e 0 + 1.
 */
class Lstore0 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução lstore_0. @details Opcode 0x3F; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Lstore0();
};

/**
 * @brief lstore_1 (0x40): desempilha um valor do tipo long e grava na local 1.
 * @details Sem operandos. Pilha: ..., value (long, 2 slots) -> ... . Grava o valor na local 1. Ocupa as locais 1 e 1 + 1.
 */
class Lstore1 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução lstore_1. @details Opcode 0x40; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Lstore1();
};

/**
 * @brief lstore_2 (0x41): desempilha um valor do tipo long e grava na local 2.
 * @details Sem operandos. Pilha: ..., value (long, 2 slots) -> ... . Grava o valor na local 2. Ocupa as locais 2 e 2 + 1.
 */
class Lstore2 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução lstore_2. @details Opcode 0x41; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Lstore2();
};

/**
 * @brief lstore_3 (0x42): desempilha um valor do tipo long e grava na local 3.
 * @details Sem operandos. Pilha: ..., value (long, 2 slots) -> ... . Grava o valor na local 3. Ocupa as locais 3 e 3 + 1.
 */
class Lstore3 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução lstore_3. @details Opcode 0x42; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Lstore3();
};

/**
 * @brief fstore (0x38): desempilha um valor do tipo float e grava em local[índice].
 * @details Operando: u1 índice (u2 com wide). Pilha: ..., value (float) -> ... . Desempilha um valor do tipo float e grava em local[índice].
 */
class Fstore : public InstrucaoGuardaLocal {
public:
    /** @brief Cria a instrução fstore. @details Opcode 0x38; o comportamento está em InstrucaoGuardaLocal::executar(). */
    Fstore();
};

/**
 * @brief fstore_0 (0x43): desempilha um valor do tipo float e grava na local 0.
 * @details Sem operandos. Pilha: ..., value (float) -> ... . Grava o valor na local 0.
 */
class Fstore0 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução fstore_0. @details Opcode 0x43; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Fstore0();
};

/**
 * @brief fstore_1 (0x44): desempilha um valor do tipo float e grava na local 1.
 * @details Sem operandos. Pilha: ..., value (float) -> ... . Grava o valor na local 1.
 */
class Fstore1 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução fstore_1. @details Opcode 0x44; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Fstore1();
};

/**
 * @brief fstore_2 (0x45): desempilha um valor do tipo float e grava na local 2.
 * @details Sem operandos. Pilha: ..., value (float) -> ... . Grava o valor na local 2.
 */
class Fstore2 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução fstore_2. @details Opcode 0x45; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Fstore2();
};

/**
 * @brief fstore_3 (0x46): desempilha um valor do tipo float e grava na local 3.
 * @details Sem operandos. Pilha: ..., value (float) -> ... . Grava o valor na local 3.
 */
class Fstore3 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução fstore_3. @details Opcode 0x46; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Fstore3();
};

/**
 * @brief dstore (0x39): desempilha um valor do tipo double e grava em local[índice].
 * @details Operando: u1 índice (u2 com wide). Pilha: ..., value (double, 2 slots) -> ... . Desempilha um valor do tipo double e grava em local[índice]. Ocupa as locais índice e índice + 1.
 */
class Dstore : public InstrucaoGuardaLocal {
public:
    /** @brief Cria a instrução dstore. @details Opcode 0x39; o comportamento está em InstrucaoGuardaLocal::executar(). */
    Dstore();
};

/**
 * @brief dstore_0 (0x47): desempilha um valor do tipo double e grava na local 0.
 * @details Sem operandos. Pilha: ..., value (double, 2 slots) -> ... . Grava o valor na local 0. Ocupa as locais 0 e 0 + 1.
 */
class Dstore0 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução dstore_0. @details Opcode 0x47; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Dstore0();
};

/**
 * @brief dstore_1 (0x48): desempilha um valor do tipo double e grava na local 1.
 * @details Sem operandos. Pilha: ..., value (double, 2 slots) -> ... . Grava o valor na local 1. Ocupa as locais 1 e 1 + 1.
 */
class Dstore1 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução dstore_1. @details Opcode 0x48; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Dstore1();
};

/**
 * @brief dstore_2 (0x49): desempilha um valor do tipo double e grava na local 2.
 * @details Sem operandos. Pilha: ..., value (double, 2 slots) -> ... . Grava o valor na local 2. Ocupa as locais 2 e 2 + 1.
 */
class Dstore2 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução dstore_2. @details Opcode 0x49; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Dstore2();
};

/**
 * @brief dstore_3 (0x4A): desempilha um valor do tipo double e grava na local 3.
 * @details Sem operandos. Pilha: ..., value (double, 2 slots) -> ... . Grava o valor na local 3. Ocupa as locais 3 e 3 + 1.
 */
class Dstore3 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução dstore_3. @details Opcode 0x4A; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Dstore3();
};

/**
 * @brief astore (0x3A): desempilha um valor do tipo referência e grava em local[índice].
 * @details Operando: u1 índice (u2 com wide). Pilha: ..., objectref | returnAddress -> ... . Desempilha um valor do tipo referência e grava em local[índice]. Aceita também returnAddress (empilhado por jsr/jsr_w e lido depois por ret).
 */
class Astore : public InstrucaoGuardaLocal {
public:
    /** @brief Cria a instrução astore. @details Opcode 0x3A; o comportamento está em InstrucaoGuardaLocal::executar(). */
    Astore();
};

/**
 * @brief astore_0 (0x4B): desempilha um valor do tipo referência e grava na local 0.
 * @details Sem operandos. Pilha: ..., objectref | returnAddress -> ... . Grava o valor na local 0. Aceita também returnAddress (usado com jsr/ret).
 */
class Astore0 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução astore_0. @details Opcode 0x4B; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Astore0();
};

/**
 * @brief astore_1 (0x4C): desempilha um valor do tipo referência e grava na local 1.
 * @details Sem operandos. Pilha: ..., objectref | returnAddress -> ... . Grava o valor na local 1. Aceita também returnAddress (usado com jsr/ret).
 */
class Astore1 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução astore_1. @details Opcode 0x4C; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Astore1();
};

/**
 * @brief astore_2 (0x4D): desempilha um valor do tipo referência e grava na local 2.
 * @details Sem operandos. Pilha: ..., objectref | returnAddress -> ... . Grava o valor na local 2. Aceita também returnAddress (usado com jsr/ret).
 */
class Astore2 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução astore_2. @details Opcode 0x4D; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Astore2();
};

/**
 * @brief astore_3 (0x4E): desempilha um valor do tipo referência e grava na local 3.
 * @details Sem operandos. Pilha: ..., objectref | returnAddress -> ... . Grava o valor na local 3. Aceita também returnAddress (usado com jsr/ret).
 */
class Astore3 : public InstrucaoGuardaLocalFixa {
public:
    /** @brief Cria a instrução astore_3. @details Opcode 0x4E; o comportamento está em InstrucaoGuardaLocalFixa::executar(). */
    Astore3();
};

/**
 * @brief iinc (0x84): soma uma constante com sinal a uma local int.
 * @details Operandos: u1 índice e s1 constante (u2 e s2 com wide). Pilha: sem alteração.
 * local[índice] = local[índice] + constante, com overflow em complemento de 2 (a soma é feita
 * em uint32_t, sem comportamento indefinido).
 */
class Iinc : public Instrucao {
public:
    /** @brief Cria a instrução iinc. @details Opcode 0x84. */
    Iinc();
    /**
     * @brief Executa o iinc.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Algoritmo: lê o índice (u1) e a constante (s1, estendida com sinal); lê a local,
     * que precisa ser int; soma em uint32_t; reinterpreta como int32_t e grava de volta.
     * @exception ErroExecucao se a local não existir ou não for int.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief wide (0xC4): executa a instrução seguinte com índice de local de 16 bits.
 * @details Formatos (JVMS 6.5 wide):
 *  - wide &lt;iload|lload|fload|dload|aload|istore|lstore|fstore|dstore|astore|ret&gt; u2 índice
 *    (4 bytes no total);
 *  - wide iinc u2 índice, s2 constante (6 bytes no total).
 *
 * O efeito na pilha é o da instrução modificada. Qualquer outro opcode depois de wide é
 * bytecode inválido.
 */
class Wide : public Instrucao {
public:
    /** @brief Cria a instrução wide. @details Opcode 0xC4. */
    Wide();
    /**
     * @brief Executa a instrução modificada.
     * @param[in,out] vm interpretador (não usado).
     * @param[in,out] frame frame atual.
     * @details Algoritmo: lê o opcode modificado (u1). Se for iinc, lê índice (u2) e constante
     * (s2) e faz o incremento. Se for ret, lê o índice (u2) e desvia para o returnAddress
     * guardado na local (frame.setPc()). Se for um load ou store com índice (0x15-0x19 ou
     * 0x36-0x3A), descobre o tipo numa tabela fixa indexada pelo opcode, lê o índice (u2) e usa
     * as mesmas funções auxiliares das formas normais.
     * @exception ErroExecucao se o opcode modificado não puder vir depois de wide, ou pelos
     *            mesmos motivos da instrução modificada.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

} // namespace jvm

#endif // JVM_INSTR_LOCAIS_HPP
