/**
 * @file formatacao.cpp
 * @brief Implementação das funções de formatação (flags, versões, escapes, descritores).
 */
#include "formatacao.hpp"

#include <cstdio>

namespace jvm {

/**
 * @brief Associação entre um bit de access_flags e o seu nome.
 */
struct NomeFlag {
    u2 bit;            /**< Máscara do bit (por exemplo 0x0001). */
    const char* nome;  /**< Nome em minúsculas, como no código Java ("public"). */
};

/** @brief Flags válidas em ClassFile.access_flags (JVMS tabela 4.1-B). */
static const NomeFlag TABELA_FLAGS_CLASSE[] = {
    {0x0001, "public"},    {0x0010, "final"},      {0x0020, "super"},
    {0x0200, "interface"}, {0x0400, "abstract"},   {0x1000, "synthetic"},
    {0x2000, "annotation"}, {0x4000, "enum"},      {0, nullptr}};

/** @brief Flags válidas em field_info.access_flags (JVMS tabela 4.5-A). */
static const NomeFlag TABELA_FLAGS_CAMPO[] = {
    {0x0001, "public"},   {0x0002, "private"},  {0x0004, "protected"},
    {0x0008, "static"},   {0x0010, "final"},    {0x0040, "volatile"},
    {0x0080, "transient"}, {0x1000, "synthetic"}, {0x4000, "enum"},
    {0, nullptr}};

/** @brief Flags válidas em method_info.access_flags (JVMS tabela 4.6-A). */
static const NomeFlag TABELA_FLAGS_METODO[] = {
    {0x0001, "public"},  {0x0002, "private"},      {0x0004, "protected"},
    {0x0008, "static"},  {0x0010, "final"},        {0x0020, "synchronized"},
    {0x0040, "bridge"},  {0x0080, "varargs"},      {0x0100, "native"},
    {0x0400, "abstract"}, {0x0800, "strict"},      {0x1000, "synthetic"},
    {0, nullptr}};

/** @brief Flags válidas em inner_class_access_flags (JVMS tabela 4.7.6-A). */
static const NomeFlag TABELA_FLAGS_CLASSE_INTERNA[] = {
    {0x0001, "public"},    {0x0002, "private"},  {0x0004, "protected"},
    {0x0008, "static"},    {0x0010, "final"},    {0x0200, "interface"},
    {0x0400, "abstract"},  {0x1000, "synthetic"}, {0x2000, "annotation"},
    {0x4000, "enum"},      {0, nullptr}};

/** @brief Flags válidas em MethodParameters.access_flags (JVMS 4.7.24). */
static const NomeFlag TABELA_FLAGS_PARAMETRO[] = {
    {0x0010, "final"}, {0x1000, "synthetic"}, {0x8000, "mandated"}, {0, nullptr}};

/**
 * @brief Escolhe a tabela de flags de um contexto.
 * @param[in] contexto lugar onde as flags aparecem.
 * @return ponteiro para a tabela, terminada por um item com nome nulo.
 * @details Um switch simples sobre ContextoFlags.
 */
static const NomeFlag* tabelaDoContexto(ContextoFlags contexto) {
    switch (contexto) {
    case FLAGS_CLASSE: return TABELA_FLAGS_CLASSE;
    case FLAGS_CAMPO: return TABELA_FLAGS_CAMPO;
    case FLAGS_METODO: return TABELA_FLAGS_METODO;
    case FLAGS_CLASSE_INTERNA: return TABELA_FLAGS_CLASSE_INTERNA;
    case FLAGS_PARAMETRO: return TABELA_FLAGS_PARAMETRO;
    }
    return TABELA_FLAGS_CLASSE;
}

std::string nomesFlags(u2 flags, ContextoFlags contexto) {
    std::string r;
    unsigned int restantes = flags;
    for (const NomeFlag* f = tabelaDoContexto(contexto); f->nome != nullptr; ++f) {
        if ((flags & f->bit) != 0) {
            if (!r.empty()) {
                r += ' ';
            }
            r += f->nome;
            restantes &= ~static_cast<unsigned int>(f->bit);
        }
    }
    if (restantes != 0) {
        if (!r.empty()) {
            r += ' ';
        }
        r += hex(restantes, 4);
    }
    return r;
}

std::string formatarFlags(u2 flags, ContextoFlags contexto) {
    return hex(flags, 4) + " [" + nomesFlags(flags, contexto) + "]";
}

std::string hex(u4 valor, int digitos) {
    char t[24];
    std::snprintf(t, sizeof(t), "0x%0*lX", digitos, static_cast<unsigned long>(valor));
    return t;
}

std::string texto(unsigned long long valor) {
    char t[32];
    std::snprintf(t, sizeof(t), "%llu", valor);
    return t;
}

std::string textoComSinal(long long valor) {
    char t[32];
    std::snprintf(t, sizeof(t), "%lld", valor);
    return t;
}

std::string nomeVersaoJava(u2 major) {
    switch (major) {
    case 45: return "Java 1.1";
    case 46: return "Java 1.2";
    case 47: return "Java 1.3";
    case 48: return "Java 1.4";
    case 49: return "Java 5";
    case 50: return "Java 6";
    case 51: return "Java 7";
    case 52: return "Java 8";
    default: break;
    }
    if (major < 45) {
        return "desconhecida";
    }
    return "Java " + texto(static_cast<unsigned long long>(major) - 44u);
}

bool versaoNoEscopo(u2 major) {
    return major >= 46 && major <= 52;
}

std::string escaparTexto(const std::string& utf8, bool escaparAspas) {
    std::string r;
    r.reserve(utf8.size());
    for (std::size_t i = 0; i < utf8.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(utf8[i]);
        switch (c) {
        case '\n': r += "\\n"; continue;
        case '\t': r += "\\t"; continue;
        case '\r': r += "\\r"; continue;
        case '\b': r += "\\b"; continue;
        case '\f': r += "\\f"; continue;
        case '\\': r += "\\\\"; continue;
        case '"':
            r += escaparAspas ? "\\\"" : "\"";
            continue;
        default: break;
        }
        char t[16];
        if (c < 0x20u || c == 0x7Fu) {
            std::snprintf(t, sizeof(t), "\\u%04X", static_cast<unsigned int>(c));
            r += t;
        } else if (c == 0xC2u && i + 1 < utf8.size() &&
                   static_cast<unsigned char>(utf8[i + 1]) >= 0x80u &&
                   static_cast<unsigned char>(utf8[i + 1]) <= 0x9Fu) {
            std::snprintf(t, sizeof(t), "\\u%04X",
                          static_cast<unsigned int>(static_cast<unsigned char>(utf8[i + 1])));
            r += t;
            ++i;
        } else {
            r += static_cast<char>(c);
        }
    }
    return r;
}

bool lerTipoDescritor(const std::string& descritor, std::size_t& pos, std::string& tipoJava) {
    std::size_t p = pos;
    unsigned int dimensoes = 0;
    while (p < descritor.size() && descritor[p] == '[') {
        ++dimensoes;
        ++p;
        if (dimensoes > 255u) {
            return false;
        }
    }
    if (p >= descritor.size()) {
        return false;
    }
    std::string base;
    switch (descritor[p]) {
    case 'B': base = "byte"; ++p; break;
    case 'C': base = "char"; ++p; break;
    case 'D': base = "double"; ++p; break;
    case 'F': base = "float"; ++p; break;
    case 'I': base = "int"; ++p; break;
    case 'J': base = "long"; ++p; break;
    case 'S': base = "short"; ++p; break;
    case 'Z': base = "boolean"; ++p; break;
    case 'L': {
        const std::size_t fimNome = descritor.find(';', p + 1);
        if (fimNome == std::string::npos || fimNome == p + 1) {
            return false;
        }
        base = descritor.substr(p + 1, fimNome - (p + 1));
        for (std::size_t i = 0; i < base.size(); ++i) {
            if (base[i] == '/') {
                base[i] = '.';
            }
        }
        p = fimNome + 1;
        break;
    }
    default:
        return false;
    }
    for (unsigned int d = 0; d < dimensoes; ++d) {
        base += "[]";
    }
    tipoJava = base;
    pos = p;
    return true;
}

std::string descritorCampoParaJava(const std::string& descritor, bool& ok) {
    std::size_t pos = 0;
    std::string tipo;
    ok = lerTipoDescritor(descritor, pos, tipo) && pos == descritor.size();
    return ok ? tipo : descritor;
}

std::string assinaturaMetodoJava(const std::string& flagsTexto, const std::string& nome,
                                 const std::string& descritor, bool semRetorno) {
    const std::string prefixo = flagsTexto.empty() ? std::string() : flagsTexto + " ";
    const std::string reserva = prefixo + nome + " " + descritor;
    if (descritor.empty() || descritor[0] != '(') {
        return reserva;
    }
    std::size_t pos = 1;
    std::string parametros;
    while (pos < descritor.size() && descritor[pos] != ')') {
        std::string tipo;
        if (!lerTipoDescritor(descritor, pos, tipo)) {
            return reserva;
        }
        if (!parametros.empty()) {
            parametros += ", ";
        }
        parametros += tipo;
    }
    if (pos >= descritor.size()) {
        return reserva;
    }
    ++pos; // pula ')'
    std::string retorno;
    if (pos < descritor.size() && descritor[pos] == 'V') {
        retorno = "void";
        ++pos;
    } else if (!lerTipoDescritor(descritor, pos, retorno)) {
        return reserva;
    }
    if (pos != descritor.size()) {
        return reserva;
    }
    if (semRetorno) {
        return prefixo + nome + "(" + parametros + ")";
    }
    return prefixo + retorno + " " + nome + "(" + parametros + ")";
}

std::vector<std::string> linhasHex(const std::vector<u1>& bytes, std::size_t limite) {
    std::vector<std::string> linhas;
    const bool cortado = bytes.size() > limite;
    const std::size_t mostrar = cortado ? limite : bytes.size();
    for (std::size_t inicio = 0; inicio < mostrar; inicio += 16) {
        char t[32];
        std::snprintf(t, sizeof(t), "%04llX:", static_cast<unsigned long long>(inicio));
        std::string linha(t);
        for (std::size_t i = inicio; i < mostrar && i < inicio + 16; ++i) {
            std::snprintf(t, sizeof(t), " %02X", static_cast<unsigned int>(bytes[i]));
            linha += t;
        }
        linhas.push_back(linha);
    }
    if (cortado) {
        linhas.push_back("... (mais " + texto(bytes.size() - mostrar) + " bytes)");
    }
    return linhas;
}

} // namespace jvm
