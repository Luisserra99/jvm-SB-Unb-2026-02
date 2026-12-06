/**
 * @file nativos.hpp
 * @brief Biblioteca Java simulada: String, StringBuilder/StringBuffer, PrintStream (print e
 *        println), System, Math, classes empacotadoras (Integer...) e exceções.
 *
 * Pela regra da disciplina, só java/lang/Object pode vir da API Java; as demais classes da
 * API usadas pelos programas são simuladas aqui. Os objetos simulados ficam na área de
 * objetos, como os do usuário:
 *
 * | Classe | Slots | Conteúdo |
 * |---|---|---|
 * | java/lang/String | 1 | slot 0: char[] com o texto (UTF-16) |
 * | java/lang/StringBuilder, StringBuffer | 2 | slot 0: char[] (capacidade); slot 1: int com o tamanho |
 * | java/lang/Throwable e subclasses | 1 | slot 0: String com a mensagem (getMessage()) |
 * | java/lang/Integer, Short, Byte, Character, Boolean, Float | 1 | slot 0: o valor |
 * | java/lang/Long, Double | 2 | slots 0-1: o valor |
 * | java/io/PrintStream | 1 | slot 0: 1 = System.out, 2 = System.err |
 *
 * Textos são produzidos unidade UTF-16 por unidade para um DestinoTexto (o console, em
 * UTF-8, ou um StringBuilder na área de objetos), sem montar strings em memória.
 */
#ifndef JVM_NATIVOS_HPP
#define JVM_NATIVOS_HPP

#include <cstddef>
#include <cstdio>

#include "frame.hpp"
#include "interpretador.hpp"
#include "tipos.hpp"

namespace jvm {

/**
 * @brief Destino de texto produzido unidade UTF-16 por unidade.
 */
class DestinoTexto {
public:
    /** @brief Destrutor virtual. @details Interface polimórfica. */
    virtual ~DestinoTexto() {}
    /**
     * @brief Recebe uma unidade UTF-16.
     * @param[in] c a unidade (pares surrogate chegam em duas chamadas).
     * @return false se a operação falhou (por exemplo, falta de memória).
     */
    virtual bool unidade(u2 c) = 0;
    /**
     * @brief Envia um texto ASCII.
     * @param[in] texto texto terminado em '\\0'.
     * @return false se alguma unidade falhou.
     * @details Chama unidade() para cada byte.
     */
    bool ascii(const char* texto);
};

/**
 * @brief Executa um método da API simulada.
 * @param[in,out] vm interpretador.
 * @param[in,out] f frame atual (argumentos no topo; o retorno é empilhado nele).
 * @param[in] classe classe citada na instrução de invocação.
 * @param[in] nome nome do método.
 * @param[in] descritor descritor do método.
 * @param[in] tipo tipo de invocação (estática ou não).
 * @return false se o método não é simulado (nada foi desempilhado).
 * @details Escolhe a simulação pela classe real do objeto receptor (para invocações de
 * instância) ou pela classe citada (estáticas). Exceções Java ficam pendentes na vm.
 */
bool executarNativo(Interpretador& vm, Frame& f, const char* classe, const char* nome, const char* descritor,
                    TipoInvocacao tipo);

/**
 * @brief Decodifica o próximo code point de um texto UTF-8.
 * @param[in] s texto.
 * @param[in] n tamanho em bytes.
 * @param[in,out] pos posição atual (avança).
 * @param[out] cp code point (U+FFFD se o byte for inválido).
 * @return false no fim do texto.
 * @details Aceita sequências de 1 a 4 bytes.
 */
bool proximoCodePointUtf8(const char* s, std::size_t n, std::size_t& pos, u4& cp);

/**
 * @brief Compara uma String simulada com um texto UTF-8.
 * @param[in,out] vm interpretador.
 * @param[in] ref String.
 * @param[in] utf8 texto.
 * @param[in] n bytes do texto.
 * @return true se têm as mesmas unidades UTF-16.
 * @details Usada pela internação de literais.
 */
bool stringIgualUtf8(Interpretador& vm, u4 ref, const char* utf8, std::size_t n);

/**
 * @brief Escreve o conteúdo de uma String simulada num arquivo, em UTF-8.
 * @param[in,out] vm interpretador.
 * @param[in] ref String (null escreve "null").
 * @param[in,out] saida arquivo (stdout, stderr).
 * @details Usado pela mensagem de exceção não tratada.
 */
void escreverString(Interpretador& vm, u4 ref, std::FILE* saida);

} // namespace jvm

#endif // JVM_NATIVOS_HPP
