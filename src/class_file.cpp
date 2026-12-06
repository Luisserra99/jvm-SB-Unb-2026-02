/**
 * @file class_file.cpp
 * @brief Implementação do parser de ClassFile e da carga de arquivos.
 */
#include "class_file.hpp"

#include <fstream>
#include <utility>

#include "formatacao.hpp"
#include "leitor_bytes.hpp"

namespace jvm {

MemberInfo::MemberInfo() : accessFlags(0), nameIndex(0), descriptorIndex(0), offset(0) {}

ClassFile::ClassFile()
    : magic(0),
      minorVersion(0),
      majorVersion(0),
      accessFlags(0),
      thisClass(0),
      superClass(0),
      tamanhoArquivo(0),
      bytesExtras(0) {}

std::string ClassFile::nomeClasse() const {
    return constantPool.resolverClasse(thisClass);
}

// API do modelo reservada ao interpretador (fase 2); o exibidor ainda nao a usa.
// cppcheck-suppress unusedFunction
std::string ClassFile::nomeSuperclasse() const {
    if (superClass == 0) {
        return std::string();
    }
    return constantPool.resolverClasse(superClass);
}

/**
 * @brief Procura um membro (campo ou método) pelo nome e descritor exatos.
 * @param[in] cp constant pool da classe.
 * @param[in] membros lista de fields ou de methods.
 * @param[in] nome nome procurado.
 * @param[in] descritor descritor procurado.
 * @return ponteiro para o membro, ou nullptr.
 * @details Compara os textos Utf8 (sem escapes) de name_index e descriptor_index.
 */
static const MemberInfo* buscarMembro(const ConstantPool& cp, const std::vector<MemberInfo>& membros,
                                      const std::string& nome, const std::string& descritor) {
    for (std::size_t i = 0; i < membros.size(); ++i) {
        const std::string* n = cp.textoUtf8(membros[i].nameIndex);
        const std::string* d = cp.textoUtf8(membros[i].descriptorIndex);
        if (n != nullptr && d != nullptr && *n == nome && *d == descritor) {
            return &membros[i];
        }
    }
    return nullptr;
}

// API do modelo reservada ao interpretador (fase 2); o exibidor ainda nao a usa.
// cppcheck-suppress unusedFunction
const MethodInfo* ClassFile::buscarMetodo(const std::string& nome,
                                          const std::string& descritor) const {
    return buscarMembro(constantPool, methods, nome, descritor);
}

// API do modelo reservada ao interpretador (fase 2); o exibidor ainda nao a usa.
// cppcheck-suppress unusedFunction
const FieldInfo* ClassFile::buscarCampo(const std::string& nome,
                                        const std::string& descritor) const {
    return buscarMembro(constantPool, fields, nome, descritor);
}

// API do modelo reservada ao interpretador (fase 2); o exibidor ainda nao a usa.
// cppcheck-suppress unusedFunction
const CodeAttribute* obterCode(const MethodInfo& metodo) {
    const AttributeInfo* a = buscarAtributo(metodo.attributes, ATRIBUTO_CODE);
    return (a != nullptr) ? a->code.get() : nullptr;
}

/**
 * @brief Lê uma lista de field_info ou method_info.
 * @param[in,out] leitor leitor posicionado em fields_count/methods_count.
 * @param[in] cp constant pool já lido.
 * @param[in] contexto CONTEXTO_CAMPO ou CONTEXTO_METODO (decide se Code é decodificado).
 * @param[in] nomeContagem "fields_count" ou "methods_count" (para mensagens).
 * @param[out] membros recebe os membros lidos.
 * @details Lê a contagem, valida que cabem pelo menos 8 bytes por membro e,
 * para cada um, lê access_flags, name_index, descriptor_index e os atributos.
 * @exception ClassFormatError se a lista estiver truncada.
 */
static void lerMembros(LeitorBytes& leitor, const ConstantPool& cp, ContextoAtributo contexto,
                       const char* nomeContagem, std::vector<MemberInfo>& membros) {
    const u2 n = leitor.lerU2(nomeContagem);
    leitor.exigirContagem(n, 8, nomeContagem);
    membros.clear();
    membros.reserve(n);
    for (u4 i = 0; i < n; ++i) {
        MemberInfo m;
        m.offset = leitor.offsetAbsoluto();
        m.accessFlags = leitor.lerU2("access_flags");
        m.nameIndex = leitor.lerU2("name_index");
        m.descriptorIndex = leitor.lerU2("descriptor_index");
        lerAtributos(leitor, cp, contexto, m.attributes);
        membros.push_back(std::move(m));
    }
}

ClassFile parseClassFile(const u1* dados, std::size_t tamanho) {
    LeitorBytes leitor(dados, tamanho, 0);
    ClassFile cf;
    cf.tamanhoArquivo = tamanho;

    cf.magic = leitor.lerU4("magic");
    if (cf.magic != MAGIC_CLASSFILE) {
        throw ClassFormatError("magic invalido: " + hex(cf.magic, 8) +
                                   " (esperado 0xCAFEBABE); o arquivo nao e um .class",
                               0);
    }
    cf.minorVersion = leitor.lerU2("minor_version");
    cf.majorVersion = leitor.lerU2("major_version");
    if (!versaoNoEscopo(cf.majorVersion)) {
        cf.avisos.push_back("major_version " + texto(cf.majorVersion) + " (" +
                            nomeVersaoJava(cf.majorVersion) +
                            ") fora do escopo Java 2-8 (major 46 a 52); exibindo mesmo assim");
    }

    cf.constantPool.ler(leitor);

    cf.accessFlags = leitor.lerU2("access_flags");
    cf.thisClass = leitor.lerU2("this_class");
    cf.superClass = leitor.lerU2("super_class");

    const u2 nInterfaces = leitor.lerU2("interfaces_count");
    leitor.exigirContagem(nInterfaces, 2, "interfaces_count");
    cf.interfaces.reserve(nInterfaces);
    for (u4 i = 0; i < nInterfaces; ++i) {
        cf.interfaces.push_back(leitor.lerU2("interfaces"));
    }

    lerMembros(leitor, cf.constantPool, CONTEXTO_CAMPO, "fields_count", cf.fields);
    lerMembros(leitor, cf.constantPool, CONTEXTO_METODO, "methods_count", cf.methods);
    lerAtributos(leitor, cf.constantPool, CONTEXTO_CLASSE, cf.attributes);

    cf.bytesExtras = leitor.restante();
    if (cf.bytesExtras != 0) {
        cf.avisos.push_back(texto(cf.bytesExtras) + " byte(s) sobrando depois do ultimo atributo " +
                            "(a partir do offset " + hex(static_cast<u4>(leitor.offsetAbsoluto()), 8) +
                            ")");
    }
    return cf;
}

void lerArquivoBinario(const std::string& caminho, std::vector<u1>& dados) {
    std::ifstream arquivo(caminho.c_str(), std::ios::in | std::ios::binary);
    if (!arquivo) {
        throw ErroArquivo("nao foi possivel abrir o arquivo '" + caminho + "'");
    }
    dados.clear();
    std::vector<char> bloco(65536);
    for (;;) {
        arquivo.read(&bloco[0], static_cast<std::streamsize>(bloco.size()));
        const std::streamsize lidos = arquivo.gcount();
        if (lidos > 0) {
            const std::size_t n = static_cast<std::size_t>(lidos);
            if (dados.size() + n > TAMANHO_MAXIMO_ARQUIVO) {
                throw ErroArquivo("arquivo '" + caminho + "' maior que o limite de " +
                                  texto(TAMANHO_MAXIMO_ARQUIVO) + " bytes");
            }
            dados.insert(dados.end(), bloco.begin(), bloco.begin() + static_cast<std::ptrdiff_t>(n));
        }
        if (!arquivo) {
            break;
        }
    }
    if (arquivo.bad()) {
        throw ErroArquivo("erro de leitura no arquivo '" + caminho + "'");
    }
}

ClassFile loadClassFile(const std::string& caminho) {
    std::vector<u1> dados;
    lerArquivoBinario(caminho, dados);
    ClassFile cf = parseClassFile(dados.empty() ? nullptr : &dados[0], dados.size());
    cf.origem = caminho;
    return cf;
}

} // namespace jvm
