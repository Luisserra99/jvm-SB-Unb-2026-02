/**
 * @file opcodes.hpp
 * @brief Tabela única dos 256 opcodes da JVM: mnemônico e formato dos operandos.
 *
 * A tabela vem de INSTRUCOES_JVM.md (seção 4.3), que foi validada contra os
 * exemplos e a JVMS SE 8 (cap. 6 e 7). O leitor-exibidor decodifica TODOS os
 * opcodes definidos, inclusive os marcados como "não implementar" para o
 * interpretador (pop/dup..., athrow, checkcast, invokedynamic, breakpoint...),
 * senão a listagem do bytecode se desalinha.
 */
#ifndef JVM_OPCODES_HPP
#define JVM_OPCODES_HPP

#include <cstdint>

#include "tipos.hpp"

namespace jvm {

/**
 * @brief Formato dos operandos que seguem um opcode no code[].
 */
enum class OperandFormat : u1 {
    NONE,             /**< Sem operandos. */
    S1,               /**< 1 byte com sinal (bipush). */
    S2,               /**< 2 bytes com sinal (sipush). */
    U1_CP,            /**< Índice u1 no constant pool (ldc). */
    U2_CP,            /**< Índice u2 no constant pool (ldc_w, getfield, invokevirtual, new...). */
    U1_LOCAL,         /**< Índice u1 de variável local (iload, astore, ret...); u2 com wide. */
    IINC,             /**< Índice u1 de local + constante s1 (iinc). */
    BRANCH2,          /**< Offset de desvio s2 (if*, goto, jsr, ifnull...). */
    BRANCH4,          /**< Offset de desvio s4 (goto_w, jsr_w). */
    TABLESWITCH,      /**< Padding + default, low, high + offsets (tamanho variável). */
    LOOKUPSWITCH,     /**< Padding + default, npairs + pares (tamanho variável). */
    WIDE,             /**< Prefixo wide: opcode modificado + u2 [+ s2 para iinc]. */
    INVOKEINTERFACE,  /**< u2 no constant pool + u1 count + u1 zero. */
    INVOKEDYNAMIC,    /**< u2 no constant pool + dois bytes zero. */
    NEWARRAY,         /**< u1 atype (código do tipo primitivo). */
    MULTIANEWARRAY,   /**< u2 no constant pool + u1 dimensões. */
    RESERVED,         /**< breakpoint, impdep1, impdep2 (reservados, não aparecem em .class válidos). */
    INVALID           /**< Opcode não atribuído (0xCB a 0xFD). */
};

/**
 * @brief Informações fixas de um opcode.
 */
struct OpcodeInfo {
    const char* mnemonic;   /**< Mnemônico oficial em minúsculas (JVMS cap. 6). */
    OperandFormat format;   /**< Formato dos operandos. */
    std::int8_t operandBytes; /**< Bytes de operando; -1 = variável (tableswitch, lookupswitch, wide). */
};

/** @brief Opcode do iinc (tratado à parte pelo wide). */
const u1 OPCODE_IINC = 0x84;
/** @brief Opcode do prefixo wide. */
const u1 OPCODE_WIDE = 0xC4;

/**
 * @brief Consulta a tabela de opcodes.
 * @param[in] opcode byte do opcode (0 a 255).
 * @return referência para a entrada da tabela (sempre existe: os 256 valores estão na tabela).
 * @details Indexação direta em um vetor estático de 256 posições.
 */
const OpcodeInfo& infoOpcode(u1 opcode);

/**
 * @brief Tags do constant pool que um opcode aceita no seu operando de índice.
 * @param[in] opcode byte do opcode.
 * @return OU de bitTag() das tags aceitas; 0 se o opcode não referencia o pool.
 * @details Segue a JVMS cap. 6: ldc/ldc_w aceitam Integer, Float, String,
 * Class, MethodType e MethodHandle; ldc2_w aceita Long e Double; get/put
 * aceitam Fieldref; invokevirtual aceita Methodref; invokespecial/invokestatic
 * aceitam Methodref e InterfaceMethodref (Java 8); invokeinterface aceita
 * InterfaceMethodref; invokedynamic aceita InvokeDynamic; new, anewarray,
 * checkcast, instanceof e multianewarray aceitam Class.
 */
u4 tagsCpEsperadas(u1 opcode);

/**
 * @brief Nome do tipo primitivo do operando atype do newarray (JVMS tabela 6.5.newarray-A).
 * @param[in] atype código do tipo (4 a 11).
 * @return "boolean", "char", "float", "double", "byte", "short", "int" ou
 *         "long"; nullptr se o código for inválido.
 * @details Indexação em tabela fixa.
 */
const char* nomeTipoArray(u1 atype);

/**
 * @brief Diz se um opcode pode vir depois do prefixo wide.
 * @param[in] opcode opcode modificado.
 * @return true para iload, fload, aload, lload, dload, istore, fstore,
 *         astore, lstore, dstore, ret e iinc.
 * @details Lista fixa da JVMS (instrução wide).
 */
bool permitidoComWide(u1 opcode);

} // namespace jvm

#endif // JVM_OPCODES_HPP
