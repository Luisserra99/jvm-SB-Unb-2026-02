/**
 * @file instrucao.cpp
 * @brief Implementação da classe base Instrucao e da tabela de despacho.
 */
#include "instrucao.hpp"
#include "instr_tipos.hpp"

#include <cstdio>

namespace jvm {

Instrucao::Instrucao(u1 opcode, const char* mnemonico) : opcode_(opcode), mnemonico_(mnemonico) {}

Instrucao::~Instrucao() {}

u1 Instrucao::opcode() const {
    return opcode_;
}

const char* Instrucao::mnemonico() const {
    return mnemonico_;
}

TabelaInstrucoes::TabelaInstrucoes() {
    for (int i = 0; i < 256; ++i) {
        tabela_[i] = nullptr;
    }
}

void TabelaInstrucoes::registrar(const Instrucao& instrucao) {
    const u1 op = instrucao.opcode();
    if (tabela_[op] != nullptr) {
        char msg[96];
        std::snprintf(msg, sizeof(msg), "opcode 0x%02X registrado duas vezes (%s e %s)",
                      static_cast<unsigned int>(op), tabela_[op]->mnemonico(), instrucao.mnemonico());
        throw ErroExecucao(msg);
    }
    tabela_[op] = &instrucao;
}

const Instrucao* TabelaInstrucoes::buscar(u1 opcode) const {
    return tabela_[opcode];
}

std::size_t TabelaInstrucoes::quantidade() const {
    std::size_t n = 0u;
    for (int i = 0; i < 256; ++i) {
        if (tabela_[i] != nullptr) {
            ++n;
        }
    }
    return n;
}

void registrarTodasInstrucoes(TabelaInstrucoes& tabela) {
    registrarConstantes(tabela);
    registrarLocais(tabela);
    registrarAritmetica(tabela);
    registrarConversoes(tabela);
    registrarDesvios(tabela);
    registrarArrays(tabela);
    registrarObjetos(tabela);
    registrarTipos(tabela);
    registrarExcecoes(tabela);
}

} // namespace jvm
