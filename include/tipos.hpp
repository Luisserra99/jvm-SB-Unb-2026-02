/**
 * @file tipos.hpp
 * @brief Tipos básicos do formato .class (u1, u2, u4) e exceções do projeto.
 *
 * Os nomes u1, u2 e u4 seguem a notação da JVMS (seção 4.1): inteiros sem
 * sinal de 1, 2 e 4 bytes. Todo o projeto fica no namespace ::jvm.
 */
#ifndef JVM_TIPOS_HPP
#define JVM_TIPOS_HPP

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>

/**
 * @namespace jvm
 * @brief Namespace de todo o código do leitor-exibidor (e, no futuro, do interpretador).
 */
namespace jvm {

/** @brief Inteiro sem sinal de 1 byte (notação da JVMS). */
typedef std::uint8_t u1;
/** @brief Inteiro sem sinal de 2 bytes, lido em big-endian (notação da JVMS). */
typedef std::uint16_t u2;
/** @brief Inteiro sem sinal de 4 bytes, lido em big-endian (notação da JVMS). */
typedef std::uint32_t u4;

/**
 * @brief Erro de formato do arquivo .class (arquivo truncado, corrompido ou inválido).
 *
 * @details Equivale ao java.lang.ClassFormatError da JVM. Guarda o offset
 * (posição em bytes, a partir do início do arquivo) onde o problema foi
 * detectado. A mensagem devolvida por what() já inclui o offset em
 * hexadecimal e em decimal, por exemplo:
 * `offset 0x00000004 (4): fim inesperado dos dados ao ler 'major_version'`.
 */
class ClassFormatError : public std::runtime_error {
public:
    /**
     * @brief Cria o erro de formato.
     * @param[in] mensagem descrição do problema (ASCII, sem o offset).
     * @param[in] offset posição absoluta no arquivo onde o erro foi detectado.
     * @details Monta a mensagem completa com montarMensagemFormato() e a
     * repassa para std::runtime_error; o offset fica disponível em offset().
     */
    ClassFormatError(const std::string& mensagem, std::size_t offset);

    /**
     * @brief Devolve o offset onde o erro foi detectado.
     * @return posição absoluta, em bytes, a partir do início do arquivo.
     * @details Apenas devolve o valor guardado no construtor.
     */
    std::size_t offset() const;

    /**
     * @brief Devolve só a descrição do problema, sem o prefixo com o offset.
     * @return a mensagem passada ao construtor.
     * @details Útil para quem quer montar a própria mensagem (por exemplo, o
     * exibidor ao marcar um atributo malformado).
     */
    const std::string& descricao() const;

private:
    std::size_t offset_;     /**< Offset absoluto do erro no arquivo. */
    std::string descricao_;  /**< Mensagem sem o prefixo do offset. */
};

/**
 * @brief Erro de entrada e saída (arquivo inexistente, sem permissão, falha de leitura).
 * @details Separado de ClassFormatError para que a CLI possa diferenciar
 * "não consegui ler o arquivo" de "o arquivo não é um .class válido".
 */
class ErroArquivo : public std::runtime_error {
public:
    /**
     * @brief Cria o erro de E/S.
     * @param[in] mensagem descrição do problema, incluindo o caminho do arquivo.
     * @details Repassa a mensagem para std::runtime_error.
     */
    explicit ErroArquivo(const std::string& mensagem);
};

/**
 * @brief Erro interno e fatal do interpretador (bytecode inconsistente, limite excedido, opcode
 *        não implementado).
 * @details Não representa exceções Java: estas são objetos na área de objetos e são tratadas
 * pela exception_table (ver Interpretador::lancarExcecao()). Um ErroExecucao encerra a JVM com
 * mensagem no stderr e código de saída 1.
 */
class ErroExecucao : public std::runtime_error {
public:
    /**
     * @brief Cria o erro.
     * @param[in] mensagem descrição do problema.
     * @details Repassa a mensagem para std::runtime_error.
     */
    explicit ErroExecucao(const std::string& mensagem);
};

/**
 * @brief Monta a mensagem completa de um erro de formato.
 * @param[in] mensagem descrição do problema.
 * @param[in] offset posição absoluta no arquivo.
 * @return texto no formato `offset 0x%08X (%u): mensagem`.
 * @details Formata o offset com snprintf (hexadecimal com 8 dígitos e
 * decimal) e concatena a descrição. Usada pelo construtor de ClassFormatError.
 */
std::string montarMensagemFormato(const std::string& mensagem, std::size_t offset);

} // namespace jvm

#endif // JVM_TIPOS_HPP
