/**
 * @file interpretador.cpp
 * @brief Laço de execução, tratamento de exceções, invocação de métodos, campos e
 *        inicialização de classes.
 */
#include "interpretador.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include "nativos.hpp"
#include "opcodes.hpp"

namespace jvm {

const char* const EXC_ARITMETICA = "java/lang/ArithmeticException";
const char* const EXC_PONTEIRO_NULO = "java/lang/NullPointerException";
const char* const EXC_INDICE_ARRAY = "java/lang/ArrayIndexOutOfBoundsException";
const char* const EXC_TAMANHO_NEGATIVO = "java/lang/NegativeArraySizeException";
const char* const EXC_ARRAY_STORE = "java/lang/ArrayStoreException";
const char* const EXC_CAST = "java/lang/ClassCastException";
const char* const EXC_SEM_MEMORIA = "java/lang/OutOfMemoryError";
const char* const EXC_ESTOURO_PILHA = "java/lang/StackOverflowError";
const char* const EXC_CLASSE_NAO_ACHADA = "java/lang/NoClassDefFoundError";
const char* const EXC_METODO_NAO_ACHADO = "java/lang/NoSuchMethodError";
const char* const EXC_CAMPO_NAO_ACHADO = "java/lang/NoSuchFieldError";
const char* const EXC_METODO_ABSTRATO = "java/lang/AbstractMethodError";
const char* const EXC_INSTANCIACAO = "java/lang/InstantiationError";
const char* const EXC_NATIVO = "java/lang/UnsatisfiedLinkError";

/** @brief ACC_STATIC. */
static const u2 F_STATIC = 0x0008u;
/** @brief ACC_SUPER (classes). */
static const u2 F_SUPER = 0x0020u;
/** @brief ACC_NATIVE. */
static const u2 F_NATIVE = 0x0100u;
/** @brief ACC_INTERFACE. */
static const u2 F_INTERFACE = 0x0200u;
/** @brief ACC_ABSTRACT. */
static const u2 F_ABSTRACT = 0x0400u;
/** @brief Máximo de slots de argumentos de um método (JVMS 4.3.3: 255). */
static const std::size_t MAX_ARGS = 256u;

ConfiguracaoJvm::ConfiguracaoJvm()
    : manterArquivos(false), usarCache(true), rastrear(false), estatisticas(false), profundidadeMaxima(4096u),
      limitePilha(64u * 1024u * 1024u), limiteObjetos(512u * 1024u * 1024u) {}

Interpretador::Interpretador()
    : excecao_(0u), baseNativa_(0u), retornoNativo_(), terminar_(false), codigoSaida_(0), out_(0u), err_(0u),
      instrucoes_(0u) {
    for (std::size_t i = 0; i < TAM_INTERN; ++i) {
        intern_[i].hash = 0u;
        intern_[i].ref = 0u;
    }
    registrarTodasInstrucoes(tabela_);
}

Interpretador::~Interpretador() {
    try {
        memPilha_.fechar(!cfg_.manterArquivos);
        memObjetos_.fechar(!cfg_.manterArquivos);
    } catch (...) {
        // destrutor não propaga exceções
    }
}

FrameStack& Interpretador::pilha() { return pilha_; }
AreaMetodos& Interpretador::metodos() { return metodos_; }
AreaObjetos& Interpretador::objetos() { return objetos_; }

const ConstantPool& Interpretador::constantPool(const Frame& f) {
    return metodos_.classe(f.classId()).arquivo.constantPool;
}

void Interpretador::encerrar(int codigo) {
    terminar_ = true;
    codigoSaida_ = codigo;
}

// ------------------------------------------------------------------------ memória

/**
 * @brief Diz se um arquivo existe (pode ser aberto para leitura).
 * @param[in] caminho caminho.
 * @return true se fopen(..., "rb") funcionou.
 * @details Só biblioteca padrão (portável para o Windows).
 */
static bool existeArquivo(const char* caminho) {
    std::FILE* f = std::fopen(caminho, "rb");
    if (f == nullptr) {
        return false;
    }
    std::fclose(f);
    return true;
}

void Interpretador::abrirMemoria(const ConfiguracaoJvm& cfg) {
    std::string dir = cfg.dirMemoria;
    if (dir.empty()) {
        const char* vars[3] = {"TMPDIR", "TEMP", "TMP"};
        for (int i = 0; i < 3 && dir.empty(); ++i) {
            const char* v = std::getenv(vars[i]);
            if (v != nullptr && v[0] != '\0') {
                dir = v;
            }
        }
#ifndef _WIN32
        if (dir.empty()) {
            dir = "/tmp";
        }
#endif
        if (dir.empty()) {
            dir = ".";
        }
    }
    const char ultimo = dir[dir.size() - 1u];
    if (ultimo != '/' && ultimo != '\\') {
        dir += '/';
    }
    unsigned long id = static_cast<unsigned long>(std::time(nullptr)) ^
                       (static_cast<unsigned long>(std::clock()) * 2654435761ul);
    id &= 0xFFFFFFul;
    char nomePilha[64];
    char nomeObjetos[64];
    std::string cp;
    std::string co;
    for (int tentativa = 0; tentativa < 1000; ++tentativa, ++id) {
        std::snprintf(nomePilha, sizeof(nomePilha), "jvm_frames_%06lx.bin", id & 0xFFFFFFul);
        std::snprintf(nomeObjetos, sizeof(nomeObjetos), "jvm_objetos_%06lx.bin", id & 0xFFFFFFul);
        cp = dir + nomePilha;
        co = dir + nomeObjetos;
        if (!existeArquivo(cp.c_str()) && !existeArquivo(co.c_str())) {
            break;
        }
    }
    memPilha_.abrir(cp.c_str(), cfg.limitePilha, cfg.usarCache, 16u);
    memObjetos_.abrir(co.c_str(), cfg.limiteObjetos, cfg.usarCache, 16u);
}

// ------------------------------------------------------------------------ execução

int Interpretador::executar(const ConfiguracaoJvm& cfg, const std::string& classeInicial,
                            const std::vector<std::string>& argumentos) {
    cfg_ = cfg;
    excecao_ = 0u;
    baseNativa_ = 0u;
    terminar_ = false;
    codigoSaida_ = 0;
    instrucoes_ = 0u;
    for (std::size_t i = 0; i < TAM_INTERN; ++i) {
        intern_[i].hash = 0u;
        intern_[i].ref = 0u;
    }
    int codigo = 0;
    try {
        abrirMemoria(cfg);
        objetos_.iniciar(&memObjetos_);
        metodos_.iniciar(cfg.classpath.c_str(), &objetos_);
        pilha_.iniciar(&memPilha_, &metodos_, cfg.profundidadeMaxima);

        const u2 ps = idClasse("java/io/PrintStream");
        out_ = objetos_.novoObjeto(ps, metodos_.classe(ps).slotsInstancia);
        err_ = objetos_.novoObjeto(ps, metodos_.classe(ps).slotsInstancia);
        objetos_.escreverCampo(out_, 0u, Value::fromInt(1));
        objetos_.escreverCampo(err_, 0u, Value::fromInt(2));

        std::string erro;
        const u2 classe = metodos_.carregar(classeInicial.c_str(), erro);
        if (classe == CLASSE_NENHUMA) {
            std::fprintf(stderr, "jvm: nao foi possivel carregar a classe principal '%s': %s\n",
                         classeInicial.c_str(), erro.c_str());
            codigo = 1;
        } else {
            u2 dona = CLASSE_NENHUMA;
            u2 metodo = 0u;
            if (!metodos_.buscarMetodo(classe, "main", "([Ljava/lang/String;)V", false, dona, metodo) ||
                (metodos_.classe(dona).arquivo.methods[metodo].accessFlags & F_STATIC) == 0u) {
                std::fprintf(stderr,
                             "jvm: o metodo main nao foi encontrado na classe '%s'; defina-o como:\n"
                             "   public static void main(String[] args)\n",
                             classeInicial.c_str());
                codigo = 1;
            } else {
                const u2 idString = idClasse("java/lang/String");
                const u4 arr = objetos_.novoArray(T_REFERENCIA, idString, 0u, static_cast<u4>(argumentos.size()));
                for (std::size_t i = 0; i < argumentos.size(); ++i) {
                    const u4 s = criarString(argumentos[i].c_str(), argumentos[i].size());
                    objetos_.escreverElemento(arr, static_cast<u4>(i), Value::fromReference(s));
                }
                const Value arg = Value::fromReference(arr);
                if (empilharMetodo(dona, metodo, &arg, 1u)) {
                    garantirInicializada(pilha_.current(), dona);
                }
                if (excecao_ == 0u) {
                    executarLaco(0u);
                }
                if (excecao_ != 0u) {
                    imprimirExcecaoNaoTratada(excecao_);
                    codigo = 1;
                } else {
                    codigo = terminar_ ? codigoSaida_ : 0;
                }
            }
        }
    } catch (const ErroExecucao& e) {
        std::fflush(stdout);
        std::fprintf(stderr, "jvm: erro de execucao: %s\n", e.what());
        if (!pilha_.empty()) {
            const Frame& f = pilha_.current();
            std::fprintf(stderr, "jvm:   em %s.%s%s, pc %lu\n", metodos_.classe(f.classId()).nome,
                         metodos_.nomeMetodo(f.classId(), f.methodIndex()),
                         metodos_.descritorMetodo(f.classId(), f.methodIndex()),
                         static_cast<unsigned long>(f.pcInstrucao()));
        }
        codigo = 1;
    } catch (const std::bad_alloc&) {
        std::fflush(stdout);
        std::fprintf(stderr, "jvm: memoria insuficiente\n");
        codigo = 1;
    }
    std::fflush(stdout);
    if (cfg.estatisticas) {
        try {
            memPilha_.sincronizar();
            memObjetos_.sincronizar();
        } catch (const ErroExecucao&) {
            // as estatísticas saem mesmo se a gravação falhar; o erro reaparece em fechar()
        }
        std::fprintf(stderr,
                     "jvm: estatisticas\n"
                     "  instrucoes executadas : %lu\n"
                     "  profundidade maxima   : %lu frames\n"
                     "  pilha de frames       : %s (pico %lu bytes, %lu leituras e %lu escritas no disco)\n"
                     "  area de objetos       : %s (%lu bytes, %lu objetos/arrays, %lu leituras e %lu escritas)\n"
                     "  classes carregadas    : %u\n",
                     instrucoes_, static_cast<unsigned long>(pilha_.maxDepthReached()), memPilha_.caminho(),
                     static_cast<unsigned long>(memPilha_.pico()), memPilha_.leiturasDisco(),
                     memPilha_.escritasDisco(), memObjetos_.caminho(), static_cast<unsigned long>(memObjetos_.usado()),
                     objetos_.quantidadeCriados(), memObjetos_.leiturasDisco(), memObjetos_.escritasDisco(),
                     static_cast<unsigned int>(metodos_.quantidade()));
    }
    try {
        if (cfg.manterArquivos && memPilha_.aberto()) {
            std::fprintf(stderr, "jvm: arquivos de memoria mantidos: %s e %s\n", memPilha_.caminho(),
                         memObjetos_.caminho());
        }
        memPilha_.fechar(!cfg.manterArquivos);
        memObjetos_.fechar(!cfg.manterArquivos);
    } catch (const ErroExecucao& e) {
        std::fprintf(stderr, "jvm: %s\n", e.what());
    }
    return codigo;
}

void Interpretador::rastrear(const Frame& f, const Instrucao& instrucao) {
    std::fprintf(stderr, "[%2lu @%06lx] %s.%s %4lu: %-16s sp=%lu\n", static_cast<unsigned long>(pilha_.size()),
                 static_cast<unsigned long>(f.fileOffset()), metodos_.classe(f.classId()).nome,
                 metodos_.nomeMetodo(f.classId(), f.methodIndex()), static_cast<unsigned long>(f.pcInstrucao()),
                 instrucao.mnemonico(), static_cast<unsigned long>(f.operandSlotsUsed()));
}

void Interpretador::executarLaco(std::size_t base) {
    while (!terminar_ && pilha_.size() > base) {
        Frame& f = pilha_.current();
        f.iniciarInstrucao();
        const u1 op = f.readU1();
        const Instrucao* ins = tabela_.buscar(op);
        if (ins == nullptr) {
            char msg[128];
            std::snprintf(msg, sizeof(msg), "opcode 0x%02X (%s) nao implementado por esta JVM",
                          static_cast<unsigned int>(op), infoOpcode(op).mnemonic);
            throw ErroExecucao(msg);
        }
        if (cfg_.rastrear) {
            rastrear(f, *ins);
        }
        ++instrucoes_;
        ins->executar(*this, f);
        if (excecao_ != 0u && !tratarExcecao(base)) {
            return;
        }
    }
}

bool Interpretador::tratarExcecao(std::size_t base) {
    const u2 classeExc = objetos_.classeDe(excecao_);
    while (pilha_.size() > base) {
        Frame& f = pilha_.current();
        const CodeAttribute* code = metodos_.code(f.classId(), f.methodIndex());
        const std::size_t pc = f.pcInstrucao();
        if (code != nullptr) {
            for (std::size_t i = 0; i < code->exceptionTable.size(); ++i) {
                const ExceptionTableEntry& e = code->exceptionTable[i];
                if (pc < e.startPc || pc >= e.endPc) {
                    continue;
                }
                bool trata = (e.catchType == 0u);
                if (!trata) {
                    const ConstantPool& cp = constantPool(f);
                    const CpInfo* c = cp.entrada(e.catchType, CONSTANT_Class);
                    const std::string* nome = (c != nullptr) ? cp.textoUtf8(c->nameIndex) : nullptr;
                    if (nome != nullptr) {
                        std::string erro;
                        const u2 idCatch = metodos_.carregar(nome->c_str(), erro);
                        trata = idCatch != CLASSE_NENHUMA && metodos_.ehSubclasse(classeExc, idCatch);
                    }
                }
                if (trata) {
                    const u4 ex = excecao_;
                    excecao_ = 0u;
                    f.clearOperands();
                    f.pushReference(ex);
                    f.setPc(e.handlerPc);
                    return true;
                }
            }
        }
        pilha_.pop();
    }
    return false;
}

// ------------------------------------------------------------------------ exceções

u4 Interpretador::criarExcecao(const char* nomeClasse, const char* mensagem) {
    const u2 c = idClasse(nomeClasse);
    const u4 obj = objetos_.novoObjeto(c, metodos_.classe(c).slotsInstancia);
    if (obj == REFERENCIA_NULA) {
        return REFERENCIA_NULA;
    }
    if (mensagem != nullptr && metodos_.classe(c).slotsInstancia > 0u) {
        const u4 s = criarString(mensagem, std::strlen(mensagem));
        objetos_.escreverCampo(obj, 0u, Value::fromReference(s));
    }
    return obj;
}

void Interpretador::lancarExcecao(const char* nomeClasse, const char* mensagem) {
    const u4 ref = criarExcecao(nomeClasse, mensagem);
    if (ref == REFERENCIA_NULA) {
        throw ErroExecucao(std::string("area de objetos cheia ao criar ") + nomeClasse);
    }
    excecao_ = ref;
}

void Interpretador::lancarReferencia(u4 ref) {
    if (ref == REFERENCIA_NULA) {
        lancarExcecao(EXC_PONTEIRO_NULO, nullptr);
        return;
    }
    excecao_ = ref;
}

bool Interpretador::excecaoPendente() const {
    return excecao_ != 0u;
}

bool Interpretador::exigirNaoNulo(u4 ref) {
    if (ref == REFERENCIA_NULA) {
        lancarExcecao(EXC_PONTEIRO_NULO, nullptr);
        return false;
    }
    return true;
}

bool Interpretador::conferirAcessoArray(u4 arrayRef, std::int32_t indice) {
    if (!exigirNaoNulo(arrayRef)) {
        return false;
    }
    const u4 comp = objetos_.comprimento(arrayRef);
    if (indice < 0 || static_cast<u4>(indice) >= comp) {
        char msg[96];
        std::snprintf(msg, sizeof(msg), "Index %ld out of bounds for length %lu", static_cast<long>(indice),
                      static_cast<unsigned long>(comp));
        lancarExcecao(EXC_INDICE_ARRAY, msg);
        return false;
    }
    return true;
}

u4 Interpretador::novoArray(u1 tipoElemento, u2 classeElemento, u1 dimensoesElemento, std::int32_t comprimento) {
    if (comprimento < 0) {
        char msg[32];
        std::snprintf(msg, sizeof(msg), "%ld", static_cast<long>(comprimento));
        lancarExcecao(EXC_TAMANHO_NEGATIVO, msg);
        return REFERENCIA_NULA;
    }
    const u4 ref = objetos_.novoArray(tipoElemento, classeElemento, dimensoesElemento, static_cast<u4>(comprimento));
    if (ref == REFERENCIA_NULA) {
        lancarExcecao(EXC_SEM_MEMORIA, "Java heap space");
    }
    return ref;
}

void Interpretador::imprimirExcecaoNaoTratada(u4 ref) {
    std::fflush(stdout);
    const u2 c = objetos_.classeDe(ref);
    std::fputs("Exception in thread \"main\" ", stderr);
    for (const char* p = metodos_.classe(c).nome; *p != '\0'; ++p) {
        std::fputc(*p == '/' ? '.' : *p, stderr);
    }
    if (metodos_.classe(c).slotsInstancia > 0u && metodos_.ehSubclasse(c, idClasse("java/lang/Throwable"))) {
        const Value msg = objetos_.lerCampo(ref, 0u, 'L');
        if (msg.type() == Value::REFERENCE && msg.asReference() != REFERENCIA_NULA) {
            std::fputs(": ", stderr);
            escreverString(*this, msg.asReference(), stderr);
        }
    }
    std::fputc('\n', stderr);
    std::fflush(stderr);
}

// ------------------------------------------------------------------------ classes

u2 Interpretador::idClasse(const char* nome) {
    std::string erro;
    const u2 c = metodos_.carregar(nome, erro);
    if (c == CLASSE_NENHUMA) {
        throw ErroExecucao(std::string("nao foi possivel carregar ") + nome + ": " + erro);
    }
    return c;
}

u2 Interpretador::carregarClasse(const char* nome) {
    std::string erro;
    const u2 c = metodos_.carregar(nome, erro);
    if (c == CLASSE_NENHUMA) {
        if (cfg_.rastrear) {
            std::fprintf(stderr, "jvm: classe %s: %s\n", nome, erro.c_str());
        }
        lancarExcecao(EXC_CLASSE_NAO_ACHADA, nome);
    }
    return c;
}

const char* Interpretador::nomeClasseCp(const Frame& f, u2 indice) {
    const ConstantPool& cp = constantPool(f);
    const CpInfo* e = cp.entrada(indice, CONSTANT_Class);
    const std::string* nome = (e != nullptr) ? cp.textoUtf8(e->nameIndex) : nullptr;
    if (nome == nullptr) {
        throw ErroExecucao("indice de constant pool nao e CONSTANT_Class valido");
    }
    return nome->c_str();
}

void Interpretador::aplicarConstantValues(u2 classe) {
    const ClasseRuntime& c = metodos_.classe(classe);
    if (c.sintetica || c.estaticos == REFERENCIA_NULA) {
        return;
    }
    const ClassFile& cf = c.arquivo;
    const ConstantPool& cp = cf.constantPool;
    for (std::size_t i = 0; i < cf.fields.size(); ++i) {
        if ((cf.fields[i].accessFlags & F_STATIC) == 0u) {
            continue;
        }
        const AttributeInfo* at = buscarAtributo(cf.fields[i].attributes, ATRIBUTO_CONSTANT_VALUE);
        const std::string* nome = cp.textoUtf8(cf.fields[i].nameIndex);
        const std::string* desc = cp.textoUtf8(cf.fields[i].descriptorIndex);
        if (at == nullptr || at->malformado || nome == nullptr || desc == nullptr) {
            continue;
        }
        CampoResolvido r;
        if (!metodos_.buscarCampo(classe, nome->c_str(), desc->c_str(), r) || r.classeDona != classe) {
            continue;
        }
        const CpInfo* e = cp.entrada(at->constantValueIndex);
        if (e == nullptr) {
            continue;
        }
        Value v;
        switch (e->tag) {
        case CONSTANT_Integer: v = Value::fromInt(e->valorInteger()); break;
        case CONSTANT_Float: v = Value::fromFloat(e->valorFloat()); break;
        case CONSTANT_Long: v = Value::fromLong(e->valorLong()); break;
        case CONSTANT_Double: v = Value::fromDouble(e->valorDouble()); break;
        case CONSTANT_String: {
            const std::string* t = cp.textoUtf8(e->stringIndex);
            if (t == nullptr) {
                continue;
            }
            v = Value::fromReference(internar(t->data(), t->size()));
            break;
        }
        default: continue;
        }
        objetos_.escreverCampo(c.estaticos, r.slot, v);
    }
}

bool Interpretador::garantirInicializada(Frame& f, u2 classe) {
    ClasseRuntime& c = metodos_.classe(classe);
    if (c.estado == CLASSE_ERRONEA) {
        lancarExcecao(EXC_CLASSE_NAO_ACHADA, c.nome);
        return false;
    }
    // A JVM do projeto possui somente uma thread: uma chamada recursiva da
    // própria inicialização pode prosseguir sem reexecutar <clinit>.
    if (c.estado == CLASSE_INICIALIZADA || c.estado == CLASSE_INICIALIZANDO) {
        return true;
    }
    c.estado = CLASSE_INICIALIZANDO;
    aplicarConstantValues(classe);
    if (c.superId != CLASSE_NENHUMA &&
        (c.arquivo.accessFlags & F_INTERFACE) == 0u && !garantirInicializada(f, c.superId)) {
        c.estado = CLASSE_ERRONEA;
        return false;
    }
    u2 dona = CLASSE_NENHUMA;
    u2 m = 0u;
    if (metodos_.buscarMetodo(classe, "<clinit>", "()V", false, dona, m)) {
        Value retorno;
        // Executa apenas os frames da inicialização; o frame solicitante
        // permanece intacto para que seu catch receba eventual exceção.
        if (!chamarMetodo(dona, m, nullptr, 0u, retorno)) {
            c.estado = CLASSE_ERRONEA;
            if (excecao_ != 0u &&
                !metodos_.ehSubclasse(objetos_.classeDe(excecao_), idClasse("java/lang/Error"))) {
                lancarExcecao("java/lang/ExceptionInInitializerError", nullptr);
            }
            return false;
        }
    }
    c.estado = CLASSE_INICIALIZADA;
    return true;
}

// ------------------------------------------------------------------------ constantes e strings

u4 Interpretador::criarString(const char* utf8, std::size_t tamanho) {
    // conta as unidades UTF-16
    u4 unidades = 0u;
    std::size_t pos = 0u;
    u4 cp = 0u;
    while (proximoCodePointUtf8(utf8, tamanho, pos, cp)) {
        unidades += (cp > 0xFFFFu) ? 2u : 1u;
    }
    const u2 idString = idClasse("java/lang/String");
    const u4 arr = objetos_.novoArray(T_CHAR, CLASSE_NENHUMA, 0u, unidades);
    const u4 s = (arr != REFERENCIA_NULA) ? objetos_.novoObjeto(idString, metodos_.classe(idString).slotsInstancia)
                                          : REFERENCIA_NULA;
    if (s == REFERENCIA_NULA) {
        lancarExcecao(EXC_SEM_MEMORIA, "Java heap space");
        return REFERENCIA_NULA;
    }
    pos = 0u;
    u4 i = 0u;
    while (proximoCodePointUtf8(utf8, tamanho, pos, cp)) {
        if (cp > 0xFFFFu) {
            const u4 v = cp - 0x10000u;
            objetos_.escreverChar(arr, i++, static_cast<u2>(0xD800u + (v >> 10)));
            objetos_.escreverChar(arr, i++, static_cast<u2>(0xDC00u + (v & 0x3FFu)));
        } else {
            objetos_.escreverChar(arr, i++, static_cast<u2>(cp));
        }
    }
    objetos_.escreverCampo(s, 0u, Value::fromReference(arr));
    return s;
}

u4 Interpretador::internar(const char* utf8, std::size_t n) {
    u4 h = 2166136261u;
    for (std::size_t i = 0; i < n; ++i) {
        h ^= static_cast<u1>(utf8[i]);
        h *= 16777619u;
    }
    std::size_t pos = h % TAM_INTERN;
    for (std::size_t k = 0; k < TAM_INTERN; ++k, pos = (pos + 1u) % TAM_INTERN) {
        if (intern_[pos].ref == 0u) {
            const u4 s = criarString(utf8, n);
            if (s != REFERENCIA_NULA) {
                intern_[pos].hash = h;
                intern_[pos].ref = s;
            }
            return s;
        }
        if (intern_[pos].hash == h && stringIgualUtf8(*this, intern_[pos].ref, utf8, n)) {
            return intern_[pos].ref;
        }
    }
    // tabela cheia: a string é criada sem internação
    return criarString(utf8, n);
}

void Interpretador::carregarConstante(Frame& f, u2 indice, bool categoria2) {
    const ConstantPool& cp = constantPool(f);
    const CpInfo* e = cp.entrada(indice);
    if (e == nullptr) {
        throw ErroExecucao("ldc com indice de constant pool invalido");
    }
    if (categoria2) {
        if (e->tag == CONSTANT_Long) {
            f.pushLong(e->valorLong());
        } else if (e->tag == CONSTANT_Double) {
            f.pushDouble(e->valorDouble());
        } else {
            throw ErroExecucao("ldc2_w exige CONSTANT_Long ou CONSTANT_Double");
        }
        return;
    }
    switch (e->tag) {
    case CONSTANT_Integer:
        f.pushInt(e->valorInteger());
        break;
    case CONSTANT_Float:
        f.pushFloat(e->valorFloat());
        break;
    case CONSTANT_String: {
        const std::string* t = cp.textoUtf8(e->stringIndex);
        if (t == nullptr) {
            throw ErroExecucao("CONSTANT_String com string_index invalido");
        }
        const u4 s = internar(t->data(), t->size());
        if (s != REFERENCIA_NULA) {
            f.pushReference(s);
        }
        break;
    }
    case CONSTANT_Class:
        throw ErroExecucao("ldc de CONSTANT_Class (literal X.class) nao e suportado: exige java.lang.Class");
    default:
        throw ErroExecucao(std::string("ldc de constante nao suportada: ") + nomeEstruturaTag(e->tag));
    }
}

// ------------------------------------------------------------------------ campos

/**
 * @brief Partes de uma referência a membro (Fieldref, Methodref, InterfaceMethodref).
 */
struct RefMembro {
    const char* classe;     /**< Nome interno da classe citada. */
    const char* nome;       /**< Nome do membro. */
    const char* descritor;  /**< Descritor do membro. */
};

/**
 * @brief Resolve os textos de uma referência a membro.
 * @param[in] cp constant pool.
 * @param[in] indice índice da referência.
 * @param[in] tags tags aceitas (OU de bitTag()).
 * @param[out] r textos resolvidos.
 * @details Usa os Utf8 exatos do pool.
 * @exception ErroExecucao se algum índice for inválido.
 */
static void resolverMembro(const ConstantPool& cp, u2 indice, u4 tags, RefMembro& r) {
    const CpInfo* e = cp.entrada(indice);
    if (e == nullptr || (bitTag(e->tag) & tags) == 0u) {
        throw ErroExecucao("referencia a membro invalida no constant pool");
    }
    const CpInfo* c = cp.entrada(e->classIndex, CONSTANT_Class);
    const CpInfo* nt = cp.entrada(e->nameAndTypeIndex, CONSTANT_NameAndType);
    const std::string* cn = (c != nullptr) ? cp.textoUtf8(c->nameIndex) : nullptr;
    const std::string* n = (nt != nullptr) ? cp.textoUtf8(nt->nameIndex) : nullptr;
    const std::string* d = (nt != nullptr) ? cp.textoUtf8(nt->descriptorIndex) : nullptr;
    if (cn == nullptr || n == nullptr || d == nullptr) {
        throw ErroExecucao("referencia a membro com indices invalidos no constant pool");
    }
    r.classe = cn->c_str();
    r.nome = n->c_str();
    r.descritor = d->c_str();
}

/**
 * @brief Confere se um valor é compatível com o tipo de um descritor de campo.
 * @param[in] v valor.
 * @param[in] tipo primeiro caractere do descritor.
 * @details Z/B/C/S/I exigem INT; J LONG; F FLOAT; D DOUBLE; L/[ REFERENCE.
 * @exception ErroExecucao se o tipo não bater.
 */
static void conferirTipoCampo(const Value& v, char tipo) {
    Value::Type esperado = Value::INT;
    switch (tipo) {
    case 'J': esperado = Value::LONG; break;
    case 'F': esperado = Value::FLOAT; break;
    case 'D': esperado = Value::DOUBLE; break;
    case 'L':
    case '[': esperado = Value::REFERENCE; break;
    default: break;
    }
    if (v.type() != esperado) {
        throw ErroExecucao(std::string("valor do tipo ") + Value::typeName(v.type()) + " gravado em campo do tipo " +
                           Value::typeName(esperado));
    }
}

void Interpretador::acessarCampo(Frame& f, u2 indice, AcessoCampo modo) {
    RefMembro r;
    resolverMembro(constantPool(f), indice, bitTag(CONSTANT_Fieldref), r);
    if (modo == GET_STATIC && std::strcmp(r.classe, "java/lang/System") == 0) {
        if (std::strcmp(r.nome, "out") == 0) {
            f.pushReference(out_);
            return;
        }
        if (std::strcmp(r.nome, "err") == 0) {
            f.pushReference(err_);
            return;
        }
    }
    const u2 c = carregarClasse(r.classe);
    if (c == CLASSE_NENHUMA) {
        return;
    }
    CampoResolvido campo;
    if (!metodos_.buscarCampo(c, r.nome, r.descritor, campo)) {
        lancarExcecao(EXC_CAMPO_NAO_ACHADO, r.nome);
        return;
    }
    const bool acessoEstatico = (modo == GET_STATIC || modo == PUT_STATIC);
    if (acessoEstatico != campo.estatico) {
        throw ErroExecucao(std::string("IncompatibleClassChangeError: campo ") + r.classe + "." + r.nome +
                           (campo.estatico ? " e estatico" : " nao e estatico"));
    }
    if (acessoEstatico) {
        if (!garantirInicializada(f, campo.classeDona)) {
            return;
        }
        const u4 bloco = metodos_.classe(campo.classeDona).estaticos;
        if (bloco == REFERENCIA_NULA) {
            throw ErroExecucao("classe sem bloco de campos estaticos");
        }
        if (modo == GET_STATIC) {
            f.push(objetos_.lerCampo(bloco, campo.slot, campo.tipo));
        } else {
            const Value v = f.pop();
            conferirTipoCampo(v, campo.tipo);
            objetos_.escreverCampo(bloco, campo.slot, v);
        }
        return;
    }
    if (modo == GET_FIELD) {
        const u4 ref = f.popReference();
        if (!exigirNaoNulo(ref)) {
            return;
        }
        f.push(objetos_.lerCampo(ref, campo.slot, campo.tipo));
    } else {
        const Value v = f.pop();
        conferirTipoCampo(v, campo.tipo);
        const u4 ref = f.popReference();
        if (!exigirNaoNulo(ref)) {
            return;
        }
        objetos_.escreverCampo(ref, campo.slot, v);
    }
}

// ------------------------------------------------------------------------ métodos

bool Interpretador::empilharMetodo(u2 classe, u2 metodo, const Value* args, std::size_t n) {
    const CodeAttribute* code = metodos_.code(classe, metodo);
    if (code == nullptr) {
        const u2 flags = metodos_.classe(classe).arquivo.methods[metodo].accessFlags;
        std::string msg = std::string(metodos_.classe(classe).nome) + "." + metodos_.nomeMetodo(classe, metodo) +
                          metodos_.descritorMetodo(classe, metodo);
        lancarExcecao((flags & F_NATIVE) != 0u ? EXC_NATIVO : EXC_METODO_ABSTRATO, msg.c_str());
        return false;
    }
    if (!pilha_.push(classe, metodo, code->maxLocals, code->maxStack)) {
        lancarExcecao(EXC_ESTOURO_PILHA, nullptr);
        return false;
    }
    Frame& nf = pilha_.current();
    std::size_t slot = 0u;
    for (std::size_t i = 0; i < n; ++i) {
        nf.storeLocal(slot, args[i]);
        slot += args[i].slots();
    }
    return true;
}

void Interpretador::invocar(Frame& f, u2 indice, TipoInvocacao tipo) {
    RefMembro r;
    resolverMembro(constantPool(f), indice, bitTag(CONSTANT_Methodref) | bitTag(CONSTANT_InterfaceMethodref), r);
    const std::size_t slotsArgs = slotsArgumentos(r.descritor);
    const bool estatico = (tipo == INVOCA_ESTATICA);
    const std::size_t total = slotsArgs + (estatico ? 0u : 1u);
    if (total > 255u) {
        throw ErroExecucao("metodo com argumentos demais");
    }

    bool achou = false;
    u2 dona = CLASSE_NENHUMA;
    u2 metodo = 0u;
    if (estatico) {
        const u2 c = carregarClasse(r.classe);
        if (c == CLASSE_NENHUMA) {
            return;
        }
        if (!metodos_.classe(c).sintetica) {
            achou = metodos_.buscarMetodo(c, r.nome, r.descritor, true, dona, metodo);
            if (!achou) {
                lancarExcecao(EXC_METODO_NAO_ACHADO, r.nome);
                return;
            }
            if (!garantirInicializada(f, dona)) {
                return;
            }
        }
    } else {
        const u4 receptor = f.referenceBelow(slotsArgs);
        if (!exigirNaoNulo(receptor)) {
            return;
        }
        if (tipo == INVOCA_ESPECIAL) {
            const u2 c = carregarClasse(r.classe);
            if (c == CLASSE_NENHUMA) {
                return;
            }
            u2 inicio = c;
            const ClasseRuntime& atual = metodos_.classe(f.classId());
            if (std::strcmp(r.nome, "<init>") != 0 && c != f.classId() && !atual.sintetica &&
                (atual.arquivo.accessFlags & F_SUPER) != 0u && metodos_.ehSubclasse(f.classId(), c) &&
                (metodos_.classe(c).sintetica || (metodos_.classe(c).arquivo.accessFlags & F_INTERFACE) == 0u)) {
                inicio = atual.superId;  // super.m(): começa na superclasse direta
            }
            achou = metodos_.buscarMetodo(inicio, r.nome, r.descritor, true, dona, metodo);
        } else {
            const u2 rc = objetos_.ehArray(receptor) ? 0u : objetos_.classeDe(receptor);
            achou = metodos_.buscarMetodo(rc, r.nome, r.descritor, true, dona, metodo);
        }
    }

    if (achou) {
        Value pilhaArgs[MAX_ARGS];
        Value args[MAX_ARGS];
        std::size_t n = 0u;
        std::size_t slots = 0u;
        while (slots < total) {
            pilhaArgs[n] = f.pop();
            slots += pilhaArgs[n].slots();
            ++n;
        }
        if (slots != total) {
            throw ErroExecucao("argumentos na pilha nao batem com o descritor do metodo");
        }
        for (std::size_t i = 0; i < n; ++i) {
            args[i] = pilhaArgs[n - 1u - i];
        }
        empilharMetodo(dona, metodo, args, n);
        return;
    }

    // método da API simulada
    if (executarNativo(*this, f, r.classe, r.nome, r.descritor, tipo)) {
        return;
    }
    const u2 c = metodos_.buscar(r.classe);
    if (c != CLASSE_NENHUMA && !metodos_.classe(c).sintetica) {
        lancarExcecao(EXC_METODO_NAO_ACHADO, r.nome);
        return;
    }
    throw ErroExecucao(std::string("metodo da API Java nao simulado por esta JVM: ") + r.classe + "." + r.nome +
                       r.descritor);
}

void Interpretador::retornar(Frame& f, const Value* valor) {
    (void)f;
    pilha_.pop();
    if (baseNativa_ != 0u && pilha_.size() == baseNativa_) {
        retornoNativo_ = (valor != nullptr) ? *valor : Value();
        return;
    }
    if (pilha_.empty()) {
        return;
    }
    if (valor != nullptr) {
        pilha_.current().push(*valor);
    }
}

void Interpretador::criarObjeto(Frame& f, u2 indice) {
    const char* nome = nomeClasseCp(f, indice);
    if (nome[0] == '[') {
        throw ErroExecucao("new com classe de array");
    }
    const u2 c = carregarClasse(nome);
    if (c == CLASSE_NENHUMA) {
        return;
    }
    const ClasseRuntime& cr = metodos_.classe(c);
    if (!cr.sintetica && (cr.arquivo.accessFlags & (F_INTERFACE | F_ABSTRACT)) != 0u) {
        lancarExcecao(EXC_INSTANCIACAO, nome);
        return;
    }
    if (!garantirInicializada(f, c)) {
        return;
    }
    const u4 ref = objetos_.novoObjeto(c, metodos_.classe(c).slotsInstancia);
    if (ref == REFERENCIA_NULA) {
        lancarExcecao(EXC_SEM_MEMORIA, "Java heap space");
        return;
    }
    f.pushReference(ref);
}

bool Interpretador::chamarMetodo(u2 classe, u2 metodo, const Value* args, std::size_t n, Value& retorno) {
    const std::size_t base = pilha_.size();
    const std::size_t baseAntiga = baseNativa_;
    const Value retornoAntigo = retornoNativo_;
    baseNativa_ = base;
    retornoNativo_ = Value();
    bool ok = empilharMetodo(classe, metodo, args, n);
    if (ok) {
        executarLaco(base);
        ok = (excecao_ == 0u && !terminar_);
    }
    retorno = retornoNativo_;
    baseNativa_ = baseAntiga;
    retornoNativo_ = retornoAntigo;
    return ok;
}

} // namespace jvm
