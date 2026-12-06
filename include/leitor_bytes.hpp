/**
 * @file leitor_bytes.hpp
 * @brief Leitor big-endian com checagem de limites sobre um buffer em memória.
 *
 * Toda a leitura do .class passa por esta classe. Ela nunca lê fora do
 * buffer: se faltarem bytes, lança ClassFormatError com o offset absoluto.
 * Os valores multibyte são montados byte a byte, então o resultado não
 * depende da endianness do computador.
 */
#ifndef JVM_LEITOR_BYTES_HPP
#define JVM_LEITOR_BYTES_HPP

#include <cstddef>
#include <vector>

#include "tipos.hpp"

namespace jvm {

/**
 * @brief Cursor de leitura sobre uma janela [dados, dados + tamanho) de um buffer.
 *
 * @details O leitor não é dono dos dados (só guarda o ponteiro). Um
 * sub-leitor (extrairSubLeitor()) enxerga apenas uma fatia do buffer, por
 * exemplo o conteúdo de um atributo, e por isso não consegue ultrapassar o
 * attribute_length declarado. O campo base_ guarda o offset da janela em
 * relação ao início do arquivo, para que as mensagens de erro mostrem a
 * posição absoluta.
 */
class LeitorBytes {
public:
    /**
     * @brief Cria um leitor sobre a janela indicada.
     * @param[in] dados início da janela (pode ser nulo se tamanho == 0).
     * @param[in] tamanho quantidade de bytes da janela.
     * @param[in] deslocamentoBase offset absoluto do primeiro byte da janela no arquivo.
     * @details A posição inicial é 0. Nenhum byte é lido no construtor.
     */
    LeitorBytes(const u1* dados, std::size_t tamanho, std::size_t deslocamentoBase = 0);

    /**
     * @brief Lê um u1.
     * @param[in] campo nome do campo lido (usado na mensagem de erro).
     * @return o byte lido.
     * @details Confere com exigirBytes() que existe 1 byte e avança a posição.
     * @exception ClassFormatError se não houver bytes suficientes.
     */
    u1 lerU1(const char* campo);

    /**
     * @brief Lê um u2 em big-endian.
     * @param[in] campo nome do campo lido (usado na mensagem de erro).
     * @return o valor de 16 bits sem sinal.
     * @details Confere os limites e monta `(b0 << 8) | b1` em aritmética sem
     * sinal, independentemente da endianness do host.
     * @exception ClassFormatError se não houver bytes suficientes.
     */
    u2 lerU2(const char* campo);

    /**
     * @brief Lê um u4 em big-endian.
     * @param[in] campo nome do campo lido (usado na mensagem de erro).
     * @return o valor de 32 bits sem sinal.
     * @details Confere os limites e monta `(b0 << 24) | (b1 << 16) | (b2 << 8) | b3`
     * em u4 (sem deslocar valores com sinal, o que seria comportamento indefinido).
     * @exception ClassFormatError se não houver bytes suficientes.
     */
    u4 lerU4(const char* campo);

    /**
     * @brief Copia n bytes para um vetor.
     * @param[in] n quantidade de bytes.
     * @param[out] destino vetor que recebe exatamente os n bytes (o conteúdo anterior é descartado).
     * @param[in] campo nome do campo lido (usado na mensagem de erro).
     * @details Confere os limites antes de alocar, de modo que uma contagem
     * absurda nunca provoca uma alocação grande.
     * @exception ClassFormatError se não houver bytes suficientes.
     */
    void lerBytes(std::size_t n, std::vector<u1>& destino, const char* campo);

    /**
     * @brief Cria um leitor para os próximos n bytes e avança este leitor além deles.
     * @param[in] n tamanho da sub-janela.
     * @param[in] campo nome do trecho (usado na mensagem de erro).
     * @return um LeitorBytes que só enxerga os n bytes seguintes.
     * @details Usado para ler o conteúdo de um atributo dentro do seu
     * attribute_length. O deslocamento base do sub-leitor é o offset absoluto
     * da posição atual.
     * @exception ClassFormatError se não houver n bytes restantes.
     */
    LeitorBytes extrairSubLeitor(std::size_t n, const char* campo);

    /**
     * @brief Garante que ainda existem pelo menos n bytes.
     * @param[in] n quantidade de bytes necessária.
     * @param[in] campo nome do campo (usado na mensagem de erro).
     * @details Compara n com restante(); se faltar, lança o erro com o offset
     * absoluto da posição atual e as quantidades necessária e disponível.
     * @exception ClassFormatError se restante() < n.
     */
    void exigirBytes(std::size_t n, const char* campo) const;

    /**
     * @brief Valida uma contagem de elementos antes de alocar memória para eles.
     * @param[in] contagem número de elementos declarado no arquivo.
     * @param[in] bytesMinimosPorElemento tamanho mínimo, em bytes, de cada elemento.
     * @param[in] campo nome da contagem (usado na mensagem de erro).
     * @details Calcula contagem * bytesMinimosPorElemento em 64 bits (sem
     * overflow) e confere com restante(). Assim, um arquivo pequeno nunca
     * consegue pedir a alocação de um vetor enorme.
     * @exception ClassFormatError se os bytes restantes não comportam os elementos.
     */
    void exigirContagem(std::size_t contagem, std::size_t bytesMinimosPorElemento,
                        const char* campo) const;

    /**
     * @brief Posição atual em relação ao início do arquivo.
     * @return deslocamento base + posição.
     * @details Usado nas mensagens de erro e para registrar onde cada estrutura começa.
     */
    std::size_t offsetAbsoluto() const;

    /**
     * @brief Bytes que ainda podem ser lidos.
     * @return tamanho da janela menos a posição atual.
     * @details Nunca é negativo: a posição nunca passa do tamanho.
     */
    std::size_t restante() const;

    /**
     * @brief Indica se todos os bytes da janela já foram consumidos.
     * @return true se restante() == 0.
     * @details Usado para detectar bytes sobrando no fim de um atributo.
     */
    bool fim() const;

private:
    const u1* dados_;     /**< Início da janela (não é dono da memória). */
    std::size_t tamanho_; /**< Tamanho da janela em bytes. */
    std::size_t pos_;     /**< Cursor: próximo byte a ler (0 <= pos_ <= tamanho_). */
    std::size_t base_;    /**< Offset absoluto do byte dados_[0] no arquivo. */
};

} // namespace jvm

#endif // JVM_LEITOR_BYTES_HPP
