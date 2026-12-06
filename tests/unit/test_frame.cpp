/**
 * @file test_frame.cpp
 * @brief Testes unitários de Value, Frame e FrameStack (pilha de frames em arquivo).
 *
 * Adaptação dos testes do protótipo de Henrique França (contribuicao_frame_jvm/tests/) para
 * a versão integrada, em que os frames ficam num arquivo (ArquivoMemoria) e o bytecode vem
 * de uma FonteCodigo. As mesmas propriedades são verificadas: slots de long/double nas
 * locais, invalidação de metade de long/double, max_stack em slots, leitura big-endian de
 * operandos e LIFO da pilha de frames. Também confere que os dados ficam de fato no arquivo
 * (com e sem cache de páginas) e que o frame chamador é restaurado depois do pop.
 *
 * Compilar e rodar (a partir da raiz): `make teste-unitario`.
 */
#include <cstdio>
#include <iostream>

#include "frame.hpp"
#include "memoria_arquivo.hpp"
#include "value.hpp"

using namespace jvm;

/** @brief Quantidade de verificações que falharam. */
static int falhas = 0;

/**
 * @brief Registra uma verificação.
 * @param[in] ok resultado.
 * @param[in] descricao texto mostrado se falhar.
 * @details Não aborta: conta as falhas para o resumo final.
 */
static void verificar(bool ok, const char* descricao) {
    if (!ok) {
        std::cerr << "FALHOU: " << descricao << '\n';
        ++falhas;
    }
}

/**
 * @brief Confere que uma ação lança ErroExecucao.
 * @param[in] acao função a executar.
 * @param[in] descricao texto mostrado se não lançar.
 * @details Equivale ao deveLancar() do protótipo.
 */
template <typename Funcao>
static void deveLancar(Funcao acao, const char* descricao) {
    bool lancou = false;
    try {
        acao();
    } catch (const ErroExecucao&) {
        lancou = true;
    }
    verificar(lancou, descricao);
}

/** @brief FonteCodigo de teste: método 0 = {0x12, 0x34, 0x7F}; método 1 = {0x00}. */
class FonteTeste : public FonteCodigo {
public:
    /**
     * @brief Devolve o bytecode dos métodos de teste.
     * @param[in] classe ignorado.
     * @param[in] metodo 0 ou 1.
     * @param[out] codigo bytecode.
     * @param[out] tamanho tamanho.
     * @return false para outros métodos.
     * @details Bytecode fixo em memória estática.
     */
    bool obterCodigo(u2 classe, u2 metodo, const u1*& codigo, u4& tamanho) const override {
        static const u1 m0[3] = {0x12u, 0x34u, 0x7Fu};
        static const u1 m1[1] = {0x00u};
        (void)classe;
        if (metodo == 0u) {
            codigo = m0;
            tamanho = 3u;
            return true;
        }
        if (metodo == 1u) {
            codigo = m1;
            tamanho = 1u;
            return true;
        }
        return false;
    }
};

/** @brief Região de memória do teste (estática: contém o cache de páginas). */
static ArquivoMemoria memoria;

/**
 * @brief Roda todos os testes com ou sem cache de páginas.
 * @param[in] cache true para usar o cache.
 * @details Cria o arquivo, executa os cenários do protótipo e apaga o arquivo.
 */
static void rodar(bool cache) {
    const char* caminho = "test_frame_memoria.bin";
    memoria.abrir(caminho, 1024u * 1024u, cache, 16u);
    FonteTeste fonte;
    FrameStack stack;
    stack.iniciar(&memoria, &fonte, 3u);
    verificar(stack.empty(), "pilha comeca vazia");
    deveLancar([&stack]() { stack.current(); }, "current() com pilha vazia");

    // Locais: int ocupa um slot; long/double ocupam dois.
    verificar(stack.push(1u, 0u, 4u, 4u), "push do primeiro frame");
    Frame& frame = stack.current();
    verificar(frame.localCount() == 4u && frame.maxStack() == 4u, "max_locals e max_stack");
    frame.storeLocal(0u, Value::fromInt(42));
    verificar(frame.loadLocal(0u).asInt() == 42, "local int");
    frame.storeLocal(1u, Value::fromLong(9000000000LL));
    verificar(frame.loadLocal(1u).asLong() == 9000000000LL, "local long");
    deveLancar([&frame]() { frame.loadLocal(2u); }, "segundo slot de long nao pode ser lido");

    // Escrever no segundo slot invalida o long que ocupava [1, 2].
    frame.storeLocal(2u, Value::fromInt(7));
    deveLancar([&frame]() { frame.loadLocal(1u); }, "long invalidado pela escrita no 2o slot");
    verificar(frame.loadLocal(2u).asInt() == 7, "int no antigo 2o slot");
    deveLancar([&frame]() { frame.storeLocal(3u, Value::fromDouble(1.0)); }, "double ultrapassando max_locals");
    deveLancar([&frame]() { frame.loadLocal(9u); }, "indice de local invalido");

    // Pilha de operandos respeita max_stack em slots, não em quantidade de valores.
    frame.push(Value::fromLong(10LL));
    verificar(frame.operandSlotsUsed() == 2u && frame.topIsCategory2(), "long ocupa 2 slots");
    frame.push(Value::fromInt(3));
    verificar(frame.operandSlotsUsed() == 3u, "int ocupa 1 slot");
    deveLancar([&frame]() { frame.push(Value::fromDouble(2.0)); }, "max_stack excedido");
    verificar(frame.pop().asInt() == 3, "pop int");
    verificar(frame.pop().asLong() == 10LL, "pop long");
    verificar(frame.operandSlotsUsed() == 0u, "pilha vazia");
    deveLancar([&frame]() { frame.pop(); }, "pop com pilha vazia");
    frame.pushFloat(1.5f);
    deveLancar([&frame]() { frame.popInt(); }, "pop tipado confere o tipo");

    // O leitor de operandos trabalha em big-endian.
    verificar(frame.readU2() == 0x1234u, "readU2 big-endian");
    verificar(frame.pc() == 2u, "pc avancou 2");
    verificar(frame.readU1() == 0x7Fu, "readU1");
    deveLancar([&frame]() { frame.readU1(); }, "leitura alem do bytecode");

    // Pilha de frames: o frame chamador é restaurado (registradores e dados) depois do pop.
    frame.clearOperands();
    frame.pushInt(1234);
    const u4 baseChamador = frame.fileOffset();
    verificar(stack.push(1u, 1u, 1u, 2u), "push do segundo frame");
    verificar(stack.size() == 2u && stack.current().fileOffset() > baseChamador, "frame novo acima do anterior");
    stack.current().storeLocal(0u, Value::fromReference(99u));
    verificar(stack.current().loadLocal(0u).asReference() == 99u, "local do frame chamado");
    verificar(stack.push(1u, 1u, 0u, 0u), "push do terceiro frame");
    verificar(!stack.push(1u, 1u, 0u, 0u), "profundidade maxima (StackOverflowError)");
    stack.pop();
    stack.pop();
    verificar(stack.size() == 1u, "volta ao primeiro frame");
    verificar(stack.current().pc() == 3u, "pc do chamador restaurado");
    verificar(stack.current().popInt() == 1234, "pilha do chamador preservada");
    verificar(stack.current().loadLocal(2u).asInt() == 7, "locais do chamador preservadas");
    stack.pop();
    verificar(stack.empty(), "pilha vazia no fim");
    deveLancar([&stack]() { stack.pop(); }, "pop com pilha vazia");

    // Os dados estão no arquivo: grava o cache e confere a marca 'FRAM' do primeiro frame.
    memoria.sincronizar();
    std::FILE* f = std::fopen(caminho, "rb");
    unsigned char marca[4] = {0, 0, 0, 0};
    if (f != nullptr) {
        std::fseek(f, static_cast<long>(baseChamador + 28u), SEEK_SET);
        verificar(std::fread(marca, 1u, 4u, f) == 4u, "leitura do arquivo da pilha");
        std::fclose(f);
    }
    verificar(marca[0] == 'F' && marca[1] == 'R' && marca[2] == 'A' && marca[3] == 'M', "frame gravado no arquivo");
    memoria.fechar(true);
}

/**
 * @brief Executa os testes com e sem cache.
 * @return 0 se tudo passou, 1 caso contrário.
 * @details Imprime "OK" no fim, como o teste do protótipo.
 */
int main() {
    try {
        rodar(true);
        rodar(false);
    } catch (const std::exception& e) {
        std::cerr << "FALHOU: excecao inesperada: " << e.what() << '\n';
        return 1;
    }
    if (falhas != 0) {
        std::cerr << falhas << " verificacao(oes) falharam\n";
        return 1;
    }
    std::cout << "OK: testes de Frame e FrameStack passaram (com e sem cache de paginas)\n";
    return 0;
}
