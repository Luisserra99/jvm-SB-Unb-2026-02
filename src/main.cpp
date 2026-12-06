/**
 * @file main.cpp
 * @brief Ponto de entrada: linha de comando do leitor-exibidor (e, no futuro, do interpretador).
 *
 * Uso: `jvm [-e | -i] [opcoes] <arquivo.class | NomeDaClasse> [argumentos do main]`.
 * Códigos de saída: 0 sucesso, 1 erro de formato, de E/S ou exceção não tratada,
 * 2 uso inválido. No interpretador, System.exit(n) devolve n. Mensagens de erro
 * vão para o stderr; o stdout recebe a saída do exibidor ou do programa Java.
 */
#include <fstream>
#include <iostream>
#include <new>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "class_file.hpp"
#include "exibidor.hpp"
#include "interpretador.hpp"

/** @brief Código de saída: sucesso. */
static const int SAIDA_SUCESSO = 0;
/** @brief Código de saída: erro de formato do .class ou de entrada/saída. */
static const int SAIDA_ERRO = 1;
/** @brief Código de saída: uso inválido da linha de comando ou modo não implementado. */
static const int SAIDA_USO = 2;

/**
 * @brief Modo de operação escolhido na linha de comando.
 */
enum ModoExecucao {
    MODO_PADRAO,      /**< Nenhum modo informado (equivale a MODO_EXIBIR). */
    MODO_EXIBIR,      /**< -e: leitor-exibidor. */
    MODO_INTERPRETAR  /**< -i: interpretador. */
};

/**
 * @brief Opções lidas da linha de comando.
 */
struct OpcoesLinhaComando {
    ModoExecucao modo;      /**< Modo escolhido (-e ou -i). */
    std::string classpath;  /**< Diretório dos .class (-cp); vazio se não informado. */
    std::string saida;      /**< Arquivo de saída (-o); vazio = stdout. */
    std::string alvo;       /**< Arquivo .class ou nome da classe. */
    std::vector<std::string> argumentosPrograma; /**< Argumentos passados ao main (modo -i). */
    std::string dirMemoria; /**< --dir-memoria: onde criar os arquivos de memória da JVM. */
    bool manterArquivos;    /**< --manter-arquivos: não apagar os arquivos de memória. */
    bool semCache;          /**< --sem-cache: acessar os arquivos de memória sem cache de páginas. */
    bool rastrear;          /**< --trace: imprimir cada instrução executada. */
    bool estatisticas;      /**< --estatisticas: imprimir estatísticas de memória no fim. */
    bool ajuda;             /**< true se -h/--help foi pedido. */

    /**
     * @brief Cria as opções padrão (modo padrão, sem classpath, saída na tela).
     * @details Inicializa todos os campos.
     */
    OpcoesLinhaComando()
        : modo(MODO_PADRAO), manterArquivos(false), semCache(false), rastrear(false), estatisticas(false),
          ajuda(false) {}
};

/**
 * @brief Escreve o texto de ajuda.
 * @param[out] out fluxo que recebe a ajuda (stdout para -h, stderr em erro de uso).
 * @details Lista os modos, as opções, exemplos e os códigos de saída. O texto
 * é ASCII (sem acentos) para aparecer corretamente em qualquer console.
 */
static void imprimirAjuda(std::ostream& out) {
    out << "Uso: jvm [modo] [opcoes] <arquivo.class | NomeDaClasse>\n"
           "\n"
           "Modos:\n"
           "  -e, --exibir             leitor-exibidor: mostra as estruturas do .class\n"
           "                           (constant pool, fields, methods, atributos e\n"
           "                           bytecode com mnemonicos). E o modo padrao.\n"
           "  -i, --interpretar        interpretador: executa o main da classe; os argumentos\n"
           "                           depois do .class sao passados ao main (String[] args)\n"
           "\n"
           "Opcoes:\n"
           "  -cp, --classpath <dir>   diretorio onde ler os arquivos .class; o argumento\n"
           "                           pode entao ser o nome da classe, com ou sem \".class\"\n"
           "                           (\"pacote.Classe\" vira <dir>/pacote/Classe.class)\n"
           "  -o, --saida <arquivo>    grava a saida no arquivo em vez de mostrar na tela\n"
           "  -h, --help               mostra esta ajuda\n"
           "\n"
           "Opcoes do interpretador (-i):\n"
           "  --dir-memoria <dir>      diretorio dos arquivos de memoria da JVM (pilha de\n"
           "                           frames e area de objetos); padrao: TMPDIR/TEMP/TMP\n"
           "  --manter-arquivos        nao apaga os arquivos de memoria no fim (inspecao)\n"
           "  --sem-cache              le/escreve os arquivos de memoria sem cache de paginas\n"
           "  --trace                  imprime no stderr cada instrucao executada\n"
           "  --estatisticas           imprime no stderr estatisticas de execucao e memoria\n"
           "\n"
           "Sem -e/-i, o programa assume -e (leitor-exibidor).\n"
           "\n"
           "Exemplos:\n"
           "  jvm -e exemplos_leitor_bytecode/fatorial.class\n"
           "  jvm -cp exemplos_leitor_bytecode fatorial\n"
           "  jvm -e -cp exemplos_leitor_bytecode Belote.class -o belote.txt\n"
           "  jvm -i exemplos_leitor_bytecode/fatorial.class\n"
           "  jvm -i -cp exemplos_leitor_bytecode Belote\n"
           "\n"
           "Codigos de saida: 0 = sucesso; 1 = erro de formato do .class, de leitura/escrita\n"
           "                  ou excecao Java nao tratada; 2 = uso invalido.\n"
           "                  No interpretador, System.exit(n) devolve n.\n";
}

/**
 * @brief Lê os argumentos da linha de comando.
 * @param[in] argc quantidade de argumentos.
 * @param[in] argv vetor de argumentos.
 * @param[out] op opções reconhecidas.
 * @param[out] erro mensagem de erro de uso (preenchida quando a função devolve false).
 * @return true se os argumentos são válidos.
 * @details Percorre argv uma vez. Reconhece -e/--exibir, -i/--interpretar
 * (não podem aparecer os dois), -cp/--classpath e -o/--saida (que exigem um
 * valor no argumento seguinte) e -h/--help. Qualquer outro argumento que
 * comece com '-' é opção desconhecida; os demais são o alvo (só um é aceito).
 */
static bool analisarArgumentos(int argc, char** argv, OpcoesLinhaComando& op, std::string& erro) {
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "-h" || a == "--help") {
            op.ajuda = true;
        } else if (a == "-e" || a == "--exibir" || a == "-i" || a == "--interpretar") {
            const ModoExecucao novo = (a == "-e" || a == "--exibir") ? MODO_EXIBIR : MODO_INTERPRETAR;
            if (op.modo != MODO_PADRAO && op.modo != novo) {
                erro = "escolha apenas um modo (-e ou -i)";
                return false;
            }
            op.modo = novo;
        } else if (a == "-cp" || a == "--classpath" || a == "-o" || a == "--saida") {
            if (i + 1 >= argc) {
                erro = "a opcao " + a + " exige um valor";
                return false;
            }
            const std::string valor = argv[++i];
            if (a == "-cp" || a == "--classpath") {
                op.classpath = valor;
            } else {
                op.saida = valor;
            }
        } else if (!op.alvo.empty() && op.modo == MODO_INTERPRETAR) {
            op.argumentosPrograma.push_back(a);  // depois do .class: argumentos do main
        } else if (a == "--dir-memoria") {
            if (i + 1 >= argc) {
                erro = "a opcao --dir-memoria exige um valor";
                return false;
            }
            op.dirMemoria = argv[++i];
        } else if (a == "--manter-arquivos") {
            op.manterArquivos = true;
        } else if (a == "--sem-cache") {
            op.semCache = true;
        } else if (a == "--trace") {
            op.rastrear = true;
        } else if (a == "--estatisticas") {
            op.estatisticas = true;
        } else if (a.size() > 1 && a[0] == '-') {
            erro = "opcao desconhecida: " + a;
            return false;
        } else {
            if (!op.alvo.empty()) {
                erro = "informe apenas um arquivo .class (recebido '" + op.alvo + "' e '" + a + "')";
                return false;
            }
            op.alvo = a;
        }
    }
    if (!op.ajuda && op.alvo.empty()) {
        erro = "nenhum arquivo .class informado";
        return false;
    }
    return true;
}

/**
 * @brief Diz se um texto termina com um sufixo.
 * @param[in] t texto.
 * @param[in] sufixo sufixo procurado.
 * @return true se t termina com sufixo.
 * @details Compara o final de t com std::string::compare.
 */
static bool terminaCom(const std::string& t, const std::string& sufixo) {
    return t.size() >= sufixo.size() && t.compare(t.size() - sufixo.size(), sufixo.size(), sufixo) == 0;
}

/**
 * @brief Diz se um arquivo pode ser aberto para leitura.
 * @param[in] caminho caminho do arquivo.
 * @return true se a abertura em modo binário funcionou.
 * @details Usa std::ifstream (só biblioteca padrão, portável para o Windows).
 */
static bool arquivoExiste(const std::string& caminho) {
    std::ifstream f(caminho.c_str(), std::ios::in | std::ios::binary);
    return static_cast<bool>(f);
}

/**
 * @brief Converte um nome de classe ("pacote.Classe") em caminho relativo ("pacote/Classe.class").
 * @param[in] nome nome da classe ou do arquivo.
 * @return o nome com ".class" no final; se ele não terminava com ".class",
 *         os pontos viram '/'.
 * @details Nomes que já terminam com ".class" são devolvidos sem mudança.
 */
static std::string nomeParaArquivo(const std::string& nome) {
    if (terminaCom(nome, ".class")) {
        return nome;
    }
    std::string r = nome;
    for (std::size_t i = 0; i < r.size(); ++i) {
        if (r[i] == '.') {
            r[i] = '/';
        }
    }
    return r + ".class";
}

/**
 * @brief Monta o caminho do arquivo a ler a partir do alvo e do classpath.
 * @param[in] op opções da linha de comando.
 * @return caminho a ser passado para loadClassFile().
 * @details Com -cp: `<dir>/<nomeParaArquivo(alvo)>`, sem duplicar o separador
 * se o diretório já termina com '/' ou '\\' (os dois funcionam no Windows).
 * Sem -cp: usa o alvo como está se o arquivo existir; senão tenta
 * nomeParaArquivo(alvo) relativo ao diretório atual.
 */
static std::string montarCaminho(const OpcoesLinhaComando& op) {
    if (!op.classpath.empty()) {
        const char ultimo = op.classpath[op.classpath.size() - 1];
        const std::string separador = (ultimo == '/' || ultimo == '\\') ? "" : "/";
        return op.classpath + separador + nomeParaArquivo(op.alvo);
    }
    if (arquivoExiste(op.alvo)) {
        return op.alvo;
    }
    const std::string alternativo = nomeParaArquivo(op.alvo);
    return arquivoExiste(alternativo) ? alternativo : op.alvo;
}

/**
 * @brief Executa o leitor-exibidor.
 * @param[in] op opções da linha de comando.
 * @return SAIDA_SUCESSO, ou SAIDA_ERRO em erro de formato/E-S.
 * @details Carrega o arquivo com loadClassFile() e chama displayClassFile()
 * sobre std::cout ou sobre o arquivo indicado por -o. Erros de formato
 * (ClassFormatError), de E/S (ErroArquivo) e falta de memória são
 * informados no stderr. Também confere se a escrita da saída funcionou.
 */
static int executarExibidor(const OpcoesLinhaComando& op) {
    const std::string caminho = montarCaminho(op);
    try {
        const jvm::ClassFile cf = jvm::loadClassFile(caminho);
        if (op.saida.empty()) {
            jvm::displayClassFile(cf, std::cout);
            std::cout.flush();
            if (!std::cout) {
                std::cerr << "jvm: erro ao escrever na saida padrao\n";
                return SAIDA_ERRO;
            }
        } else {
            std::ofstream arquivo(op.saida.c_str(), std::ios::out | std::ios::trunc);
            if (!arquivo) {
                std::cerr << "jvm: nao foi possivel criar o arquivo de saida '" << op.saida << "'\n";
                return SAIDA_ERRO;
            }
            jvm::displayClassFile(cf, arquivo);
            arquivo.close();
            if (!arquivo) {
                std::cerr << "jvm: erro ao escrever o arquivo de saida '" << op.saida << "'\n";
                return SAIDA_ERRO;
            }
        }
    } catch (const jvm::ClassFormatError& e) {
        std::cerr << "jvm: erro de formato em '" << caminho << "': " << e.what() << '\n';
        return SAIDA_ERRO;
    } catch (const jvm::ErroArquivo& e) {
        std::cerr << "jvm: " << e.what() << '\n';
        return SAIDA_ERRO;
    } catch (const std::bad_alloc&) {
        std::cerr << "jvm: memoria insuficiente ao processar '" << caminho << "'\n";
        return SAIDA_ERRO;
    }
    return SAIDA_SUCESSO;
}

/**
 * @brief Separa um caminho de .class em diretório (classpath) e nome da classe.
 * @param[in] op opções da linha de comando.
 * @param[out] classpath diretório dos .class.
 * @param[out] classe nome interno da classe (com '/').
 * @details Com -cp: o alvo é o nome da classe ("pacote.Classe", com ou sem ".class").
 * Sem -cp: se o alvo é um caminho de arquivo ("dir/fatorial.class"), o classpath é o
 * diretório dele e a classe é o nome do arquivo sem ".class"; senão o classpath é ".".
 */
static void separarClasse(const OpcoesLinhaComando& op, std::string& classpath, std::string& classe) {
    std::string alvo = op.alvo;
    if (!op.classpath.empty()) {
        classpath = op.classpath;
        if (terminaCom(alvo, ".class")) {
            alvo.resize(alvo.size() - 6u);
        }
    } else {
        const std::size_t barra = alvo.find_last_of("/\\");
        if (barra != std::string::npos) {
            classpath = alvo.substr(0, barra);
            if (classpath.empty()) {
                classpath = "/";
            }
            alvo = alvo.substr(barra + 1u);
        } else {
            classpath = ".";
        }
        if (terminaCom(alvo, ".class")) {
            alvo.resize(alvo.size() - 6u);
        }
    }
    for (std::size_t i = 0; i < alvo.size(); ++i) {
        if (alvo[i] == '.' || alvo[i] == '\\') {
            alvo[i] = '/';
        }
    }
    classe = alvo;
}

/**
 * @brief Executa o interpretador.
 * @param[in] op opções da linha de comando.
 * @return código de saída do programa Java (0, 1 em exceção/erro, ou o de System.exit()).
 * @details Monta a ConfiguracaoJvm e chama Interpretador::executar(). O interpretador é
 * estático: ele contém os caches de páginas dos arquivos de memória e a tabela de classes,
 * que não devem ficar na pilha do C++ nem na heap.
 */
static int executarInterpretador(const OpcoesLinhaComando& op) {
    static jvm::Interpretador vm;
    jvm::ConfiguracaoJvm cfg;
    std::string classe;
    separarClasse(op, cfg.classpath, classe);
    cfg.dirMemoria = op.dirMemoria;
    cfg.manterArquivos = op.manterArquivos;
    cfg.usarCache = !op.semCache;
    cfg.rastrear = op.rastrear;
    cfg.estatisticas = op.estatisticas;
    return vm.executar(cfg, classe, op.argumentosPrograma);
}

/**
 * @brief Função principal.
 * @param[in] argc quantidade de argumentos.
 * @param[in] argv argumentos da linha de comando.
 * @return código de saída (0 sucesso, 1 erro de formato/E-S, 2 uso inválido/não implementado).
 * @details No Windows, muda a página de código do console para UTF-8
 * (SetConsoleOutputCP), para que strings não-ASCII do constant pool apareçam
 * corretamente. Depois analisa os argumentos (analisarArgumentos()), mostra
 * a ajuda se pedida e despacha para o exibidor ou para o interpretador.
 */
int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    OpcoesLinhaComando op;
    std::string erro;
    if (!analisarArgumentos(argc, argv, op, erro)) {
        std::cerr << "jvm: " << erro << "\n\n";
        imprimirAjuda(std::cerr);
        return SAIDA_USO;
    }
    if (op.ajuda) {
        imprimirAjuda(std::cout);
        return SAIDA_SUCESSO;
    }
    if (op.modo == MODO_INTERPRETAR) {
        if (!op.saida.empty()) {
            std::cerr << "jvm: a opcao -o vale apenas para o leitor-exibidor (-e)\n";
            return SAIDA_USO;
        }
        return executarInterpretador(op);
    }
    return executarExibidor(op);
}
