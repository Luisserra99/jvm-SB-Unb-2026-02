/**
 * @file instr_arrays.cpp
 * @brief Implementação das instruções de arrays e de registrarArrays().
 *
 * Todas as verificações de null, de índice e de tamanho negativo usam os serviços do
 * Interpretador (conferirAcessoArray(), exigirNaoNulo(), novoArray()); os elementos são
 * lidos e escritos pela AreaObjetos, que guarda os arrays em arquivo.
 */
#include "instr_arrays.hpp"

#include <cstdio>
#include <cstring>
#include <string>

#include "area_metodos.hpp"
#include "area_objetos.hpp"
#include "interpretador.hpp"

namespace jvm {

namespace {

/**
 * @brief Monta e lança um ErroExecucao com o mnemônico da instrução.
 * @param[in] instrucao instrução que encontrou o problema.
 * @param[in] mensagem descrição do problema.
 * @details Só é usada em caminhos de erro (bytecode inconsistente), que encerram a JVM.
 * @exception ErroExecucao sempre.
 */
[[noreturn]] void erroArray(const Instrucao& instrucao, const char* mensagem) {
    throw ErroExecucao(std::string(instrucao.mnemonico()) + ": " + mensagem);
}

/**
 * @brief Acrescenta um caractere a um texto num buffer fixo, sem estourá-lo.
 * @param[out] destino buffer (sempre terminado em '\\0').
 * @param[in] tamanho tamanho do buffer (> 0).
 * @param[in,out] pos posição de escrita (avança se o caractere couber).
 * @param[in] c caractere.
 * @details Se o buffer estiver cheio, o caractere é descartado (texto truncado).
 */
void anexar(char* destino, std::size_t tamanho, std::size_t& pos, char c) {
    if (pos + 1 < tamanho) {
        destino[pos] = c;
        ++pos;
    }
    destino[pos] = '\0';
}

/**
 * @brief Acrescenta um nome interno de classe trocando '/' por '.'.
 * @param[out] destino buffer.
 * @param[in] tamanho tamanho do buffer.
 * @param[in,out] pos posição de escrita.
 * @param[in] nome nome interno ("java/lang/String").
 * @details Usa anexar() caractere a caractere.
 */
void anexarNomeJava(char* destino, std::size_t tamanho, std::size_t& pos, const char* nome) {
    for (const char* p = nome; *p != '\0'; ++p) {
        anexar(destino, tamanho, pos, *p == '/' ? '.' : *p);
    }
}

} // namespace

// ====================================================================== bases

InstrucaoAcessoArray::InstrucaoAcessoArray(u1 opcode, const char* mnemonico, u1 tipoElemento,
                                           u1 tipoAlternativo)
    : Instrucao(opcode, mnemonico), tipoElemento_(tipoElemento), tipoAlternativo_(tipoAlternativo) {}

void InstrucaoAcessoArray::conferirTipoArray(Interpretador& vm, u4 ref) const {
    const u1 tipo = vm.objetos().tipoElemento(ref);
    if (tipo != tipoElemento_ && tipo != tipoAlternativo_) {
        erroArray(*this, "tipo de elemento do array incompatível com a instrução");
    }
}

InstrucaoLoadArray::InstrucaoLoadArray(u1 opcode, const char* mnemonico, u1 tipoElemento,
                                       u1 tipoAlternativo)
    : InstrucaoAcessoArray(opcode, mnemonico, tipoElemento, tipoAlternativo) {}

void InstrucaoLoadArray::executar(Interpretador& vm, Frame& frame) const {
    const std::int32_t indice = frame.popInt();
    const u4 ref = frame.popReference();
    if (!vm.conferirAcessoArray(ref, indice)) {
        return;
    }
    conferirTipoArray(vm, ref);
    frame.push(vm.objetos().lerElemento(ref, static_cast<u4>(indice)));
}

InstrucaoStoreArray::InstrucaoStoreArray(u1 opcode, const char* mnemonico, u1 tipoElemento,
                                         u1 tipoAlternativo, Value::Type tipoValor)
    : InstrucaoAcessoArray(opcode, mnemonico, tipoElemento, tipoAlternativo), tipoValor_(tipoValor) {}

bool InstrucaoStoreArray::prepararStore(Interpretador& vm, Frame& frame, Value& valor, u4& ref,
                                        u4& indice) const {
    valor = frame.pop();
    if (valor.type() != tipoValor_) {
        erroArray(*this, "valor de tipo incompatível no topo da pilha");
    }
    const std::int32_t i = frame.popInt();
    ref = frame.popReference();
    if (!vm.conferirAcessoArray(ref, i)) {
        return false;
    }
    conferirTipoArray(vm, ref);
    indice = static_cast<u4>(i);
    return true;
}

void InstrucaoStoreArray::executar(Interpretador& vm, Frame& frame) const {
    Value valor;
    u4 ref = REFERENCIA_NULA;
    u4 indice = 0;
    if (!prepararStore(vm, frame, valor, ref, indice)) {
        return;
    }
    vm.objetos().escreverElemento(ref, indice, valor);
}

InstrucaoCriaArrayReferencia::InstrucaoCriaArrayReferencia(u1 opcode, const char* mnemonico)
    : Instrucao(opcode, mnemonico) {}

bool InstrucaoCriaArrayReferencia::resolverDescritorArray(Interpretador& vm, const char* nome,
                                                          u1& dimensoes, u1& tipoBase,
                                                          u2& classeBase) const {
    std::size_t d = 0;
    while (nome[d] == '[') {
        ++d;
    }
    if (d == 0 || d > MAX_DIMENSOES_ARRAY) {
        erroArray(*this, "descritor de array com número de dimensões inválido");
    }
    dimensoes = static_cast<u1>(d);
    const char* base = nome + d;
    if (base[0] == 'L') {
        const std::size_t n = std::strlen(base);
        // "L" + pelo menos um caractere + ";"
        if (n < 3 || base[n - 1] != ';' || n - 2 >= TAM_MAX_NOME_CLASSE) {
            erroArray(*this, "descritor de classe-base malformado");
        }
        char nomeBase[TAM_MAX_NOME_CLASSE];
        std::memcpy(nomeBase, base + 1, n - 2);
        nomeBase[n - 2] = '\0';
        tipoBase = T_REFERENCIA;
        classeBase = vm.carregarClasse(nomeBase);
        return classeBase != CLASSE_NENHUMA;
    }
    const u1 tipo = AreaObjetos::tipoDeDescritor(base[0]);
    if (tipo == 0 || tipo == T_REFERENCIA || base[1] != '\0') {
        erroArray(*this, "descritor de tipo primitivo inválido");
    }
    tipoBase = tipo;
    classeBase = CLASSE_NENHUMA;
    return true;
}

// ====================================================================== xaload

Iaload::Iaload() : InstrucaoLoadArray(0x2E, "iaload", T_INT, T_INT) {}
Laload::Laload() : InstrucaoLoadArray(0x2F, "laload", T_LONG, T_LONG) {}
Faload::Faload() : InstrucaoLoadArray(0x30, "faload", T_FLOAT, T_FLOAT) {}
Daload::Daload() : InstrucaoLoadArray(0x31, "daload", T_DOUBLE, T_DOUBLE) {}
Aaload::Aaload() : InstrucaoLoadArray(0x32, "aaload", T_REFERENCIA, T_REFERENCIA) {}
Baload::Baload() : InstrucaoLoadArray(0x33, "baload", T_BYTE, T_BOOLEAN) {}
Caload::Caload() : InstrucaoLoadArray(0x34, "caload", T_CHAR, T_CHAR) {}
Saload::Saload() : InstrucaoLoadArray(0x35, "saload", T_SHORT, T_SHORT) {}

// ====================================================================== xastore

Iastore::Iastore() : InstrucaoStoreArray(0x4F, "iastore", T_INT, T_INT, Value::INT) {}
Lastore::Lastore() : InstrucaoStoreArray(0x50, "lastore", T_LONG, T_LONG, Value::LONG) {}
Fastore::Fastore() : InstrucaoStoreArray(0x51, "fastore", T_FLOAT, T_FLOAT, Value::FLOAT) {}
Dastore::Dastore() : InstrucaoStoreArray(0x52, "dastore", T_DOUBLE, T_DOUBLE, Value::DOUBLE) {}
Aastore::Aastore()
    : InstrucaoStoreArray(0x53, "aastore", T_REFERENCIA, T_REFERENCIA, Value::REFERENCE) {}
Bastore::Bastore() : InstrucaoStoreArray(0x54, "bastore", T_BYTE, T_BOOLEAN, Value::INT) {}
Castore::Castore() : InstrucaoStoreArray(0x55, "castore", T_CHAR, T_CHAR, Value::INT) {}
Sastore::Sastore() : InstrucaoStoreArray(0x56, "sastore", T_SHORT, T_SHORT, Value::INT) {}

bool Aastore::compativel(Interpretador& vm, u4 ref, u4 valor) {
    AreaObjetos& objetos = vm.objetos();
    const bool valorEhArray = objetos.ehArray(valor);
    if (objetos.dimensoesElemento(ref) > 0) {
        // Componente é array (por exemplo int[][] ou String[][]): só aceita arrays.
        return valorEhArray;
    }
    const u2 classeElemento = objetos.classeDe(ref);
    if (classeElemento == CLASSE_NENHUMA || classeElemento == 0) {
        // Object[] (id 0) aceita qualquer referência.
        return true;
    }
    if (valorEhArray) {
        // Arrays só são atribuíveis a Object, Cloneable e Serializable (JVMS 6.5.aastore).
        const char* nome = vm.metodos().classe(classeElemento).nome;
        return std::strcmp(nome, "java/lang/Cloneable") == 0 ||
               std::strcmp(nome, "java/io/Serializable") == 0;
    }
    return vm.metodos().ehSubclasse(objetos.classeDe(valor), classeElemento);
}

void Aastore::nomeClasseJava(Interpretador& vm, u4 ref, char* destino, std::size_t tamanho) {
    AreaObjetos& objetos = vm.objetos();
    std::size_t pos = 0;
    destino[0] = '\0';
    if (!objetos.ehArray(ref)) {
        anexarNomeJava(destino, tamanho, pos, vm.metodos().classe(objetos.classeDe(ref)).nome);
        return;
    }
    const std::size_t dimensoes = static_cast<std::size_t>(objetos.dimensoesElemento(ref)) + 1u;
    for (std::size_t i = 0; i < dimensoes; ++i) {
        anexar(destino, tamanho, pos, '[');
    }
    const u2 classe = objetos.classeDe(ref);
    if (classe != CLASSE_NENHUMA) {
        anexar(destino, tamanho, pos, 'L');
        anexarNomeJava(destino, tamanho, pos, vm.metodos().classe(classe).nome);
        anexar(destino, tamanho, pos, ';');
        return;
    }
    // Base primitiva: desce pelo elemento 0 até o array de primitivos (no máximo
    // "dimensoes" passos, para não entrar em ciclo).
    u4 atual = ref;
    for (std::size_t passo = 1; passo < dimensoes; ++passo) {
        if (objetos.tipoElemento(atual) != T_REFERENCIA || objetos.comprimento(atual) == 0) {
            break;
        }
        const u4 proximo = objetos.lerElemento(atual, 0).asReference();
        if (proximo == REFERENCIA_NULA || !objetos.ehArray(proximo)) {
            break;
        }
        atual = proximo;
    }
    const u1 tipo = objetos.tipoElemento(atual);
    anexar(destino, tamanho, pos, tipo != T_REFERENCIA ? AreaObjetos::descritorDeTipo(tipo) : '?');
}

void Aastore::executar(Interpretador& vm, Frame& frame) const {
    Value valor;
    u4 ref = REFERENCIA_NULA;
    u4 indice = 0;
    if (!prepararStore(vm, frame, valor, ref, indice)) {
        return;
    }
    const u4 r = valor.asReference();
    if (r != REFERENCIA_NULA && !compativel(vm, ref, r)) {
        char nome[TAM_MAX_NOME_CLASSE + MAX_DIMENSOES_ARRAY + 4u];
        nomeClasseJava(vm, r, nome, sizeof nome);
        vm.lancarExcecao(EXC_ARRAY_STORE, nome);
        return;
    }
    vm.objetos().escreverElemento(ref, indice, valor);
}

// ====================================================================== newarray, anewarray

Newarray::Newarray() : Instrucao(0xBC, "newarray") {}

void Newarray::executar(Interpretador& vm, Frame& frame) const {
    const u1 atype = frame.readU1();
    if (atype < T_BOOLEAN || atype > T_LONG) {
        erroArray(*this, "atype inválido (esperado de 4 a 11)");
    }
    const std::int32_t count = frame.popInt();
    const u4 ref = vm.novoArray(atype, CLASSE_NENHUMA, 0, count);
    if (ref == REFERENCIA_NULA) {
        return;  // NegativeArraySizeException ou OutOfMemoryError pendente
    }
    frame.pushReference(ref);
}

Anewarray::Anewarray() : InstrucaoCriaArrayReferencia(0xBD, "anewarray") {}

void Anewarray::executar(Interpretador& vm, Frame& frame) const {
    const u2 indice = frame.readU2();
    const std::int32_t count = frame.popInt();
    const char* nome = vm.nomeClasseCp(frame, indice);
    u1 dimensoes = 0;
    u2 classeElemento = CLASSE_NENHUMA;
    if (nome[0] == '[') {
        u1 tipoBase = 0;
        if (!resolverDescritorArray(vm, nome, dimensoes, tipoBase, classeElemento)) {
            return;  // NoClassDefFoundError pendente
        }
    } else {
        classeElemento = vm.carregarClasse(nome);
        if (classeElemento == CLASSE_NENHUMA) {
            return;  // NoClassDefFoundError pendente
        }
    }
    const u4 ref = vm.novoArray(T_REFERENCIA, classeElemento, dimensoes, count);
    if (ref == REFERENCIA_NULA) {
        return;  // NegativeArraySizeException ou OutOfMemoryError pendente
    }
    frame.pushReference(ref);
}

// ====================================================================== arraylength

Arraylength::Arraylength() : Instrucao(0xBE, "arraylength") {}

void Arraylength::executar(Interpretador& vm, Frame& frame) const {
    const u4 ref = frame.popReference();
    if (!vm.exigirNaoNulo(ref)) {
        return;
    }
    // O comprimento veio de um int >= 0, então cabe em int32_t.
    frame.pushInt(static_cast<std::int32_t>(vm.objetos().comprimento(ref)));
}

// ====================================================================== multianewarray

Multianewarray::Multianewarray() : InstrucaoCriaArrayReferencia(0xC5, "multianewarray") {}

u4 Multianewarray::criarNivel(Interpretador& vm, const Forma& forma, u1 nivel) {
    const u1 dimElemento = static_cast<u1>(forma.dimensoesTotal - nivel - 1u);
    const u1 tipo = dimElemento == 0 ? forma.tipoBase : static_cast<u1>(T_REFERENCIA);
    const std::int32_t comprimento = forma.comprimentos[nivel];
    const u4 ref = vm.novoArray(tipo, forma.classeBase, dimElemento, comprimento);
    if (ref == REFERENCIA_NULA) {
        return REFERENCIA_NULA;  // exceção pendente
    }
    if (static_cast<std::size_t>(nivel) + 1u < forma.dimensoesCriadas) {
        const u4 n = static_cast<u4>(comprimento);
        const u1 proximoNivel = static_cast<u1>(nivel + 1u);
        for (u4 i = 0; i < n; ++i) {
            const u4 sub = criarNivel(vm, forma, proximoNivel);
            if (sub == REFERENCIA_NULA) {
                return REFERENCIA_NULA;
            }
            vm.objetos().escreverElemento(ref, i, Value::fromReference(sub));
        }
    }
    return ref;
}

void Multianewarray::executar(Interpretador& vm, Frame& frame) const {
    const u2 indice = frame.readU2();
    const u1 dimensoes = frame.readU1();
    if (dimensoes == 0) {
        erroArray(*this, "número de dimensões deve ser >= 1");
    }
    const char* nome = vm.nomeClasseCp(frame, indice);
    if (nome[0] != '[') {
        erroArray(*this, "o CONSTANT_Class não é um tipo array");
    }
    std::int32_t comprimentos[MAX_DIMENSOES_ARRAY];
    Forma forma;
    forma.comprimentos = comprimentos;
    forma.dimensoesCriadas = dimensoes;
    forma.dimensoesTotal = 0;
    forma.tipoBase = 0;
    forma.classeBase = CLASSE_NENHUMA;
    // Resolução do tipo primeiro (JVMS 6.5.multianewarray: erros de resolução vêm antes
    // da verificação dos comprimentos).
    if (!resolverDescritorArray(vm, nome, forma.dimensoesTotal, forma.tipoBase, forma.classeBase)) {
        return;  // NoClassDefFoundError pendente
    }
    if (dimensoes > forma.dimensoesTotal) {
        erroArray(*this, "mais dimensões do que o tipo array possui");
    }

    // O último comprimento desempilhado é o da 1ª dimensão (a mais externa).
    std::size_t i = dimensoes;
    while (i > 0) {
        --i;
        comprimentos[i] = frame.popInt();
    }
    // Nenhum array é criado se algum comprimento for negativo.
    for (std::size_t k = 0; k < dimensoes; ++k) {
        if (comprimentos[k] < 0) {
            char mensagem[16];
            std::snprintf(mensagem, sizeof mensagem, "%ld", static_cast<long>(comprimentos[k]));
            vm.lancarExcecao(EXC_TAMANHO_NEGATIVO, mensagem);
            return;
        }
    }

    const u4 ref = criarNivel(vm, forma, 0);
    if (ref == REFERENCIA_NULA) {
        return;  // OutOfMemoryError pendente
    }
    frame.pushReference(ref);
}

// ====================================================================== registro

void registrarArrays(TabelaInstrucoes& t) {
    static const Iaload iaload;
    static const Laload laload;
    static const Faload faload;
    static const Daload daload;
    static const Aaload aaload;
    static const Baload baload;
    static const Caload caload;
    static const Saload saload;
    static const Iastore iastore;
    static const Lastore lastore;
    static const Fastore fastore;
    static const Dastore dastore;
    static const Aastore aastore;
    static const Bastore bastore;
    static const Castore castore;
    static const Sastore sastore;
    static const Newarray newarray;
    static const Anewarray anewarray;
    static const Arraylength arraylength;
    static const Multianewarray multianewarray;

    t.registrar(iaload);
    t.registrar(laload);
    t.registrar(faload);
    t.registrar(daload);
    t.registrar(aaload);
    t.registrar(baload);
    t.registrar(caload);
    t.registrar(saload);
    t.registrar(iastore);
    t.registrar(lastore);
    t.registrar(fastore);
    t.registrar(dastore);
    t.registrar(aastore);
    t.registrar(bastore);
    t.registrar(castore);
    t.registrar(sastore);
    t.registrar(newarray);
    t.registrar(anewarray);
    t.registrar(arraylength);
    t.registrar(multianewarray);
}

} // namespace jvm
