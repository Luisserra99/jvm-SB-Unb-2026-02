/**
 * @file fuzz_classfile.cpp
 * @brief Alvo do libFuzzer: interpreta e exibe bytes arbitrários como se fossem um .class.
 *
 * Compilação (feita por `make fuzz`, exige clang++):
 * `clang++ -std=c++11 -g -O1 -fsanitize=fuzzer,address,undefined -Iinclude fuzz/fuzz_classfile.cpp src/(todos menos main.cpp)`.
 *
 * Só ClassFormatError é esperado (entrada inválida). Qualquer outra exceção,
 * leitura fora dos limites, vazamento ou comportamento indefinido é um bug e
 * faz o libFuzzer parar e gravar a entrada que o provocou (crash-*).
 */
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <streambuf>

#include "class_file.hpp"
#include "exibidor.hpp"

/**
 * @brief streambuf que descarta tudo o que recebe (equivale a /dev/null, mas portátil).
 * @details Evita gastar memória e tempo guardando a saída do exibidor; a
 * formatação continua sendo executada por inteiro.
 */
class BufferNulo : public std::streambuf {
protected:
    /**
     * @brief Descarta um caractere.
     * @param[in] c caractere recebido.
     * @return c (indica sucesso), ou um valor diferente de EOF se c for EOF.
     * @details Nunca falha, para o ostream não entrar em estado de erro.
     */
    int_type overflow(int_type c) override {
        return traits_type::not_eof(c);
    }

    /**
     * @brief Descarta um bloco de caracteres.
     * @param[in] s início do bloco (não é lido).
     * @param[in] n tamanho do bloco.
     * @return n (todos os caracteres "escritos").
     * @details Versão rápida para blocos inteiros.
     */
    std::streamsize xsputn(const char* s, std::streamsize n) override {
        (void)s;
        return n;
    }
};

/**
 * @brief Ponto de entrada chamado pelo libFuzzer para cada entrada gerada.
 * @param[in] dados bytes da entrada.
 * @param[in] tamanho quantidade de bytes.
 * @return sempre 0 (convenção do libFuzzer).
 * @details Chama jvm::parseClassFile() e, se a leitura funcionar,
 * jvm::displayClassFile() sobre um ostream que descarta a saída. Só
 * jvm::ClassFormatError é capturada.
 */
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* dados, std::size_t tamanho) {
    try {
        const jvm::ClassFile cf = jvm::parseClassFile(dados, tamanho);
        BufferNulo buffer;
        std::ostream saida(&buffer);
        jvm::displayClassFile(cf, saida);
    } catch (const jvm::ClassFormatError&) {
        // Entrada invalida: comportamento esperado.
    }
    return 0;
}
