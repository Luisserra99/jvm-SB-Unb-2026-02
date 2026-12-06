// Testa cada forma das instruções de manipulação da pilha (JVMS 6.5).
#include <cstdio>
#include <iostream>
#include <string>

#include "frame.hpp"
#include "instr_constantes.hpp"
#include "interpretador.hpp"

using namespace jvm;

static ArquivoMemoria memoria;
static Interpretador vm;
static int falhas = 0;

class CodigoTeste : public FonteCodigo {
public:
    bool obterCodigo(u2, u2, const u1*& codigo, u4& tamanho) const override {
        static const u1 bytes[] = {0};
        codigo = bytes;
        tamanho = 1u;
        return true;
    }
};

// Letra minúscula representa long e letra maiúscula representa int; letras
// diferentes tornam visíveis inversões ou duplicações na ordem errada.
static void empilhar(Frame& f, char letra) {
    if (letra >= 'a' && letra <= 'z') f.pushLong(letra);
    else f.pushInt(letra);
}

static void caso(Frame& f, const Instrucao& instrucao, const char* entrada,
                 const char* esperado) {
    f.clearOperands();
    for (const char* p = entrada; *p; ++p) empilhar(f, *p);
    try {
        instrucao.executar(vm, f);
        std::string obtido;
        while (f.operandSlotsUsed() != 0u) {
            const Value v = f.pop();
            obtido.insert(obtido.begin(), static_cast<char>(v.isCategory2() ? v.asLong() : v.asInt()));
        }
        if (obtido != esperado) {
            std::cerr << "FALHOU: " << instrucao.mnemonico() << " " << entrada
                      << " -> " << obtido << " (esperado " << esperado << ")\n";
            ++falhas;
        }
    } catch (const ErroExecucao& e) {
        std::cerr << "FALHOU: " << instrucao.mnemonico() << " " << entrada << ": " << e.what() << '\n';
        ++falhas;
    }
}

static void invalido(Frame& f, const Instrucao& instrucao, const char* entrada) {
    f.clearOperands();
    for (const char* p = entrada; *p; ++p) empilhar(f, *p);
    try {
        instrucao.executar(vm, f);
        std::cerr << "FALHOU: " << instrucao.mnemonico() << " aceitou " << entrada << '\n';
        ++falhas;
    } catch (const ErroExecucao&) {}
}

int main() {
    memoria.abrir("test_instr_pilha_memoria.bin", 1024u * 1024u, true, 16u);
    CodigoTeste fonte;
    FrameStack stack;
    stack.iniciar(&memoria, &fonte, 2u);
    if (!stack.push(0u, 0u, 0u, 16u)) return 1;
    Frame& f = stack.current();

    Pop2 pop2; DupX1 dx1; DupX2 dx2; Dup2X1 d2x1; Dup2X2 d2x2; Swap swap;
    TabelaInstrucoes tabela;
    registrarConstantes(tabela);
    const Instrucao* instrucoes[] = {&pop2, &dx1, &dx2, &d2x1, &d2x2, &swap};
    for (std::size_t i = 0; i < sizeof(instrucoes) / sizeof(instrucoes[0]); ++i) {
        const Instrucao* registrada = tabela.buscar(instrucoes[i]->opcode());
        if (!registrada || std::string(registrada->mnemonico()) != instrucoes[i]->mnemonico()) {
            std::cerr << "FALHOU: instrucao nao registrada: " << instrucoes[i]->mnemonico() << '\n';
            ++falhas;
        }
    }
    caso(f, pop2, "ABC", "A"); caso(f, pop2, "Aa", "A");
    caso(f, dx1, "AB", "BAB");
    caso(f, dx2, "ABC", "CABC"); caso(f, dx2, "aB", "BaB");
    caso(f, d2x1, "ABC", "BCABC"); caso(f, d2x1, "Aa", "aAa");
    caso(f, d2x2, "ABCD", "CDABCD"); caso(f, d2x2, "aBC", "BCaBC");
    caso(f, d2x2, "ABc", "cABc"); caso(f, d2x2, "ab", "bab");
    caso(f, swap, "AB", "BA");

    invalido(f, pop2, "aB"); invalido(f, pop2, "A");
    invalido(f, dx1, "aB"); invalido(f, dx1, "Aa");
    invalido(f, dx2, "aBC"); invalido(f, dx2, "Aa");
    invalido(f, d2x1, "aBC"); invalido(f, d2x1, "ab");
    invalido(f, d2x2, "aBCD"); invalido(f, d2x2, "ABcD");
    invalido(f, swap, "aB"); invalido(f, swap, "Aa");
    invalido(f, dx1, "");

    // max_stack conta slots e a duplicação não pode ultrapassá-lo.
    if (!stack.push(0u, 0u, 0u, 2u)) return 1;
    Frame& limitado = stack.current();
    invalido(limitado, dx1, "AB");
    stack.pop();

    stack.pop();
    memoria.fechar(true);
    if (falhas) return 1;
    std::cout << "OK: instrucoes de pilha, todas as formas e categorias invalidas\n";
    return 0;
}
