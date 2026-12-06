/**
 * @file class_file.hpp
 * @brief Modelo em memória de um arquivo .class (JVMS 4.1) e funções de carga.
 *
 * Este é o ponto de entrada da biblioteca: parseClassFile() lê um buffer
 * (usado pelo fuzzer e por quem já tem os bytes) e loadClassFile() lê um
 * arquivo do disco. O mesmo modelo ClassFile é usado pelo exibidor e será
 * usado pelo interpretador.
 */
#ifndef JVM_CLASS_FILE_HPP
#define JVM_CLASS_FILE_HPP

#include <cstddef>
#include <string>
#include <vector>

#include "atributos.hpp"
#include "constant_pool.hpp"
#include "tipos.hpp"

namespace jvm {

/** @brief Valor obrigatório dos 4 primeiros bytes de um .class. */
const u4 MAGIC_CLASSFILE = 0xCAFEBABEu;

/** @brief Tamanho máximo aceito por loadClassFile() (proteção contra arquivos absurdos). */
const std::size_t TAMANHO_MAXIMO_ARQUIVO = 64u * 1024u * 1024u;

/**
 * @brief Um field_info ou method_info (as duas estruturas têm o mesmo layout, JVMS 4.5/4.6).
 */
struct MemberInfo {
    u2 accessFlags;                       /**< Flags de acesso (ver ContextoFlags). */
    u2 nameIndex;                         /**< Índice do Utf8 com o nome. */
    u2 descriptorIndex;                   /**< Índice do Utf8 com o descritor. */
    std::vector<AttributeInfo> attributes; /**< Atributos do campo ou método. */
    std::size_t offset;                   /**< Offset absoluto do início da estrutura no arquivo. */

    /**
     * @brief Cria um membro vazio.
     * @details Zera flags, índices e offset.
     */
    MemberInfo();
};

/** @brief field_info (JVMS 4.5). */
typedef MemberInfo FieldInfo;
/** @brief method_info (JVMS 4.6). */
typedef MemberInfo MethodInfo;

/**
 * @brief Arquivo .class completo em memória (estrutura ClassFile da JVMS 4.1).
 *
 * @details Os campos têm os mesmos nomes da especificação. Além deles, a
 * estrutura guarda o tamanho do arquivo, o caminho de origem (quando lido do
 * disco), os avisos não fatais encontrados na leitura (versão fora do escopo,
 * bytes sobrando no fim) e o número de bytes extras após o último atributo.
 */
struct ClassFile {
    u4 magic;                              /**< Deve ser 0xCAFEBABE. */
    u2 minorVersion;                       /**< minor_version. */
    u2 majorVersion;                       /**< major_version (46 = Java 1.2 ... 52 = Java 8). */
    ConstantPool constantPool;             /**< constant_pool (inclui constant_pool_count). */
    u2 accessFlags;                        /**< Flags da classe (ver FLAGS_CLASSE). */
    u2 thisClass;                          /**< Índice da CONSTANT_Class desta classe. */
    u2 superClass;                         /**< Índice da CONSTANT_Class da superclasse; 0 só em java/lang/Object. */
    std::vector<u2> interfaces;            /**< Índices de CONSTANT_Class das superinterfaces diretas. */
    std::vector<FieldInfo> fields;         /**< Campos declarados. */
    std::vector<MethodInfo> methods;       /**< Métodos declarados. */
    std::vector<AttributeInfo> attributes; /**< Atributos da classe (SourceFile, InnerClasses...). */

    std::size_t tamanhoArquivo;            /**< Tamanho total do buffer lido, em bytes. */
    std::size_t bytesExtras;               /**< Bytes sobrando depois do último atributo (deveria ser 0). */
    std::string origem;                    /**< Caminho do arquivo (vazio se veio de um buffer). */
    std::vector<std::string> avisos;       /**< Problemas não fatais encontrados na leitura. */

    /**
     * @brief Cria um ClassFile vazio.
     * @details Zera todos os campos numéricos.
     */
    ClassFile();

    /**
     * @brief Nome interno desta classe (this_class resolvido), por exemplo "java/lang/String".
     * @return o nome, ou um marcador de índice inválido.
     * @details Usa ConstantPool::resolverClasse(), que já escapa caracteres de controle.
     */
    std::string nomeClasse() const;

    /**
     * @brief Nome interno da superclasse (super_class resolvido).
     * @return o nome, ou string vazia se super_class == 0.
     * @details Usa ConstantPool::resolverClasse().
     */
    std::string nomeSuperclasse() const;

    /**
     * @brief Procura um método pelo nome e pelo descritor.
     * @param[in] nome nome do método (por exemplo "main").
     * @param[in] descritor descritor (por exemplo "([Ljava/lang/String;)V").
     * @return ponteiro para o method_info, ou nullptr se não existir.
     * @details Busca linear comparando os textos Utf8 exatos (sem escapes).
     * Pensada para o interpretador (achar main, `\<clinit\>`, métodos invocados).
     */
    const MethodInfo* buscarMetodo(const std::string& nome, const std::string& descritor) const;

    /**
     * @brief Procura um campo pelo nome e pelo descritor.
     * @param[in] nome nome do campo.
     * @param[in] descritor descritor do campo (por exemplo "I").
     * @return ponteiro para o field_info, ou nullptr se não existir.
     * @details Busca linear comparando os textos Utf8 exatos.
     */
    const FieldInfo* buscarCampo(const std::string& nome, const std::string& descritor) const;
};

/**
 * @brief Devolve o atributo Code decodificado de um método.
 * @param[in] metodo method_info.
 * @return ponteiro para o CodeAttribute, ou nullptr se o método não tem Code
 *         (abstrato/nativo) ou se o Code está malformado.
 * @details Usa buscarAtributo() com ATRIBUTO_CODE.
 */
const CodeAttribute* obterCode(const MethodInfo& metodo);

/**
 * @brief Lê e valida um arquivo .class a partir de um buffer em memória.
 * @param[in] dados início do buffer (pode ser nulo se tamanho == 0).
 * @param[in] tamanho tamanho do buffer em bytes.
 * @return o ClassFile montado (independente do buffer, que pode ser liberado depois).
 * @details Algoritmo (JVMS 4.1, na ordem do arquivo):
 *  1. magic (u4), que precisa ser 0xCAFEBABE; senão o resto não é lido;
 *  2. minor_version e major_version; fora de 46..52 gera aviso, sem abortar;
 *  3. constant pool (ConstantPool::ler());
 *  4. access_flags, this_class, super_class;
 *  5. interfaces_count e os índices (contagem validada antes de alocar);
 *  6. fields_count e cada field_info (lerMembro());
 *  7. methods_count e cada method_info (lerMembro());
 *  8. attributes da classe (lerAtributos());
 *  9. bytes sobrando no fim viram aviso.
 *
 * Toda leitura confere os limites do buffer; nenhuma contagem provoca
 * alocação maior do que os bytes restantes permitem.
 * @exception ClassFormatError se o arquivo estiver truncado ou for inválido.
 */
ClassFile parseClassFile(const u1* dados, std::size_t tamanho);

/**
 * @brief Lê um arquivo .class do disco e o interpreta.
 * @param[in] caminho caminho do arquivo (aceita '/' e '\\' no Windows).
 * @return o ClassFile montado, com o campo origem preenchido.
 * @details Lê o arquivo inteiro em modo binário para um std::vector
 * (lerArquivoBinario()) e chama parseClassFile().
 * @exception ErroArquivo se o arquivo não puder ser aberto ou lido.
 * @exception ClassFormatError se o conteúdo não for um .class válido.
 */
ClassFile loadClassFile(const std::string& caminho);

/**
 * @brief Lê um arquivo binário inteiro para a memória.
 * @param[in] caminho caminho do arquivo.
 * @param[out] dados recebe todos os bytes do arquivo.
 * @details Abre com std::ios::binary (sem conversão de fim de linha no
 * Windows) e lê em blocos de 64 KiB até o fim, recusando arquivos maiores
 * que TAMANHO_MAXIMO_ARQUIVO.
 * @exception ErroArquivo se não for possível abrir ou ler o arquivo.
 */
void lerArquivoBinario(const std::string& caminho, std::vector<u1>& dados);

} // namespace jvm

#endif // JVM_CLASS_FILE_HPP
