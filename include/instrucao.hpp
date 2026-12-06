/**
 * @file instrucao.hpp
 * @brief Classe base das instruções e tabela de despacho por opcode.
 *
 * Cada opcode implementado é uma classe derivada de Instrucao (por exemplo Iadd, Iload0,
 * Invokevirtual), com uma única instância estática. A TabelaInstrucoes é um vetor de 256
 * ponteiros indexado pelo opcode: o laço do interpretador lê o opcode, pega a instrução
 * na tabela e chama executar() (despacho por função virtual, sem switch/tableswitch).
 *
 * As classes estão separadas por família, um par .hpp/.cpp por família:
 *
 * | Família | Arquivos | Opcodes |
 * |---|---|---|
 * | constantes e pilha | instr_constantes.hpp/.cpp | 0x00-0x14, pop, dup, dup2 |
 * | variáveis locais | instr_locais.hpp/.cpp | loads/stores 0x15-0x2D, 0x36-0x4E, iinc, wide |
 * | aritmética | instr_aritmetica.hpp/.cpp | 0x60-0x83 |
 * | conversões e comparações | instr_conversoes.hpp/.cpp | 0x85-0x98 |
 * | desvios | instr_desvios.hpp/.cpp | 0x99-0xAB, ifnull, ifnonnull, goto_w, jsr_w |
 * | arrays | instr_arrays.hpp/.cpp | xaload, xastore, newarray, anewarray, arraylength, multianewarray |
 * | objetos e métodos | instr_objetos.hpp/.cpp | returns, get/put field/static, invokes, new |
 */
#ifndef JVM_INSTRUCAO_HPP
#define JVM_INSTRUCAO_HPP

#include <cstddef>

#include "frame.hpp"
#include "tipos.hpp"

namespace jvm {

class Interpretador;

/**
 * @brief Uma instrução da JVM (classe base abstrata).
 *
 * @details Contrato de executar():
 *  - ao ser chamada, frame.pc() aponta para o byte seguinte ao opcode e
 *    frame.pcInstrucao() para o opcode; os operandos são lidos com frame.readU1() etc.;
 *  - desvios usam frame.desviar(offset), relativo ao opcode;
 *  - exceções Java (ArithmeticException, NullPointerException...) são lançadas com
 *    vm.lancarExcecao(); depois disso a instrução deve retornar imediatamente;
 *  - erros internos (bytecode inconsistente) lançam ErroExecucao;
 *  - invocações, retornos e acessos a estáticos podem trocar o frame atual: depois de
 *    chamá-los a instrução não deve mais usar @p frame.
 */
class Instrucao {
public:
    /**
     * @brief Cria a instrução.
     * @param[in] opcode valor do opcode (0x00 a 0xFF).
     * @param[in] mnemonico mnemônico oficial (literal de string, não é copiado).
     * @details As instâncias são estáticas; nenhuma memória é alocada.
     */
    Instrucao(u1 opcode, const char* mnemonico);
    /**
     * @brief Destrutor virtual.
     * @details Classe base polimórfica.
     */
    virtual ~Instrucao();
    /**
     * @brief Opcode da instrução.
     * @return o opcode.
     * @details Índice da instrução na TabelaInstrucoes.
     */
    u1 opcode() const;
    /**
     * @brief Mnemônico da instrução.
     * @return por exemplo "iadd".
     * @details Usado pelo rastreamento (--trace) e nas mensagens de erro.
     */
    const char* mnemonico() const;
    /**
     * @brief Executa a instrução sobre o frame atual.
     * @param[in,out] vm interpretador (serviços: exceções, campos, invocações, objetos).
     * @param[in,out] frame frame atual (pilha de operandos, locais, pc).
     * @details Ver o contrato na descrição da classe.
     */
    virtual void executar(Interpretador& vm, Frame& frame) const = 0;

private:
    u1 opcode_;               /**< Opcode. */
    const char* mnemonico_;   /**< Mnemônico. */
};

/**
 * @brief Tabela de despacho: opcode -> instrução.
 */
class TabelaInstrucoes {
public:
    /**
     * @brief Cria a tabela vazia (todos os opcodes sem instrução).
     * @details Zera os 256 ponteiros.
     */
    TabelaInstrucoes();
    /**
     * @brief Registra uma instrução no índice do seu opcode.
     * @param[in] instrucao instância estática da instrução.
     * @details Usada pelas funções registrarXxx() de cada família.
     * @exception ErroExecucao se o opcode já tiver uma instrução registrada.
     */
    void registrar(const Instrucao& instrucao);
    /**
     * @brief Instrução de um opcode.
     * @param[in] opcode o opcode lido do bytecode.
     * @return a instrução, ou nullptr se o opcode não foi implementado.
     * @details Acesso direto ao vetor.
     */
    const Instrucao* buscar(u1 opcode) const;
    /**
     * @brief Quantidade de opcodes registrados.
     * @return o número de entradas não nulas.
     * @details Usado pelo teste de cobertura da tabela.
     */
    std::size_t quantidade() const;

private:
    const Instrucao* tabela_[256];  /**< Instrução de cada opcode (nullptr = não implementado). */
};

/**
 * @brief Monta a tabela com todas as famílias de instruções.
 * @param[out] tabela tabela a preencher.
 * @details Chama registrarConstantes(), registrarLocais(), registrarAritmetica(),
 * registrarConversoes(), registrarDesvios(), registrarArrays() e registrarObjetos().
 */
void registrarTodasInstrucoes(TabelaInstrucoes& tabela);

/** @brief Registra nop, aconst_null, iconst_*, lconst_*, fconst_*, dconst_*, bipush, sipush, ldc, ldc_w, ldc2_w, pop, dup e dup2. @param[out] t tabela. @details Ver instr_constantes.cpp. */
void registrarConstantes(TabelaInstrucoes& t);
/** @brief Registra loads/stores de locais, iinc e wide. @param[out] t tabela. @details Ver instr_locais.cpp. */
void registrarLocais(TabelaInstrucoes& t);
/** @brief Registra as instruções aritméticas e lógicas (0x60-0x83). @param[out] t tabela. @details Ver instr_aritmetica.cpp. */
void registrarAritmetica(TabelaInstrucoes& t);
/** @brief Registra as conversões (0x85-0x93) e lcmp/fcmpl/fcmpg/dcmpl/dcmpg. @param[out] t tabela. @details Ver instr_conversoes.cpp. */
void registrarConversoes(TabelaInstrucoes& t);
/** @brief Registra os desvios, switches, jsr/ret e goto_w/jsr_w. @param[out] t tabela. @details Ver instr_desvios.cpp. */
void registrarDesvios(TabelaInstrucoes& t);
/** @brief Registra as instruções de arrays. @param[out] t tabela. @details Ver instr_arrays.cpp. */
void registrarArrays(TabelaInstrucoes& t);
/** @brief Registra returns, get/put field/static, invokes e new. @param[out] t tabela. @details Ver instr_objetos.cpp. */
void registrarObjetos(TabelaInstrucoes& t);
/** @brief Registra a instrução athrow. @param[out] t tabela. */
void registrarExcecoes(TabelaInstrucoes& t);

} // namespace jvm

#endif // JVM_INSTRUCAO_HPP
