/**
 * @file tipos.cpp
 * @brief Implementação das exceções declaradas em tipos.hpp.
 */
#include "tipos.hpp"

#include <cstdio>

namespace jvm {

std::string montarMensagemFormato(const std::string& mensagem, std::size_t offset) {
    char prefixo[64];
    const unsigned long long valor = static_cast<unsigned long long>(offset);
    std::snprintf(prefixo, sizeof(prefixo), "offset 0x%08llX (%llu): ", valor, valor);
    return std::string(prefixo) + mensagem;
}

ClassFormatError::ClassFormatError(const std::string& mensagem, std::size_t offset)
    : std::runtime_error(montarMensagemFormato(mensagem, offset)),
      offset_(offset),
      descricao_(mensagem) {}

std::size_t ClassFormatError::offset() const {
    return offset_;
}

const std::string& ClassFormatError::descricao() const {
    return descricao_;
}

ErroArquivo::ErroArquivo(const std::string& mensagem) : std::runtime_error(mensagem) {}

ErroExecucao::ErroExecucao(const std::string& mensagem) : std::runtime_error(mensagem) {}

} // namespace jvm
