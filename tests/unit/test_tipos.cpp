/** @file test_tipos.cpp
 * @brief Testa checkcast, instanceof e atribuições de arrays.
 * Execute a partir da raiz, para carregar os fixtures de tests/java/classes.
 */
#include <cstdio>
#include <iostream>
#include <string>

#include "instr_tipos.hpp"
#include "instr_arrays.hpp"
#include "instrucao.hpp"
#include "interpretador.hpp"

using namespace jvm;

static Interpretador vm;
static ArquivoMemoria memoriaObjetos;
static ArquivoMemoria memoriaFrames;
static int falhas = 0;

static void conferir(bool ok, const char* descricao) {
    if (!ok) { std::cerr << "FALHOU: " << descricao << '\n'; ++falhas; }
}

class FonteTeste : public FonteCodigo {
public:
    u1 bytes[2];
    FonteTeste() { bytes[0] = 0u; bytes[1] = 0u; }
    bool obterCodigo(u2, u2, const u1*& codigo, u4& tamanho) const override {
        codigo = bytes; tamanho = 2u; return true;
    }
    void indice(u2 valor) { bytes[0] = static_cast<u1>(valor >> 8); bytes[1] = static_cast<u1>(valor); }
};

static u2 acharClasseCp(const ConstantPool& cp, const char* nome) {
    for (u2 i = 1; i < cp.count(); ++i) {
        const CpInfo* info = cp.entrada(i, CONSTANT_Class);
        const std::string* texto = info ? cp.textoUtf8(info->nameIndex) : nullptr;
        if (texto && *texto == nome) return i;
    }
    throw ErroExecucao(std::string("fixture sem classe no constant pool: ") + nome);
}

int main() {
    memoriaObjetos.abrir("test_tipos_objetos.bin", 1024u * 1024u, true, 16u);
    memoriaFrames.abrir("test_tipos_frames.bin", 1024u * 1024u, true, 16u);
    vm.objetos().iniciar(&memoriaObjetos);
    vm.metodos().iniciar("tests/java/classes", &vm.objetos());
    const u2 principal = vm.carregarClasse("Heranca");
    const u2 cao = vm.carregarClasse("Cao");
    const u2 gato = vm.carregarClasse("Gato");
    const u2 forma = vm.carregarClasse("Forma");
    const u2 stringId = vm.carregarClasse("java/lang/String");
    conferir(principal != CLASSE_NENHUMA && cao != CLASSE_NENHUMA && gato != CLASSE_NENHUMA &&
             forma != CLASSE_NENHUMA && stringId != CLASSE_NENHUMA, "classes carregadas");

    conferir(tiposReferenciaCompativeis(vm, "LCao;", "LAnimal;"), "classe implementa interface");
    conferir(tiposReferenciaCompativeis(vm, "Ljava/lang/String;", "Ljava/lang/CharSequence;"),
             "String sintetica implementa CharSequence");
    conferir(!tiposReferenciaCompativeis(vm, "LCao;", "LGato;"), "classes incompativeis");
    conferir(tiposReferenciaCompativeis(vm, "[[I", "[Ljava/lang/Object;"), "int[][] e Object[]");
    conferir(tiposReferenciaCompativeis(vm, "[[I", "[Ljava/lang/Cloneable;"), "int[][] e Cloneable[]");
    conferir(!tiposReferenciaCompativeis(vm, "[[I", "[[J"), "int[][] nao e long[][]");
    conferir(!tiposReferenciaCompativeis(vm, "[I", "[Ljava/lang/Object;"), "int[] nao e Object[]");
    conferir(tiposReferenciaCompativeis(vm, "[LCao;", "[LAnimal;"), "covariancia de interface");
    conferir(!tiposReferenciaCompativeis(vm, "[LCao;", "[LGato;"), "arrays de classe incompativeis");

    const u4 matriz = vm.objetos().novoArray(T_REFERENCIA, CLASSE_NENHUMA, 1u, 0u);
    vm.objetos().definirTipoBase(matriz, T_INT);
    conferir(descritorReferencia(vm, matriz) == "[[I", "tipo de matriz primitiva vazia");
    conferir(vm.objetos().comprimento(matriz) == 0u, "comprimento de matriz vazia");
    const u4 strings = vm.objetos().novoArray(T_REFERENCIA, stringId, 0u, 0u);
    conferir(descritorReferencia(vm, strings) == "[Ljava/lang/String;", "tipo de array de strings vazio");
    const u4 vetor = vm.objetos().novoArray(T_REFERENCIA, 0u, 0u, 1u);
    vm.objetos().escreverElemento(vetor, 0u, Value::fromReference(matriz));
    conferir(vm.objetos().lerElemento(vetor, 0u).asReference() == matriz, "Object[] guarda array");

    FonteTeste fonte;
    FrameStack pilha;
    pilha.iniciar(&memoriaFrames, &fonte, 10u);
    TabelaInstrucoes tabela;
    registrarTipos(tabela);
    const u2 cpAnimal = acharClasseCp(vm.metodos().classe(principal).arquivo.constantPool, "Animal");
    const u2 cpForma = acharClasseCp(vm.metodos().classe(principal).arquivo.constantPool, "Forma");
    const u4 objeto = vm.objetos().novoObjeto(cao, vm.metodos().classe(cao).slotsInstancia);

    // Executa aastore com um array multidimensional vazio dentro de Object[].
    Aastore aastore;
    pilha.push(principal, 0u, 0u, 4u);
    pilha.current().pushReference(vetor); pilha.current().pushInt(0); pilha.current().pushReference(matriz);
    aastore.executar(vm, pilha.current());
    conferir(!vm.excecaoPendente() && vm.objetos().lerElemento(vetor, 0u).asReference() == matriz,
             "aastore aceita array dentro de Object[]");
    pilha.pop();

    fonte.indice(cpAnimal); pilha.push(principal, 0u, 0u, 4u);
    pilha.current().pushReference(objeto);
    tabela.buscar(0xC1u)->executar(vm, pilha.current());
    conferir(pilha.current().popInt() == 1, "instanceof de interface"); pilha.pop();

    fonte.indice(cpForma); pilha.push(principal, 0u, 0u, 4u);
    pilha.current().pushReference(objeto);
    tabela.buscar(0xC1u)->executar(vm, pilha.current());
    conferir(pilha.current().popInt() == 0, "instanceof negativo"); pilha.pop();

    fonte.indice(cpAnimal); pilha.push(principal, 0u, 0u, 4u);
    pilha.current().pushReference(objeto);
    tabela.buscar(0xC0u)->executar(vm, pilha.current());
    conferir(pilha.current().popReference() == objeto, "checkcast preserva identidade"); pilha.pop();

    pilha.push(principal, 0u, 0u, 4u); pilha.current().pushReference(0u);
    tabela.buscar(0xC0u)->executar(vm, pilha.current());
    conferir(pilha.current().popReference() == 0u, "checkcast aceita null"); pilha.pop();
    pilha.push(principal, 0u, 0u, 4u); pilha.current().pushReference(0u);
    tabela.buscar(0xC1u)->executar(vm, pilha.current());
    conferir(pilha.current().popInt() == 0, "instanceof null e falso"); pilha.pop();

    fonte.indice(cpForma); pilha.push(principal, 0u, 0u, 4u);
    pilha.current().pushReference(objeto);
    tabela.buscar(0xC0u)->executar(vm, pilha.current());
    conferir(vm.excecaoPendente(), "checkcast invalido lanca excecao"); pilha.pop();

    memoriaFrames.fechar(true); memoriaObjetos.fechar(true);
    if (falhas != 0) return 1;
    std::cout << "OK: tipos de referencia, arrays, checkcast e instanceof\n";
    return 0;
}
