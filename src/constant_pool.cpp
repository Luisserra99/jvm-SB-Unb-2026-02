/**
 * @file constant_pool.cpp
 * @brief Implementação da leitura e da resolução do constant pool.
 */
#include "constant_pool.hpp"

#include "formatacao.hpp"
#include "numeros_java.hpp"
#include "utf8_modificado.hpp"

namespace jvm {

CpInfo::CpInfo()
    : tag(TAG_INVALIDA),
      continuacao(false),
      offset(0),
      nameIndex(0),
      classIndex(0),
      nameAndTypeIndex(0),
      stringIndex(0),
      descriptorIndex(0),
      bootstrapMethodAttrIndex(0),
      referenceKind(0),
      referenceIndex(0),
      bytes(0),
      highBytes(0),
      lowBytes(0),
      utf8Valido(true) {}

std::int32_t CpInfo::valorInteger() const {
    return inteiroDeBits(bytes);
}

float CpInfo::valorFloat() const {
    return floatDeBits(bytes);
}

std::int64_t CpInfo::valorLong() const {
    return longDeBits(highBytes, lowBytes);
}

double CpInfo::valorDouble() const {
    return doubleDeBits(highBytes, lowBytes);
}

std::string nomeCurtoTag(u1 tag) {
    switch (tag) {
    case CONSTANT_Utf8: return "Utf8";
    case CONSTANT_Integer: return "Integer";
    case CONSTANT_Float: return "Float";
    case CONSTANT_Long: return "Long";
    case CONSTANT_Double: return "Double";
    case CONSTANT_Class: return "Class";
    case CONSTANT_String: return "String";
    case CONSTANT_Fieldref: return "Fieldref";
    case CONSTANT_Methodref: return "Methodref";
    case CONSTANT_InterfaceMethodref: return "InterfaceMethodref";
    case CONSTANT_NameAndType: return "NameAndType";
    case CONSTANT_MethodHandle: return "MethodHandle";
    case CONSTANT_MethodType: return "MethodType";
    case CONSTANT_InvokeDynamic: return "InvokeDynamic";
    default: break;
    }
    return "tag " + texto(tag);
}

std::string nomeEstruturaTag(u1 tag) {
    switch (tag) {
    case CONSTANT_Utf8:
    case CONSTANT_Integer:
    case CONSTANT_Float:
    case CONSTANT_Long:
    case CONSTANT_Double:
    case CONSTANT_Class:
    case CONSTANT_String:
    case CONSTANT_Fieldref:
    case CONSTANT_Methodref:
    case CONSTANT_InterfaceMethodref:
    case CONSTANT_NameAndType:
    case CONSTANT_MethodHandle:
    case CONSTANT_MethodType:
    case CONSTANT_InvokeDynamic:
        return "CONSTANT_" + nomeCurtoTag(tag) + "_info";
    default: break;
    }
    return "CONSTANT_<tag " + texto(tag) + " desconhecida>";
}

std::string nomeReferenceKind(u1 tipo) {
    static const char* const NOMES[] = {
        nullptr,           "REF_getField",      "REF_getStatic",
        "REF_putField",    "REF_putStatic",     "REF_invokeVirtual",
        "REF_invokeStatic", "REF_invokeSpecial", "REF_newInvokeSpecial",
        "REF_invokeInterface"};
    if (tipo >= 1 && tipo <= 9) {
        return NOMES[tipo];
    }
    return "REF_<invalido " + texto(tipo) + ">";
}

ConstantPool::ConstantPool() {}

void ConstantPool::lerEntrada(LeitorBytes& leitor, CpInfo& e) {
    switch (e.tag) {
    case CONSTANT_Utf8: {
        const u2 tamanho = leitor.lerU2("CONSTANT_Utf8_info.length");
        leitor.lerBytes(tamanho, e.utf8Bytes, "CONSTANT_Utf8_info.bytes");
        const u1* inicio = e.utf8Bytes.empty() ? nullptr : &e.utf8Bytes[0];
        e.utf8Valido = utf8ModificadoParaUtf8(inicio, e.utf8Bytes.size(), e.utf8Texto);
        break;
    }
    case CONSTANT_Integer:
        e.bytes = leitor.lerU4("CONSTANT_Integer_info.bytes");
        break;
    case CONSTANT_Float:
        e.bytes = leitor.lerU4("CONSTANT_Float_info.bytes");
        break;
    case CONSTANT_Long:
    case CONSTANT_Double:
        e.highBytes = leitor.lerU4("high_bytes");
        e.lowBytes = leitor.lerU4("low_bytes");
        break;
    case CONSTANT_Class:
        e.nameIndex = leitor.lerU2("CONSTANT_Class_info.name_index");
        break;
    case CONSTANT_String:
        e.stringIndex = leitor.lerU2("CONSTANT_String_info.string_index");
        break;
    case CONSTANT_Fieldref:
    case CONSTANT_Methodref:
    case CONSTANT_InterfaceMethodref:
        e.classIndex = leitor.lerU2("class_index");
        e.nameAndTypeIndex = leitor.lerU2("name_and_type_index");
        break;
    case CONSTANT_NameAndType:
        e.nameIndex = leitor.lerU2("CONSTANT_NameAndType_info.name_index");
        e.descriptorIndex = leitor.lerU2("CONSTANT_NameAndType_info.descriptor_index");
        break;
    case CONSTANT_MethodHandle:
        e.referenceKind = leitor.lerU1("CONSTANT_MethodHandle_info.reference_kind");
        e.referenceIndex = leitor.lerU2("CONSTANT_MethodHandle_info.reference_index");
        break;
    case CONSTANT_MethodType:
        e.descriptorIndex = leitor.lerU2("CONSTANT_MethodType_info.descriptor_index");
        break;
    case CONSTANT_InvokeDynamic:
        e.bootstrapMethodAttrIndex =
            leitor.lerU2("CONSTANT_InvokeDynamic_info.bootstrap_method_attr_index");
        e.nameAndTypeIndex = leitor.lerU2("CONSTANT_InvokeDynamic_info.name_and_type_index");
        break;
    default:
        throw ClassFormatError("tag desconhecida " + texto(e.tag) +
                                   " (tags validas: 1, 3-12, 15, 16, 18)",
                               e.offset);
    }
}

void ConstantPool::ler(LeitorBytes& leitor) {
    entradas_.clear();
    const std::size_t offsetContagem = leitor.offsetAbsoluto();
    const u2 contagem = leitor.lerU2("constant_pool_count");
    if (contagem == 0) {
        throw ClassFormatError("constant_pool_count = 0 (deve ser pelo menos 1)", offsetContagem);
    }
    // A menor entrada (Class, String, Utf8 vazio...) tem 3 bytes: valida antes de alocar.
    leitor.exigirContagem(static_cast<std::size_t>(contagem) - 1u, 3, "constant_pool_count - 1");
    entradas_.resize(contagem);
    for (u4 i = 1; i < contagem; ++i) {
        CpInfo& e = entradas_[i];
        e.offset = leitor.offsetAbsoluto();
        try {
            e.tag = leitor.lerU1("cp_info.tag");
            lerEntrada(leitor, e);
        } catch (const ClassFormatError& erro) {
            throw ClassFormatError("constant_pool[#" + texto(i) + "]: " + erro.descricao(),
                                   erro.offset());
        }
        if (e.tag == CONSTANT_Long || e.tag == CONSTANT_Double) {
            if (i + 1u >= contagem) {
                throw ClassFormatError("constant_pool[#" + texto(i) + "]: " +
                                           nomeEstruturaTag(e.tag) +
                                           " no ultimo indice (falta o slot seguinte)",
                                       e.offset);
            }
            entradas_[i + 1u].continuacao = true;
            entradas_[i + 1u].offset = e.offset;
            ++i;
        }
    }
}

u2 ConstantPool::count() const {
    return static_cast<u2>(entradas_.size());
}

const CpInfo* ConstantPool::slot(u2 indice) const {
    if (indice >= entradas_.size()) {
        return nullptr;
    }
    return &entradas_[indice];
}

const CpInfo* ConstantPool::entrada(u2 indice) const {
    if (indice == 0 || indice >= entradas_.size()) {
        return nullptr;
    }
    const CpInfo& e = entradas_[indice];
    if (e.continuacao || e.tag == TAG_INVALIDA) {
        return nullptr;
    }
    return &e;
}

const CpInfo* ConstantPool::entrada(u2 indice, u1 tag) const {
    const CpInfo* e = entrada(indice);
    if (e == nullptr || e->tag != tag) {
        return nullptr;
    }
    return e;
}

const std::string* ConstantPool::textoUtf8(u2 indice) const {
    const CpInfo* e = entrada(indice, CONSTANT_Utf8);
    return e != nullptr ? &e->utf8Texto : nullptr;
}

std::string ConstantPool::motivoIndiceInvalido(u2 indice) const {
    if (indice == 0 || indice >= entradas_.size()) {
        return "indice invalido #" + texto(indice);
    }
    if (entradas_[indice].continuacao) {
        return "indice invalido #" + texto(indice) + " (slot de continuacao de long/double)";
    }
    if (entradas_[indice].tag == TAG_INVALIDA) {
        return "indice invalido #" + texto(indice);
    }
    return std::string();
}

std::string ConstantPool::marcadorTipoErrado(u2 indice, const char* esperado) const {
    const CpInfo* e = entrada(indice);
    if (e == nullptr) {
        return "<" + motivoIndiceInvalido(indice) + ">";
    }
    return "<#" + texto(indice) + " e " + nomeCurtoTag(e->tag) + ", esperado " + esperado + ">";
}

std::string ConstantPool::resolverUtf8(u2 indice) const {
    const CpInfo* e = entrada(indice, CONSTANT_Utf8);
    if (e == nullptr) {
        return marcadorTipoErrado(indice, "Utf8");
    }
    return escaparTexto(e->utf8Texto, false);
}

std::string ConstantPool::resolverClasse(u2 indice) const {
    const CpInfo* e = entrada(indice, CONSTANT_Class);
    if (e == nullptr) {
        return marcadorTipoErrado(indice, "Class");
    }
    return resolverUtf8(e->nameIndex);
}

std::string ConstantPool::resolverNomeETipo(u2 indice) const {
    const CpInfo* e = entrada(indice, CONSTANT_NameAndType);
    if (e == nullptr) {
        return marcadorTipoErrado(indice, "NameAndType");
    }
    return resolverUtf8(e->nameIndex) + " : " + resolverUtf8(e->descriptorIndex);
}

std::string ConstantPool::resolverMembro(u2 indice) const {
    const CpInfo* e = entrada(indice);
    if (e == nullptr || (e->tag != CONSTANT_Fieldref && e->tag != CONSTANT_Methodref &&
                         e->tag != CONSTANT_InterfaceMethodref)) {
        return marcadorTipoErrado(indice, "Fieldref/Methodref/InterfaceMethodref");
    }
    const std::string classe = resolverClasse(e->classIndex);
    const CpInfo* nt = entrada(e->nameAndTypeIndex, CONSTANT_NameAndType);
    if (nt == nullptr) {
        return classe + "." + marcadorTipoErrado(e->nameAndTypeIndex, "NameAndType");
    }
    return classe + "." + resolverUtf8(nt->nameIndex) + " : " + resolverUtf8(nt->descriptorIndex);
}

std::string ConstantPool::resolver(u2 indice) const {
    const CpInfo* e = entrada(indice);
    if (e == nullptr) {
        return "<" + motivoIndiceInvalido(indice) + ">";
    }
    switch (e->tag) {
    case CONSTANT_Utf8: return resolverUtf8(indice);
    case CONSTANT_Integer: return textoComSinal(e->valorInteger());
    case CONSTANT_Float: return formatarFloatJava(e->valorFloat());
    case CONSTANT_Long: return formatarLong(e->valorLong());
    case CONSTANT_Double: return formatarDoubleJava(e->valorDouble());
    case CONSTANT_Class: return resolverClasse(indice);
    case CONSTANT_String: return resolverUtf8(e->stringIndex);
    case CONSTANT_Fieldref:
    case CONSTANT_Methodref:
    case CONSTANT_InterfaceMethodref: return resolverMembro(indice);
    case CONSTANT_NameAndType: return resolverNomeETipo(indice);
    case CONSTANT_MethodHandle:
        return nomeReferenceKind(e->referenceKind) + " " + resolverMembro(e->referenceIndex);
    case CONSTANT_MethodType: return resolverUtf8(e->descriptorIndex);
    case CONSTANT_InvokeDynamic:
        return "bootstrap[" + texto(e->bootstrapMethodAttrIndex) + "] " +
               resolverNomeETipo(e->nameAndTypeIndex);
    default: break;
    }
    return "<tag desconhecida " + texto(e->tag) + ">";
}

std::string ConstantPool::referencia(u2 indice) const {
    const std::string prefixo = "#" + texto(indice) + " ";
    if (indice == 0 || indice >= entradas_.size() || entradas_[indice].tag == TAG_INVALIDA) {
        if (indice < entradas_.size() && entradas_[indice].continuacao) {
            return prefixo + "<indice invalido: slot de continuacao de long/double>";
        }
        return prefixo + "<indice invalido>";
    }
    return prefixo + "<" + resolver(indice) + ">";
}

std::string ConstantPool::referencia(u2 indice, u4 tagsAceitas) const {
    std::string r = referencia(indice);
    const CpInfo* e = entrada(indice);
    if (e != nullptr && (tagsAceitas & bitTag(e->tag)) == 0) {
        r += " [tipo inesperado: " + nomeEstruturaTag(e->tag) + "]";
    }
    return r;
}

} // namespace jvm
