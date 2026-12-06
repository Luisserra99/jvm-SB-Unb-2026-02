/**
 * @file interpretador.hpp
 * @brief Interpretador: laço de execução, exceções Java e serviços usados pelas instruções.
 *
 * Organização da memória de execução (tudo em arquivos do sistema operacional, ver
 * memoria_arquivo.hpp):
 *  - pilha de frames: `jvm_frames_<id>.bin` (FrameStack);
 *  - objetos, arrays e blocos de campos estáticos: `jvm_objetos_<id>.bin` (AreaObjetos).
 * A área de métodos (AreaMetodos) guarda os ClassFile lidos pelo leitor numa tabela fixa.
 *
 * O laço de execução é iterativo (não usa recursão do C++ para chamadas Java): invocar um
 * método empilha um frame no arquivo e o laço continua no novo frame; retornar desempilha.
 * A única recursão acontece quando a biblioteca simulada precisa chamar um método Java
 * (por exemplo, toString() de um objeto do usuário dentro de println(Object)).
 */
#ifndef JVM_INTERPRETADOR_HPP
#define JVM_INTERPRETADOR_HPP

#include <cstddef>
#include <string>
#include <vector>

#include "area_metodos.hpp"
#include "area_objetos.hpp"
#include "constant_pool.hpp"
#include "frame.hpp"
#include "instrucao.hpp"
#include "memoria_arquivo.hpp"
#include "value.hpp"

namespace jvm {

/** @brief Nome interno de java.lang.ArithmeticException (divisão inteira por zero). */
extern const char* const EXC_ARITMETICA;
/** @brief Nome interno de java.lang.NullPointerException. */
extern const char* const EXC_PONTEIRO_NULO;
/** @brief Nome interno de java.lang.ArrayIndexOutOfBoundsException. */
extern const char* const EXC_INDICE_ARRAY;
/** @brief Nome interno de java.lang.NegativeArraySizeException. */
extern const char* const EXC_TAMANHO_NEGATIVO;
/** @brief Nome interno de java.lang.ArrayStoreException. */
extern const char* const EXC_ARRAY_STORE;
/** @brief Nome interno de java.lang.ClassCastException. */
extern const char* const EXC_CAST;
/** @brief Nome interno de java.lang.OutOfMemoryError. */
extern const char* const EXC_SEM_MEMORIA;
/** @brief Nome interno de java.lang.StackOverflowError. */
extern const char* const EXC_ESTOURO_PILHA;
/** @brief Nome interno de java.lang.NoClassDefFoundError. */
extern const char* const EXC_CLASSE_NAO_ACHADA;
/** @brief Nome interno de java.lang.NoSuchMethodError. */
extern const char* const EXC_METODO_NAO_ACHADO;
/** @brief Nome interno de java.lang.NoSuchFieldError. */
extern const char* const EXC_CAMPO_NAO_ACHADO;
/** @brief Nome interno de java.lang.AbstractMethodError. */
extern const char* const EXC_METODO_ABSTRATO;
/** @brief Nome interno de java.lang.InstantiationError. */
extern const char* const EXC_INSTANCIACAO;
/** @brief Nome interno de java.lang.UnsatisfiedLinkError (método da API não simulado). */
extern const char* const EXC_NATIVO;

/** @brief Tipo de invocação (opcode invoke*). */
enum TipoInvocacao {
    INVOCA_VIRTUAL,    /**< invokevirtual: despacho pela classe real do objeto. */
    INVOCA_ESPECIAL,   /**< invokespecial: construtores, privados e super.m(). */
    INVOCA_ESTATICA,   /**< invokestatic. */
    INVOCA_INTERFACE   /**< invokeinterface: despacho pela classe real do objeto. */
};

/** @brief Tipo de acesso a campo. */
enum AcessoCampo {
    GET_STATIC,  /**< getstatic. */
    PUT_STATIC,  /**< putstatic. */
    GET_FIELD,   /**< getfield. */
    PUT_FIELD    /**< putfield. */
};

/** @brief Opções de execução (vindas da linha de comando). */
struct ConfiguracaoJvm {
    std::string classpath;       /**< Diretório dos .class do usuário. */
    std::string dirMemoria;      /**< Onde criar os arquivos de memória ("" = diretório temporário do sistema). */
    bool manterArquivos;         /**< true para não apagar os arquivos de memória no fim. */
    bool usarCache;              /**< false para acessar os arquivos sem cache de páginas. */
    bool rastrear;               /**< true para imprimir cada instrução executada no stderr. */
    bool estatisticas;           /**< true para imprimir estatísticas de memória no fim. */
    std::size_t profundidadeMaxima; /**< Máximo de frames (StackOverflowError acima disso). */
    u4 limitePilha;              /**< Tamanho máximo do arquivo da pilha de frames. */
    u4 limiteObjetos;            /**< Tamanho máximo do arquivo de objetos. */

    /**
     * @brief Valores padrão.
     * @details Cache ligado, arquivos apagados no fim, 4096 frames, 64 MiB de pilha e
     * 512 MiB de objetos.
     */
    ConfiguracaoJvm();
};

/**
 * @brief O interpretador da JVM.
 *
 * @details Deve ter duração estática (contém as regiões de memória, com os caches de
 * páginas, e a tabela de classes).
 */
class Interpretador {
public:
    /**
     * @brief Cria o interpretador e monta a tabela de instruções.
     * @details Chama registrarTodasInstrucoes().
     */
    Interpretador();
    /**
     * @brief Fecha (e apaga, salvo --manter-arquivos) os arquivos de memória.
     * @details Seguro mesmo se executar() não foi chamada.
     */
    ~Interpretador();

    /**
     * @brief Executa o método main de uma classe.
     * @param[in] cfg opções.
     * @param[in] classeInicial nome interno da classe (por exemplo "fatorial" ou "pacote/Classe").
     * @param[in] argumentos argumentos passados ao main (String[]).
     * @return código de saída: 0 sucesso; 1 exceção não tratada ou erro; o valor de
     *         System.exit() se ele for chamado.
     * @details Algoritmo:
     *  1. cria os arquivos de memória e inicia a pilha de frames e as áreas;
     *  2. carrega a classe e procura `public static void main(String[])`;
     *  3. cria o String[] dos argumentos, empilha o frame do main e, por cima, os
     *     \<clinit\> pendentes;
     *  4. roda executarLaco() até a pilha esvaziar;
     *  5. exceção não tratada: imprime "Exception in thread "main" ..." no stderr.
     */
    int executar(const ConfiguracaoJvm& cfg, const std::string& classeInicial,
                 const std::vector<std::string>& argumentos);

    // ------------------------------------------------------------------ acesso às áreas
    /** @brief Pilha de frames. @return a pilha. @details Frame atual: pilha().current(). */
    FrameStack& pilha();
    /** @brief Área de métodos. @return a área. @details Tabela de classes carregadas. */
    AreaMetodos& metodos();
    /** @brief Área de objetos. @return a área. @details Objetos e arrays em arquivo. */
    AreaObjetos& objetos();
    /**
     * @brief Constant pool da classe do método de um frame.
     * @param[in] f frame.
     * @return o constant pool.
     * @details Atalho para metodos().classe(f.classId()).arquivo.constantPool.
     */
    const ConstantPool& constantPool(const Frame& f);

    // ------------------------------------------------------------------ exceções Java
    /**
     * @brief Cria uma exceção da JVM e a marca como pendente.
     * @param[in] nomeClasse nome interno, por exemplo EXC_ARITMETICA.
     * @param[in] mensagem mensagem (getMessage()); nullptr = sem mensagem.
     * @details O laço de execução procura o tratador na exception_table depois que a
     * instrução retornar. A instrução deve retornar logo após esta chamada.
     */
    void lancarExcecao(const char* nomeClasse, const char* mensagem);
    /**
     * @brief Lança uma exceção já existente, como na instrução athrow.
     * @param[in] ref referência ao objeto Throwable; null provoca NullPointerException.
     * @details Preserva a identidade do objeto para os tratadores de exceção.
     */
    void lancarReferencia(u4 ref);
    /**
     * @brief Diz se há exceção pendente.
     * @return true entre o lançamento e o tratamento.
     * @details Consultada pelo laço após cada instrução.
     */
    bool excecaoPendente() const;
    /**
     * @brief Lança NullPointerException se @p ref for nula.
     * @param[in] ref referência.
     * @return true se a referência não é nula (pode continuar).
     * @details Atalho para as instruções de campo, de array e de invocação.
     */
    bool exigirNaoNulo(u4 ref);
    /**
     * @brief Confere referência e índice de um acesso a array.
     * @param[in] arrayRef referência para o array.
     * @param[in] indice índice (int, com sinal).
     * @return true se o acesso é válido; senão lança NullPointerException ou
     *         ArrayIndexOutOfBoundsException ("Index 5 out of bounds for length 3") e devolve false.
     * @details Usada por todos os xaload/xastore.
     */
    bool conferirAcessoArray(u4 arrayRef, std::int32_t indice);
    /**
     * @brief Cria um array, conferindo tamanho negativo e falta de memória.
     * @param[in] tipoElemento TipoElementoArray.
     * @param[in] classeElemento classe-base do elemento (ver AreaObjetos::novoArray()) ou CLASSE_NENHUMA.
     * @param[in] dimensoesElemento dimensões do elemento (0 se não é array).
     * @param[in] comprimento comprimento pedido (int).
     * @return a referência, ou REFERENCIA_NULA com NegativeArraySizeException ou
     *         OutOfMemoryError pendente.
     * @details Usada por newarray, anewarray e multianewarray.
     */
    u4 novoArray(u1 tipoElemento, u2 classeElemento, u1 dimensoesElemento, std::int32_t comprimento);

    // ------------------------------------------------------------------ constantes, classes
    /**
     * @brief Empilha uma constante do pool (ldc, ldc_w, ldc2_w).
     * @param[in,out] f frame atual.
     * @param[in] indice índice no constant pool.
     * @param[in] categoria2 true para ldc2_w (só Long/Double); false para ldc/ldc_w
     *            (Integer, Float, String).
     * @details Strings literais são internadas: o mesmo texto devolve sempre o mesmo objeto.
     * @exception ErroExecucao se a constante for de tipo não suportado.
     */
    void carregarConstante(Frame& f, u2 indice, bool categoria2);
    /**
     * @brief Nome (texto exato) de um CONSTANT_Class do pool do frame.
     * @param[in] f frame.
     * @param[in] indice índice de um CONSTANT_Class.
     * @return o nome interno ("Carta", "[I", "[Ljava/lang/String;").
     * @exception ErroExecucao se o índice não for um CONSTANT_Class válido.
     */
    const char* nomeClasseCp(const Frame& f, u2 indice);
    /**
     * @brief Carrega uma classe pelo nome interno, lançando NoClassDefFoundError se não existir.
     * @param[in] nome nome interno (não pode começar com '[').
     * @return o id, ou CLASSE_NENHUMA com exceção pendente.
     * @details Não executa \<clinit\> (anewarray, checkcast, catch não inicializam a classe).
     */
    u2 carregarClasse(const char* nome);

    // ------------------------------------------------------------------ objetos e métodos
    /**
     * @brief getstatic, putstatic, getfield e putfield.
     * @param[in,out] f frame atual.
     * @param[in] indice índice do CONSTANT_Fieldref.
     * @param[in] modo tipo de acesso.
     * @details getstatic/putstatic inicializam a classe (empilhando \<clinit\> e
     * re-executando a instrução depois). getstatic java/lang/System.out/err empilha o
     * PrintStream simulado.
     */
    void acessarCampo(Frame& f, u2 indice, AcessoCampo modo);
    /**
     * @brief invokevirtual, invokespecial, invokestatic e invokeinterface.
     * @param[in,out] f frame atual (os argumentos estão no topo da pilha de operandos).
     * @param[in] indice índice do CONSTANT_Methodref / InterfaceMethodref.
     * @param[in] tipo tipo de invocação.
     * @details Métodos de classes do usuário: empilha um novo frame com os argumentos nas
     * locais. Métodos da API (String, StringBuilder, PrintStream, Math, exceções...):
     * executa a simulação (nativos.hpp) e empilha o retorno no próprio frame.
     */
    void invocar(Frame& f, u2 indice, TipoInvocacao tipo);
    /**
     * @brief Retorno de método (ireturn ... return).
     * @param[in,out] f frame atual (o que está retornando).
     * @param[in] valor valor de retorno, ou nullptr para return (void).
     * @details Desempilha o frame e empilha o valor no frame chamador (ou o entrega à
     * chamada aninhada feita pela biblioteca simulada).
     */
    void retornar(Frame& f, const Value* valor);
    /**
     * @brief new: cria um objeto da classe do CONSTANT_Class @p indice.
     * @param[in,out] f frame atual.
     * @param[in] indice índice do CONSTANT_Class.
     * @details Inicializa a classe (\<clinit\>) se preciso; lança InstantiationError para
     * interfaces e classes abstratas.
     */
    void criarObjeto(Frame& f, u2 indice);

    // ------------------------------------------------------------------ apoio à biblioteca simulada
    /**
     * @brief Cria uma String simulada a partir de texto UTF-8.
     * @param[in] utf8 texto.
     * @param[in] tamanho bytes do texto.
     * @return a referência, ou REFERENCIA_NULA com OutOfMemoryError pendente.
     * @details Cria o char[] (UTF-16) e o objeto java/lang/String que aponta para ele.
     */
    u4 criarString(const char* utf8, std::size_t tamanho);
    /**
     * @brief Id de uma classe sintética da API (carregando-a se preciso).
     * @param[in] nome nome interno, por exemplo "java/lang/String".
     * @return o id.
     * @exception ErroExecucao se a tabela de classes estiver cheia.
     */
    u2 idClasse(const char* nome);
    /**
     * @brief Chama um método Java (de classe do usuário) a partir de código nativo.
     * @param[in] classe id da classe dona do método.
     * @param[in] metodo índice do método.
     * @param[in] args argumentos (incluindo o this em args[0], se não for estático).
     * @param[in] n quantidade de argumentos.
     * @param[out] retorno valor devolvido (TOP se void).
     * @return false se o método terminou com exceção (que continua pendente).
     * @details Empilha o frame e roda um laço de execução aninhado até ele retornar.
     */
    bool chamarMetodo(u2 classe, u2 metodo, const Value* args, std::size_t n, Value& retorno);
    /**
     * @brief Encerra a execução (System.exit).
     * @param[in] codigo código de saída do processo.
     * @details O laço para depois da instrução atual.
     */
    void encerrar(int codigo);

private:
    /**
     * @brief Executa instruções até a pilha ter no máximo @p base frames.
     * @param[in] base profundidade em que o laço para (0 = fim do programa).
     * @details Para cada instrução: marca o pc da instrução, lê o opcode, busca na
     * TabelaInstrucoes e chama executar(); se houver exceção pendente, chama
     * tratarExcecao(). Opcode sem instrução: ErroExecucao.
     */
    void executarLaco(std::size_t base);
    /**
     * @brief Procura o tratador da exceção pendente, desempilhando frames.
     * @param[in] base profundidade mínima (não desempilha abaixo dela).
     * @return true se achou um tratador (a execução continua nele).
     * @details Percorre a exception_table do método atual: start_pc <= pc < end_pc e
     * catch_type 0 ou superclasse da exceção. Sem tratador, desempilha o frame e repete
     * no chamador (JVMS 2.10).
     */
    bool tratarExcecao(std::size_t base);
    /**
     * @brief Garante que a classe está inicializada (executa \<clinit\> das que faltam).
     * @param[in,out] f frame atual (a instrução que provocou a inicialização).
     * @param[in] classe id da classe.
     * @return true se a classe já estava pronta (a instrução pode continuar); false se
     *         frames de \<clinit\> foram empilhados (a instrução será re-executada depois deles).
     * @details Inicializa antes a superclasse (JVMS 5.5). Aplica os ConstantValue dos campos
     * estáticos. Marca as classes como inicializadas antes de rodar o \<clinit\>.
     */
    bool garantirInicializada(Frame& f, u2 classe);
    /**
     * @brief Empilha um frame para um método de classe do usuário e copia os argumentos.
     * @param[in] classe classe dona.
     * @param[in] metodo índice do método.
     * @param[in] args argumentos (this primeiro).
     * @param[in] n quantidade.
     * @return false se lançou exceção (StackOverflowError, AbstractMethodError...).
     * @details As locais recebem os argumentos em ordem; long/double ocupam 2 locais.
     */
    bool empilharMetodo(u2 classe, u2 metodo, const Value* args, std::size_t n);
    /**
     * @brief Cria o objeto de uma exceção com mensagem.
     * @param[in] nomeClasse nome interno.
     * @param[in] mensagem mensagem ou nullptr.
     * @return a referência (REFERENCIA_NULA se faltar memória).
     * @details Usado por lancarExcecao().
     */
    u4 criarExcecao(const char* nomeClasse, const char* mensagem);
    /**
     * @brief Imprime a exceção não tratada no stderr, como a JVM real.
     * @param[in] ref objeto da exceção.
     * @details Formato: `Exception in thread "main" java.lang.ArithmeticException: / by zero`.
     */
    void imprimirExcecaoNaoTratada(u4 ref);
    /**
     * @brief Cria os nomes dos arquivos de memória e abre as regiões.
     * @param[in] cfg opções (diretório, limites, cache).
     * @details Usa o diretório de cfg.dirMemoria, ou TMPDIR/TEMP/TMP, ou o diretório atual.
     */
    void abrirMemoria(const ConfiguracaoJvm& cfg);
    /**
     * @brief Imprime a instrução prestes a ser executada (--trace).
     * @param[in] f frame atual.
     * @param[in] instrucao instrução.
     * @details Formato: `[prof @offset] Classe.metodo pc: mnemonico sp=N`, em que offset é a
     * posição do frame no arquivo da pilha de frames.
     */
    void rastrear(const Frame& f, const Instrucao& instrucao);

    /**
     * @brief Devolve a String internada com o texto dado (criando-a na primeira vez).
     * @param[in] utf8 texto.
     * @param[in] n bytes do texto.
     * @return a referência, ou REFERENCIA_NULA com OutOfMemoryError pendente.
     * @details Tabela hash fixa (endereçamento aberto) com o hash FNV-1a do texto; a
     * igualdade é conferida com stringIgualUtf8(). Garante que literais iguais sejam o
     * mesmo objeto, como em Java ("a" == "a").
     */
    u4 internar(const char* utf8, std::size_t n);
    /**
     * @brief Aplica os atributos ConstantValue aos campos estáticos de uma classe.
     * @param[in] classe id da classe.
     * @details Executado na inicialização da classe, antes do \<clinit\> (JVMS 5.5).
     */
    void aplicarConstantValues(u2 classe);

    /** @brief Uma entrada da tabela de strings internadas. */
    struct EntradaIntern {
        u4 hash;  /**< Hash FNV-1a do texto UTF-8. */
        u4 ref;   /**< Referência da String (0 = entrada livre). */
    };
    /** @brief Capacidade da tabela de strings internadas. */
    static const std::size_t TAM_INTERN = 4096u;

    EntradaIntern intern_[TAM_INTERN]; /**< Strings literais internadas. */
    TabelaInstrucoes tabela_;   /**< Despacho opcode -> instrução. */
    ArquivoMemoria memPilha_;   /**< Arquivo da pilha de frames. */
    ArquivoMemoria memObjetos_; /**< Arquivo dos objetos, arrays e estáticos. */
    FrameStack pilha_;          /**< Pilha de frames. */
    AreaMetodos metodos_;       /**< Área de métodos. */
    AreaObjetos objetos_;       /**< Área de objetos. */
    ConfiguracaoJvm cfg_;       /**< Opções da execução atual. */
    u4 excecao_;                /**< Exceção pendente (0 = nenhuma). */
    std::size_t baseNativa_;    /**< Profundidade da chamada aninhada atual (0 = nenhuma). */
    Value retornoNativo_;       /**< Valor devolvido à chamada aninhada. */
    bool terminar_;             /**< System.exit() chamado. */
    int codigoSaida_;           /**< Código de System.exit(). */
    u4 out_;                    /**< PrintStream de System.out. */
    u4 err_;                    /**< PrintStream de System.err. */
    unsigned long instrucoes_;  /**< Instruções executadas (estatística). */
};

} // namespace jvm

#endif // JVM_INTERPRETADOR_HPP
