/**
 * @file utf8_modificado.cpp
 * @brief Implementação da decodificação do UTF-8 modificado (JVMS 4.4.7).
 */
#include "utf8_modificado.hpp"

namespace jvm {

/**
 * @brief Indica se um byte é de continuação (`10xxxxxx`).
 * @param[in] b byte a testar.
 * @return true se os dois bits mais altos são `10`.
 * @details Compara `b & 0xC0` com `0x80`.
 */
static bool ehContinuacao(u1 b) {
    return (b & 0xC0u) == 0x80u;
}

bool decodificarUtf8Modificado(const u1* bytes, std::size_t n, std::u16string& saida) {
    saida.clear();
    if (bytes == nullptr || n == 0) {
        return true;
    }
    saida.reserve(n);
    bool valido = true;
    std::size_t i = 0;
    while (i < n) {
        const u1 b0 = bytes[i];
        if (b0 >= 0x01 && b0 <= 0x7F) {
            saida.push_back(static_cast<char16_t>(b0));
            i += 1;
        } else if ((b0 & 0xE0u) == 0xC0u && i + 1 < n && ehContinuacao(bytes[i + 1])) {
            const unsigned int unidade =
                ((static_cast<unsigned int>(b0) & 0x1Fu) << 6) |
                (static_cast<unsigned int>(bytes[i + 1]) & 0x3Fu);
            saida.push_back(static_cast<char16_t>(unidade));
            i += 2;
        } else if ((b0 & 0xF0u) == 0xE0u && i + 2 < n && ehContinuacao(bytes[i + 1]) &&
                   ehContinuacao(bytes[i + 2])) {
            const unsigned int unidade =
                ((static_cast<unsigned int>(b0) & 0x0Fu) << 12) |
                ((static_cast<unsigned int>(bytes[i + 1]) & 0x3Fu) << 6) |
                (static_cast<unsigned int>(bytes[i + 2]) & 0x3Fu);
            saida.push_back(static_cast<char16_t>(unidade));
            i += 3;
        } else {
            // 0x00, continuação solta, 0xF0..0xFF ou sequência truncada.
            saida.push_back(CARACTERE_SUBSTITUICAO);
            valido = false;
            i += 1;
        }
    }
    return valido;
}

void anexarCodePointUtf8(u4 codePoint, std::string& saida) {
    if (codePoint > 0x10FFFFu || (codePoint >= 0xD800u && codePoint <= 0xDFFFu)) {
        codePoint = 0xFFFDu;
    }
    if (codePoint <= 0x7Fu) {
        saida.push_back(static_cast<char>(codePoint));
    } else if (codePoint <= 0x7FFu) {
        saida.push_back(static_cast<char>(0xC0u | (codePoint >> 6)));
        saida.push_back(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
    } else if (codePoint <= 0xFFFFu) {
        saida.push_back(static_cast<char>(0xE0u | (codePoint >> 12)));
        saida.push_back(static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)));
        saida.push_back(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
    } else {
        saida.push_back(static_cast<char>(0xF0u | (codePoint >> 18)));
        saida.push_back(static_cast<char>(0x80u | ((codePoint >> 12) & 0x3Fu)));
        saida.push_back(static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)));
        saida.push_back(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
    }
}

bool utf16ParaUtf8(const std::u16string& texto, std::string& saida) {
    saida.clear();
    saida.reserve(texto.size());
    bool valido = true;
    std::size_t i = 0;
    while (i < texto.size()) {
        const u4 u = static_cast<u4>(texto[i]);
        if (u >= 0xD800u && u <= 0xDBFFu && i + 1 < texto.size()) {
            const u4 baixo = static_cast<u4>(texto[i + 1]);
            if (baixo >= 0xDC00u && baixo <= 0xDFFFu) {
                const u4 codePoint = 0x10000u + ((u - 0xD800u) << 10) + (baixo - 0xDC00u);
                anexarCodePointUtf8(codePoint, saida);
                i += 2;
                continue;
            }
        }
        if (u >= 0xD800u && u <= 0xDFFFu) {
            anexarCodePointUtf8(0xFFFDu, saida);
            valido = false;
        } else {
            anexarCodePointUtf8(u, saida);
        }
        i += 1;
    }
    return valido;
}

bool utf8ModificadoParaUtf8(const u1* bytes, std::size_t n, std::string& saida) {
    std::u16string unidades;
    const bool bytesValidos = decodificarUtf8Modificado(bytes, n, unidades);
    const bool paresValidos = utf16ParaUtf8(unidades, saida);
    return bytesValidos && paresValidos;
}

} // namespace jvm
