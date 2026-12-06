/**
 * @file area_metodos.hpp
 * @brief Área de métodos: classes carregadas, hierarquia, busca de métodos e de campos.
 *
 * As classes ficam num vetor de tamanho fixo (MAX_CLASSES), sem alocação dinâmica na
 * área de métodos; cada entrada guarda o ClassFile lido pelo leitor (o modelo do
 * leitor-exibidor é reaproveitado sem mudanças) e os dados de execução da classe.
 *
 * Classes da API Java (java/lang/String, java/io/PrintStream, exceções...) não são lidas
 * de arquivos: como só java/lang/Object pode vir da API, elas são "sintéticas", isto é,
 * existem só como nome + superclasse, e os métodos delas são simulados pela biblioteca
 * simulada (nativos.hpp).
 */
#ifndef JVM_AREA_METODOS_HPP
#define JVM_AREA_METODOS_HPP

#include <cstddef>
#include <string>

#include "class_file.hpp"
#include "frame.hpp"
#include "tipos.hpp"

namespace jvm {

class AreaObjetos;

/** @brief Quantidade máxima de classes carregadas ao mesmo tempo. */
const u2 MAX_CLASSES = 256u;
/** @brief Id que indica "nenhuma classe" (superclasse de Object, classe não encontrada). */
const u2 CLASSE_NENHUMA = 0xFFFFu;
/** @brief Tamanho máximo de um nome interno de classe (inclui o '\\0'). */
const std::size_t TAM_MAX_NOME_CLASSE = 256u;
/** @brief Quantidade máxima de superinterfaces diretas de uma classe. */
const std::size_t MAX_INTERFACES = 32u;

/** @brief Estado de uma entrada da tabela de classes. */
enum EstadoClasse {
    CLASSE_LIVRE,        /**< Entrada sem uso. */
    CLASSE_CARREGADA,    /**< Carregada e preparada (estáticos alocados), sem \<clinit\> executado. */
    CLASSE_INICIALIZANDO, /**< Inicialização em curso nesta thread. */
    CLASSE_INICIALIZADA, /**< Inicialização concluída normalmente. */
    CLASSE_ERRONEA      /**< Inicialização falhou; novos usos ativos devem falhar. */
};

/**
 * @brief Uma classe carregada (entrada da área de métodos).
 */
struct ClasseRuntime {
    EstadoClasse estado;                  /**< Estado da entrada. */
    bool sintetica;                       /**< true para classes da API simuladas (sem ClassFile). */
    char nome[TAM_MAX_NOME_CLASSE];       /**< Nome interno, por exemplo "java/lang/String". */
    u2 superId;                           /**< Id da superclasse (CLASSE_NENHUMA para Object). */
    u2 interfaces[MAX_INTERFACES];        /**< Ids das superinterfaces diretas. */
    u2 numInterfaces;                     /**< Quantidade de superinterfaces. */
    ClassFile arquivo;                    /**< Conteúdo do .class (vazio se sintética). */
    u4 estaticos;                         /**< Bloco dos campos estáticos na área de objetos (0 = nenhum). */
    u2 slotsInstancia;                    /**< Slots dos campos de instância, contando os herdados. */
    u2 slotsEstaticos;                    /**< Slots dos campos estáticos declarados. */

    /**
     * @brief Cria uma entrada livre.
     * @details Zera todos os campos.
     */
    ClasseRuntime();
};

/** @brief Resultado da resolução de um campo. */
struct CampoResolvido {
    u2 classeDona;     /**< Classe que declara o campo. */
    u2 indiceCampo;    /**< Índice em ClassFile::fields da classe dona. */
    bool estatico;     /**< true para campos static. */
    u2 slot;           /**< Slot do campo no objeto (instância) ou no bloco de estáticos. */
    char tipo;         /**< Primeiro caractere do descritor (I, J, F, D, L, [, Z, B, C, S). */
};

/**
 * @brief Área de métodos: tabela de classes carregadas.
 *
 * @details Também implementa FonteCodigo, para a FrameStack obter o bytecode de um
 * método a partir de (classe, método).
 */
class AreaMetodos : public FonteCodigo {
public:
    /**
     * @brief Cria a área vazia.
     * @details iniciar() precisa ser chamada antes de carregar classes.
     */
    AreaMetodos();

    /**
     * @brief Define o classpath e a área de objetos e esvazia a tabela.
     * @param[in] classpath diretório dos .class do usuário ("" = diretório atual).
     * @param[in] objetos área onde os blocos de estáticos serão alocados.
     * @details Também registra java/lang/Object, sempre com id 0.
     */
    void iniciar(const char* classpath, AreaObjetos* objetos);

    /**
     * @brief Carrega uma classe pelo nome interno (com superclasses e interfaces).
     * @param[in] nome nome interno, por exemplo "Carta" ou "java/lang/String".
     * @param[out] erro motivo da falha (quando devolve CLASSE_NENHUMA).
     * @return o id da classe, ou CLASSE_NENHUMA se ela não existe.
     * @details Algoritmo:
     *  1. se já está na tabela, devolve o id;
     *  2. nomes que começam com "java/" ou "javax/" viram classes sintéticas (com a
     *     superclasse conhecida, ver superclasseSintetica());
     *  3. senão lê `<classpath>/<nome>.class` com loadClassFile(), confere se this_class
     *     bate com o nome, carrega a superclasse e as interfaces (recursivamente), calcula
     *     os slots de instância e de estáticos e aloca o bloco de estáticos.
     */
    u2 carregar(const char* nome, std::string& erro);
    /**
     * @brief Procura uma classe já carregada.
     * @param[in] nome nome interno.
     * @return o id, ou CLASSE_NENHUMA.
     * @details Busca linear com strcmp.
     */
    u2 buscar(const char* nome) const;
    /**
     * @brief Acesso a uma classe carregada.
     * @param[in] id id da classe.
     * @return a entrada.
     * @exception ErroExecucao se o id for inválido.
     */
    ClasseRuntime& classe(u2 id);
    /**
     * @brief Acesso a uma classe carregada (somente leitura).
     * @param[in] id id da classe.
     * @return a entrada.
     * @exception ErroExecucao se o id for inválido.
     */
    const ClasseRuntime& classe(u2 id) const;
    /**
     * @brief Quantidade de entradas usadas.
     * @return número de classes carregadas.
     * @details Os ids vão de 0 a quantidade() - 1.
     */
    u2 quantidade() const;

    /**
     * @brief Diz se @p filha é @p mae, subclasse dela ou implementa a interface @p mae.
     * @param[in] filha id da classe testada.
     * @param[in] mae id da classe ou interface.
     * @return true se a atribuição filha -> mae é válida.
     * @details Sobe pela cadeia de superclasses e percorre as interfaces recursivamente.
     */
    bool ehSubclasse(u2 filha, u2 mae) const;

    /**
     * @brief Procura um método pelo nome e descritor.
     * @param[in] classe classe onde a busca começa.
     * @param[in] nome nome do método.
     * @param[in] descritor descritor do método.
     * @param[in] herdados true para continuar nas superclasses (e, por fim, nos métodos
     *            default das interfaces).
     * @param[out] dona classe onde o método foi achado.
     * @param[out] indice índice em ClassFile::methods.
     * @return false se não achou (classes sintéticas não têm métodos: são simuladas).
     * @details Busca linear comparando os Utf8 exatos.
     */
    bool buscarMetodo(u2 classe, const char* nome, const char* descritor, bool herdados, u2& dona,
                      u2& indice) const;
    /**
     * @brief Procura um campo (JVMS 5.4.3.2: própria classe, interfaces, superclasse).
     * @param[in] classe classe onde a busca começa.
     * @param[in] nome nome do campo.
     * @param[in] descritor descritor do campo.
     * @param[out] r classe dona, índice, se é estático e o slot.
     * @return false se o campo não existe.
     * @details O slot de um campo de instância é slotsInstancia(superclasse da dona) mais
     * os slots dos campos de instância declarados antes dele (long/double contam 2).
     */
    bool buscarCampo(u2 classe, const char* nome, const char* descritor, CampoResolvido& r) const;

    /**
     * @brief Implementa FonteCodigo: devolve o code[] de um método.
     * @param[in] classe id da classe.
     * @param[in] metodo índice do método.
     * @param[out] codigo ponteiro para o bytecode.
     * @param[out] tamanho code_length.
     * @return false se a classe/método não existe ou não tem Code.
     * @details Usa obterCode() do leitor.
     */
    bool obterCodigo(u2 classe, u2 metodo, const u1*& codigo, u4& tamanho) const override;
    /**
     * @brief Devolve o atributo Code de um método.
     * @param[in] classe id da classe.
     * @param[in] metodo índice do método.
     * @return o Code, ou nullptr se não houver (abstrato, nativo ou classe sintética).
     * @details Usa obterCode() do leitor.
     */
    const CodeAttribute* code(u2 classe, u2 metodo) const;
    /**
     * @brief Nome de um método (texto Utf8 exato).
     * @param[in] classe id da classe.
     * @param[in] metodo índice do método.
     * @return o nome, ou "?" se inválido.
     * @details Usado em mensagens e no rastreamento.
     */
    const char* nomeMetodo(u2 classe, u2 metodo) const;
    /**
     * @brief Descritor de um método (texto Utf8 exato).
     * @param[in] classe id da classe.
     * @param[in] metodo índice do método.
     * @return o descritor, ou "?" se inválido.
     * @details Usado para contar os argumentos.
     */
    const char* descritorMetodo(u2 classe, u2 metodo) const;
    /**
     * @brief Superclasse sintética conhecida de uma classe da API.
     * @param[in] nome nome interno da classe da API.
     * @return o nome da superclasse ("java/lang/Object" se não for conhecida; nullptr para Object).
     * @details Tabela fixa com String, StringBuilder, as exceções da JVM etc.
     */
    static const char* superclasseSintetica(const char* nome);
    /**
     * @brief Slots de instância de uma classe sintética.
     * @param[in] nome nome interno.
     * @return quantos slots os objetos dela usam (ver nativos.hpp).
     * @details String: 1 (array de char); StringBuilder/StringBuffer: 2 (array, tamanho);
     * Throwable e subclasses: 1 (mensagem); Integer etc.: 1; Long/Double: 2.
     */
    static u2 slotsSinteticos(const char* nome);

private:
    /**
     * @brief Ocupa a próxima entrada livre da tabela.
     * @param[in] nome nome interno.
     * @param[out] erro mensagem se a tabela estiver cheia ou o nome for longo demais.
     * @return o id, ou CLASSE_NENHUMA.
     * @details Copia o nome para o buffer fixo da entrada.
     */
    u2 novaEntrada(const char* nome, std::string& erro);
    /**
     * @brief Calcula os slots e aloca o bloco de estáticos de uma classe lida do disco.
     * @param[in] id id da classe.
     * @param[out] erro mensagem se a área de objetos estiver cheia.
     * @return false em erro.
     * @details Soma 1 ou 2 slots por campo (J/D = 2), separando estáticos e de instância.
     */
    bool preparar(u2 id, std::string& erro);

    ClasseRuntime classes_[MAX_CLASSES];  /**< Tabela de classes. */
    u2 quantidade_;                       /**< Entradas usadas. */
    char classpath_[TAM_MAX_CAMINHO];     /**< Diretório dos .class do usuário. */
    AreaObjetos* objetos_;                /**< Onde alocar os blocos de estáticos. */
};

/**
 * @brief Conta os slots dos argumentos de um descritor de método.
 * @param[in] descritor por exemplo "(IJLjava/lang/String;[D)V".
 * @return slots dos argumentos (J e D contam 2; o this não é contado).
 * @details Percorre o descritor entre '(' e ')'.
 * @exception ErroExecucao se o descritor for malformado.
 */
std::size_t slotsArgumentos(const char* descritor);
/**
 * @brief Tipo de retorno de um descritor de método.
 * @param[in] descritor descritor do método.
 * @return o caractere depois de ')' ('V', 'I', 'J', 'L', '[' ...).
 * @exception ErroExecucao se o descritor for malformado.
 */
char tipoRetorno(const char* descritor);

} // namespace jvm

#endif // JVM_AREA_METODOS_HPP
