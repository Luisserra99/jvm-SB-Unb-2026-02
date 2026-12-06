/**
 * @file value.hpp
 * @brief Valor tipado da JVM (int, long, float, double, referência, returnAddress).
 *
 * Baseado no protótipo de Henrique França (contribuicao_frame_jvm/include/value.hpp):
 * mesma interface (fromInt(), asInt(), slots()...), com a representação interna
 * compactada em 64 bits para caber nos slots dos arquivos de frames e de objetos.
 *
 * Um Value é um valor **lógico** da JVM: long e double são um único Value, mas
 * ocupam dois slots (categoria computacional 2, JVMS 2.11.1) nas variáveis locais,
 * na pilha de operandos e nos campos. Os demais tipos ocupam um slot (categoria 1).
 * boolean, byte, char e short viram INT na pilha, como na JVM real.
 */
#ifndef JVM_VALUE_HPP
#define JVM_VALUE_HPP

#include <cstddef>
#include <cstdint>

#include "tipos.hpp"

namespace jvm {

/** @brief Inteiro com sinal de 1 byte (operando de bipush, iinc...). */
typedef std::int8_t s1;
/** @brief Inteiro com sinal de 2 bytes (sipush, offsets de desvio). */
typedef std::int16_t s2;
/** @brief Inteiro com sinal de 4 bytes (goto_w, tableswitch...). */
typedef std::int32_t s4;

/** @brief Referência nula: nenhum objeto começa no offset 0 da área de objetos. */
const u4 REFERENCIA_NULA = 0u;

/**
 * @brief Valor tipado da JVM.
 *
 * @details Guarda o tipo e os bits do valor num inteiro de 64 bits. Os métodos
 * asXxx() conferem o tipo e lançam ErroExecucao se ele não bater: isso pega
 * bytecode inconsistente (ou erros do interpretador) em vez de ler lixo.
 * Value não aloca memória dinâmica: é copiado por valor.
 */
class Value {
public:
    /** @brief Tipo do valor (o código numérico é gravado no byte de tag do slot). */
    enum Type {
        TOP = 0,             /**< Sem valor: local não inicializada (não pode ser empilhado). */
        INT = 1,             /**< int (também boolean, byte, char, short). Categoria 1. */
        LONG = 2,            /**< long. Categoria 2. */
        FLOAT = 3,           /**< float. Categoria 1. */
        DOUBLE = 4,          /**< double. Categoria 2. */
        REFERENCE = 5,       /**< Referência (offset na área de objetos; 0 = null). Categoria 1. */
        RETURN_ADDRESS = 6   /**< returnAddress de jsr/jsr_w. Categoria 1. */
    };

    /**
     * @brief Cria um valor TOP (vazio).
     * @details Usado para locais ainda não inicializadas.
     */
    Value();

    /**
     * @brief Cria um int.
     * @param[in] value valor.
     * @return Value do tipo INT.
     * @details Guarda os 32 bits do valor.
     */
    static Value fromInt(std::int32_t value);
    /**
     * @brief Cria um long.
     * @param[in] value valor.
     * @return Value do tipo LONG.
     * @details Guarda os 64 bits do valor.
     */
    static Value fromLong(std::int64_t value);
    /**
     * @brief Cria um float.
     * @param[in] value valor.
     * @return Value do tipo FLOAT.
     * @details Copia os bits IEEE 754 com memcpy (sem violar strict aliasing).
     */
    static Value fromFloat(float value);
    /**
     * @brief Cria um double.
     * @param[in] value valor.
     * @return Value do tipo DOUBLE.
     * @details Copia os bits IEEE 754 com memcpy.
     */
    static Value fromDouble(double value);
    /**
     * @brief Cria uma referência.
     * @param[in] id offset do objeto na área de objetos (REFERENCIA_NULA = null).
     * @return Value do tipo REFERENCE.
     * @details Referências são offsets no arquivo da área de objetos.
     */
    static Value fromReference(std::uint32_t id);
    /**
     * @brief Cria um returnAddress (jsr, jsr_w).
     * @param[in] pc endereço de retorno (pc dentro do code[] do método).
     * @return Value do tipo RETURN_ADDRESS.
     * @details Usado só por jsr/jsr_w (empilham) e ret (lê da local).
     */
    static Value fromReturnAddress(std::uint32_t pc);
    /**
     * @brief Reconstrói um valor a partir do tipo e dos bits crus.
     * @param[in] type tipo.
     * @param[in] bits 64 bits do valor (para categoria 1 só os 32 de baixo importam).
     * @return o Value.
     * @details Usada ao ler slots dos arquivos de frames e de objetos.
     */
    static Value fromBits(Type type, std::uint64_t bits);

    /**
     * @brief Tipo do valor.
     * @return o Type.
     * @details Apenas devolve o campo.
     */
    Type type() const;
    /**
     * @brief Quantidade de slots ocupados.
     * @return 2 para LONG/DOUBLE, 0 para TOP e 1 para os demais.
     * @details Categoria computacional da JVMS 2.11.1.
     */
    std::size_t slots() const;
    /**
     * @brief Diz se o valor é de categoria 2 (long ou double).
     * @return true para LONG e DOUBLE.
     * @details Equivale a slots() == 2.
     */
    bool isCategory2() const;
    /**
     * @brief Bits crus do valor.
     * @return os 64 bits guardados.
     * @details Usada ao gravar o valor em slots de arquivo.
     */
    std::uint64_t bits() const;

    /**
     * @brief Lê o valor como int.
     * @return o int.
     * @details Confere o tipo.
     * @exception ErroExecucao se o tipo não for INT.
     */
    std::int32_t asInt() const;
    /**
     * @brief Lê o valor como long.
     * @return o long.
     * @details Confere o tipo.
     * @exception ErroExecucao se o tipo não for LONG.
     */
    std::int64_t asLong() const;
    /**
     * @brief Lê o valor como float.
     * @return o float.
     * @details Confere o tipo e reconstrói o float com memcpy.
     * @exception ErroExecucao se o tipo não for FLOAT.
     */
    float asFloat() const;
    /**
     * @brief Lê o valor como double.
     * @return o double.
     * @details Confere o tipo e reconstrói o double com memcpy.
     * @exception ErroExecucao se o tipo não for DOUBLE.
     */
    double asDouble() const;
    /**
     * @brief Lê o valor como referência.
     * @return o offset do objeto (REFERENCIA_NULA = null).
     * @details Confere o tipo.
     * @exception ErroExecucao se o tipo não for REFERENCE.
     */
    std::uint32_t asReference() const;
    /**
     * @brief Lê o valor como returnAddress.
     * @return o pc de retorno.
     * @details Confere o tipo.
     * @exception ErroExecucao se o tipo não for RETURN_ADDRESS.
     */
    std::uint32_t asReturnAddress() const;

    /**
     * @brief Nome do tipo, para mensagens de erro e rastreamento.
     * @param[in] type tipo.
     * @return por exemplo "int" ou "reference".
     * @details Tabela fixa de nomes.
     */
    static const char* typeName(Type type);

private:
    /**
     * @brief Cria um valor com tipo e bits.
     * @param[in] type tipo.
     * @param[in] bits bits do valor.
     * @details Construtor interno usado pelas fábricas fromXxx().
     */
    Value(Type type, std::uint64_t bits);

    /**
     * @brief Lança ErroExecucao de tipo inesperado.
     * @param[in] esperado tipo pedido pelo chamador.
     * @details Monta uma mensagem "valor de tipo X usado como Y".
     */
    void tipoInvalido(Type esperado) const;

    Type type_;           /**< Tipo do valor. */
    std::uint64_t bits_;  /**< Bits do valor (int e afins nos 32 de baixo). */
};

} // namespace jvm

#endif // JVM_VALUE_HPP
