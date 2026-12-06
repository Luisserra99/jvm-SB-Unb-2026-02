/**
 * @file utf8_modificado.hpp
 * @brief Decodificação do "UTF-8 modificado" da JVM (JVMS 4.4.7).
 *
 * As strings do constant pool (CONSTANT_Utf8_info) usam uma variante do
 * UTF-8: o caractere U+0000 vira os bytes `C0 80`, e caracteres fora do BMP
 * são gravados como dois surrogates UTF-16 de 3 bytes cada (6 bytes no total).
 * Este módulo converte esse formato para UTF-16 (útil para o futuro
 * interpretador, que precisa de String.length()/charAt()) e para o UTF-8
 * padrão (usado na exibição). Bytes inválidos nunca derrubam o programa:
 * viram U+FFFD (caractere de substituição) e a função informa que houve erro.
 */
#ifndef JVM_UTF8_MODIFICADO_HPP
#define JVM_UTF8_MODIFICADO_HPP

#include <cstddef>
#include <string>

#include "tipos.hpp"

namespace jvm {

/** @brief Unidade de código usada para caracteres inválidos (U+FFFD, "replacement character"). */
const char16_t CARACTERE_SUBSTITUICAO = 0xFFFD;

/**
 * @brief Decodifica UTF-8 modificado para uma sequência de unidades UTF-16.
 * @param[in] bytes início dos bytes do CONSTANT_Utf8_info (pode ser nulo se n == 0).
 * @param[in] n quantidade de bytes.
 * @param[out] saida recebe as unidades UTF-16 (o conteúdo anterior é descartado).
 * @return true se todos os bytes formavam sequências válidas; false se algum
 *         byte precisou ser substituído por U+FFFD.
 * @details Percorre os bytes e reconhece as três formas da JVMS:
 *  - `0xxxxxxx` (1 byte, exceto o byte 0, proibido): unidade 0x01..0x7F;
 *  - `110xxxxx 10xxxxxx` (2 bytes): unidade de 11 bits (inclui `C0 80` = U+0000);
 *  - `1110xxxx 10xxxxxx 10xxxxxx` (3 bytes): unidade de 16 bits (inclui surrogates).
 *
 * Um byte inicial inválido (0x00, 0x80..0xBF, 0xF0..0xFF) ou uma sequência
 * truncada/sem byte de continuação gera U+FFFD e consome apenas 1 byte, para
 * ressincronizar no byte seguinte. Toda leitura confere o índice contra n.
 */
bool decodificarUtf8Modificado(const u1* bytes, std::size_t n, std::u16string& saida);

/**
 * @brief Converte unidades UTF-16 para UTF-8 padrão.
 * @param[in] texto unidades UTF-16 (por exemplo, o resultado de decodificarUtf8Modificado()).
 * @param[out] saida recebe os bytes UTF-8 (o conteúdo anterior é descartado).
 * @return true se não havia surrogates isolados; false se algum foi trocado por U+FFFD.
 * @details Um par surrogate alto (D800..DBFF) seguido de baixo (DC00..DFFF)
 * vira um único code point de 4 bytes em UTF-8. Surrogates isolados viram
 * U+FFFD. U+0000 é gravado como o byte 0 (o std::string comporta), e quem
 * exibe deve escapá-lo (ver escaparTexto() em formatacao.hpp).
 */
bool utf16ParaUtf8(const std::u16string& texto, std::string& saida);

/**
 * @brief Converte UTF-8 modificado diretamente para UTF-8 padrão.
 * @param[in] bytes início dos bytes do CONSTANT_Utf8_info (pode ser nulo se n == 0).
 * @param[in] n quantidade de bytes.
 * @param[out] saida recebe o texto em UTF-8 padrão.
 * @return true se a entrada era totalmente válida.
 * @details Encadeia decodificarUtf8Modificado() e utf16ParaUtf8(); o
 * resultado é sempre UTF-8 bem formado, mesmo que a entrada seja inválida.
 */
bool utf8ModificadoParaUtf8(const u1* bytes, std::size_t n, std::string& saida);

/**
 * @brief Acrescenta a codificação UTF-8 de um code point a uma string.
 * @param[in] codePoint valor Unicode entre 0 e 0x10FFFF (outros valores viram U+FFFD).
 * @param[in,out] saida string que recebe 1 a 4 bytes no final.
 * @details Escolhe o tamanho da sequência pela faixa do code point
 * (até 0x7F, 0x7FF, 0xFFFF ou 0x10FFFF) e monta os bytes com máscaras sem sinal.
 */
void anexarCodePointUtf8(u4 codePoint, std::string& saida);

} // namespace jvm

#endif // JVM_UTF8_MODIFICADO_HPP
