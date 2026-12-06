/**
 * @file instr_constantes.cpp
 * @brief Implementação da família "constantes e pilha" e de registrarConstantes().
 *
 * Nenhuma instrução aloca memória dinâmica: os valores são locais (Value é copiado por valor)
 * e as instâncias registradas são estáticas locais de registrarConstantes().
 */
#include "instr_constantes.hpp"

#include "interpretador.hpp"

namespace jvm {

// ====================================================================== nop / aconst_null

Nop::Nop() : Instrucao(0x00u, "nop") {}

void Nop::executar(Interpretador&, Frame&) const {}

AconstNull::AconstNull() : Instrucao(0x01u, "aconst_null") {}

void AconstNull::executar(Interpretador&, Frame& frame) const {
    frame.pushReference(REFERENCIA_NULA);
}

// ====================================================================== iconst_*

InstrucaoConstanteInt::InstrucaoConstanteInt(u1 opcode, const char* mnemonico, s4 valor)
    : Instrucao(opcode, mnemonico), valor_(valor) {}

void InstrucaoConstanteInt::executar(Interpretador&, Frame& frame) const {
    frame.pushInt(valor_);
}

IconstM1::IconstM1() : InstrucaoConstanteInt(0x02u, "iconst_m1", -1) {}
Iconst0::Iconst0() : InstrucaoConstanteInt(0x03u, "iconst_0", 0) {}
Iconst1::Iconst1() : InstrucaoConstanteInt(0x04u, "iconst_1", 1) {}
Iconst2::Iconst2() : InstrucaoConstanteInt(0x05u, "iconst_2", 2) {}
Iconst3::Iconst3() : InstrucaoConstanteInt(0x06u, "iconst_3", 3) {}
Iconst4::Iconst4() : InstrucaoConstanteInt(0x07u, "iconst_4", 4) {}
Iconst5::Iconst5() : InstrucaoConstanteInt(0x08u, "iconst_5", 5) {}

// ====================================================================== lconst_*

InstrucaoConstanteLong::InstrucaoConstanteLong(u1 opcode, const char* mnemonico, std::int64_t valor)
    : Instrucao(opcode, mnemonico), valor_(valor) {}

void InstrucaoConstanteLong::executar(Interpretador&, Frame& frame) const {
    frame.pushLong(valor_);
}

Lconst0::Lconst0() : InstrucaoConstanteLong(0x09u, "lconst_0", 0) {}
Lconst1::Lconst1() : InstrucaoConstanteLong(0x0Au, "lconst_1", 1) {}

// ====================================================================== fconst_*

InstrucaoConstanteFloat::InstrucaoConstanteFloat(u1 opcode, const char* mnemonico, float valor)
    : Instrucao(opcode, mnemonico), valor_(valor) {}

void InstrucaoConstanteFloat::executar(Interpretador&, Frame& frame) const {
    frame.pushFloat(valor_);
}

Fconst0::Fconst0() : InstrucaoConstanteFloat(0x0Bu, "fconst_0", 0.0f) {}
Fconst1::Fconst1() : InstrucaoConstanteFloat(0x0Cu, "fconst_1", 1.0f) {}
Fconst2::Fconst2() : InstrucaoConstanteFloat(0x0Du, "fconst_2", 2.0f) {}

// ====================================================================== dconst_*

InstrucaoConstanteDouble::InstrucaoConstanteDouble(u1 opcode, const char* mnemonico, double valor)
    : Instrucao(opcode, mnemonico), valor_(valor) {}

void InstrucaoConstanteDouble::executar(Interpretador&, Frame& frame) const {
    frame.pushDouble(valor_);
}

Dconst0::Dconst0() : InstrucaoConstanteDouble(0x0Eu, "dconst_0", 0.0) {}
Dconst1::Dconst1() : InstrucaoConstanteDouble(0x0Fu, "dconst_1", 1.0) {}

// ====================================================================== bipush / sipush

Bipush::Bipush() : Instrucao(0x10u, "bipush") {}

void Bipush::executar(Interpretador&, Frame& frame) const {
    // s1 -> s4: a conversão entre inteiros com sinal preserva o valor (extensão de sinal).
    const s1 imediato = frame.readS1();
    frame.pushInt(static_cast<s4>(imediato));
}

Sipush::Sipush() : Instrucao(0x11u, "sipush") {}

void Sipush::executar(Interpretador&, Frame& frame) const {
    const s2 imediato = frame.readS2();
    frame.pushInt(static_cast<s4>(imediato));
}

// ====================================================================== ldc / ldc_w / ldc2_w

Ldc::Ldc() : Instrucao(0x12u, "ldc") {}

void Ldc::executar(Interpretador& vm, Frame& frame) const {
    const u2 indice = static_cast<u2>(frame.readU1());
    vm.carregarConstante(frame, indice, false);
}

LdcW::LdcW() : Instrucao(0x13u, "ldc_w") {}

void LdcW::executar(Interpretador& vm, Frame& frame) const {
    const u2 indice = frame.readU2();
    vm.carregarConstante(frame, indice, false);
}

Ldc2W::Ldc2W() : Instrucao(0x14u, "ldc2_w") {}

void Ldc2W::executar(Interpretador& vm, Frame& frame) const {
    const u2 indice = frame.readU2();
    vm.carregarConstante(frame, indice, true);
}

// ====================================================================== pop / dup / dup2

Pop::Pop() : Instrucao(0x57u, "pop") {}

void Pop::executar(Interpretador&, Frame& frame) const {
    if (frame.topIsCategory2()) {
        throw ErroExecucao("pop sobre valor de categoria 2 (long/double): bytecode invalido");
    }
    (void)frame.pop();
}

Dup::Dup() : Instrucao(0x59u, "dup") {}

void Dup::executar(Interpretador&, Frame& frame) const {
    if (frame.topIsCategory2()) {
        throw ErroExecucao("dup sobre valor de categoria 2 (long/double): bytecode invalido");
    }
    const Value topo = frame.peek();
    frame.push(topo);
}

Dup2::Dup2() : Instrucao(0x5Cu, "dup2") {}

void Dup2::executar(Interpretador&, Frame& frame) const {
    if (frame.topIsCategory2()) {
        // Forma 2: ..., value -> ..., value, value (value é long/double).
        const Value topo = frame.peek();
        frame.push(topo);
        return;
    }
    // Forma 1: ..., value2, value1 -> ..., value2, value1, value2, value1.
    const Value value1 = frame.pop();
    if (frame.topIsCategory2()) {
        throw ErroExecucao("dup2 (forma 1) com value2 de categoria 2: bytecode invalido");
    }
    const Value value2 = frame.pop();
    frame.push(value2);
    frame.push(value1);
    frame.push(value2);
    frame.push(value1);
}

namespace {

// Um grupo ocupa dois slots, mas pode conter um ou dois valores.
struct GrupoDoisSlots {
    Value inferior;
    Value superior;
    bool doisValores;
};

Value tirarCategoria1(Frame& frame, const char* instrucao) {
    if (frame.topIsCategory2()) {
        throw ErroExecucao(std::string(instrucao) + ": esperado valor de categoria 1");
    }
    return frame.pop();
}

GrupoDoisSlots tirarDoisSlots(Frame& frame, const char* instrucao) {
    GrupoDoisSlots grupo;
    grupo.superior = frame.pop();
    grupo.doisValores = !grupo.superior.isCategory2();
    if (grupo.doisValores) {
        grupo.inferior = tirarCategoria1(frame, instrucao);
    }
    return grupo;
}

void empilharGrupo(Frame& frame, const GrupoDoisSlots& grupo) {
    if (grupo.doisValores) frame.push(grupo.inferior);
    frame.push(grupo.superior);
}

} // namespace

Pop2::Pop2() : Instrucao(0x58u, "pop2") {}

void Pop2::executar(Interpretador&, Frame& frame) const {
    (void)tirarDoisSlots(frame, "pop2");
}

DupX1::DupX1() : Instrucao(0x5Au, "dup_x1") {}

void DupX1::executar(Interpretador&, Frame& frame) const {
    const Value topo = tirarCategoria1(frame, "dup_x1");
    const Value inferior = tirarCategoria1(frame, "dup_x1");
    frame.push(topo);
    frame.push(inferior);
    frame.push(topo);
}

DupX2::DupX2() : Instrucao(0x5Bu, "dup_x2") {}

void DupX2::executar(Interpretador&, Frame& frame) const {
    const Value topo = tirarCategoria1(frame, "dup_x2");
    const GrupoDoisSlots inferior = tirarDoisSlots(frame, "dup_x2");
    frame.push(topo);
    empilharGrupo(frame, inferior);
    frame.push(topo);
}

Dup2X1::Dup2X1() : Instrucao(0x5Du, "dup2_x1") {}

void Dup2X1::executar(Interpretador&, Frame& frame) const {
    const GrupoDoisSlots topo = tirarDoisSlots(frame, "dup2_x1");
    const Value inferior = tirarCategoria1(frame, "dup2_x1");
    empilharGrupo(frame, topo);
    frame.push(inferior);
    empilharGrupo(frame, topo);
}

Dup2X2::Dup2X2() : Instrucao(0x5Eu, "dup2_x2") {}

void Dup2X2::executar(Interpretador&, Frame& frame) const {
    const GrupoDoisSlots topo = tirarDoisSlots(frame, "dup2_x2");
    const GrupoDoisSlots inferior = tirarDoisSlots(frame, "dup2_x2");
    empilharGrupo(frame, topo);
    empilharGrupo(frame, inferior);
    empilharGrupo(frame, topo);
}

Swap::Swap() : Instrucao(0x5Fu, "swap") {}

void Swap::executar(Interpretador&, Frame& frame) const {
    const Value topo = tirarCategoria1(frame, "swap");
    const Value inferior = tirarCategoria1(frame, "swap");
    frame.push(topo);
    frame.push(inferior);
}

// ====================================================================== registro

void registrarConstantes(TabelaInstrucoes& t) {
    static const Nop nop;
    static const AconstNull aconstNull;
    static const IconstM1 iconstM1;
    static const Iconst0 iconst0;
    static const Iconst1 iconst1;
    static const Iconst2 iconst2;
    static const Iconst3 iconst3;
    static const Iconst4 iconst4;
    static const Iconst5 iconst5;
    static const Lconst0 lconst0;
    static const Lconst1 lconst1;
    static const Fconst0 fconst0;
    static const Fconst1 fconst1;
    static const Fconst2 fconst2;
    static const Dconst0 dconst0;
    static const Dconst1 dconst1;
    static const Bipush bipush;
    static const Sipush sipush;
    static const Ldc ldc;
    static const LdcW ldcW;
    static const Ldc2W ldc2W;
    static const Pop pop;
    static const Pop2 pop2;
    static const Dup dup;
    static const DupX1 dupX1;
    static const DupX2 dupX2;
    static const Dup2 dup2;
    static const Dup2X1 dup2X1;
    static const Dup2X2 dup2X2;
    static const Swap swap;

    t.registrar(nop);
    t.registrar(aconstNull);
    t.registrar(iconstM1);
    t.registrar(iconst0);
    t.registrar(iconst1);
    t.registrar(iconst2);
    t.registrar(iconst3);
    t.registrar(iconst4);
    t.registrar(iconst5);
    t.registrar(lconst0);
    t.registrar(lconst1);
    t.registrar(fconst0);
    t.registrar(fconst1);
    t.registrar(fconst2);
    t.registrar(dconst0);
    t.registrar(dconst1);
    t.registrar(bipush);
    t.registrar(sipush);
    t.registrar(ldc);
    t.registrar(ldcW);
    t.registrar(ldc2W);
    t.registrar(pop);
    t.registrar(pop2);
    t.registrar(dup);
    t.registrar(dupX1);
    t.registrar(dupX2);
    t.registrar(dup2);
    t.registrar(dup2X1);
    t.registrar(dup2X2);
    t.registrar(swap);
}

} // namespace jvm
