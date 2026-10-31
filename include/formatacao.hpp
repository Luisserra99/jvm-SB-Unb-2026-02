/**
 * @file formatacao.hpp
 * @brief Funções auxiliares de formatação: flags de acesso, versões, hexadecimal,
 *        escape de strings e tradução de descritores para a sintaxe Java.
 */
#ifndef JVM_FORMATACAO_HPP
#define JVM_FORMATACAO_HPP

#include <string>
#include <vector>

#include "tipos.hpp"

namespace jvm {

/**
 * @brief Onde um conjunto de access_flags aparece (cada lugar tem a sua tabela na JVMS).
 */
enum ContextoFlags {
    FLAGS_CLASSE,          /**< ClassFile.access_flags (JVMS tabela 4.1-B). */
    FLAGS_CAMPO,           /**< field_info.access_flags (JVMS tabela 4.5-A). */
    FLAGS_METODO,          /**< method_info.access_flags (JVMS tabela 4.6-A). */
    FLAGS_CLASSE_INTERNA,  /**< InnerClasses.inner_class_access_flags (JVMS tabela 4.7.6-A). */
    FLAGS_PARAMETRO        /**< MethodParameters.access_flags (JVMS 4.7.24). */
};

/**
 * @brief Traduz access_flags para os nomes das flags.
 * @param[in] flags valor u2 lido do arquivo.
 * @param[in] contexto tabela de flags a usar (classe, campo, método...).
 * @return nomes em minúsculas separados por espaço (por exemplo "public static final");
 *         bits desconhecidos aparecem como "0x...". String vazia se flags == 0.
 * @details Percorre a tabela do contexto na ordem da JVMS e testa cada bit.
 * O mesmo bit tem nomes diferentes conforme o contexto (0x0020 é "super" numa
 * classe e "synchronized" num método; 0x0040 é "volatile" num campo e
 * "bridge" num método), por isso o contexto é obrigatório.
 */
std::string nomesFlags(u2 flags, ContextoFlags contexto);

/**
 * @brief Formata access_flags como "0x0021 [public super]".
 * @param[in] flags valor u2 lido do arquivo.
 * @param[in] contexto tabela de flags a usar.
 * @return hexadecimal com 4 dígitos seguido dos nomes entre colchetes.
 * @details Combina hex() e nomesFlags(); com flags == 0 mostra "0x0000 []".
 */
std::string formatarFlags(u2 flags, ContextoFlags contexto);

/**
 * @brief Formata um número em hexadecimal maiúsculo com prefixo "0x".
 * @param[in] valor número a formatar.
 * @param[in] digitos quantidade mínima de dígitos (completa com zeros à esquerda).
 * @return texto como "0xCAFEBABE" ou "0x0021".
 * @details Usa snprintf com "%0*X".
 */
std::string hex(u4 valor, int digitos);

/**
 * @brief Nome da versão do Java correspondente ao major_version.
 * @param[in] major major_version do arquivo.
 * @return por exemplo "Java 1.2" (46), "Java 6" (50), "Java 8" (52) ou
 *         "Java 21" (65); "desconhecida" se major < 45.
 * @details 45 -> 1.1, 46 -> 1.2, 47 -> 1.3, 48 -> 1.4, 49 -> 5, 50 -> 6,
 * 51 -> 7, 52 -> 8 e, a partir de 53, Java (major - 44).
 */
std::string nomeVersaoJava(u2 major);

/**
 * @brief Diz se a versão está no escopo do projeto (bytecode Java 2 a 8).
 * @param[in] major major_version do arquivo.
 * @return true se 46 <= major <= 52.
 * @details Fora dessa faixa o exibidor continua, mas mostra um aviso.
 */
bool versaoNoEscopo(u2 major);

/**
 * @brief Escapa caracteres de controle de um texto UTF-8 para exibição.
 * @param[in] utf8 texto em UTF-8 padrão (por exemplo, já decodificado do UTF-8 modificado).
 * @param[in] escaparAspas true para também escapar '"' (texto exibido entre aspas).
 * @return cópia do texto com `\n`, `\t`, `\r`, `\b`, `\f`, `\\` e, para os demais
 *         caracteres de controle (U+0000..U+001F, U+007F..U+009F), `\uXXXX`.
 * @details Percorre os bytes; os de 0x00 a 0x7F são testados diretamente e
 * as sequências `C2 80`..`C2 9F` (controles C1) também são escapadas. Os
 * demais bytes (letras acentuadas etc.) são copiados como estão.
 */
std::string escaparTexto(const std::string& utf8, bool escaparAspas);

/**
 * @brief Traduz um descritor de campo para a sintaxe Java.
 * @param[in] descritor descritor da JVMS, por exemplo "I", "[[D" ou "Ljava/lang/String;".
 * @param[out] ok recebe false se o descritor estiver malformado.
 * @return por exemplo "int", "double[][]" ou "java.lang.String"; em caso de erro, o próprio descritor.
 * @details Usa lerTipoDescritor() a partir da posição 0 e exige que o
 * descritor seja consumido por inteiro.
 */
std::string descritorCampoParaJava(const std::string& descritor, bool& ok);

/**
 * @brief Monta a assinatura Java de um método a partir do nome e do descritor.
 * @param[in] flagsTexto flags já traduzidas (por exemplo "public static"); pode ser vazia.
 * @param[in] nome nome a mostrar (para construtores, o nome simples da classe).
 * @param[in] descritor descritor do método, por exemplo "(I[Ljava/lang/String;)V".
 * @param[in] semRetorno true para omitir o tipo de retorno (construtores).
 * @return por exemplo "public static void main(java.lang.String[])" ou
 *         "public Carta(int, java.lang.String, int)"; se o descritor estiver
 *         malformado, "flags nome descritor".
 * @details Lê os tipos dos parâmetros entre '(' e ')' com lerTipoDescritor()
 * e depois o tipo de retorno ('V' vira "void"). Exige que o descritor seja
 * consumido por inteiro.
 */
std::string assinaturaMetodoJava(const std::string& flagsTexto, const std::string& nome,
                                 const std::string& descritor, bool semRetorno);

/**
 * @brief Lê um tipo de campo (FieldType da JVMS 4.3.2) de um descritor.
 * @param[in] descritor texto completo do descritor.
 * @param[in,out] pos posição inicial; ao final, aponta para o primeiro caractere depois do tipo.
 * @param[out] tipoJava recebe o tipo na sintaxe Java.
 * @return true se um tipo válido foi lido.
 * @details Reconhece os tipos base (B C D F I J S Z), objetos ("L...;", com
 * '/' trocado por '.') e arrays ('[' repetido, até 255 dimensões como manda
 * a JVMS). Nunca lê além do fim da string.
 */
bool lerTipoDescritor(const std::string& descritor, std::size_t& pos, std::string& tipoJava);

/**
 * @brief Formata bytes em hexadecimal, 16 por linha.
 * @param[in] bytes dados a mostrar.
 * @param[in] limite máximo de bytes mostrados (o restante é resumido numa linha final).
 * @return linhas no formato "0000: CA FE BA BE ...".
 * @details Usada para atributos desconhecidos ou malformados. Se houver mais
 * bytes que o limite, acrescenta a linha "... (mais N bytes)".
 */
std::vector<std::string> linhasHex(const std::vector<u1>& bytes, std::size_t limite);

/**
 * @brief Formata um inteiro sem sinal em decimal.
 * @param[in] valor número a formatar.
 * @return texto decimal.
 * @details Usa snprintf com "%llu" (alternativa portátil a std::to_string).
 */
std::string texto(unsigned long long valor);

/**
 * @brief Formata um inteiro com sinal em decimal.
 * @param[in] valor número a formatar.
 * @return texto decimal com sinal.
 * @details Usa snprintf com "%lld".
 */
std::string textoComSinal(long long valor);

} // namespace jvm

#endif // JVM_FORMATACAO_HPP
