/**
 * @file main.cpp
 * @brief Ponto de entrada: linha de comando do leitor-exibidor (e, no futuro, do interpretador).
 *
 * Uso: `jvm [-e | -i] [-cp <dir>] [-o <arquivo>] <arquivo.class | NomeDaClasse>`.
 * Códigos de saída: 0 sucesso, 1 erro de formato ou de E/S, 2 uso inválido
 * ou funcionalidade não implementada. Mensagens de erro vão para o stderr; o
 * stdout recebe apenas a saída do exibidor.
 */
#include <fstream>
#include <iostream>
#include <new>
#include <string>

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
    MODO_INTERPRETAR  /**< -i: interpretador (ainda não implementado). */
};

/**
 * @brief Opções lidas da linha de comando.
 */
struct OpcoesLinhaComando {
    ModoExecucao modo;      /**< Modo escolhido (-e ou -i). */
    std::string classpath;  /**< Diretório dos .class (-cp); vazio se não informado. */
    std::string saida;      /**< Arquivo de saída (-o); vazio = stdout. */
    std::string alvo;       /**< Arquivo .class ou nome da classe. */
    bool ajuda;             /**< true se -h/--help foi pedido. */

    /**
     * @brief Cria as opções padrão (modo padrão, sem classpath, saída na tela).
     * @details Inicializa todos os campos.
     */
    OpcoesLinhaComando() : modo(MODO_PADRAO), ajuda(false) {}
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
           "  -i, --interpretar        interpretador (ainda nao implementado nesta versao)\n"
           "\n"
           "Opcoes:\n"
           "  -cp, --classpath <dir>   diretorio onde ler os arquivos .class; o argumento\n"
           "                           pode entao ser o nome da classe, com ou sem \".class\"\n"
           "                           (\"pacote.Classe\" vira <dir>/pacote/Classe.class)\n"
           "  -o, --saida <arquivo>    grava a saida no arquivo em vez de mostrar na tela\n"
           "  -h, --help               mostra esta ajuda\n"
           "\n"
           "Sem -e/-i, o programa assume -e (leitor-exibidor).\n"
           "\n"
           "Exemplos:\n"
           "  jvm -e exemplos_leitor_bytecode/fatorial.class\n"
           "  jvm -cp exemplos_leitor_bytecode fatorial\n"
           "  jvm -e -cp exemplos_leitor_bytecode Belote.class -o belote.txt\n"
           "\n"
           "Codigos de saida: 0 = sucesso; 1 = erro de formato do .class ou de leitura/escrita;\n"
           "                  2 = uso invalido ou funcionalidade nao implementada.\n";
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
 * @brief Função principal.
 * @param[in] argc quantidade de argumentos.
 * @param[in] argv argumentos da linha de comando.
 * @return código de saída (0 sucesso, 1 erro de formato/E-S, 2 uso inválido/não implementado).
 * @details No Windows, muda a página de código do console para UTF-8
 * (SetConsoleOutputCP), para que strings não-ASCII do constant pool apareçam
 * corretamente. Depois analisa os argumentos (analisarArgumentos()), mostra
 * a ajuda se pedida e despacha para o exibidor ou para o interpretador (que,
 * por enquanto, só informa que não está implementado).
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
        std::cerr << "jvm: o interpretador (-i) ainda nao foi implementado nesta versao; "
                     "use -e para o leitor-exibidor\n";
        return SAIDA_USO;
    }
    return executarExibidor(op);
}
