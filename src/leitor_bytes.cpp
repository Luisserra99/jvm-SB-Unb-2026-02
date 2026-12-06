/**
 * @file leitor_bytes.cpp
 * @brief Implementação do LeitorBytes (leitura big-endian com checagem de limites).
 */
#include "leitor_bytes.hpp"

#include <cstdio>
#include <string>

namespace jvm {

LeitorBytes::LeitorBytes(const u1* dados, std::size_t tamanho, std::size_t deslocamentoBase)
    : dados_(dados), tamanho_(dados != nullptr ? tamanho : 0), pos_(0), base_(deslocamentoBase) {}

void LeitorBytes::exigirBytes(std::size_t n, const char* campo) const {
    if (n > restante()) {
        char texto[160];
        std::snprintf(texto, sizeof(texto),
                      "fim inesperado dos dados ao ler '%s' (necessarios %llu bytes, restam %llu)",
                      campo, static_cast<unsigned long long>(n),
                      static_cast<unsigned long long>(restante()));
        throw ClassFormatError(texto, offsetAbsoluto());
    }
}

void LeitorBytes::exigirContagem(std::size_t contagem, std::size_t bytesMinimosPorElemento,
                                 const char* campo) const {
    const unsigned long long necessario =
        static_cast<unsigned long long>(contagem) *
        static_cast<unsigned long long>(bytesMinimosPorElemento);
    if (necessario > static_cast<unsigned long long>(restante())) {
        char texto[200];
        std::snprintf(texto, sizeof(texto),
                      "contagem '%s' = %llu exige pelo menos %llu bytes, mas restam %llu",
                      campo, static_cast<unsigned long long>(contagem), necessario,
                      static_cast<unsigned long long>(restante()));
        throw ClassFormatError(texto, offsetAbsoluto());
    }
}

u1 LeitorBytes::lerU1(const char* campo) {
    exigirBytes(1, campo);
    const u1 valor = dados_[pos_];
    pos_ += 1;
    return valor;
}

u2 LeitorBytes::lerU2(const char* campo) {
    exigirBytes(2, campo);
    const unsigned int b0 = dados_[pos_];
    const unsigned int b1 = dados_[pos_ + 1];
    pos_ += 2;
    return static_cast<u2>((b0 << 8) | b1);
}

u4 LeitorBytes::lerU4(const char* campo) {
    exigirBytes(4, campo);
    const u4 b0 = dados_[pos_];
    const u4 b1 = dados_[pos_ + 1];
    const u4 b2 = dados_[pos_ + 2];
    const u4 b3 = dados_[pos_ + 3];
    pos_ += 4;
    return (b0 << 24) | (b1 << 16) | (b2 << 8) | b3;
}

void LeitorBytes::lerBytes(std::size_t n, std::vector<u1>& destino, const char* campo) {
    exigirBytes(n, campo);
    if (n == 0) {
        destino.clear();
        return;
    }
    destino.assign(dados_ + pos_, dados_ + pos_ + n);
    pos_ += n;
}

LeitorBytes LeitorBytes::extrairSubLeitor(std::size_t n, const char* campo) {
    exigirBytes(n, campo);
    const u1* inicio = (n > 0) ? dados_ + pos_ : nullptr;
    LeitorBytes sub(inicio, n, offsetAbsoluto());
    pos_ += n;
    return sub;
}

std::size_t LeitorBytes::offsetAbsoluto() const {
    return base_ + pos_;
}

std::size_t LeitorBytes::restante() const {
    return tamanho_ - pos_;
}

bool LeitorBytes::fim() const {
    return pos_ == tamanho_;
}

} // namespace jvm
