/**
 * @file frame.hpp
 * @brief Frame de execução e pilha de frames, guardados em arquivo.
 *
 * Evolução do protótipo de Henrique França (contribuicao_frame_jvm/): mantém a interface
 * de Frame (push/pop/peek, storeLocal/loadLocal, pc/setPc, readU1/readU2) e de FrameStack
 * (push/pop/current/empty/size) e as mesmas regras de slots de long/double, mas os dados
 * deixam de ficar em std::vector/std::unique_ptr: cada frame é um bloco contíguo do arquivo
 * da pilha de frames (ArquivoMemoria).
 *
 * Layout de um frame no arquivo (offsets relativos ao início do frame):
 *
 * | offset | tamanho | campo |
 * |---|---|---|
 * | 0  | u4 | offset do frame anterior (0 = nenhum) |
 * | 4  | u2 | id da classe do método (AreaMetodos) |
 * | 6  | u2 | índice do método em ClassFile::methods |
 * | 8  | u4 | pc (próxima instrução a ler) |
 * | 12 | u4 | pc da instrução em execução |
 * | 16 | u2 | max_locals |
 * | 18 | u2 | max_stack |
 * | 20 | u2 | sp: slots ocupados na pilha de operandos |
 * | 22 | u2 | flags (reservado) |
 * | 24 | u4 | profundidade do frame (1 = o primeiro) |
 * | 28 | u4 | marca 'FRAM' (0x4652414D), para depuração |
 * | 32 | 8 * max_locals | variáveis locais (um slot por índice) |
 * | 32 + 8 * max_locals | 8 * max_stack | pilha de operandos |
 *
 * Cada slot tem 8 bytes: tag (u1, Value::Type ou SLOT_CONTINUACAO), 3 bytes zero e 4 bytes
 * de dados (big-endian). Um long/double ocupa dois slots: o primeiro com a tag LONG/DOUBLE e
 * os 32 bits altos, o segundo com a tag SLOT_CONTINUACAO e os 32 bits baixos.
 *
 * Os "registradores" do frame atual (pc, pc da instrução, sp) ficam no objeto Frame, em
 * RAM, durante a execução do método, e são gravados no cabeçalho do arquivo quando outro
 * frame é empilhado por cima (como uma troca de contexto); o restante do frame é lido e
 * escrito diretamente no arquivo.
 */
#ifndef JVM_FRAME_HPP
#define JVM_FRAME_HPP

#include <cstddef>
#include <cstdint>

#include "memoria_arquivo.hpp"
#include "value.hpp"

namespace jvm {

/** @brief Tag de slot: segunda metade de um long/double. */
const u1 SLOT_CONTINUACAO = 0x80u;
/** @brief Tamanho de um slot nos arquivos de frames e de objetos, em bytes. */
const u4 TAM_SLOT = 8u;
/** @brief Tamanho do cabeçalho de um frame no arquivo, em bytes. */
const u4 TAM_CABECALHO_FRAME = 32u;

/**
 * @brief Lê um Value de slots de arquivo (formato descrito em frame.hpp).
 * @param[in,out] mem região de memória.
 * @param[in] offset início do primeiro slot.
 * @param[in] limiteSlots quantos slots existem a partir de @p offset (para não ler além).
 * @return o valor (TOP se o slot nunca foi escrito).
 * @details Se a tag for LONG/DOUBLE, lê também o slot seguinte (32 bits baixos).
 * @exception ErroExecucao se o slot for a continuação de um long/double ou se o valor
 *            de categoria 2 estiver truncado.
 */
Value lerValorSlots(ArquivoMemoria& mem, u4 offset, std::size_t limiteSlots);
/**
 * @brief Grava um Value em slots de arquivo (formato descrito em frame.hpp).
 * @param[in,out] mem região de memória.
 * @param[in] offset início do primeiro slot.
 * @param[in] v valor (long/double ocupam 2 slots).
 * @details Escreve tag + dados de cada slot com uma única chamada a escrever().
 */
void gravarValorSlots(ArquivoMemoria& mem, u4 offset, const Value& v);

/**
 * @brief Interface para obter o bytecode de um método a partir de (classe, método).
 * @details Implementada pela AreaMetodos. O frame guarda no arquivo apenas os ids da classe e
 * do método; o ponteiro para o code[] é obtido de novo quando o frame volta a ser o atual.
 */
class FonteCodigo {
public:
    /** @brief Destrutor virtual. @details Interface polimórfica. */
    virtual ~FonteCodigo() {}
    /**
     * @brief Devolve o code[] de um método.
     * @param[in] classe id da classe.
     * @param[in] metodo índice do método.
     * @param[out] codigo ponteiro para o primeiro byte do bytecode.
     * @param[out] tamanho code_length.
     * @return false se o método não existe ou não tem Code.
     * @details Não aloca memória: o code[] já está no ClassFile carregado.
     */
    virtual bool obterCodigo(u2 classe, u2 metodo, const u1*& codigo, u4& tamanho) const = 0;
};

class FrameStack;

/**
 * @brief Contexto de execução de uma chamada de método (visão do frame atual).
 *
 * @details Um Frame é uma "janela" sobre um bloco do arquivo da pilha de frames. A
 * FrameStack mantém um único objeto Frame, recarregado a cada push/pop: depois de
 * empilhar ou desempilhar frames (invocações, retornos, \<clinit\>), uma referência
 * Frame& antiga passa a mostrar o novo frame atual. Por isso uma instrução que invoca
 * um método deve fazer isso como última ação.
 */
class Frame {
public:
    /**
     * @brief Cria um frame vazio (não associado a nenhum bloco).
     * @details Estado inicial do frame atual da FrameStack.
     */
    Frame();

    /**
     * @brief pc da próxima leitura de bytecode.
     * @return offset dentro do code[] do método.
     * @details Registrador em RAM.
     */
    std::size_t pc() const;
    /**
     * @brief Muda o pc.
     * @param[in] newPc novo pc (0 .. codeSize()).
     * @details Usado por desvios absolutos (ret) e pelos tratadores de exceção.
     * @exception ErroExecucao se o pc sair do code[].
     */
    void setPc(std::size_t newPc);
    /**
     * @brief pc do opcode da instrução em execução.
     * @return offset do opcode dentro do code[].
     * @details Base dos desvios relativos (JVMS: offsets contam a partir do opcode).
     */
    std::size_t pcInstrucao() const;
    /**
     * @brief Marca o início de uma instrução (pcInstrucao = pc).
     * @details Chamada pelo laço do interpretador antes de ler cada opcode.
     */
    void iniciarInstrucao();
    /**
     * @brief Desvio relativo à instrução atual: pc = pcInstrucao() + deslocamento.
     * @param[in] deslocamento offset com sinal (de if*, goto, jsr, switch...).
     * @details Confere se o destino fica dentro do code[].
     * @exception ErroExecucao se o destino for inválido.
     */
    void desviar(std::int32_t deslocamento);
    /**
     * @brief Pula os bytes de alinhamento de tableswitch/lookupswitch.
     * @details Avança o pc até o próximo múltiplo de 4 (contado a partir de code[0]).
     */
    void alinhar4();
    /**
     * @brief Tamanho do code[] do método.
     * @return code_length.
     * @details Obtido da FonteCodigo ao carregar o frame.
     */
    std::size_t codeSize() const;
    /**
     * @brief Lê 1 byte de operando e avança o pc.
     * @return o byte.
     * @exception ErroExecucao se o code[] acabar.
     */
    std::uint8_t readU1();
    /**
     * @brief Lê 1 byte com sinal e avança o pc.
     * @return o valor.
     * @exception ErroExecucao se o code[] acabar.
     */
    std::int8_t readS1();
    /**
     * @brief Lê 2 bytes big-endian sem sinal e avança o pc.
     * @return o valor.
     * @exception ErroExecucao se o code[] acabar.
     */
    std::uint16_t readU2();
    /**
     * @brief Lê 2 bytes big-endian com sinal e avança o pc.
     * @return o valor.
     * @exception ErroExecucao se o code[] acabar.
     */
    std::int16_t readS2();
    /**
     * @brief Lê 4 bytes big-endian com sinal e avança o pc.
     * @return o valor.
     * @exception ErroExecucao se o code[] acabar.
     */
    std::int32_t readS4();

    /**
     * @brief Empilha um valor na pilha de operandos.
     * @param[in] value valor (long/double usam 2 slots).
     * @details Grava os slots no arquivo e avança sp.
     * @exception ErroExecucao se o valor for TOP ou se max_stack for excedido.
     */
    void push(const Value& value);
    /**
     * @brief Desempilha o valor do topo.
     * @return o valor (long/double são lidos dos dois slots do topo).
     * @exception ErroExecucao se a pilha estiver vazia.
     */
    Value pop();
    /**
     * @brief Lê o valor do topo sem desempilhar.
     * @return o valor.
     * @exception ErroExecucao se a pilha estiver vazia.
     */
    Value peek() const;
    /**
     * @brief Diz se o valor do topo é de categoria 2, sem desempilhar.
     * @return true se o slot do topo é a continuação de um long/double.
     * @details Usado por pop2/dup2 para escolher a forma da instrução.
     * @exception ErroExecucao se a pilha estiver vazia.
     */
    bool topIsCategory2() const;
    /**
     * @brief Lê a referência que está @p slotsAcima slots abaixo do topo, sem desempilhar.
     * @param[in] slotsAcima quantos slots há acima dela (0 = a referência é o topo).
     * @return a referência.
     * @details Usado por invokevirtual/invokeinterface para achar o objeto receptor
     * (que fica abaixo dos argumentos).
     * @exception ErroExecucao se o slot não existir ou não for uma referência.
     */
    std::uint32_t referenceBelow(std::size_t slotsAcima) const;

    /** @brief Empilha um int. @param[in] v valor. @details Atalho para push(Value::fromInt(v)). */
    void pushInt(std::int32_t v);
    /** @brief Empilha um long. @param[in] v valor. @details Atalho para push(Value::fromLong(v)). */
    void pushLong(std::int64_t v);
    /** @brief Empilha um float. @param[in] v valor. @details Atalho para push(Value::fromFloat(v)). */
    void pushFloat(float v);
    /** @brief Empilha um double. @param[in] v valor. @details Atalho para push(Value::fromDouble(v)). */
    void pushDouble(double v);
    /** @brief Empilha uma referência. @param[in] ref referência (0 = null). @details Atalho para push(Value::fromReference(ref)). */
    void pushReference(std::uint32_t ref);
    /** @brief Desempilha um int. @return o valor. @details pop().asInt(); erro se o tipo não bater. */
    std::int32_t popInt();
    /** @brief Desempilha um long. @return o valor. @details pop().asLong(); erro se o tipo não bater. */
    std::int64_t popLong();
    /** @brief Desempilha um float. @return o valor. @details pop().asFloat(); erro se o tipo não bater. */
    float popFloat();
    /** @brief Desempilha um double. @return o valor. @details pop().asDouble(); erro se o tipo não bater. */
    double popDouble();
    /** @brief Desempilha uma referência. @return o valor. @details pop().asReference(); erro se o tipo não bater. */
    std::uint32_t popReference();

    /**
     * @brief Slots ocupados na pilha de operandos.
     * @return sp.
     * @details long/double contam 2.
     */
    std::size_t operandSlotsUsed() const;
    /**
     * @brief Esvazia a pilha de operandos.
     * @details Usado ao desviar para um tratador de exceção (JVMS 2.10).
     */
    void clearOperands();

    /**
     * @brief Grava uma variável local.
     * @param[in] index índice da local.
     * @param[in] value valor; long/double ocupam index e index + 1.
     * @details Como no protótipo: se a escrita sobrepõe metade de um long/double antigo,
     * a outra metade é invalidada (vira TOP).
     * @exception ErroExecucao se o índice (ou index + 1, na categoria 2) passar de max_locals.
     */
    void storeLocal(std::size_t index, const Value& value);
    /**
     * @brief Lê uma variável local.
     * @param[in] index índice da local.
     * @return o valor.
     * @exception ErroExecucao se a local não foi inicializada ou é a 2ª metade de um long/double.
     */
    Value loadLocal(std::size_t index) const;
    /**
     * @brief Quantidade de variáveis locais.
     * @return max_locals.
     * @details Lido do Code do método.
     */
    std::size_t localCount() const;
    /**
     * @brief Tamanho máximo da pilha de operandos.
     * @return max_stack.
     * @details Lido do Code do método.
     */
    std::size_t maxStack() const;

    /**
     * @brief Id da classe do método em execução.
     * @return índice na AreaMetodos.
     * @details Usado para achar o constant pool do método.
     */
    u2 classId() const;
    /**
     * @brief Índice do método em ClassFile::methods.
     * @return o índice.
     * @details Usado para achar o Code e a exception_table.
     */
    u2 methodIndex() const;
    /**
     * @brief Offset do frame no arquivo da pilha.
     * @return o offset do cabeçalho.
     * @details Usado no rastreamento (--trace) e nos testes.
     */
    u4 fileOffset() const;
    /**
     * @brief Diz se o frame está associado a um bloco do arquivo.
     * @return false antes do primeiro push e com a pilha vazia.
     * @details Consulta o ponteiro da região.
     */
    bool valid() const;

private:
    friend class FrameStack;

    /**
     * @brief Offset do slot @p i das locais.
     * @param[in] i índice da local.
     * @return offset no arquivo.
     * @details base + cabeçalho + 8 * i.
     */
    u4 localOffset(std::size_t i) const;
    /**
     * @brief Offset do slot @p i da pilha de operandos (0 = fundo).
     * @param[in] i índice do slot.
     * @return offset no arquivo.
     * @details Logo depois das locais.
     */
    u4 stackOffset(std::size_t i) const;
    /**
     * @brief Tag do slot de local @p i.
     * @param[in] i índice.
     * @return a tag gravada.
     * @details Lê 1 byte do arquivo.
     */
    u1 localTag(std::size_t i) const;
    /**
     * @brief Invalida o long/double que ocupa a local @p index (se houver).
     * @param[in] index índice da local.
     * @details Mesma regra de clearWideValueAt() do protótipo.
     */
    void clearWideValueAt(std::size_t index);
    /**
     * @brief Confere um índice de local.
     * @param[in] index índice.
     * @exception ErroExecucao se index >= max_locals.
     */
    void checkLocalIndex(std::size_t index) const;

    ArquivoMemoria* mem_;      /**< Região da pilha de frames (nullptr = frame vazio). */
    u4 base_;                  /**< Offset do cabeçalho no arquivo. */
    u2 classe_;                /**< Id da classe do método. */
    u2 metodo_;                /**< Índice do método. */
    const u1* codigo_;         /**< code[] do método (no ClassFile carregado). */
    u4 tamCodigo_;             /**< code_length. */
    u4 pc_;                    /**< Registrador pc. */
    u4 pcInstrucao_;           /**< pc do opcode em execução. */
    u2 maxLocals_;             /**< max_locals. */
    u2 maxStack_;              /**< max_stack. */
    u2 sp_;                    /**< Slots ocupados na pilha de operandos. */
};

/**
 * @brief Pilha LIFO dos frames ativos, guardada num arquivo.
 *
 * @details Os frames ficam um após o outro no arquivo (ArquivoMemoria), cada um apontando
 * para o anterior. push() salva os registradores do frame atual no cabeçalho dele e cria o
 * novo bloco; pop() libera o bloco do topo e recarrega o anterior.
 */
class FrameStack {
public:
    /**
     * @brief Cria uma pilha sem região associada.
     * @details iniciar() precisa ser chamada antes do primeiro push().
     */
    FrameStack();
    /**
     * @brief Associa a pilha a uma região de memória.
     * @param[in] mem região (arquivo) onde os frames serão gravados.
     * @param[in] fonte quem fornece o code[] de cada método.
     * @param[in] profundidadeMaxima quantidade máxima de frames (StackOverflowError acima disso).
     * @details Esvazia a pilha.
     */
    void iniciar(ArquivoMemoria* mem, const FonteCodigo* fonte, std::size_t profundidadeMaxima);
    /**
     * @brief Empilha um novo frame, que passa a ser o atual.
     * @param[in] classe id da classe do método.
     * @param[in] metodo índice do método.
     * @param[in] maxLocals max_locals do Code.
     * @param[in] maxStack max_stack do Code.
     * @return false se a profundidade máxima ou o limite do arquivo seria excedido
     *         (o chamador lança StackOverflowError).
     * @details Grava pc/pcInstrucao/sp do frame atual no cabeçalho dele, aloca
     * 32 + 8 * (maxLocals + maxStack) bytes, grava o cabeçalho do novo frame e o carrega.
     * @exception ErroExecucao se o método não tiver code[].
     */
    bool push(u2 classe, u2 metodo, u2 maxLocals, u2 maxStack);
    /**
     * @brief Desempilha o frame atual.
     * @details Libera o bloco no arquivo e recarrega o frame anterior (se houver).
     * @exception ErroExecucao se a pilha estiver vazia.
     */
    void pop();
    /**
     * @brief Frame atual (topo).
     * @return referência ao objeto Frame mantido pela pilha.
     * @exception ErroExecucao se a pilha estiver vazia.
     */
    Frame& current();
    /**
     * @brief Frame atual (topo), somente leitura.
     * @return referência constante.
     * @exception ErroExecucao se a pilha estiver vazia.
     */
    const Frame& current() const;
    /**
     * @brief Diz se não há frames.
     * @return true se size() == 0.
     * @details Fim da execução do programa.
     */
    bool empty() const;
    /**
     * @brief Quantidade de frames.
     * @return a profundidade atual.
     * @details Usada pelo interpretador para chamadas aninhadas (métodos chamados pela
     * biblioteca simulada, como toString()).
     */
    std::size_t size() const;
    /**
     * @brief Maior profundidade atingida.
     * @return o pico.
     * @details Estatística mostrada com --estatisticas.
     */
    std::size_t maxDepthReached() const;

private:
    /**
     * @brief Grava os registradores do frame atual no cabeçalho dele.
     * @details pc, pc da instrução e sp.
     */
    void salvarAtual();
    /**
     * @brief Carrega o frame cujo cabeçalho está em @p base.
     * @param[in] base offset do cabeçalho.
     * @details Lê o cabeçalho e obtém o code[] da FonteCodigo.
     * @exception ErroExecucao se o cabeçalho estiver corrompido ou o método não tiver Code.
     */
    void carregar(u4 base);

    ArquivoMemoria* mem_;        /**< Região dos frames. */
    const FonteCodigo* fonte_;   /**< Fornecedor do bytecode. */
    Frame atual_;                /**< Frame do topo. */
    std::size_t profundidade_;   /**< Quantidade de frames. */
    std::size_t maximo_;         /**< Profundidade máxima. */
    std::size_t pico_;           /**< Maior profundidade atingida. */
};

} // namespace jvm

#endif // JVM_FRAME_HPP
