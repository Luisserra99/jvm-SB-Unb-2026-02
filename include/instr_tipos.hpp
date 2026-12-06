#ifndef JVM_INSTR_TIPOS_HPP
#define JVM_INSTR_TIPOS_HPP

#include <string>
#include "tipos.hpp"

namespace jvm {
class Interpretador;
class TabelaInstrucoes;

/** @brief Retorna o descritor da classe real de uma referência não nula. */
std::string descritorReferencia(Interpretador& vm, u4 ref);
/** @brief Testa atribuição entre descritores de tipos de referência; pode lançar exceção Java. */
bool tiposReferenciaCompativeis(Interpretador& vm, const std::string& origem, const std::string& destino);
/** @brief Registra checkcast e instanceof. */
void registrarTipos(TabelaInstrucoes& tabela);
}
#endif
