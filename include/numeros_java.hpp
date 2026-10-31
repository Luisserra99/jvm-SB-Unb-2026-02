/**
 * @file numeros_java.hpp
 * @brief Conversão de bits e formatação de números no estilo do Java.
 *
 * Módulo reutilizável: o exibidor usa para mostrar CONSTANT_Float/Double/
 * Integer/Long, e o futuro interpretador vai usar para simular
 * System.out.println(float/double), que precisa produzir exatamente o mesmo
 * texto que Float.toString()/Double.toString().
 */
#ifndef JVM_NUMEROS_JAVA_HPP
#define JVM_NUMEROS_JAVA_HPP

#include <cstdint>
#include <string>

#include "tipos.hpp"

namespace jvm {

/**
 * @brief Reinterpreta 32 bits como int32_t (complemento de 2).
 * @param[in] bits valor lido do arquivo (CONSTANT_Integer_info.bytes).
 * @return o inteiro com sinal correspondente.
 * @details Usa std::memcpy, que é bem definido em C++11 (sem conversão
 * dependente de implementação nem violação de strict aliasing).
 */
std::int32_t inteiroDeBits(u4 bits);

/**
 * @brief Junta high_bytes e low_bytes num int64_t (CONSTANT_Long_info).
 * @param[in] alto 32 bits mais significativos.
 * @param[in] baixo 32 bits menos significativos.
 * @return o long do Java correspondente.
 * @details Monta `((uint64_t)alto << 32) | baixo` em aritmética sem sinal e
 * reinterpreta com std::memcpy.
 */
std::int64_t longDeBits(u4 alto, u4 baixo);

/**
 * @brief Reinterpreta 32 bits como float IEEE 754 (Float.intBitsToFloat).
 * @param[in] bits valor lido do arquivo (CONSTANT_Float_info.bytes).
 * @return o float correspondente (pode ser NaN, infinito, -0.0, subnormal).
 * @details Usa std::memcpy (o float do C++ é IEEE 754 binary32 nas plataformas alvo).
 */
float floatDeBits(u4 bits);

/**
 * @brief Junta high_bytes e low_bytes num double IEEE 754 (Double.longBitsToDouble).
 * @param[in] alto 32 bits mais significativos.
 * @param[in] baixo 32 bits menos significativos.
 * @return o double correspondente.
 * @details Monta os 64 bits sem sinal e reinterpreta com std::memcpy.
 */
double doubleDeBits(u4 alto, u4 baixo);

/**
 * @brief Formata um float exatamente como Float.toString() do Java.
 * @param[in] valor número a formatar.
 * @return texto como "3.0", "-5.0", "0.33333334", "1.0E10", "1.4E-45", "NaN",
 *         "Infinity", "-Infinity" ou "-0.0".
 * @details Algoritmo:
 *  1. trata NaN, infinitos e zeros (com sinal);
 *  2. acha a menor quantidade de dígitos significativos (1 a 9) cuja
 *     representação decimal, relida com std::strtof, devolve exatamente o
 *     mesmo float (ver digitosMaisCurtos() em numeros_java.cpp);
 *  3. se a menor representação tiver 1 dígito, testa também a de 2 dígitos
 *     mais próxima (regra do Java para casos como 1.4E-45);
 *  4. escreve em notação decimal se 10^-3 <= |valor| < 10^7 (sempre com pelo
 *     menos um dígito depois do ponto) e em notação científica "d.dddE<exp>" fora dessa faixa.
 */
std::string formatarFloatJava(float valor);

/**
 * @brief Formata um double exatamente como Double.toString() do Java.
 * @param[in] valor número a formatar.
 * @return texto como "2.0", "98.24", "0.30000000000000004", "1.0E10", "4.9E-324",
 *         "NaN", "Infinity", "-Infinity" ou "-0.0".
 * @details Mesmo algoritmo de formatarFloatJava(), com até 17 dígitos e
 * releitura por std::strtod.
 */
std::string formatarDoubleJava(double valor);

/**
 * @brief Formata um int64_t em decimal.
 * @param[in] valor número a formatar.
 * @return texto decimal com sinal (por exemplo "-400000000").
 * @details Usa snprintf com "%lld"; existe para não depender de
 * std::to_string, que falta em algumas versões antigas do MinGW.
 */
std::string formatarLong(std::int64_t valor);

} // namespace jvm

#endif // JVM_NUMEROS_JAVA_HPP
