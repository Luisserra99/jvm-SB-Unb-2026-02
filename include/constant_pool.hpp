/**
 * @file constant_pool.hpp
 * @brief Constant pool (JVMS 4.4): entradas, leitura e resolução tolerante de índices.
 */
#ifndef JVM_CONSTANT_POOL_HPP
#define JVM_CONSTANT_POOL_HPP

#include <cstdint>
#include <string>
#include <vector>

#include "leitor_bytes.hpp"
#include "tipos.hpp"

namespace jvm {

/**
 * @brief Tags das entradas do constant pool aceitas para bytecode Java 2 a 8 (JVMS tabela 4.4-A).
 */
enum TagConstante {
    TAG_INVALIDA = 0,                  /**< Slot 0 ou slot de continuação de Long/Double (não é tag do arquivo). */
    CONSTANT_Utf8 = 1,                 /**< Texto em UTF-8 modificado. */
    CONSTANT_Integer = 3,              /**< int de 32 bits. */
    CONSTANT_Float = 4,                /**< float IEEE 754. */
    CONSTANT_Long = 5,                 /**< long de 64 bits (ocupa 2 slots). */
    CONSTANT_Double = 6,               /**< double IEEE 754 (ocupa 2 slots). */
    CONSTANT_Class = 7,                /**< Referência a classe ou interface. */
    CONSTANT_String = 8,               /**< Literal java.lang.String. */
    CONSTANT_Fieldref = 9,             /**< Referência a campo. */
    CONSTANT_Methodref = 10,           /**< Referência a método de classe. */
    CONSTANT_InterfaceMethodref = 11,  /**< Referência a método de interface. */
    CONSTANT_NameAndType = 12,         /**< Par nome + descritor. */
    CONSTANT_MethodHandle = 15,        /**< Method handle (Java 7+). */
    CONSTANT_MethodType = 16,          /**< Tipo de método (Java 7+). */
    CONSTANT_InvokeDynamic = 18        /**< Call site do invokedynamic (Java 7+). */
};

/**
 * @brief Máscara de bit de uma tag, para montar conjuntos de tags aceitas.
 * @param[in] tag valor da tag (0 a 31).
 * @return `1u << tag`.
 * @details Permite expressar "Methodref ou InterfaceMethodref" como
 * `bitTag(CONSTANT_Methodref) | bitTag(CONSTANT_InterfaceMethodref)`.
 */
inline u4 bitTag(unsigned int tag) {
    return (tag < 32u) ? (static_cast<u4>(1) << tag) : 0u;
}

/**
 * @brief Uma entrada do constant pool (cp_info), com os campos de todas as tags.
 *
 * @details Em vez de uma hierarquia de classes, a entrada guarda os campos
 * com os mesmos nomes da JVMS; cada tag usa só alguns deles (indicados em
 * cada campo) e os demais ficam zerados. Isso mantém a estrutura copiável e
 * fácil de comparar com a especificação. Entradas Long/Double ocupam dois
 * índices: o segundo fica com tag = TAG_INVALIDA e continuacao = true.
 */
struct CpInfo {
    u1 tag;                       /**< Tag (TagConstante); TAG_INVALIDA no slot 0 e nos slots de continuação. */
    bool continuacao;             /**< true se este é o 2º slot de um Long/Double ("large numeric continued"). */
    std::size_t offset;           /**< Offset absoluto do byte da tag no arquivo. */
    u2 nameIndex;                 /**< Class, NameAndType: índice do Utf8 com o nome. */
    u2 classIndex;                /**< Fieldref, Methodref, InterfaceMethodref: índice da Class. */
    u2 nameAndTypeIndex;          /**< Fieldref, Methodref, InterfaceMethodref, InvokeDynamic: índice do NameAndType. */
    u2 stringIndex;               /**< String: índice do Utf8 com o texto. */
    u2 descriptorIndex;           /**< NameAndType, MethodType: índice do Utf8 com o descritor. */
    u2 bootstrapMethodAttrIndex;  /**< InvokeDynamic: índice na tabela do atributo BootstrapMethods. */
    u1 referenceKind;             /**< MethodHandle: tipo de referência (1 a 9, REF_getField...). */
    u2 referenceIndex;            /**< MethodHandle: índice do Fieldref/Methodref/InterfaceMethodref. */
    u4 bytes;                     /**< Integer, Float: os 4 bytes do valor. */
    u4 highBytes;                 /**< Long, Double: 4 bytes mais significativos. */
    u4 lowBytes;                  /**< Long, Double: 4 bytes menos significativos. */
    std::vector<u1> utf8Bytes;    /**< Utf8: bytes crus, como estão no arquivo (UTF-8 modificado). */
    std::string utf8Texto;        /**< Utf8: texto convertido para UTF-8 padrão (sem escapes). */
    bool utf8Valido;              /**< Utf8: false se algum byte inválido virou U+FFFD. */

    /**
     * @brief Cria uma entrada vazia (tag inválida, todos os campos zerados).
     * @details Garante que nenhum campo fica sem inicialização.
     */
    CpInfo();

    /**
     * @brief Valor de um CONSTANT_Integer.
     * @return bytes reinterpretado como int32_t.
     * @details Chama inteiroDeBits(); o chamador deve conferir a tag antes.
     */
    std::int32_t valorInteger() const;

    /**
     * @brief Valor de um CONSTANT_Float.
     * @return bytes reinterpretado como float IEEE 754.
     * @details Chama floatDeBits(); o chamador deve conferir a tag antes.
     */
    float valorFloat() const;

    /**
     * @brief Valor de um CONSTANT_Long.
     * @return (highBytes << 32) | lowBytes como int64_t.
     * @details Chama longDeBits(); o chamador deve conferir a tag antes.
     */
    std::int64_t valorLong() const;

    /**
     * @brief Valor de um CONSTANT_Double.
     * @return os 64 bits reinterpretados como double IEEE 754.
     * @details Chama doubleDeBits(); o chamador deve conferir a tag antes.
     */
    double valorDouble() const;
};

/**
 * @brief Nome da estrutura da JVMS para uma tag.
 * @param[in] tag tag da entrada.
 * @return por exemplo "CONSTANT_Methodref_info"; "CONSTANT_<tag N desconhecida>" para tags fora da tabela.
 * @details Usada nos títulos das entradas do pool e nas mensagens de tipo inesperado.
 */
std::string nomeEstruturaTag(u1 tag);

/**
 * @brief Nome curto de uma tag (sem o prefixo CONSTANT_ e o sufixo _info).
 * @param[in] tag tag da entrada.
 * @return por exemplo "Methodref"; "tag N" para tags desconhecidas.
 * @details Usada em mensagens curtas.
 */
std::string nomeCurtoTag(u1 tag);

/**
 * @brief Nome do reference_kind de um CONSTANT_MethodHandle (JVMS tabela 5.4.3.5-A).
 * @param[in] tipo valor de reference_kind (1 a 9).
 * @return por exemplo "REF_invokeStatic"; "REF_<invalido N>" fora da faixa.
 * @details Consulta uma tabela indexada pelo valor.
 */
std::string nomeReferenceKind(u1 tipo);

/**
 * @brief Constant pool de um arquivo .class, indexado de 1 a constant_pool_count - 1.
 *
 * @details Guarda as entradas num vetor com constant_pool_count posições (a
 * posição 0 não é usada). As funções resolverXxx() devolvem textos prontos
 * para exibição e nunca falham: índices inválidos (0, fora do intervalo,
 * slot de continuação ou tag errada) viram marcadores como
 * `<indice invalido #N>`. As funções que devolvem ponteiros (entrada(),
 * textoUtf8()) devolvem nullptr nos mesmos casos e servem ao interpretador.
 */
class ConstantPool {
public:
    /**
     * @brief Cria um pool vazio (constant_pool_count = 0).
     * @details Estado válido antes de ler(); todas as consultas devolvem "inválido".
     */
    ConstantPool();

    /**
     * @brief Lê constant_pool_count e todas as entradas.
     * @param[in,out] leitor leitor posicionado em constant_pool_count; avança até depois do pool.
     * @details Algoritmo:
     *  1. lê constant_pool_count (u2), que deve ser >= 1;
     *  2. confere que restam pelo menos 3 bytes por entrada (menor entrada possível) antes de alocar;
     *  3. para i = 1 .. count - 1 lê a tag e os campos da tag (lerEntrada());
     *     Long e Double ocupam também o índice i + 1, marcado como continuação;
     *  4. tags desconhecidas e Long/Double no último índice geram erro de formato.
     * @exception ClassFormatError se o pool estiver truncado ou tiver tag inválida.
     */
    void ler(LeitorBytes& leitor);

    /**
     * @brief Valor de constant_pool_count lido do arquivo.
     * @return o número de entradas + 1 (0 se o pool ainda não foi lido).
     * @details É o tamanho do vetor interno.
     */
    u2 count() const;

    /**
     * @brief Entrada com índice válido e utilizável.
     * @param[in] indice índice no pool.
     * @return ponteiro para a entrada, ou nullptr se indice == 0, indice >= count()
     *         ou se o índice é o slot de continuação de um Long/Double.
     * @details Nunca acessa o vetor fora dos limites.
     */
    const CpInfo* entrada(u2 indice) const;

    /**
     * @brief Entrada com índice válido e tag esperada.
     * @param[in] indice índice no pool.
     * @param[in] tag tag esperada.
     * @return ponteiro para a entrada, ou nullptr se o índice for inválido ou a tag diferente.
     * @details Chama entrada(u2) e compara a tag.
     */
    const CpInfo* entrada(u2 indice, u1 tag) const;

    /**
     * @brief Entrada crua de qualquer slot (inclusive o 0 e os de continuação).
     * @param[in] indice índice no pool.
     * @return ponteiro para a entrada, ou nullptr se indice >= count().
     * @details Usada pelo exibidor para mostrar também os slots inutilizáveis.
     */
    const CpInfo* slot(u2 indice) const;

    /**
     * @brief Texto (UTF-8 padrão, sem escapes) de um CONSTANT_Utf8.
     * @param[in] indice índice no pool.
     * @return ponteiro para o texto, ou nullptr se o índice não for um Utf8 válido.
     * @details Pensada para o interpretador, que precisa do texto exato (sem escapes).
     */
    const std::string* textoUtf8(u2 indice) const;

    /**
     * @brief Texto de um Utf8, escapado, pronto para exibição.
     * @param[in] indice índice no pool.
     * @return o texto, ou um marcador `<indice invalido #N>` / `<#N nao e Utf8 ...>`.
     * @details Aplica escaparTexto() ao texto decodificado.
     */
    std::string resolverUtf8(u2 indice) const;

    /**
     * @brief Nome de uma classe a partir de um CONSTANT_Class.
     * @param[in] indice índice de um CONSTANT_Class.
     * @return o nome interno (por exemplo "java/lang/Object") ou um marcador de erro.
     * @details Confere a tag Class e resolve name_index com resolverUtf8().
     */
    std::string resolverClasse(u2 indice) const;

    /**
     * @brief Texto "nome : descritor" de um CONSTANT_NameAndType.
     * @param[in] indice índice de um CONSTANT_NameAndType.
     * @return por exemplo `"<init> : ()V"` ou um marcador de erro.
     * @details Confere a tag e resolve name_index e descriptor_index.
     */
    std::string resolverNomeETipo(u2 indice) const;

    /**
     * @brief Texto "Classe.nome : descritor" de um Fieldref/Methodref/InterfaceMethodref.
     * @param[in] indice índice da referência.
     * @return por exemplo "java/io/PrintStream.println : (I)V" ou um marcador de erro.
     * @details Confere se a tag é de referência a membro e resolve class_index
     * (resolverClasse()) e name_and_type_index (resolverNomeETipo()).
     */
    std::string resolverMembro(u2 indice) const;

    /**
     * @brief Valor "representado" por qualquer entrada, no estilo do jclasslib.
     * @param[in] indice índice no pool.
     * @return Utf8: o texto; Integer/Long: o número; Float/Double: o número no
     *         formato do Java; Class: o nome; String: o texto; referências:
     *         "Classe.nome : desc"; NameAndType: "nome : desc"; MethodHandle:
     *         "REF_xxx Classe.nome : desc"; MethodType: o descritor;
     *         InvokeDynamic: "bootstrap #k nome : desc". Índices inválidos
     *         viram marcadores.
     * @details Cada caso resolve só índices do tipo esperado (por exemplo, um
     * MethodHandle só segue para Fieldref/Methodref/InterfaceMethodref). Por
     * isso não há recursão infinita mesmo com um pool malicioso que tenha ciclos.
     */
    std::string resolver(u2 indice) const;

    /**
     * @brief Referência ao pool no formato do jclasslib: "#N <valor>".
     * @param[in] indice índice no pool.
     * @return "#N <valor>" (valor de resolver()), ou "#N <indice invalido>" etc.
     * @details Não confere a tag; para isso use referencia(u2, u4).
     */
    std::string referencia(u2 indice) const;

    /**
     * @brief Referência ao pool conferindo a tag: "#N <valor>".
     * @param[in] indice índice no pool.
     * @param[in] tagsAceitas conjunto de tags aceitas (OU de bitTag()).
     * @return "#N <valor>" e, se a tag não for uma das aceitas, o sufixo
     *         " [tipo inesperado: CONSTANT_Xxx]".
     * @details Mostra o valor mesmo com tag errada (é mais informativo) e só
     * acrescenta o aviso.
     */
    std::string referencia(u2 indice, u4 tagsAceitas) const;

    /**
     * @brief Mensagem que descreve por que um índice não é utilizável.
     * @param[in] indice índice no pool.
     * @return texto vazio se o índice é válido; senão "indice invalido #N"
     *         ou "indice invalido #N (slot de continuacao de long/double)".
     * @details Base dos marcadores usados pelas funções resolverXxx().
     */
    std::string motivoIndiceInvalido(u2 indice) const;

private:
    /**
     * @brief Lê os campos de uma entrada cuja tag já foi lida.
     * @param[in,out] leitor leitor posicionado logo depois do byte da tag.
     * @param[in,out] e entrada a preencher (tag e offset já definidos).
     * @details Um switch por tag lê os campos na ordem da JVMS 4.4. Utf8 lê
     * length e os bytes e os decodifica com utf8ModificadoParaUtf8(). Uma tag
     * fora da tabela 4.4-A (inclusive 2, 13, 14, 17 e as do Java 9+) é erro de formato.
     * @exception ClassFormatError se a tag for desconhecida ou faltarem bytes.
     */
    static void lerEntrada(LeitorBytes& leitor, CpInfo& e);

    /**
     * @brief Marcador de erro para um índice com tag diferente da esperada.
     * @param[in] indice índice consultado.
     * @param[in] esperado nome curto do tipo esperado (por exemplo "Utf8").
     * @return por exemplo "<#5 nao e Utf8 (e String)>" ou "<indice invalido #5>".
     * @details Usa motivoIndiceInvalido() quando o índice nem é utilizável.
     */
    std::string marcadorTipoErrado(u2 indice, const char* esperado) const;

    std::vector<CpInfo> entradas_;  /**< Entradas; tamanho = constant_pool_count, posição 0 sem uso. */
};

} // namespace jvm

#endif // JVM_CONSTANT_POOL_HPP
