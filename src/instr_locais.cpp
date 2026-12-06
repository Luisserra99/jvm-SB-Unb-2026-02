/**
 * @file instr_locais.cpp
 * @brief Implementação das instruções de variáveis locais (loads, stores, iinc e wide) e de
 *        registrarLocais().
 *
 * Nenhuma instrução aloca memória: os valores passam por Value (cópia por valor) e são lidos e
 * gravados no arquivo da pilha de frames pelo Frame.
 */
#include "instr_locais.hpp"

#include <cstdint>
#include <cstdio>

#include "numeros_java.hpp"
#include "tipos.hpp"

namespace jvm {

namespace {

/** @brief Opcode de iinc (pode vir depois de wide). */
const u1 OP_IINC = 0x84u;
/** @brief Opcode de ret (pode vir depois de wide). */
const u1 OP_RET = 0xA9u;
/** @brief Primeiro load com índice (iload). */
const u1 OP_PRIMEIRO_LOAD = 0x15u;
/** @brief Último load com índice (aload). */
const u1 OP_ULTIMO_LOAD = 0x19u;
/** @brief Primeiro store com índice (istore). */
const u1 OP_PRIMEIRO_STORE = 0x36u;
/** @brief Último store com índice (astore). */
const u1 OP_ULTIMO_STORE = 0x3Au;

/**
 * @brief Tipo de cada load/store com índice, na ordem dos opcodes (i, l, f, d, a).
 * @details Indexada por (opcode - 0x15) para loads e (opcode - 0x36) para stores; usada pelo
 * wide para não precisar de um switch por opcode.
 */
const Value::Type TIPOS_POR_OPCODE[5] = {
    Value::INT, Value::LONG, Value::FLOAT, Value::DOUBLE, Value::REFERENCE
};

/**
 * @brief Lança ErroExecucao de tipo errado numa local ou no topo da pilha.
 * @param[in] operacao "load" ou "store".
 * @param[in] indice índice da local.
 * @param[in] esperado tipo exigido pela instrução.
 * @param[in] obtido tipo encontrado.
 * @details Monta a mensagem num buffer fixo com snprintf (sem alocação até o throw).
 * @exception ErroExecucao sempre.
 */
void erroTipoLocal(const char* operacao, std::size_t indice, Value::Type esperado,
                   Value::Type obtido) {
    char buf[160];
    std::snprintf(buf, sizeof(buf), "%s da local %lu: esperado %s, encontrado %s", operacao,
                  static_cast<unsigned long>(indice), Value::typeName(esperado),
                  Value::typeName(obtido));
    throw ErroExecucao(buf);
}

/**
 * @brief Empilha local[indice], conferindo o tipo.
 * @param[in,out] frame frame atual.
 * @param[in] indice índice da local.
 * @param[in] tipo tipo exigido (INT, LONG, FLOAT, DOUBLE ou REFERENCE).
 * @details Usada por todos os loads (formas u1, implícita e wide). aload não aceita
 * returnAddress (JVMS 6.5 aload).
 * @exception ErroExecucao se o tipo não bater (ou pelos erros de Frame::loadLocal()).
 */
void carregarLocal(Frame& frame, std::size_t indice, Value::Type tipo) {
    const Value v = frame.loadLocal(indice);
    if (v.type() != tipo) {
        erroTipoLocal("load", indice, tipo, v.type());
    }
    frame.push(v);
}

/**
 * @brief Desempilha um valor e grava em local[indice], conferindo o tipo.
 * @param[in,out] frame frame atual.
 * @param[in] indice índice da local.
 * @param[in] tipo tipo exigido; REFERENCE aceita também RETURN_ADDRESS (astore depois de jsr).
 * @details Usada por todos os stores (formas u1, implícita e wide).
 * @exception ErroExecucao se o tipo não bater (ou pelos erros de Frame::pop()/storeLocal()).
 */
void guardarLocal(Frame& frame, std::size_t indice, Value::Type tipo) {
    const Value v = frame.pop();
    const bool aceito = v.type() == tipo ||
                        (tipo == Value::REFERENCE && v.type() == Value::RETURN_ADDRESS);
    if (!aceito) {
        erroTipoLocal("store", indice, tipo, v.type());
    }
    frame.storeLocal(indice, v);
}

/**
 * @brief Soma uma constante a uma local int (iinc e wide iinc).
 * @param[in,out] frame frame atual.
 * @param[in] indice índice da local.
 * @param[in] constante valor a somar (já estendido com sinal).
 * @details A soma é feita em uint32_t (aritmética modular, sem overflow com sinal) e o
 * resultado é reinterpretado como int32_t com inteiroDeBits().
 * @exception ErroExecucao se a local não for int.
 */
void incrementarLocal(Frame& frame, std::size_t indice, s4 constante) {
    const s4 atual = frame.loadLocal(indice).asInt();
    const u4 soma = static_cast<u4>(atual) + static_cast<u4>(constante);
    frame.storeLocal(indice, Value::fromInt(inteiroDeBits(soma)));
}

} // namespace

// ---------------------------------------------------------------- classes-base

InstrucaoCarregaLocal::InstrucaoCarregaLocal(u1 opcode, const char* mnemonico, Value::Type tipo)
    : Instrucao(opcode, mnemonico), tipo_(tipo) {}

void InstrucaoCarregaLocal::executar(Interpretador& /*vm*/, Frame& frame) const {
    const std::size_t indice = frame.readU1();
    carregarLocal(frame, indice, tipo_);
}

InstrucaoCarregaLocalFixa::InstrucaoCarregaLocalFixa(u1 opcode, const char* mnemonico,
                                                     Value::Type tipo, u1 indice)
    : Instrucao(opcode, mnemonico), tipo_(tipo), indice_(indice) {}

void InstrucaoCarregaLocalFixa::executar(Interpretador& /*vm*/, Frame& frame) const {
    carregarLocal(frame, indice_, tipo_);
}

InstrucaoGuardaLocal::InstrucaoGuardaLocal(u1 opcode, const char* mnemonico, Value::Type tipo)
    : Instrucao(opcode, mnemonico), tipo_(tipo) {}

void InstrucaoGuardaLocal::executar(Interpretador& /*vm*/, Frame& frame) const {
    const std::size_t indice = frame.readU1();
    guardarLocal(frame, indice, tipo_);
}

InstrucaoGuardaLocalFixa::InstrucaoGuardaLocalFixa(u1 opcode, const char* mnemonico,
                                                   Value::Type tipo, u1 indice)
    : Instrucao(opcode, mnemonico), tipo_(tipo), indice_(indice) {}

void InstrucaoGuardaLocalFixa::executar(Interpretador& /*vm*/, Frame& frame) const {
    guardarLocal(frame, indice_, tipo_);
}

// ---------------------------------------------------------------- opcodes

Iload::Iload() : InstrucaoCarregaLocal(0x15u, "iload", Value::INT) {}
Iload0::Iload0() : InstrucaoCarregaLocalFixa(0x1Au, "iload_0", Value::INT, 0u) {}
Iload1::Iload1() : InstrucaoCarregaLocalFixa(0x1Bu, "iload_1", Value::INT, 1u) {}
Iload2::Iload2() : InstrucaoCarregaLocalFixa(0x1Cu, "iload_2", Value::INT, 2u) {}
Iload3::Iload3() : InstrucaoCarregaLocalFixa(0x1Du, "iload_3", Value::INT, 3u) {}
Lload::Lload() : InstrucaoCarregaLocal(0x16u, "lload", Value::LONG) {}
Lload0::Lload0() : InstrucaoCarregaLocalFixa(0x1Eu, "lload_0", Value::LONG, 0u) {}
Lload1::Lload1() : InstrucaoCarregaLocalFixa(0x1Fu, "lload_1", Value::LONG, 1u) {}
Lload2::Lload2() : InstrucaoCarregaLocalFixa(0x20u, "lload_2", Value::LONG, 2u) {}
Lload3::Lload3() : InstrucaoCarregaLocalFixa(0x21u, "lload_3", Value::LONG, 3u) {}
Fload::Fload() : InstrucaoCarregaLocal(0x17u, "fload", Value::FLOAT) {}
Fload0::Fload0() : InstrucaoCarregaLocalFixa(0x22u, "fload_0", Value::FLOAT, 0u) {}
Fload1::Fload1() : InstrucaoCarregaLocalFixa(0x23u, "fload_1", Value::FLOAT, 1u) {}
Fload2::Fload2() : InstrucaoCarregaLocalFixa(0x24u, "fload_2", Value::FLOAT, 2u) {}
Fload3::Fload3() : InstrucaoCarregaLocalFixa(0x25u, "fload_3", Value::FLOAT, 3u) {}
Dload::Dload() : InstrucaoCarregaLocal(0x18u, "dload", Value::DOUBLE) {}
Dload0::Dload0() : InstrucaoCarregaLocalFixa(0x26u, "dload_0", Value::DOUBLE, 0u) {}
Dload1::Dload1() : InstrucaoCarregaLocalFixa(0x27u, "dload_1", Value::DOUBLE, 1u) {}
Dload2::Dload2() : InstrucaoCarregaLocalFixa(0x28u, "dload_2", Value::DOUBLE, 2u) {}
Dload3::Dload3() : InstrucaoCarregaLocalFixa(0x29u, "dload_3", Value::DOUBLE, 3u) {}
Aload::Aload() : InstrucaoCarregaLocal(0x19u, "aload", Value::REFERENCE) {}
Aload0::Aload0() : InstrucaoCarregaLocalFixa(0x2Au, "aload_0", Value::REFERENCE, 0u) {}
Aload1::Aload1() : InstrucaoCarregaLocalFixa(0x2Bu, "aload_1", Value::REFERENCE, 1u) {}
Aload2::Aload2() : InstrucaoCarregaLocalFixa(0x2Cu, "aload_2", Value::REFERENCE, 2u) {}
Aload3::Aload3() : InstrucaoCarregaLocalFixa(0x2Du, "aload_3", Value::REFERENCE, 3u) {}
Istore::Istore() : InstrucaoGuardaLocal(0x36u, "istore", Value::INT) {}
Istore0::Istore0() : InstrucaoGuardaLocalFixa(0x3Bu, "istore_0", Value::INT, 0u) {}
Istore1::Istore1() : InstrucaoGuardaLocalFixa(0x3Cu, "istore_1", Value::INT, 1u) {}
Istore2::Istore2() : InstrucaoGuardaLocalFixa(0x3Du, "istore_2", Value::INT, 2u) {}
Istore3::Istore3() : InstrucaoGuardaLocalFixa(0x3Eu, "istore_3", Value::INT, 3u) {}
Lstore::Lstore() : InstrucaoGuardaLocal(0x37u, "lstore", Value::LONG) {}
Lstore0::Lstore0() : InstrucaoGuardaLocalFixa(0x3Fu, "lstore_0", Value::LONG, 0u) {}
Lstore1::Lstore1() : InstrucaoGuardaLocalFixa(0x40u, "lstore_1", Value::LONG, 1u) {}
Lstore2::Lstore2() : InstrucaoGuardaLocalFixa(0x41u, "lstore_2", Value::LONG, 2u) {}
Lstore3::Lstore3() : InstrucaoGuardaLocalFixa(0x42u, "lstore_3", Value::LONG, 3u) {}
Fstore::Fstore() : InstrucaoGuardaLocal(0x38u, "fstore", Value::FLOAT) {}
Fstore0::Fstore0() : InstrucaoGuardaLocalFixa(0x43u, "fstore_0", Value::FLOAT, 0u) {}
Fstore1::Fstore1() : InstrucaoGuardaLocalFixa(0x44u, "fstore_1", Value::FLOAT, 1u) {}
Fstore2::Fstore2() : InstrucaoGuardaLocalFixa(0x45u, "fstore_2", Value::FLOAT, 2u) {}
Fstore3::Fstore3() : InstrucaoGuardaLocalFixa(0x46u, "fstore_3", Value::FLOAT, 3u) {}
Dstore::Dstore() : InstrucaoGuardaLocal(0x39u, "dstore", Value::DOUBLE) {}
Dstore0::Dstore0() : InstrucaoGuardaLocalFixa(0x47u, "dstore_0", Value::DOUBLE, 0u) {}
Dstore1::Dstore1() : InstrucaoGuardaLocalFixa(0x48u, "dstore_1", Value::DOUBLE, 1u) {}
Dstore2::Dstore2() : InstrucaoGuardaLocalFixa(0x49u, "dstore_2", Value::DOUBLE, 2u) {}
Dstore3::Dstore3() : InstrucaoGuardaLocalFixa(0x4Au, "dstore_3", Value::DOUBLE, 3u) {}
Astore::Astore() : InstrucaoGuardaLocal(0x3Au, "astore", Value::REFERENCE) {}
Astore0::Astore0() : InstrucaoGuardaLocalFixa(0x4Bu, "astore_0", Value::REFERENCE, 0u) {}
Astore1::Astore1() : InstrucaoGuardaLocalFixa(0x4Cu, "astore_1", Value::REFERENCE, 1u) {}
Astore2::Astore2() : InstrucaoGuardaLocalFixa(0x4Du, "astore_2", Value::REFERENCE, 2u) {}
Astore3::Astore3() : InstrucaoGuardaLocalFixa(0x4Eu, "astore_3", Value::REFERENCE, 3u) {}

Iinc::Iinc() : Instrucao(OP_IINC, "iinc") {}

void Iinc::executar(Interpretador& /*vm*/, Frame& frame) const {
    const std::size_t indice = frame.readU1();
    const s4 constante = frame.readS1();
    incrementarLocal(frame, indice, constante);
}

Wide::Wide() : Instrucao(0xC4u, "wide") {}

void Wide::executar(Interpretador& /*vm*/, Frame& frame) const {
    const u1 modificado = frame.readU1();
    if (modificado == OP_IINC) {
        const std::size_t indice = frame.readU2();
        const s4 constante = frame.readS2();
        incrementarLocal(frame, indice, constante);
        return;
    }
    if (modificado == OP_RET) {
        const std::size_t indice = frame.readU2();
        frame.setPc(frame.loadLocal(indice).asReturnAddress());
        return;
    }
    if (modificado >= OP_PRIMEIRO_LOAD && modificado <= OP_ULTIMO_LOAD) {
        const std::size_t indice = frame.readU2();
        carregarLocal(frame, indice, TIPOS_POR_OPCODE[modificado - OP_PRIMEIRO_LOAD]);
        return;
    }
    if (modificado >= OP_PRIMEIRO_STORE && modificado <= OP_ULTIMO_STORE) {
        const std::size_t indice = frame.readU2();
        guardarLocal(frame, indice, TIPOS_POR_OPCODE[modificado - OP_PRIMEIRO_STORE]);
        return;
    }
    char buf[96];
    std::snprintf(buf, sizeof(buf), "opcode 0x%02X invalido depois de wide (pc %lu)",
                  static_cast<unsigned>(modificado),
                  static_cast<unsigned long>(frame.pcInstrucao()));
    throw ErroExecucao(buf);
}

// ---------------------------------------------------------------- registro

void registrarLocais(TabelaInstrucoes& t) {
    static const Iload iload;
    t.registrar(iload);
    static const Iload0 iload0;
    t.registrar(iload0);
    static const Iload1 iload1;
    t.registrar(iload1);
    static const Iload2 iload2;
    t.registrar(iload2);
    static const Iload3 iload3;
    t.registrar(iload3);
    static const Lload lload;
    t.registrar(lload);
    static const Lload0 lload0;
    t.registrar(lload0);
    static const Lload1 lload1;
    t.registrar(lload1);
    static const Lload2 lload2;
    t.registrar(lload2);
    static const Lload3 lload3;
    t.registrar(lload3);
    static const Fload fload;
    t.registrar(fload);
    static const Fload0 fload0;
    t.registrar(fload0);
    static const Fload1 fload1;
    t.registrar(fload1);
    static const Fload2 fload2;
    t.registrar(fload2);
    static const Fload3 fload3;
    t.registrar(fload3);
    static const Dload dload;
    t.registrar(dload);
    static const Dload0 dload0;
    t.registrar(dload0);
    static const Dload1 dload1;
    t.registrar(dload1);
    static const Dload2 dload2;
    t.registrar(dload2);
    static const Dload3 dload3;
    t.registrar(dload3);
    static const Aload aload;
    t.registrar(aload);
    static const Aload0 aload0;
    t.registrar(aload0);
    static const Aload1 aload1;
    t.registrar(aload1);
    static const Aload2 aload2;
    t.registrar(aload2);
    static const Aload3 aload3;
    t.registrar(aload3);
    static const Istore istore;
    t.registrar(istore);
    static const Istore0 istore0;
    t.registrar(istore0);
    static const Istore1 istore1;
    t.registrar(istore1);
    static const Istore2 istore2;
    t.registrar(istore2);
    static const Istore3 istore3;
    t.registrar(istore3);
    static const Lstore lstore;
    t.registrar(lstore);
    static const Lstore0 lstore0;
    t.registrar(lstore0);
    static const Lstore1 lstore1;
    t.registrar(lstore1);
    static const Lstore2 lstore2;
    t.registrar(lstore2);
    static const Lstore3 lstore3;
    t.registrar(lstore3);
    static const Fstore fstore;
    t.registrar(fstore);
    static const Fstore0 fstore0;
    t.registrar(fstore0);
    static const Fstore1 fstore1;
    t.registrar(fstore1);
    static const Fstore2 fstore2;
    t.registrar(fstore2);
    static const Fstore3 fstore3;
    t.registrar(fstore3);
    static const Dstore dstore;
    t.registrar(dstore);
    static const Dstore0 dstore0;
    t.registrar(dstore0);
    static const Dstore1 dstore1;
    t.registrar(dstore1);
    static const Dstore2 dstore2;
    t.registrar(dstore2);
    static const Dstore3 dstore3;
    t.registrar(dstore3);
    static const Astore astore;
    t.registrar(astore);
    static const Astore0 astore0;
    t.registrar(astore0);
    static const Astore1 astore1;
    t.registrar(astore1);
    static const Astore2 astore2;
    t.registrar(astore2);
    static const Astore3 astore3;
    t.registrar(astore3);
    static const Iinc iinc;
    t.registrar(iinc);
    static const Wide wide;
    t.registrar(wide);
}

} // namespace jvm
