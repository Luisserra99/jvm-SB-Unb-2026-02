/**
 * @file instr_objetos.cpp
 * @brief Implementação das instruções de objetos e métodos e de registrarObjetos().
 *
 * Cada instrução lê seus operandos e chama o serviço correspondente do Interpretador
 * (retornar(), acessarCampo(), invocar(), criarObjeto()). Depois dessa chamada o frame
 * atual pode ter mudado, então nenhuma instrução volta a usar o parâmetro @p frame.
 */
#include "instr_objetos.hpp"

#include <string>

namespace jvm {

// ====================================================================== returns

InstrucaoRetornoValor::InstrucaoRetornoValor(u1 opcode, const char* mnemonico, Value::Type tipo)
    : Instrucao(opcode, mnemonico), tipo_(tipo) {}

void InstrucaoRetornoValor::executar(Interpretador& vm, Frame& frame) const {
    const Value valor = frame.pop();
    if (valor.type() != tipo_) {
        throw ErroExecucao(std::string(mnemonico()) + ": valor de retorno de tipo incompatível");
    }
    vm.retornar(frame, &valor);
}

Ireturn::Ireturn() : InstrucaoRetornoValor(0xAC, "ireturn", Value::INT) {}
Lreturn::Lreturn() : InstrucaoRetornoValor(0xAD, "lreturn", Value::LONG) {}
Freturn::Freturn() : InstrucaoRetornoValor(0xAE, "freturn", Value::FLOAT) {}
Dreturn::Dreturn() : InstrucaoRetornoValor(0xAF, "dreturn", Value::DOUBLE) {}
Areturn::Areturn() : InstrucaoRetornoValor(0xB0, "areturn", Value::REFERENCE) {}

Return::Return() : Instrucao(0xB1, "return") {}

void Return::executar(Interpretador& vm, Frame& frame) const {
    vm.retornar(frame, nullptr);
}

// ====================================================================== campos

InstrucaoCampo::InstrucaoCampo(u1 opcode, const char* mnemonico, AcessoCampo modo)
    : Instrucao(opcode, mnemonico), modo_(modo) {}

void InstrucaoCampo::executar(Interpretador& vm, Frame& frame) const {
    const u2 indice = frame.readU2();
    vm.acessarCampo(frame, indice, modo_);
}

Getstatic::Getstatic() : InstrucaoCampo(0xB2, "getstatic", GET_STATIC) {}
Putstatic::Putstatic() : InstrucaoCampo(0xB3, "putstatic", PUT_STATIC) {}
Getfield::Getfield() : InstrucaoCampo(0xB4, "getfield", GET_FIELD) {}
Putfield::Putfield() : InstrucaoCampo(0xB5, "putfield", PUT_FIELD) {}

// ====================================================================== invocações

InstrucaoInvocacao::InstrucaoInvocacao(u1 opcode, const char* mnemonico, TipoInvocacao tipo)
    : Instrucao(opcode, mnemonico), tipo_(tipo) {}

void InstrucaoInvocacao::executar(Interpretador& vm, Frame& frame) const {
    const u2 indice = frame.readU2();
    vm.invocar(frame, indice, tipo_);
}

TipoInvocacao InstrucaoInvocacao::tipo() const {
    return tipo_;
}

Invokevirtual::Invokevirtual() : InstrucaoInvocacao(0xB6, "invokevirtual", INVOCA_VIRTUAL) {}
Invokespecial::Invokespecial() : InstrucaoInvocacao(0xB7, "invokespecial", INVOCA_ESPECIAL) {}
Invokestatic::Invokestatic() : InstrucaoInvocacao(0xB8, "invokestatic", INVOCA_ESTATICA) {}
Invokeinterface::Invokeinterface()
    : InstrucaoInvocacao(0xB9, "invokeinterface", INVOCA_INTERFACE) {}

void Invokeinterface::executar(Interpretador& vm, Frame& frame) const {
    const u2 indice = frame.readU2();
    const u1 count = frame.readU1();
    const u1 zero = frame.readU1();
    if (count == 0) {
        throw ErroExecucao("invokeinterface: operando count deve ser diferente de zero");
    }
    if (zero != 0) {
        throw ErroExecucao("invokeinterface: quarto byte da instrução deve ser zero");
    }
    vm.invocar(frame, indice, tipo());
}

// ====================================================================== new

New::New() : Instrucao(0xBB, "new") {}

void New::executar(Interpretador& vm, Frame& frame) const {
    const u2 indice = frame.readU2();
    vm.criarObjeto(frame, indice);
}

// ====================================================================== registro

void registrarObjetos(TabelaInstrucoes& t) {
    static const Ireturn ireturn;
    static const Lreturn lreturn;
    static const Freturn freturn;
    static const Dreturn dreturn;
    static const Areturn areturn;
    static const Return retorno;
    static const Getstatic getstatic;
    static const Putstatic putstatic;
    static const Getfield getfield;
    static const Putfield putfield;
    static const Invokevirtual invokevirtual;
    static const Invokespecial invokespecial;
    static const Invokestatic invokestatic;
    static const Invokeinterface invokeinterface;
    static const New novo;

    t.registrar(ireturn);
    t.registrar(lreturn);
    t.registrar(freturn);
    t.registrar(dreturn);
    t.registrar(areturn);
    t.registrar(retorno);
    t.registrar(getstatic);
    t.registrar(putstatic);
    t.registrar(getfield);
    t.registrar(putfield);
    t.registrar(invokevirtual);
    t.registrar(invokespecial);
    t.registrar(invokestatic);
    t.registrar(invokeinterface);
    t.registrar(novo);
}

} // namespace jvm
