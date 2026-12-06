/**
 * @file desmontador.hpp
 * @brief Decodificação do bytecode (code[]) em instruções e formatação dos mnemônicos.
 *
 * A decodificação é separada da formatação: decodificarInstrucao() produz
 * uma estrutura InstrucaoDecodificada (útil também para o futuro interpretador e para
 * testes), e formatarInstrucao() gera o texto no estilo do jclasslib, com os
 * operandos que apontam para o constant pool já resolvidos.
 */
#ifndef JVM_DESMONTADOR_HPP
#define JVM_DESMONTADOR_HPP

#include <cstdint>
#include <string>
#include <vector>

#include "constant_pool.hpp"
#include "tipos.hpp"

namespace jvm {

/**
 * @brief Resultado da decodificação de uma instrução.
 */
enum StatusInstrucao {
    INSTRUCAO_OK,               /**< Instrução decodificada. */
    INSTRUCAO_OPCODE_INVALIDO,  /**< Opcode não atribuído (0xCB a 0xFD): não dá para saber o tamanho. */
    INSTRUCAO_TRUNCADA,         /**< Os operandos passariam do fim do code[]. */
    INSTRUCAO_SWITCH_INVALIDO,  /**< tableswitch com low > high ou lookupswitch com npairs < 0. */
    INSTRUCAO_WIDE_INVALIDO     /**< wide seguido de opcode que não aceita wide. */
};

/**
 * @brief Um par (chave, offset) de tableswitch ou lookupswitch.
 */
struct ParSwitch {
    std::int32_t chave;   /**< Valor do case (tableswitch: low + i; lookupswitch: match). */
    std::int32_t offset;  /**< Offset relativo ao pc do opcode do switch. */
};

/**
 * @brief Uma instrução decodificada.
 *
 * @details Só os campos relevantes para o formato do opcode são preenchidos
 * (os demais ficam zerados). Os valores com sinal (bipush, sipush, desvios,
 * iinc, switches) já estão convertidos para int32_t.
 */
struct InstrucaoDecodificada {
    u4 pc;                        /**< Posição do opcode no code[]. */
    u1 opcode;                    /**< Byte do opcode (para wide: 0xC4). */
    u4 tamanho;                   /**< Tamanho total da instrução em bytes (opcode + operandos + padding). */
    u1 opcodeModificado;          /**< wide: opcode que vem depois do prefixo. */
    u2 indiceCp;                  /**< Índice no constant pool (ldc*, get/put*, invoke*, new, ...). */
    u2 indiceLocal;               /**< Índice de variável local (loads/stores/ret/iinc, também com wide). */
    std::int32_t valor;           /**< bipush/sipush: constante; iinc: incremento; newarray: atype;
                                       multianewarray: dimensões; invokeinterface: count. */
    std::int32_t offsetDesvio;    /**< Desvios: offset relativo; switches: offset do default. */
    std::int32_t low;             /**< tableswitch: menor chave. */
    std::int32_t high;            /**< tableswitch: maior chave. */
    std::vector<ParSwitch> pares; /**< tableswitch/lookupswitch: casos, na ordem do arquivo. */
    u1 bytesFixos[2];             /**< invokeinterface: 4º byte (deve ser 0); invokedynamic: 3º e 4º bytes (devem ser 0). */

    /**
     * @brief Cria uma instrução zerada.
     * @details Zera todos os campos numéricos.
     */
    InstrucaoDecodificada();
};

/**
 * @brief Resultado da desmontagem de um code[] inteiro.
 */
struct ResultadoDesmontagem {
    std::vector<InstrucaoDecodificada> instrucoes; /**< Instruções decodificadas até o fim ou até o primeiro erro. */
    StatusInstrucao status;            /**< INSTRUCAO_OK se o code[] foi decodificado até o fim. */
    u4 pcErro;                         /**< pc da instrução que não pôde ser decodificada (se status != OK). */

    /**
     * @brief Cria um resultado vazio e sem erro.
     * @details status = INSTRUCAO_OK e pcErro = 0.
     */
    ResultadoDesmontagem();
};

/**
 * @brief Decodifica a instrução que começa em pc.
 * @param[in] codigo início do code[] (pode ser nulo se tamanhoCodigo == 0).
 * @param[in] tamanhoCodigo code_length.
 * @param[in] pc posição do opcode.
 * @param[out] saida recebe a instrução decodificada (zerada antes).
 * @return INSTRUCAO_OK ou o motivo da falha.
 * @details Consulta o formato do opcode em infoOpcode() e lê os operandos
 * big-endian, sempre conferindo, antes de cada leitura, que os bytes cabem
 * em [pc, tamanhoCodigo). Casos especiais:
 *  - tableswitch/lookupswitch: 0 a 3 bytes de padding, de modo que o
 *    default comece num múltiplo de 4 contado a partir de code[0]; o tamanho
 *    da tabela é calculado em 64 bits e validado antes de alocar os pares;
 *  - wide: 5 bytes de operando para iinc (u1 opcode, u2 índice, s2 constante)
 *    e 3 para os demais (u1 opcode, u2 índice);
 *  - invokeinterface (u2, count, 0) e invokedynamic (u2, 0, 0): 4 bytes;
 *  - breakpoint/impdep1/impdep2: decodificados como 1 byte (como o javap).
 *
 * Nunca lê fora de [codigo, codigo + tamanhoCodigo).
 */
StatusInstrucao decodificarInstrucao(const u1* codigo, std::size_t tamanhoCodigo, u4 pc,
                                     InstrucaoDecodificada& saida);

/**
 * @brief Desmonta um code[] inteiro.
 * @param[in] codigo bytes do atributo Code.
 * @return as instruções e, se houver, o pc do primeiro erro.
 * @details Começa em pc = 0 e repete decodificarInstrucao(), avançando o
 * tamanho de cada instrução, até o fim do code[]. No primeiro erro (opcode
 * inválido, instrução truncada...) para, porque não é possível saber onde a
 * próxima instrução começaria (continuar dessincronizaria a listagem).
 */
ResultadoDesmontagem desmontarCodigo(const std::vector<u1>& codigo);

/**
 * @brief Texto que descreve um StatusInstrucao.
 * @param[in] status status a descrever.
 * @return por exemplo "opcode invalido" ou "instrucao truncada (passa do fim do code[])".
 * @details Usado na marcação de erro da listagem.
 */
std::string descreverStatus(StatusInstrucao status);

/**
 * @brief Formata uma instrução decodificada no estilo do jclasslib.
 * @param[in] ins instrução decodificada.
 * @param[in] cp constant pool, para resolver os operandos de índice.
 * @param[in] tamanhoCodigo code_length (para marcar destinos de desvio fora do code[]).
 * @return linhas de texto sem o pc: a primeira é a instrução (por exemplo
 *         "invokevirtual #4 <java/io/PrintStream.println : (I)V>"); switches
 *         têm uma linha a mais por caso e uma para o default.
 * @details Exemplos de saída: "bipush -5", "iload 4", "iinc 2 by 1",
 * "ifle 12 (+8)", "goto 2 (-10)", "newarray 10 (int)",
 * "multianewarray #2 <[[Ljava/lang/String;> dim 2",
 * "invokeinterface #7 <Somar.somar : (II)I> count 3", "wide iinc 300 by 1000",
 * "tableswitch 0 to 2" seguido de "0: 28 (+27)" ... "default: 34 (+33)".
 * Índices de pool com tag inesperada recebem o aviso de ConstantPool::referencia().
 */
std::vector<std::string> formatarInstrucao(const InstrucaoDecodificada& ins, const ConstantPool& cp,
                                           std::size_t tamanhoCodigo);

/**
 * @brief Formata o destino de um desvio: absoluto e relativo.
 * @param[in] pc posição do opcode do desvio.
 * @param[in] offset offset relativo (com sinal).
 * @param[in] tamanhoCodigo code_length.
 * @return por exemplo "12 (+8)" ou "2 (-10)"; acrescenta " [destino fora do code]"
 *         se o alvo não estiver em [0, tamanhoCodigo).
 * @details O alvo é calculado em 64 bits (pc + offset), sem risco de overflow.
 */
std::string formatarDestino(u4 pc, std::int32_t offset, std::size_t tamanhoCodigo);

} // namespace jvm

#endif // JVM_DESMONTADOR_HPP
