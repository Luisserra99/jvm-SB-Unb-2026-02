/**
 * @file numeros_java.cpp
 * @brief Implementação da conversão de bits e da formatação Float/Double.toString().
 */
#include "numeros_java.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace jvm {

std::int32_t inteiroDeBits(u4 bits) {
    std::int32_t valor;
    std::memcpy(&valor, &bits, sizeof(valor));
    return valor;
}

std::int64_t longDeBits(u4 alto, u4 baixo) {
    const std::uint64_t bits = (static_cast<std::uint64_t>(alto) << 32) | baixo;
    std::int64_t valor;
    std::memcpy(&valor, &bits, sizeof(valor));
    return valor;
}

float floatDeBits(u4 bits) {
    static_assert(sizeof(float) == sizeof(u4), "float precisa ter 32 bits");
    float valor;
    std::memcpy(&valor, &bits, sizeof(valor));
    return valor;
}

double doubleDeBits(u4 alto, u4 baixo) {
    static_assert(sizeof(double) == sizeof(std::uint64_t), "double precisa ter 64 bits");
    const std::uint64_t bits = (static_cast<std::uint64_t>(alto) << 32) | baixo;
    double valor;
    std::memcpy(&valor, &bits, sizeof(valor));
    return valor;
}

std::string formatarLong(std::int64_t valor) {
    char texto[32];
    std::snprintf(texto, sizeof(texto), "%lld", static_cast<long long>(valor));
    return texto;
}

/**
 * @brief Arredonda um número positivo para p dígitos significativos.
 * @param[in] valor número finito e positivo.
 * @param[in] p quantidade de dígitos significativos (1 a 17).
 * @param[out] mantissa dígitos como inteiro (por exemplo 9824 para 98.24 com p = 4).
 * @param[out] expoente10 expoente tal que valor ~ mantissa * 10^expoente10.
 * @return true se a saída de snprintf foi interpretada com sucesso.
 * @details Usa `snprintf("%.*e", p - 1, valor)`, que devolve o decimal de p
 * dígitos corretamente arredondado (por exemplo "9.824e+01"). Os dígitos
 * antes do 'e' (sem o ponto) formam a mantissa, e o expoente é ajustado em
 * (p - 1) para que a mantissa seja inteira.
 */
static bool arredondarDigitos(double valor, int p, std::uint64_t& mantissa, int& expoente10) {
    char texto[64];
    const int escritos = std::snprintf(texto, sizeof(texto), "%.*e", p - 1, valor);
    if (escritos <= 0 || escritos >= static_cast<int>(sizeof(texto))) {
        return false;
    }
    std::uint64_t m = 0;
    int digitos = 0;
    const char* c = texto;
    for (; *c != '\0' && *c != 'e' && *c != 'E'; ++c) {
        if (*c >= '0' && *c <= '9') {
            m = m * 10u + static_cast<std::uint64_t>(*c - '0');
            ++digitos;
        }
    }
    if (*c == '\0' || digitos != p) {
        return false;
    }
    const long exp = std::strtol(c + 1, nullptr, 10);
    mantissa = m;
    expoente10 = static_cast<int>(exp) - (p - 1);
    return true;
}

/**
 * @brief Verifica se mantissa * 10^expoente10, relido, reproduz o valor original.
 * @param[in] mantissa dígitos do candidato.
 * @param[in] expoente10 expoente do candidato.
 * @param[in] alvo valor original (positivo).
 * @param[in] ehFloat true para reler com std::strtof (precisão float).
 * @return true se a releitura devolve exatamente o mesmo número.
 * @details Escreve o candidato como texto "<mantissa>e<expoente>" e o relê
 * com strtof/strtod, que fazem o arredondamento para o mais próximo exigido
 * pelo Java. Comparar com == é correto aqui porque os valores são finitos e
 * positivos (não há NaN nem -0.0).
 */
static bool releIgual(std::uint64_t mantissa, int expoente10, double alvo, bool ehFloat) {
    char texto[64];
    std::snprintf(texto, sizeof(texto), "%llue%d", static_cast<unsigned long long>(mantissa),
                  expoente10);
    if (ehFloat) {
        const float relido = std::strtof(texto, nullptr);
        return relido == static_cast<float>(alvo);
    }
    const double relido = std::strtod(texto, nullptr);
    return relido == alvo;
}

/**
 * @brief Acha a representação decimal mais curta que identifica o valor.
 * @param[in] valor número finito e positivo.
 * @param[in] ehFloat true se o valor é um float (até 9 dígitos), false para double (até 17).
 * @param[out] mantissa dígitos da representação escolhida.
 * @param[out] expoente10 expoente da representação escolhida.
 * @details Para p = 1, 2, ... testa o decimal de p dígitos corretamente
 * arredondado e, se ele não servir, os vizinhos de mesma quantidade de dígitos
 * (mantissa + 1 e mantissa - 1), que cobrem os casos em que o intervalo de
 * arredondamento é assimétrico (potências de 2). O primeiro p que funciona é
 * o mais curto. Seguindo a especificação do Java (JDK 19+), quando o mais
 * curto tem só 1 dígito também se considera o de 2 dígitos mais próximo do
 * valor (por isso Double.MIN_VALUE é "4.9E-324" e não "5.0E-324").
 */
static void digitosMaisCurtos(double valor, bool ehFloat, std::uint64_t& mantissa,
                              int& expoente10) {
    const int maximo = ehFloat ? 9 : 17;
    for (int p = 1; p <= maximo; ++p) {
        std::uint64_t m = 0;
        int e = 0;
        if (!arredondarDigitos(valor, p, m, e)) {
            continue;
        }
        bool achou = false;
        if (releIgual(m, e, valor, ehFloat)) {
            achou = true;
        } else if (releIgual(m + 1u, e, valor, ehFloat)) {
            m += 1u;
            achou = true;
        } else if (m > 1u && releIgual(m - 1u, e, valor, ehFloat)) {
            m -= 1u;
            achou = true;
        }
        if (achou) {
            if (p == 1) {
                std::uint64_t m2 = 0;
                int e2 = 0;
                if (arredondarDigitos(valor, 2, m2, e2) && releIgual(m2, e2, valor, ehFloat)) {
                    m = m2;
                    e = e2;
                }
            }
            mantissa = m;
            expoente10 = e;
            return;
        }
    }
    // Com 9 (float) ou 17 (double) dígitos a releitura sempre funciona; isto é só uma garantia.
    if (!arredondarDigitos(valor, maximo, mantissa, expoente10)) {
        mantissa = 0;
        expoente10 = 0;
    }
}

/**
 * @brief Escreve mantissa * 10^expoente10 no formato textual do Java.
 * @param[in] negativo true para prefixar o sinal '-'.
 * @param[in] mantissa dígitos significativos.
 * @param[in] expoente10 expoente da mantissa inteira.
 * @return texto como "100.6", "0.001", "1.0E7" ou "4.9E-324".
 * @details Remove zeros à direita da mantissa, calcula o expoente científico
 * E (posição do primeiro dígito) e escolhe a notação: decimal se -3 <= E < 7
 * (equivale a 10^-3 <= |v| < 10^7), com ".0" quando não há parte fracionária;
 * senão, científica "d.ddd" + "E" + E, com pelo menos um dígito depois do ponto.
 */
static std::string escreverNotacaoJava(bool negativo, std::uint64_t mantissa, int expoente10) {
    char bufferDigitos[32];
    std::snprintf(bufferDigitos, sizeof(bufferDigitos), "%llu",
                  static_cast<unsigned long long>(mantissa));
    std::string digitos(bufferDigitos);
    while (digitos.size() > 1 && digitos[digitos.size() - 1] == '0') {
        digitos.erase(digitos.size() - 1);
        ++expoente10;
    }
    const int expCientifico = static_cast<int>(digitos.size()) - 1 + expoente10;
    std::string r = negativo ? "-" : "";
    if (expCientifico >= -3 && expCientifico < 7) {
        if (expCientifico >= 0) {
            const std::size_t inteiros = static_cast<std::size_t>(expCientifico) + 1u;
            if (digitos.size() <= inteiros) {
                r += digitos;
                r.append(inteiros - digitos.size(), '0');
                r += ".0";
            } else {
                r += digitos.substr(0, inteiros);
                r += '.';
                r += digitos.substr(inteiros);
            }
        } else {
            r += "0.";
            r.append(static_cast<std::size_t>(-expCientifico - 1), '0');
            r += digitos;
        }
    } else {
        r += digitos[0];
        r += '.';
        r += (digitos.size() > 1) ? digitos.substr(1) : std::string("0");
        char textoExp[16];
        std::snprintf(textoExp, sizeof(textoExp), "E%d", expCientifico);
        r += textoExp;
    }
    return r;
}

/**
 * @brief Núcleo comum de formatarFloatJava() e formatarDoubleJava().
 * @param[in] valor número a formatar (um float convertido para double sem perda, ou um double).
 * @param[in] ehFloat true para usar a precisão de float.
 * @return o texto no formato do Java.
 * @details Trata os casos especiais (NaN, infinitos, zeros com sinal), chama
 * digitosMaisCurtos() com o valor absoluto e escreverNotacaoJava() com o sinal.
 */
static std::string formatarPontoFlutuanteJava(double valor, bool ehFloat) {
    if (std::isnan(valor)) {
        return "NaN";
    }
    if (std::isinf(valor)) {
        return valor > 0 ? "Infinity" : "-Infinity";
    }
    const bool negativo = std::signbit(valor);
    if (valor == 0.0) {
        return negativo ? "-0.0" : "0.0";
    }
    std::uint64_t mantissa = 0;
    int expoente10 = 0;
    digitosMaisCurtos(std::fabs(valor), ehFloat, mantissa, expoente10);
    return escreverNotacaoJava(negativo, mantissa, expoente10);
}

std::string formatarFloatJava(float valor) {
    return formatarPontoFlutuanteJava(static_cast<double>(valor), true);
}

std::string formatarDoubleJava(double valor) {
    return formatarPontoFlutuanteJava(valor, false);
}

} // namespace jvm
