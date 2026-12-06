/**
 * @file area_metodos.cpp
 * @brief Implementação da área de métodos (tabela de classes carregadas).
 */
#include "area_metodos.hpp"

#include <cstring>
#include <utility>

#include "area_objetos.hpp"

namespace jvm {

/** @brief ACC_STATIC (campos e métodos). */
static const u2 ACC_STATIC_ = 0x0008u;
/** @brief ACC_ABSTRACT (métodos). */
static const u2 ACC_ABSTRACT_ = 0x0400u;

ClasseRuntime::ClasseRuntime()
    : estado(CLASSE_LIVRE), sintetica(false), superId(CLASSE_NENHUMA), numInterfaces(0u), arquivo(),
      estaticos(0u), slotsInstancia(0u), slotsEstaticos(0u) {
    nome[0] = '\0';
    for (std::size_t i = 0; i < MAX_INTERFACES; ++i) {
        interfaces[i] = CLASSE_NENHUMA;
    }
}

/** @brief Par (classe da API, superclasse) da tabela de classes sintéticas. */
struct ParSintetico {
    const char* nome;        /**< Nome interno da classe. */
    const char* superclasse; /**< Nome interno da superclasse. */
};

/** @brief Hierarquia conhecida das classes da API simuladas (as demais estendem Object). */
static const ParSintetico TABELA_SINTETICA[] = {
    {"java/lang/Throwable", "java/lang/Object"},
    {"java/lang/Exception", "java/lang/Throwable"},
    {"java/lang/Error", "java/lang/Throwable"},
    {"java/lang/RuntimeException", "java/lang/Exception"},
    {"java/lang/ArithmeticException", "java/lang/RuntimeException"},
    {"java/lang/NullPointerException", "java/lang/RuntimeException"},
    {"java/lang/IndexOutOfBoundsException", "java/lang/RuntimeException"},
    {"java/lang/ArrayIndexOutOfBoundsException", "java/lang/IndexOutOfBoundsException"},
    {"java/lang/StringIndexOutOfBoundsException", "java/lang/IndexOutOfBoundsException"},
    {"java/lang/NegativeArraySizeException", "java/lang/RuntimeException"},
    {"java/lang/ClassCastException", "java/lang/RuntimeException"},
    {"java/lang/ArrayStoreException", "java/lang/RuntimeException"},
    {"java/lang/IllegalArgumentException", "java/lang/RuntimeException"},
    {"java/lang/NumberFormatException", "java/lang/IllegalArgumentException"},
    {"java/lang/IllegalStateException", "java/lang/RuntimeException"},
    {"java/lang/UnsupportedOperationException", "java/lang/RuntimeException"},
    {"java/lang/InterruptedException", "java/lang/Exception"},
    {"java/lang/CloneNotSupportedException", "java/lang/Exception"},
    {"java/io/IOException", "java/lang/Exception"},
    {"java/lang/VirtualMachineError", "java/lang/Error"},
    {"java/lang/StackOverflowError", "java/lang/VirtualMachineError"},
    {"java/lang/OutOfMemoryError", "java/lang/VirtualMachineError"},
    {"java/lang/LinkageError", "java/lang/Error"},
    {"java/lang/NoClassDefFoundError", "java/lang/LinkageError"},
    {"java/lang/ExceptionInInitializerError", "java/lang/LinkageError"},
    {"java/lang/UnsatisfiedLinkError", "java/lang/LinkageError"},
    {"java/lang/IncompatibleClassChangeError", "java/lang/LinkageError"},
    {"java/lang/NoSuchMethodError", "java/lang/IncompatibleClassChangeError"},
    {"java/lang/NoSuchFieldError", "java/lang/IncompatibleClassChangeError"},
    {"java/lang/AbstractMethodError", "java/lang/IncompatibleClassChangeError"},
    {"java/lang/InstantiationError", "java/lang/IncompatibleClassChangeError"},
    {"java/lang/Integer", "java/lang/Number"},
    {"java/lang/Long", "java/lang/Number"},
    {"java/lang/Float", "java/lang/Number"},
    {"java/lang/Double", "java/lang/Number"},
    {"java/lang/Short", "java/lang/Number"},
    {"java/lang/Byte", "java/lang/Number"},
};

const char* AreaMetodos::superclasseSintetica(const char* nome) {
    if (std::strcmp(nome, "java/lang/Object") == 0) {
        return nullptr;
    }
    for (std::size_t i = 0; i < sizeof(TABELA_SINTETICA) / sizeof(TABELA_SINTETICA[0]); ++i) {
        if (std::strcmp(nome, TABELA_SINTETICA[i].nome) == 0) {
            return TABELA_SINTETICA[i].superclasse;
        }
    }
    return "java/lang/Object";
}

u2 AreaMetodos::slotsSinteticos(const char* nome) {
    if (std::strcmp(nome, "java/lang/StringBuilder") == 0 || std::strcmp(nome, "java/lang/StringBuffer") == 0 ||
        std::strcmp(nome, "java/lang/Long") == 0 || std::strcmp(nome, "java/lang/Double") == 0) {
        return 2u;
    }
    if (std::strcmp(nome, "java/lang/String") == 0 || std::strcmp(nome, "java/lang/Throwable") == 0 ||
        std::strcmp(nome, "java/io/PrintStream") == 0 || std::strcmp(nome, "java/lang/Integer") == 0 ||
        std::strcmp(nome, "java/lang/Float") == 0 || std::strcmp(nome, "java/lang/Short") == 0 ||
        std::strcmp(nome, "java/lang/Byte") == 0 || std::strcmp(nome, "java/lang/Character") == 0 ||
        std::strcmp(nome, "java/lang/Boolean") == 0) {
        return 1u;
    }
    return 0u;
}

AreaMetodos::AreaMetodos() : quantidade_(0u), objetos_(nullptr) {
    classpath_[0] = '\0';
}

void AreaMetodos::iniciar(const char* classpath, AreaObjetos* objetos) {
    for (u2 i = 0; i < quantidade_; ++i) {
        classes_[i] = ClasseRuntime();
    }
    quantidade_ = 0u;
    objetos_ = objetos;
    std::size_t n = std::strlen(classpath);
    if (n >= TAM_MAX_CAMINHO) {
        throw ErroExecucao("classpath muito longo");
    }
    std::memcpy(classpath_, classpath, n + 1u);
    std::string erro;
    if (carregar("java/lang/Object", erro) != 0u) {
        throw ErroExecucao("java/lang/Object deveria ter id 0");
    }
}

u2 AreaMetodos::buscar(const char* nome) const {
    for (u2 i = 0; i < quantidade_; ++i) {
        if (classes_[i].estado != CLASSE_LIVRE && std::strcmp(classes_[i].nome, nome) == 0) {
            return i;
        }
    }
    return CLASSE_NENHUMA;
}

u2 AreaMetodos::novaEntrada(const char* nome, std::string& erro) {
    if (quantidade_ >= MAX_CLASSES) {
        erro = "tabela de classes cheia";
        return CLASSE_NENHUMA;
    }
    const std::size_t n = std::strlen(nome);
    if (n == 0u || n >= TAM_MAX_NOME_CLASSE) {
        erro = "nome de classe invalido ou muito longo";
        return CLASSE_NENHUMA;
    }
    const u2 id = quantidade_++;
    classes_[id] = ClasseRuntime();
    std::memcpy(classes_[id].nome, nome, n + 1u);
    classes_[id].estado = CLASSE_CARREGADA;
    return id;
}

/**
 * @brief Nome exato (texto Utf8) de um CONSTANT_Class.
 * @param[in] cp constant pool.
 * @param[in] indice índice do CONSTANT_Class.
 * @return o texto, ou nullptr se o índice for inválido.
 * @details Não escapa caracteres (diferente de ConstantPool::resolverClasse()).
 */
static const std::string* nomeClasseExato(const ConstantPool& cp, u2 indice) {
    const CpInfo* e = cp.entrada(indice, CONSTANT_Class);
    return e == nullptr ? nullptr : cp.textoUtf8(e->nameIndex);
}

u2 AreaMetodos::carregar(const char* nome, std::string& erro) {
    const u2 existente = buscar(nome);
    if (existente != CLASSE_NENHUMA) {
        return existente;
    }
    if (nome[0] == '[') {
        erro = "classe de array nao pode ser carregada como classe comum";
        return CLASSE_NENHUMA;
    }
    if (std::strncmp(nome, "java/", 5) == 0 || std::strncmp(nome, "javax/", 6) == 0) {
        // classe da API: sintética (só Object poderia vir da API, as demais são simuladas)
        const char* sup = superclasseSintetica(nome);
        u2 supId = CLASSE_NENHUMA;
        if (sup != nullptr) {
            supId = carregar(sup, erro);
            if (supId == CLASSE_NENHUMA) {
                return CLASSE_NENHUMA;
            }
        }
        const u2 id = novaEntrada(nome, erro);
        if (id == CLASSE_NENHUMA) {
            return CLASSE_NENHUMA;
        }
        ClasseRuntime& c = classes_[id];
        c.sintetica = true;
        c.superId = supId;
        c.slotsInstancia = static_cast<u2>((supId != CLASSE_NENHUMA ? classes_[supId].slotsInstancia : 0u) +
                                           slotsSinteticos(nome));
        c.estado = CLASSE_INICIALIZADA;
        return id;
    }

    // classe do usuário: <classpath>/<nome>.class
    std::string caminho;
    if (classpath_[0] != '\0') {
        caminho = classpath_;
        const char ultimo = caminho[caminho.size() - 1u];
        if (ultimo != '/' && ultimo != '\\') {
            caminho += '/';
        }
    }
    caminho += nome;
    caminho += ".class";
    ClassFile cf;
    try {
        cf = loadClassFile(caminho);
    } catch (const ErroArquivo& e) {
        erro = e.what();
        return CLASSE_NENHUMA;
    } catch (const ClassFormatError& e) {
        erro = std::string("arquivo '") + caminho + "' invalido: " + e.what();
        return CLASSE_NENHUMA;
    }
    const std::string* proprio = nomeClasseExato(cf.constantPool, cf.thisClass);
    if (proprio == nullptr || *proprio != nome) {
        erro = std::string("o arquivo '") + caminho + "' contem a classe '" +
               (proprio != nullptr ? *proprio : std::string("?")) + "', e nao '" + nome + "'";
        return CLASSE_NENHUMA;
    }
    if (cf.interfaces.size() > MAX_INTERFACES) {
        erro = std::string("a classe '") + nome + "' tem interfaces demais";
        return CLASSE_NENHUMA;
    }
    const u2 id = novaEntrada(nome, erro);
    if (id == CLASSE_NENHUMA) {
        return CLASSE_NENHUMA;
    }
    classes_[id].arquivo = std::move(cf);
    const ClassFile& arq = classes_[id].arquivo;

    // superclasse e interfaces (recursivo)
    if (arq.superClass != 0u) {
        const std::string* sup = nomeClasseExato(arq.constantPool, arq.superClass);
        if (sup == nullptr) {
            erro = std::string("super_class invalida em '") + nome + "'";
            classes_[id].estado = CLASSE_LIVRE;
            return CLASSE_NENHUMA;
        }
        const u2 supId = carregar(sup->c_str(), erro);
        if (supId == CLASSE_NENHUMA) {
            classes_[id].estado = CLASSE_LIVRE;
            return CLASSE_NENHUMA;
        }
        classes_[id].superId = supId;
    }
    for (std::size_t i = 0; i < arq.interfaces.size(); ++i) {
        const std::string* inome = nomeClasseExato(arq.constantPool, arq.interfaces[i]);
        if (inome == nullptr) {
            erro = std::string("interface invalida em '") + nome + "'";
            classes_[id].estado = CLASSE_LIVRE;
            return CLASSE_NENHUMA;
        }
        const u2 iid = carregar(inome->c_str(), erro);
        if (iid == CLASSE_NENHUMA) {
            classes_[id].estado = CLASSE_LIVRE;
            return CLASSE_NENHUMA;
        }
        classes_[id].interfaces[classes_[id].numInterfaces++] = iid;
    }
    if (!preparar(id, erro)) {
        classes_[id].estado = CLASSE_LIVRE;
        return CLASSE_NENHUMA;
    }
    return id;
}

/**
 * @brief Slots ocupados por um campo, pelo descritor.
 * @param[in] descritor descritor do campo.
 * @return 2 para J e D, 1 para os demais.
 * @details Categoria computacional do tipo do campo.
 */
static u2 slotsDoDescritor(const std::string* descritor) {
    if (descritor != nullptr && !descritor->empty() && ((*descritor)[0] == 'J' || (*descritor)[0] == 'D')) {
        return 2u;
    }
    return 1u;
}

bool AreaMetodos::preparar(u2 id, std::string& erro) {
    ClasseRuntime& c = classes_[id];
    u4 inst = (c.superId != CLASSE_NENHUMA) ? classes_[c.superId].slotsInstancia : 0u;
    u4 est = 0u;
    const ClassFile& arq = c.arquivo;
    for (std::size_t i = 0; i < arq.fields.size(); ++i) {
        const u2 s = slotsDoDescritor(arq.constantPool.textoUtf8(arq.fields[i].descriptorIndex));
        if ((arq.fields[i].accessFlags & ACC_STATIC_) != 0u) {
            est += s;
        } else {
            inst += s;
        }
    }
    if (inst > 0xFFFFu || est > 0xFFFFu) {
        erro = std::string("campos demais na classe '") + c.nome + "'";
        return false;
    }
    c.slotsInstancia = static_cast<u2>(inst);
    c.slotsEstaticos = static_cast<u2>(est);
    if (est > 0u) {
        c.estaticos = objetos_->novoObjeto(id, c.slotsEstaticos);
        if (c.estaticos == REFERENCIA_NULA) {
            erro = "area de objetos cheia ao alocar os campos estaticos";
            return false;
        }
    }
    return true;
}

ClasseRuntime& AreaMetodos::classe(u2 id) {
    if (id >= quantidade_ || classes_[id].estado == CLASSE_LIVRE) {
        throw ErroExecucao("id de classe invalido");
    }
    return classes_[id];
}

const ClasseRuntime& AreaMetodos::classe(u2 id) const {
    if (id >= quantidade_ || classes_[id].estado == CLASSE_LIVRE) {
        throw ErroExecucao("id de classe invalido");
    }
    return classes_[id];
}

u2 AreaMetodos::quantidade() const {
    return quantidade_;
}

bool AreaMetodos::ehSubclasse(u2 filha, u2 mae) const {
    if (filha == CLASSE_NENHUMA || mae == CLASSE_NENHUMA || filha >= quantidade_ || mae >= quantidade_) {
        return false;
    }
    if (filha == mae) {
        return true;
    }
    const ClasseRuntime& c = classes_[filha];
    // A API simulada não possui ClassFile com a lista de interfaces. Registra aqui
    // as relações das classes sintéticas usadas pela biblioteca simulada (Java 8).
    if (c.sintetica) {
        const char* nome = c.nome;
        const char* alvo = classes_[mae].nome;
        const bool string = std::strcmp(nome, "java/lang/String") == 0;
        const bool builder = std::strcmp(nome, "java/lang/StringBuilder") == 0 ||
                             std::strcmp(nome, "java/lang/StringBuffer") == 0;
        const bool box = std::strcmp(nome, "java/lang/Integer") == 0 ||
                         std::strcmp(nome, "java/lang/Long") == 0 ||
                         std::strcmp(nome, "java/lang/Float") == 0 ||
                         std::strcmp(nome, "java/lang/Double") == 0 ||
                         std::strcmp(nome, "java/lang/Short") == 0 ||
                         std::strcmp(nome, "java/lang/Byte") == 0 ||
                         std::strcmp(nome, "java/lang/Boolean") == 0 ||
                         std::strcmp(nome, "java/lang/Character") == 0;
        if ((string || builder) && std::strcmp(alvo, "java/lang/CharSequence") == 0) return true;
        if (builder && std::strcmp(alvo, "java/lang/Appendable") == 0) return true;
        if ((string || box) && std::strcmp(alvo, "java/lang/Comparable") == 0) return true;
        if ((string || builder || box || std::strcmp(nome, "java/lang/Number") == 0 ||
             std::strcmp(nome, "java/lang/Throwable") == 0) &&
            std::strcmp(alvo, "java/io/Serializable") == 0) return true;
    }
    for (u2 i = 0; i < c.numInterfaces; ++i) {
        if (ehSubclasse(c.interfaces[i], mae)) {
            return true;
        }
    }
    return ehSubclasse(c.superId, mae);
}

/**
 * @brief Procura um método declarado numa única classe.
 * @param[in] c classe.
 * @param[in] nome nome.
 * @param[in] descritor descritor.
 * @param[out] indice índice achado.
 * @return true se achou.
 * @details Compara os textos Utf8 exatos.
 */
static bool metodoDeclarado(const ClasseRuntime& c, const char* nome, const char* descritor, u2& indice) {
    if (c.sintetica) {
        return false;
    }
    const ClassFile& cf = c.arquivo;
    for (std::size_t i = 0; i < cf.methods.size(); ++i) {
        const std::string* n = cf.constantPool.textoUtf8(cf.methods[i].nameIndex);
        const std::string* d = cf.constantPool.textoUtf8(cf.methods[i].descriptorIndex);
        if (n != nullptr && d != nullptr && *n == nome && *d == descritor) {
            indice = static_cast<u2>(i);
            return true;
        }
    }
    return false;
}

bool AreaMetodos::buscarMetodo(u2 classe, const char* nome, const char* descritor, bool herdados, u2& dona,
                               u2& indice) const {
    for (u2 c = classe; c != CLASSE_NENHUMA && c < quantidade_; c = classes_[c].superId) {
        if (metodoDeclarado(classes_[c], nome, descritor, indice)) {
            dona = c;
            return true;
        }
        if (!herdados) {
            return false;
        }
    }
    // métodos default (não abstratos) das superinterfaces (Java 8)
    for (u2 c = classe; c != CLASSE_NENHUMA && c < quantidade_; c = classes_[c].superId) {
        const ClasseRuntime& cr = classes_[c];
        for (u2 i = 0; i < cr.numInterfaces; ++i) {
            u2 d = CLASSE_NENHUMA;
            u2 m = 0u;
            if (buscarMetodo(cr.interfaces[i], nome, descritor, true, d, m) &&
                (classes_[d].arquivo.methods[m].accessFlags & ACC_ABSTRACT_) == 0u) {
                dona = d;
                indice = m;
                return true;
            }
        }
    }
    return false;
}

bool AreaMetodos::buscarCampo(u2 classe, const char* nome, const char* descritor, CampoResolvido& r) const {
    for (u2 c = classe; c != CLASSE_NENHUMA && c < quantidade_; c = classes_[c].superId) {
        const ClasseRuntime& cr = classes_[c];
        if (!cr.sintetica) {
            const ClassFile& cf = cr.arquivo;
            u4 inst = (cr.superId != CLASSE_NENHUMA) ? classes_[cr.superId].slotsInstancia : 0u;
            u4 est = 0u;
            for (std::size_t i = 0; i < cf.fields.size(); ++i) {
                const std::string* n = cf.constantPool.textoUtf8(cf.fields[i].nameIndex);
                const std::string* d = cf.constantPool.textoUtf8(cf.fields[i].descriptorIndex);
                const bool estatico = (cf.fields[i].accessFlags & ACC_STATIC_) != 0u;
                if (n != nullptr && d != nullptr && *n == nome && *d == descritor) {
                    r.classeDona = c;
                    r.indiceCampo = static_cast<u2>(i);
                    r.estatico = estatico;
                    r.slot = static_cast<u2>(estatico ? est : inst);
                    r.tipo = (*d)[0];
                    return true;
                }
                const u2 s = slotsDoDescritor(d);
                if (estatico) {
                    est += s;
                } else {
                    inst += s;
                }
            }
        }
        for (u2 i = 0; i < cr.numInterfaces; ++i) {
            if (buscarCampo(cr.interfaces[i], nome, descritor, r)) {
                return true;
            }
        }
    }
    return false;
}

const CodeAttribute* AreaMetodos::code(u2 classe, u2 metodo) const {
    if (classe >= quantidade_ || classes_[classe].sintetica) {
        return nullptr;
    }
    const ClassFile& cf = classes_[classe].arquivo;
    if (metodo >= cf.methods.size()) {
        return nullptr;
    }
    return obterCode(cf.methods[metodo]);
}

bool AreaMetodos::obterCodigo(u2 classe, u2 metodo, const u1*& codigo, u4& tamanho) const {
    const CodeAttribute* c = code(classe, metodo);
    if (c == nullptr || c->code.empty()) {
        return false;
    }
    codigo = &c->code[0];
    tamanho = static_cast<u4>(c->code.size());
    return true;
}

const char* AreaMetodos::nomeMetodo(u2 classe, u2 metodo) const {
    if (classe >= quantidade_ || classes_[classe].sintetica) {
        return "?";
    }
    const ClassFile& cf = classes_[classe].arquivo;
    if (metodo >= cf.methods.size()) {
        return "?";
    }
    const std::string* n = cf.constantPool.textoUtf8(cf.methods[metodo].nameIndex);
    return n != nullptr ? n->c_str() : "?";
}

const char* AreaMetodos::descritorMetodo(u2 classe, u2 metodo) const {
    if (classe >= quantidade_ || classes_[classe].sintetica) {
        return "?";
    }
    const ClassFile& cf = classes_[classe].arquivo;
    if (metodo >= cf.methods.size()) {
        return "?";
    }
    const std::string* d = cf.constantPool.textoUtf8(cf.methods[metodo].descriptorIndex);
    return d != nullptr ? d->c_str() : "?";
}

std::size_t slotsArgumentos(const char* descritor) {
    if (descritor == nullptr || descritor[0] != '(') {
        throw ErroExecucao("descritor de metodo invalido");
    }
    std::size_t slots = 0u;
    const char* p = descritor + 1;
    while (*p != ')') {
        if (*p == '\0') {
            throw ErroExecucao("descritor de metodo sem ')'");
        }
        if (*p == 'J' || *p == 'D') {
            slots += 2u;
            ++p;
            continue;
        }
        while (*p == '[') {
            ++p;
        }
        if (*p == 'L') {
            while (*p != ';') {
                if (*p == '\0') {
                    throw ErroExecucao("descritor de metodo com classe sem ';'");
                }
                ++p;
            }
        } else if (std::strchr("ZBCSIFJD", *p) == nullptr || *p == '\0') {
            throw ErroExecucao("tipo invalido em descritor de metodo");
        }
        ++p;
        ++slots;
    }
    return slots;
}

char tipoRetorno(const char* descritor) {
    const char* p = (descritor != nullptr) ? std::strchr(descritor, ')') : nullptr;
    if (p == nullptr || p[1] == '\0') {
        throw ErroExecucao("descritor de metodo sem tipo de retorno");
    }
    return p[1];
}

} // namespace jvm
