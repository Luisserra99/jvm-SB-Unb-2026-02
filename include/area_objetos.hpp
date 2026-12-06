/**
 * @file area_objetos.hpp
 * @brief Área de objetos: objetos, arrays e blocos de estáticos guardados em arquivo.
 *
 * Substitui a "heap" da JVM: cada objeto ou array é um bloco do arquivo da área de objetos
 * (ArquivoMemoria) e uma referência Java é o offset desse bloco (0 = null). A alocação é
 * sequencial e não há coletor de lixo (programas de teste pequenos cabem no limite).
 *
 * Layout de um bloco:
 *
 * | offset | tamanho | campo |
 * |---|---|---|
 * | 0  | u1 | marca: 'O' (0x4F) objeto ou 'A' (0x41) array |
 * | 1  | u1 | tipo do elemento (arrays: T_INT, T_REFERENCIA...) |
 * | 2  | u2 | objeto: id da classe; array: id da classe-base do elemento (String para String[] e String[][]; CLASSE_NENHUMA se a base é primitiva) |
 * | 4  | u4 | objeto: quantidade de slots; array: comprimento (arraylength) |
 * | 8  | u4 | hash de identidade (hashCode() de Object) |
 * | 12 | 2 bytes | reservado |
 * | 14 | u1 | array: tipo-base (inclusive em arrays multidimensionais vazios) |
 * | 15 | u1 | array: dimensões do tipo do elemento (0 = elemento não é array) |
 * | 16 | ... | objeto: slots de 8 bytes (mesmo formato dos frames); array: elementos com o
 *               tamanho natural (1 byte para byte/boolean, 2 para char/short, 4 para
 *               int/float/referência, 8 para long/double), big-endian |
 */
#ifndef JVM_AREA_OBJETOS_HPP
#define JVM_AREA_OBJETOS_HPP

#include <cstddef>

#include "frame.hpp"
#include "memoria_arquivo.hpp"
#include "value.hpp"

namespace jvm {

/** @brief Códigos de tipo de elemento (os de 4 a 11 são o atype do newarray, JVMS tabela 6.5.newarray-A). */
enum TipoElementoArray {
    T_BOOLEAN = 4,      /**< boolean[] (1 byte por elemento). */
    T_CHAR = 5,         /**< char[] (2 bytes, sem sinal). */
    T_FLOAT = 6,        /**< float[] (4 bytes). */
    T_DOUBLE = 7,       /**< double[] (8 bytes). */
    T_BYTE = 8,         /**< byte[] (1 byte, com sinal). */
    T_SHORT = 9,        /**< short[] (2 bytes, com sinal). */
    T_INT = 10,         /**< int[] (4 bytes). */
    T_LONG = 11,        /**< long[] (8 bytes). */
    T_REFERENCIA = 12   /**< Array de referências (objetos ou outros arrays), 4 bytes. */
};

/** @brief Tamanho do cabeçalho de um bloco da área de objetos. */
const u4 TAM_CABECALHO_OBJETO = 16u;
/** @brief Marca de bloco de objeto. */
const u1 MARCA_OBJETO = 0x4Fu;
/** @brief Marca de bloco de array. */
const u1 MARCA_ARRAY = 0x41u;

/**
 * @brief Área de objetos (a "heap" da JVM, em arquivo).
 */
class AreaObjetos {
public:
    /**
     * @brief Cria a área sem região associada.
     * @details iniciar() precisa ser chamada antes de alocar.
     */
    AreaObjetos();
    /**
     * @brief Associa a área a uma região de memória.
     * @param[in] mem região (arquivo) dos objetos; deve ter sido aberta com bytes reservados,
     *            para que nenhum objeto fique no offset 0 (null).
     * @details Zera o contador de objetos.
     */
    void iniciar(ArquivoMemoria* mem);

    /**
     * @brief Cria um objeto com todos os campos zerados (default: 0, 0.0, null).
     * @param[in] classe id da classe.
     * @param[in] slots quantidade de slots de campos (long/double contam 2).
     * @return a referência, ou REFERENCIA_NULA se a área estiver cheia (OutOfMemoryError).
     * @details Os slots começam com tag TOP; lerCampo() de um slot TOP devolve o default
     * conforme o descritor, via lerCampoTipado().
     */
    u4 novoObjeto(u2 classe, u2 slots);
    /**
     * @brief Cria um array com os elementos zerados.
     * @param[in] tipoElemento TipoElementoArray.
     * @param[in] classeElemento id da classe-base do elemento ("String" tanto em String[] quanto
     *            em String[][]), ou CLASSE_NENHUMA se a base é primitiva (int[], int[][]...).
     * @param[in] dimensoesElemento quantas dimensões o elemento tem (0 se não é array):
     *            int[] -> tipo T_INT, dims 0; int[][] -> T_REFERENCIA, dims 1; String[] ->
     *            T_REFERENCIA, dims 0.
     * @param[in] comprimento quantidade de elementos (já conferido como >= 0 pelo chamador).
     * @return a referência, ou REFERENCIA_NULA se a área estiver cheia.
     * @details Reserva 16 + comprimento * tamanhoElemento() bytes.
     */
    u4 novoArray(u1 tipoElemento, u2 classeElemento, u1 dimensoesElemento, u4 comprimento);

    /**
     * @brief Diz se @p ref aponta para um bloco válido.
     * @param[in] ref referência.
     * @return true se ref != 0, está dentro da área e o bloco tem marca válida.
     * @details Proteção contra referências corrompidas.
     */
    bool valida(u4 ref);
    /**
     * @brief Diz se a referência é um array.
     * @param[in] ref referência não nula.
     * @return true se a marca for 'A'.
     * @exception ErroExecucao se a referência for inválida.
     */
    bool ehArray(u4 ref);
    /**
     * @brief Classe de um objeto.
     * @param[in] ref referência não nula.
     * @return id da classe (para arrays: id da classe-base do elemento, ou CLASSE_NENHUMA).
     * @exception ErroExecucao se a referência for inválida.
     */
    u2 classeDe(u4 ref);
    /**
     * @brief Tipo do elemento de um array.
     * @param[in] ref referência para array.
     * @return TipoElementoArray.
     * @exception ErroExecucao se não for array.
     */
    u1 tipoElemento(u4 ref);
    /**
     * @brief Dimensões do elemento de um array (0 se o elemento não é array).
     * @param[in] ref referência para array.
     * @return as dimensões.
     * @exception ErroExecucao se não for array.
     */
    u1 dimensoesElemento(u4 ref);
    /** @brief Tipo primitivo ou de referência na base do array, inclusive multidimensional. */
    u1 tipoBase(u4 ref);
    /** @brief Define o tipo-base de um array de componentes que também são arrays. */
    void definirTipoBase(u4 ref, u1 tipo);
    /**
     * @brief Comprimento de um array (arraylength).
     * @param[in] ref referência para array.
     * @return o comprimento.
     * @exception ErroExecucao se não for array.
     */
    u4 comprimento(u4 ref);
    /**
     * @brief Hash de identidade (Object.hashCode()).
     * @param[in] ref referência não nula.
     * @return o hash gravado no cabeçalho.
     * @exception ErroExecucao se a referência for inválida.
     */
    u4 hashIdentidade(u4 ref);

    /**
     * @brief Lê um campo (slot) de um objeto.
     * @param[in] ref referência para objeto.
     * @param[in] slot slot do campo.
     * @param[in] tipoDescritor primeiro caractere do descritor do campo; define o default
     *            quando o slot nunca foi escrito (TOP): 0, 0L, 0.0f, 0.0 ou null.
     * @return o valor.
     * @exception ErroExecucao se o slot não existir.
     */
    Value lerCampo(u4 ref, u2 slot, char tipoDescritor);
    /**
     * @brief Escreve um campo (slot) de um objeto.
     * @param[in] ref referência para objeto.
     * @param[in] slot slot do campo.
     * @param[in] v valor (long/double ocupam slot e slot + 1).
     * @exception ErroExecucao se o slot não existir.
     */
    void escreverCampo(u4 ref, u2 slot, const Value& v);

    /**
     * @brief Lê um elemento de array convertido para Value.
     * @param[in] ref referência para array.
     * @param[in] indice índice (o chamador já conferiu 0 <= indice < comprimento).
     * @return byte/boolean e short com extensão de sinal, char sem sinal (todos como INT);
     *         FLOAT, LONG, DOUBLE ou REFERENCE conforme o tipo.
     * @exception ErroExecucao se o índice estiver fora do array.
     */
    Value lerElemento(u4 ref, u4 indice);
    /**
     * @brief Escreve um elemento de array.
     * @param[in] ref referência para array.
     * @param[in] indice índice (já conferido pelo chamador).
     * @param[in] v valor: INT para byte/boolean/char/short/int (truncado ao tamanho do
     *            elemento), FLOAT, LONG, DOUBLE ou REFERENCE.
     * @exception ErroExecucao se o índice estiver fora do array ou o tipo não bater.
     */
    void escreverElemento(u4 ref, u4 indice, const Value& v);
    /**
     * @brief Lê um char de um char[] (atalho usado pelas strings simuladas).
     * @param[in] ref referência para char[].
     * @param[in] indice índice.
     * @return a unidade UTF-16.
     * @exception ErroExecucao se o índice estiver fora do array.
     */
    u2 lerChar(u4 ref, u4 indice);
    /**
     * @brief Escreve um char num char[].
     * @param[in] ref referência para char[].
     * @param[in] indice índice.
     * @param[in] c unidade UTF-16.
     * @exception ErroExecucao se o índice estiver fora do array.
     */
    void escreverChar(u4 ref, u4 indice, u2 c);

    /**
     * @brief Tamanho de um elemento, em bytes.
     * @param[in] tipo TipoElementoArray.
     * @return 1, 2, 4 ou 8.
     * @exception ErroExecucao se o tipo for inválido.
     */
    static u4 tamanhoElemento(u1 tipo);
    /**
     * @brief Tipo de elemento correspondente a um caractere de descritor.
     * @param[in] c 'Z', 'C', 'F', 'D', 'B', 'S', 'I', 'J', 'L' ou '['.
     * @return o TipoElementoArray ('L' e '[' dão T_REFERENCIA), ou 0 se inválido.
     * @details Usado por multianewarray e pela biblioteca simulada.
     */
    static u1 tipoDeDescritor(char c);
    /**
     * @brief Caractere de descritor de um tipo de elemento.
     * @param[in] tipo TipoElementoArray.
     * @return 'Z', 'C', 'F', 'D', 'B', 'S', 'I', 'J' ou 'L'.
     * @details Usado para montar nomes de arrays ("[I") em toString().
     */
    static char descritorDeTipo(u1 tipo);
    /**
     * @brief Quantidade de objetos e arrays criados.
     * @return o contador.
     * @details Estatística mostrada com --estatisticas.
     */
    unsigned long quantidadeCriados() const;

private:
    /**
     * @brief Lê e confere o cabeçalho de um bloco.
     * @param[in] ref referência.
     * @param[out] h os 16 bytes do cabeçalho.
     * @exception ErroExecucao se a referência for inválida.
     */
    void cabecalho(u4 ref, u1* h);
    /**
     * @brief Confere que @p ref é um array e devolve tipo e comprimento.
     * @param[in] ref referência.
     * @param[out] tipo tipo do elemento.
     * @param[out] comp comprimento.
     * @exception ErroExecucao se não for array.
     */
    void dadosArray(u4 ref, u1& tipo, u4& comp);

    ArquivoMemoria* mem_;      /**< Região dos objetos. */
    unsigned long criados_;    /**< Objetos e arrays criados. */
};

} // namespace jvm

#endif // JVM_AREA_OBJETOS_HPP
