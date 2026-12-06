/**
 * @file nativos.cpp
 * @brief Implementação da biblioteca Java simulada (ver nativos.hpp).
 *
 * Cada classe simulada tem uma função tratadora (tratarString(), tratarBuilder(),
 * tratarPrintStream()...). executarNativo() desempilha os argumentos, escolhe a tratadora
 * pela classe do receptor (ou pela classe citada, nas estáticas) e empilha o retorno. Se o
 * método não é simulado, os argumentos voltam para a pilha e executarNativo() devolve false.
 */
#include "nativos.hpp"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>

#include "numeros_java.hpp"
#include "instr_tipos.hpp"

namespace jvm {

namespace {

/** @brief Resultado de uma tratadora de método simulado. */
enum Resultado {
    NAO_SIMULADO,  /**< O método não existe na simulação. */
    FEITO,         /**< Executado; o retorno (se houver) está em Chamada::retorno. */
    EXCECAO        /**< Executado e lançou exceção Java (pendente na vm). */
};

/** @brief Dados de uma chamada a método simulado. */
struct Chamada {
    Interpretador* vm;       /**< Interpretador. */
    const char* classe;      /**< Classe citada na instrução. */
    const char* nome;        /**< Nome do método. */
    const char* desc;        /**< Descritor do método. */
    bool estatico;           /**< true em invokestatic. */
    Value args[256];         /**< Argumentos (this em args[0] se não estático). */
    std::size_t n;           /**< Quantidade de argumentos. */
    Value retorno;           /**< Valor de retorno (TOP se void). */
};

/**
 * @brief Compara o nome e o descritor de uma chamada.
 * @param[in] c chamada.
 * @param[in] nome nome esperado.
 * @param[in] desc descritor esperado (nullptr = qualquer).
 * @return true se bater.
 * @details Atalho usado em todas as tratadoras.
 */
bool eh(const Chamada& c, const char* nome, const char* desc) {
    return std::strcmp(c.nome, nome) == 0 && (desc == nullptr || std::strcmp(c.desc, desc) == 0);
}

/**
 * @brief Argumento i (sem contar o this) de uma chamada.
 * @param[in] c chamada.
 * @param[in] i índice do argumento (0 = primeiro depois do this).
 * @return o valor.
 * @details Desloca 1 nas chamadas de instância.
 */
const Value& arg(const Chamada& c, std::size_t i) {
    return c.args[i + (c.estatico ? 0u : 1u)];
}

/**
 * @brief Objeto receptor (this) de uma chamada de instância.
 * @param[in] c chamada.
 * @return a referência.
 * @details args[0].
 */
u4 eu(const Chamada& c) {
    return c.args[0].asReference();
}

// ------------------------------------------------------------------ destinos de texto

/** @brief Destino que escreve UTF-8 num arquivo (stdout/stderr). */
class DestinoArquivo : public DestinoTexto {
public:
    /**
     * @brief Cria o destino.
     * @param[in] arquivo arquivo de saída.
     * @details Sem surrogate pendente.
     */
    explicit DestinoArquivo(std::FILE* arquivo) : arquivo_(arquivo), alto_(0u) {}
    /**
     * @brief Escreve uma unidade UTF-16 convertida para UTF-8.
     * @param[in] c unidade.
     * @return sempre true.
     * @details Junta pares surrogate; surrogate isolado vira U+FFFD.
     */
    bool unidade(u2 c) override {
        u4 cp = c;
        if (c >= 0xD800u && c <= 0xDBFFu) {
            if (alto_ != 0u) {
                escrever(0xFFFDu);
            }
            alto_ = c;
            return true;
        }
        if (c >= 0xDC00u && c <= 0xDFFFu) {
            if (alto_ == 0u) {
                cp = 0xFFFDu;
            } else {
                cp = 0x10000u + ((static_cast<u4>(alto_) - 0xD800u) << 10) + (c - 0xDC00u);
                alto_ = 0u;
            }
        } else if (alto_ != 0u) {
            escrever(0xFFFDu);
            alto_ = 0u;
        }
        escrever(cp);
        return true;
    }

private:
    /**
     * @brief Escreve um code point em UTF-8.
     * @param[in] cp code point.
     * @details 1 a 4 bytes.
     */
    void escrever(u4 cp) {
        if (cp < 0x80u) {
            std::fputc(static_cast<int>(cp), arquivo_);
        } else if (cp < 0x800u) {
            std::fputc(static_cast<int>(0xC0u | (cp >> 6)), arquivo_);
            std::fputc(static_cast<int>(0x80u | (cp & 0x3Fu)), arquivo_);
        } else if (cp < 0x10000u) {
            std::fputc(static_cast<int>(0xE0u | (cp >> 12)), arquivo_);
            std::fputc(static_cast<int>(0x80u | ((cp >> 6) & 0x3Fu)), arquivo_);
            std::fputc(static_cast<int>(0x80u | (cp & 0x3Fu)), arquivo_);
        } else {
            std::fputc(static_cast<int>(0xF0u | (cp >> 18)), arquivo_);
            std::fputc(static_cast<int>(0x80u | ((cp >> 12) & 0x3Fu)), arquivo_);
            std::fputc(static_cast<int>(0x80u | ((cp >> 6) & 0x3Fu)), arquivo_);
            std::fputc(static_cast<int>(0x80u | (cp & 0x3Fu)), arquivo_);
        }
    }

    std::FILE* arquivo_;  /**< Arquivo de saída. */
    u2 alto_;             /**< Surrogate alto pendente (0 = nenhum). */
};

// ------------------------------------------------------------------ strings e builders

/**
 * @brief char[] de uma String simulada.
 * @param[in,out] vm interpretador.
 * @param[in] s String.
 * @return o array (0 se a String não foi inicializada).
 * @details Slot 0 da String.
 */
u4 arrayString(Interpretador& vm, u4 s) {
    const Value v = vm.objetos().lerCampo(s, 0u, 'L');
    return v.asReference();
}

/**
 * @brief Tamanho de uma String simulada.
 * @param[in,out] vm interpretador.
 * @param[in] s String.
 * @return quantidade de unidades UTF-16.
 * @details Comprimento do char[].
 */
u4 tamanhoString(Interpretador& vm, u4 s) {
    const u4 a = arrayString(vm, s);
    return a == REFERENCIA_NULA ? 0u : vm.objetos().comprimento(a);
}

/**
 * @brief char[] de um StringBuilder/StringBuffer.
 * @param[in,out] vm interpretador.
 * @param[in] sb builder.
 * @return o array (capacidade).
 * @details Slot 0.
 */
u4 arrayBuilder(Interpretador& vm, u4 sb) {
    return vm.objetos().lerCampo(sb, 0u, 'L').asReference();
}

/**
 * @brief Tamanho de um StringBuilder/StringBuffer.
 * @param[in,out] vm interpretador.
 * @param[in] sb builder.
 * @return quantidade de unidades usadas.
 * @details Slot 1.
 */
u4 tamanhoBuilder(Interpretador& vm, u4 sb) {
    return static_cast<u4>(vm.objetos().lerCampo(sb, 1u, 'I').asInt());
}

/**
 * @brief Garante capacidade para @p extra unidades a mais num builder.
 * @param[in,out] vm interpretador.
 * @param[in] sb builder.
 * @param[in] extra unidades a acrescentar.
 * @return false se faltou memória (OutOfMemoryError pendente).
 * @details Se não couber, cria um char[] com o dobro + 2 (ou o necessário) e copia.
 */
bool garantirCapacidade(Interpretador& vm, u4 sb, u4 extra) {
    AreaObjetos& o = vm.objetos();
    u4 arr = arrayBuilder(vm, sb);
    const u4 tam = tamanhoBuilder(vm, sb);
    const u4 cap = arr == REFERENCIA_NULA ? 0u : o.comprimento(arr);
    if (tam + extra <= cap && arr != REFERENCIA_NULA) {
        return true;
    }
    u4 nova = cap * 2u + 2u;
    if (nova < tam + extra) {
        nova = tam + extra;
    }
    const u4 novo = vm.novoArray(T_CHAR, CLASSE_NENHUMA, 0u, static_cast<std::int32_t>(nova));
    if (novo == REFERENCIA_NULA) {
        return false;
    }
    for (u4 i = 0; i < tam; ++i) {
        o.escreverChar(novo, i, o.lerChar(arr, i));
    }
    o.escreverCampo(sb, 0u, Value::fromReference(novo));
    return true;
}

/** @brief Destino que acrescenta texto a um StringBuilder/StringBuffer da área de objetos. */
class DestinoBuilder : public DestinoTexto {
public:
    /**
     * @brief Cria o destino.
     * @param[in,out] vm interpretador.
     * @param[in] sb builder.
     * @details Não copia nada.
     */
    DestinoBuilder(Interpretador& vm, u4 sb) : vm_(vm), sb_(sb) {}
    /**
     * @brief Acrescenta uma unidade.
     * @param[in] c unidade UTF-16.
     * @return false se faltou memória.
     * @details Garante capacidade, grava no fim e incrementa o tamanho.
     */
    bool unidade(u2 c) override {
        if (!garantirCapacidade(vm_, sb_, 1u)) {
            return false;
        }
        const u4 tam = tamanhoBuilder(vm_, sb_);
        vm_.objetos().escreverChar(arrayBuilder(vm_, sb_), tam, c);
        vm_.objetos().escreverCampo(sb_, 1u, Value::fromInt(static_cast<std::int32_t>(tam + 1u)));
        return true;
    }

private:
    Interpretador& vm_;  /**< Interpretador. */
    u4 sb_;              /**< Builder de destino. */
};

/**
 * @brief Cria um StringBuilder vazio (objeto temporário usado para montar textos).
 * @param[in,out] vm interpretador.
 * @return a referência, ou 0 com OutOfMemoryError pendente.
 * @details Capacidade inicial 16.
 */
u4 novoBuilder(Interpretador& vm) {
    const u2 c = vm.idClasse("java/lang/StringBuilder");
    const u4 sb = vm.objetos().novoObjeto(c, vm.metodos().classe(c).slotsInstancia);
    if (sb == REFERENCIA_NULA) {
        vm.lancarExcecao(EXC_SEM_MEMORIA, "Java heap space");
        return REFERENCIA_NULA;
    }
    vm.objetos().escreverCampo(sb, 1u, Value::fromInt(0));
    const u4 arr = vm.novoArray(T_CHAR, CLASSE_NENHUMA, 0u, 16);
    if (arr == REFERENCIA_NULA) {
        return REFERENCIA_NULA;
    }
    vm.objetos().escreverCampo(sb, 0u, Value::fromReference(arr));
    return sb;
}

/**
 * @brief Cria uma String com as unidades [inicio, fim) de um char[].
 * @param[in,out] vm interpretador.
 * @param[in] arr char[] de origem (pode ser 0 se fim == inicio).
 * @param[in] inicio primeira unidade.
 * @param[in] fim uma depois da última.
 * @return a String, ou 0 com OutOfMemoryError pendente.
 * @details Copia para um char[] novo, do tamanho exato.
 */
u4 stringDeArray(Interpretador& vm, u4 arr, u4 inicio, u4 fim) {
    const u4 n = fim - inicio;
    const u4 novo = vm.novoArray(T_CHAR, CLASSE_NENHUMA, 0u, static_cast<std::int32_t>(n));
    if (novo == REFERENCIA_NULA) {
        return REFERENCIA_NULA;
    }
    for (u4 i = 0; i < n; ++i) {
        vm.objetos().escreverChar(novo, i, vm.objetos().lerChar(arr, inicio + i));
    }
    const u2 c = vm.idClasse("java/lang/String");
    const u4 s = vm.objetos().novoObjeto(c, vm.metodos().classe(c).slotsInstancia);
    if (s == REFERENCIA_NULA) {
        vm.lancarExcecao(EXC_SEM_MEMORIA, "Java heap space");
        return REFERENCIA_NULA;
    }
    vm.objetos().escreverCampo(s, 0u, Value::fromReference(novo));
    return s;
}

/**
 * @brief Converte o conteúdo de um builder em String.
 * @param[in,out] vm interpretador.
 * @param[in] sb builder.
 * @return a String nova.
 * @details stringDeArray() com [0, tamanho).
 */
u4 stringDeBuilder(Interpretador& vm, u4 sb) {
    return stringDeArray(vm, arrayBuilder(vm, sb), 0u, tamanhoBuilder(vm, sb));
}

/**
 * @brief Nome da classe sintética mais próxima de uma classe (ela mesma ou um ancestral).
 * @param[in,out] vm interpretador.
 * @param[in] c id da classe.
 * @return o nome interno (por exemplo "java/lang/Exception" para uma exceção do usuário).
 * @details Sobe pela cadeia de superclasses até a primeira sintética.
 */
const char* baseSintetica(Interpretador& vm, u2 c) {
    while (c != CLASSE_NENHUMA && !vm.metodos().classe(c).sintetica) {
        c = vm.metodos().classe(c).superId;
    }
    return c == CLASSE_NENHUMA ? "java/lang/Object" : vm.metodos().classe(c).nome;
}

/**
 * @brief Diz se uma referência é de uma classe (ou subclasse) com o nome dado.
 * @param[in,out] vm interpretador.
 * @param[in] ref referência não nula.
 * @param[in] nome nome interno da classe.
 * @return true se ref instanceof nome.
 * @details Arrays nunca são.
 */
bool instancia(Interpretador& vm, u4 ref, const char* nome) {
    if (vm.objetos().ehArray(ref)) {
        return false;
    }
    const u2 alvo = vm.metodos().buscar(nome);
    return alvo != CLASSE_NENHUMA && vm.metodos().ehSubclasse(vm.objetos().classeDe(ref), alvo);
}

/**
 * @brief Envia as unidades de um char[] (intervalo) a um destino.
 * @param[in,out] vm interpretador.
 * @param[in,out] d destino.
 * @param[in] arr char[].
 * @param[in] inicio primeira unidade.
 * @param[in] fim uma depois da última.
 * @return false se o destino falhou.
 * @details Laço simples sobre lerChar().
 */
bool anexarArray(Interpretador& vm, DestinoTexto& d, u4 arr, u4 inicio, u4 fim) {
    for (u4 i = inicio; i < fim; ++i) {
        if (!d.unidade(vm.objetos().lerChar(arr, i))) {
            return false;
        }
    }
    return true;
}

/**
 * @brief Envia o texto de uma String a um destino.
 * @param[in,out] vm interpretador.
 * @param[in,out] d destino.
 * @param[in] s String (não nula).
 * @return false se o destino falhou.
 * @details Usa o char[] do slot 0.
 */
bool anexarString(Interpretador& vm, DestinoTexto& d, u4 s) {
    const u4 a = arrayString(vm, s);
    return a == REFERENCIA_NULA || anexarArray(vm, d, a, 0u, vm.objetos().comprimento(a));
}

/**
 * @brief Envia um número em hexadecimal minúsculo a um destino.
 * @param[in,out] d destino.
 * @param[in] v valor.
 * @return false se o destino falhou.
 * @details Formato do Integer.toHexString().
 */
bool anexarHex(DestinoTexto& d, u4 v) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%lx", static_cast<unsigned long>(v));
    return d.ascii(buf);
}

/**
 * @brief Envia um nome interno com '/' trocado por '.'.
 * @param[in,out] d destino.
 * @param[in] nome nome interno.
 * @return false se o destino falhou.
 * @details Formato do Class.getName().
 */
bool anexarNomeClasse(DestinoTexto& d, const char* nome) {
    for (const char* p = nome; *p != '\0'; ++p) {
        if (!d.unidade(static_cast<u2>(*p == '/' ? '.' : static_cast<unsigned char>(*p)))) {
            return false;
        }
    }
    return true;
}

/**
 * @brief Texto padrão de Object.toString(): "Classe@hash" (arrays: "[I@hash").
 * @param[in,out] vm interpretador.
 * @param[in,out] d destino.
 * @param[in] ref objeto não nulo.
 * @return false se o destino falhou.
 * @details O hash é o hash de identidade gravado no cabeçalho do objeto.
 */
bool anexarPadrao(Interpretador& vm, DestinoTexto& d, u4 ref) {
    AreaObjetos& o = vm.objetos();
    if (o.ehArray(ref)) {
        const u1 tipo = o.tipoElemento(ref);
        const u1 dims = o.dimensoesElemento(ref);
        for (u1 i = 0; i <= dims; ++i) {
            if (!d.unidade('[')) {
                return false;
            }
        }
        const u2 c = o.classeDe(ref);
        if (tipo == T_REFERENCIA && c != CLASSE_NENHUMA) {
            if (!d.unidade('L') || !anexarNomeClasse(d, vm.metodos().classe(c).nome) || !d.unidade(';')) {
                return false;
            }
        } else if (!d.unidade(static_cast<u2>(AreaObjetos::descritorDeTipo(o.tipoBase(ref))))) {
            return false;
        }
    } else if (!anexarNomeClasse(d, vm.metodos().classe(o.classeDe(ref)).nome)) {
        return false;
    }
    return d.unidade('@') && anexarHex(d, o.hashIdentidade(ref));
}

bool anexarValor(Interpretador& vm, DestinoTexto& d, const Value& v, char tipo);

/**
 * @brief Envia String.valueOf(obj) a um destino.
 * @param[in,out] vm interpretador.
 * @param[in,out] d destino.
 * @param[in] ref objeto (pode ser null).
 * @return false se o destino falhou ou se toString() do usuário lançou exceção.
 * @details null -> "null"; String e builders -> o texto; empacotadoras -> o valor;
 * exceções -> "classe: mensagem"; objetos do usuário com toString() próprio -> chama o
 * método Java (Interpretador::chamarMetodo()); demais -> anexarPadrao().
 */
bool anexarObjeto(Interpretador& vm, DestinoTexto& d, u4 ref) {
    if (ref == REFERENCIA_NULA) {
        return d.ascii("null");
    }
    AreaObjetos& o = vm.objetos();
    if (o.ehArray(ref)) {
        return anexarPadrao(vm, d, ref);
    }
    const u2 c = o.classeDe(ref);
    // toString() escrito pelo usuário (na classe ou numa superclasse do usuário)
    u2 dona = CLASSE_NENHUMA;
    u2 m = 0u;
    if (vm.metodos().buscarMetodo(c, "toString", "()Ljava/lang/String;", true, dona, m)) {
        const Value thisV = Value::fromReference(ref);
        Value r;
        if (!vm.chamarMetodo(dona, m, &thisV, 1u, r)) {
            return false;
        }
        return anexarObjeto(vm, d, r.type() == Value::REFERENCE ? r.asReference() : REFERENCIA_NULA);
    }
    const char* base = baseSintetica(vm, c);
    if (std::strcmp(base, "java/lang/String") == 0) {
        return anexarString(vm, d, ref);
    }
    if (std::strcmp(base, "java/lang/StringBuilder") == 0 || std::strcmp(base, "java/lang/StringBuffer") == 0) {
        return anexarArray(vm, d, arrayBuilder(vm, ref), 0u, tamanhoBuilder(vm, ref));
    }
    if (std::strcmp(base, "java/lang/Integer") == 0 || std::strcmp(base, "java/lang/Short") == 0 ||
        std::strcmp(base, "java/lang/Byte") == 0) {
        return anexarValor(vm, d, o.lerCampo(ref, 0u, 'I'), 'I');
    }
    if (std::strcmp(base, "java/lang/Long") == 0) {
        return anexarValor(vm, d, o.lerCampo(ref, 0u, 'J'), 'J');
    }
    if (std::strcmp(base, "java/lang/Double") == 0) {
        return anexarValor(vm, d, o.lerCampo(ref, 0u, 'D'), 'D');
    }
    if (std::strcmp(base, "java/lang/Float") == 0) {
        return anexarValor(vm, d, o.lerCampo(ref, 0u, 'F'), 'F');
    }
    if (std::strcmp(base, "java/lang/Character") == 0) {
        return anexarValor(vm, d, o.lerCampo(ref, 0u, 'C'), 'C');
    }
    if (std::strcmp(base, "java/lang/Boolean") == 0) {
        return anexarValor(vm, d, o.lerCampo(ref, 0u, 'Z'), 'Z');
    }
    if (instancia(vm, ref, "java/lang/Throwable")) {
        if (!anexarNomeClasse(d, vm.metodos().classe(c).nome)) {
            return false;
        }
        const Value msg = o.lerCampo(ref, 0u, 'L');
        if (msg.asReference() != REFERENCIA_NULA) {
            return d.ascii(": ") && anexarObjeto(vm, d, msg.asReference());
        }
        return true;
    }
    return anexarPadrao(vm, d, ref);
}

/**
 * @brief Envia String.valueOf(v) a um destino, conforme o tipo do descritor.
 * @param[in,out] vm interpretador.
 * @param[in,out] d destino.
 * @param[in] v valor.
 * @param[in] tipo caractere do descritor: Z, C, B, S, I, J, F, D, L ou [.
 * @return false se o destino falhou.
 * @details float/double usam o formato do Java (formatarFloatJava()/formatarDoubleJava());
 * char[] ('[' com array de char) envia os caracteres; outros arrays usam anexarPadrao().
 */
bool anexarValor(Interpretador& vm, DestinoTexto& d, const Value& v, char tipo) {
    char buf[40];
    switch (tipo) {
    case 'Z':
        return d.ascii(v.asInt() != 0 ? "true" : "false");
    case 'C':
        return d.unidade(static_cast<u2>(static_cast<u4>(v.asInt()) & 0xFFFFu));
    case 'B':
    case 'S':
    case 'I':
        std::snprintf(buf, sizeof(buf), "%ld", static_cast<long>(v.asInt()));
        return d.ascii(buf);
    case 'J':
        std::snprintf(buf, sizeof(buf), "%lld", static_cast<long long>(v.asLong()));
        return d.ascii(buf);
    case 'F':
        return d.ascii(formatarFloatJava(v.asFloat()).c_str());
    case 'D':
        return d.ascii(formatarDoubleJava(v.asDouble()).c_str());
    case '[': {
        const u4 ref = v.asReference();
        if (ref != REFERENCIA_NULA && vm.objetos().ehArray(ref) && vm.objetos().tipoElemento(ref) == T_CHAR) {
            return anexarArray(vm, d, ref, 0u, vm.objetos().comprimento(ref));
        }
        return anexarObjeto(vm, d, ref);
    }
    default:
        return anexarObjeto(vm, d, v.asReference());
    }
}

/**
 * @brief Monta uma String nova com String.valueOf(v).
 * @param[in,out] vm interpretador.
 * @param[in] v valor.
 * @param[in] tipo caractere do descritor.
 * @return a String, ou 0 com exceção pendente.
 * @details Usa um StringBuilder temporário na área de objetos.
 */
u4 stringDeValor(Interpretador& vm, const Value& v, char tipo) {
    const u4 sb = novoBuilder(vm);
    if (sb == REFERENCIA_NULA) {
        return REFERENCIA_NULA;
    }
    DestinoBuilder d(vm, sb);
    if (!anexarValor(vm, d, v, tipo)) {
        return REFERENCIA_NULA;
    }
    return stringDeBuilder(vm, sb);
}

/**
 * @brief Compara duas Strings.
 * @param[in,out] vm interpretador.
 * @param[in] a String.
 * @param[in] b String.
 * @param[in] ignorarCaixa true para equalsIgnoreCase (só ASCII).
 * @return true se iguais.
 * @details Compara tamanho e unidades.
 */
bool stringsIguais(Interpretador& vm, u4 a, u4 b, bool ignorarCaixa) {
    const u4 n = tamanhoString(vm, a);
    if (n != tamanhoString(vm, b)) {
        return false;
    }
    const u4 aa = arrayString(vm, a);
    const u4 ab = arrayString(vm, b);
    for (u4 i = 0; i < n; ++i) {
        u2 x = vm.objetos().lerChar(aa, i);
        u2 y = vm.objetos().lerChar(ab, i);
        if (ignorarCaixa) {
            if (x >= 'A' && x <= 'Z') x = static_cast<u2>(x + 32u);
            if (y >= 'A' && y <= 'Z') y = static_cast<u2>(y + 32u);
        }
        if (x != y) {
            return false;
        }
    }
    return true;
}

/**
 * @brief Procura uma substring.
 * @param[in,out] vm interpretador.
 * @param[in] s String onde procurar.
 * @param[in] alvo String procurada.
 * @param[in] inicio índice inicial.
 * @return o índice, ou -1.
 * @details Busca ingênua O(n*m).
 */
std::int32_t indiceDe(Interpretador& vm, u4 s, u4 alvo, u4 inicio) {
    const u4 n = tamanhoString(vm, s);
    const u4 m = tamanhoString(vm, alvo);
    const u4 as = arrayString(vm, s);
    const u4 aa = arrayString(vm, alvo);
    for (u4 i = inicio; i + m <= n; ++i) {
        u4 k = 0u;
        while (k < m && vm.objetos().lerChar(as, i + k) == vm.objetos().lerChar(aa, k)) {
            ++k;
        }
        if (k == m) {
            return static_cast<std::int32_t>(i);
        }
    }
    return -1;
}

/**
 * @brief Copia o texto de uma String para um buffer ASCII (para conversões numéricas).
 * @param[in,out] vm interpretador.
 * @param[in] s String.
 * @param[out] buf buffer.
 * @param[in] tam tamanho do buffer.
 * @return false se a String for longa demais ou tiver caractere não ASCII.
 * @details Termina o buffer com '\\0'.
 */
bool stringParaAscii(Interpretador& vm, u4 s, char* buf, std::size_t tam) {
    const u4 n = tamanhoString(vm, s);
    if (n + 1u > tam) {
        return false;
    }
    const u4 a = arrayString(vm, s);
    for (u4 i = 0; i < n; ++i) {
        const u2 c = vm.objetos().lerChar(a, i);
        if (c == 0u || c > 0x7Fu) {
            return false;
        }
        buf[i] = static_cast<char>(c);
    }
    buf[n] = '\0';
    return true;
}

/**
 * @brief Lança NumberFormatException no formato do Java.
 * @param[in,out] vm interpretador.
 * @param[in] s String que não pôde ser convertida.
 * @details Mensagem: For input string: "texto".
 */
void erroNumero(Interpretador& vm, u4 s) {
    char buf[96];
    char texto[64];
    if (s == REFERENCIA_NULA) {
        vm.lancarExcecao("java/lang/NumberFormatException", "null");
        return;
    }
    if (!stringParaAscii(vm, s, texto, sizeof(texto))) {
        std::strcpy(texto, "?");
    }
    std::snprintf(buf, sizeof(buf), "For input string: \"%s\"", texto);
    vm.lancarExcecao("java/lang/NumberFormatException", buf);
}

/**
 * @brief Converte texto decimal em inteiro com faixa [minimo, maximo].
 * @param[in] t texto ASCII.
 * @param[in] minimo menor valor aceito.
 * @param[in] maximo maior valor aceito.
 * @param[out] r resultado.
 * @return false se o texto não for um inteiro válido na faixa.
 * @details Sinal opcional e dígitos 0-9, como Integer.parseInt()/Long.parseLong().
 */
bool lerInteiro(const char* t, long long minimo, long long maximo, long long& r) {
    bool neg = false;
    std::size_t i = 0;
    if (t[0] == '-' || t[0] == '+') {
        neg = (t[0] == '-');
        i = 1;
    }
    if (t[i] == '\0') {
        return false;
    }
    unsigned long long v = 0u;
    const unsigned long long limite = neg ? static_cast<unsigned long long>(-(minimo + 1)) + 1u
                                          : static_cast<unsigned long long>(maximo);
    for (; t[i] != '\0'; ++i) {
        if (t[i] < '0' || t[i] > '9') {
            return false;
        }
        v = v * 10u + static_cast<unsigned long long>(t[i] - '0');
        if (v > limite) {
            return false;
        }
    }
    if (neg) {
        r = (v == 0u) ? 0 : -static_cast<long long>(v - 1u) - 1;
    } else {
        r = static_cast<long long>(v);
    }
    return true;
}

/**
 * @brief Cria um objeto empacotador (Integer, Long...) com o valor dado.
 * @param[in,out] vm interpretador.
 * @param[in] classe nome interno da classe empacotadora.
 * @param[in] v valor (INT, LONG, FLOAT ou DOUBLE).
 * @return a referência, ou 0 com exceção pendente.
 * @details Grava o valor no slot 0.
 */
u4 empacotar(Interpretador& vm, const char* classe, const Value& v) {
    const u2 c = vm.idClasse(classe);
    const u4 o = vm.objetos().novoObjeto(c, vm.metodos().classe(c).slotsInstancia);
    if (o == REFERENCIA_NULA) {
        vm.lancarExcecao(EXC_SEM_MEMORIA, "Java heap space");
        return REFERENCIA_NULA;
    }
    vm.objetos().escreverCampo(o, 0u, v);
    return o;
}

/**
 * @brief Define o retorno como uma String (ou EXCECAO se a criação falhou).
 * @param[in,out] c chamada.
 * @param[in] s String criada (0 = falhou).
 * @return FEITO ou EXCECAO.
 * @details Atalho para as tratadoras que devolvem String.
 */
Resultado retornarString(Chamada& c, u4 s) {
    if (s == REFERENCIA_NULA && c.vm->excecaoPendente()) {
        return EXCECAO;
    }
    c.retorno = Value::fromReference(s);
    return FEITO;
}

// ------------------------------------------------------------------ tratadoras por classe

/**
 * @brief Métodos de java/lang/Object (para qualquer receptor).
 * @param[in,out] c chamada.
 * @return resultado.
 * @details \<init\>, hashCode, equals, toString.
 */
Resultado tratarObject(Chamada& c) {
    Interpretador& vm = *c.vm;
    if (c.estatico) {
        return NAO_SIMULADO;
    }
    if (eh(c, "<init>", "()V")) {
        return FEITO;
    }
    if (eh(c, "hashCode", "()I")) {
        c.retorno = Value::fromInt(static_cast<std::int32_t>(vm.objetos().hashIdentidade(eu(c))));
        return FEITO;
    }
    if (eh(c, "equals", "(Ljava/lang/Object;)Z")) {
        c.retorno = Value::fromInt(eu(c) == arg(c, 0).asReference() ? 1 : 0);
        return FEITO;
    }
    if (eh(c, "toString", "()Ljava/lang/String;")) {
        const u4 sb = novoBuilder(vm);
        if (sb == REFERENCIA_NULA) {
            return EXCECAO;
        }
        DestinoBuilder d(vm, sb);
        if (!anexarPadrao(vm, d, eu(c))) {
            return EXCECAO;
        }
        return retornarString(c, stringDeBuilder(vm, sb));
    }
    return NAO_SIMULADO;
}

/**
 * @brief Métodos de java/io/PrintStream: print, println e flush.
 * @param[in,out] c chamada.
 * @return resultado.
 * @details O slot 0 do PrintStream diz se é System.out (1) ou System.err (2).
 * println(x) escreve String.valueOf(x) e '\\n'.
 */
Resultado tratarPrintStream(Chamada& c) {
    Interpretador& vm = *c.vm;
    const bool ln = eh(c, "println", nullptr);
    if (!ln && !eh(c, "print", nullptr) && !eh(c, "flush", "()V")) {
        return NAO_SIMULADO;
    }
    const int qual = vm.objetos().lerCampo(eu(c), 0u, 'I').asInt();
    std::FILE* saida = (qual == 2) ? stderr : stdout;
    if (eh(c, "flush", "()V")) {
        std::fflush(saida);
        return FEITO;
    }
    if (saida == stderr) {
        std::fflush(stdout);
    }
    DestinoArquivo d(saida);
    if (std::strcmp(c.desc, "()V") != 0) {
        if (c.n != 2u) {
            return NAO_SIMULADO;
        }
        if (!anexarValor(vm, d, arg(c, 0), c.desc[1])) {
            return EXCECAO;
        }
    } else if (!ln) {
        return NAO_SIMULADO;
    }
    if (ln) {
        std::fputc('\n', saida);
    }
    if (saida == stderr) {
        std::fflush(stderr);
    }
    return FEITO;
}

/**
 * @brief Métodos de instância de java/lang/String.
 * @param[in,out] c chamada.
 * @return resultado.
 * @details Construtores, length, charAt, equals, compareTo, concat, substring, indexOf,
 * startsWith/endsWith/contains, maiúsculas/minúsculas, trim, toCharArray, hashCode etc.
 */
Resultado tratarString(Chamada& c) {
    Interpretador& vm = *c.vm;
    AreaObjetos& o = vm.objetos();
    const u4 s = eu(c);
    if (eh(c, "<init>", nullptr)) {
        u4 arr = REFERENCIA_NULA;
        if (eh(c, "<init>", "()V")) {
            arr = vm.novoArray(T_CHAR, CLASSE_NENHUMA, 0u, 0);
        } else if (eh(c, "<init>", "(Ljava/lang/String;)V")) {
            const u4 outra = arg(c, 0).asReference();
            if (!vm.exigirNaoNulo(outra)) {
                return EXCECAO;
            }
            arr = arrayString(vm, outra);
        } else if (eh(c, "<init>", "([C)V") || eh(c, "<init>", "([CII)V")) {
            const u4 src = arg(c, 0).asReference();
            if (!vm.exigirNaoNulo(src)) {
                return EXCECAO;
            }
            u4 ini = 0u;
            u4 fim = o.comprimento(src);
            if (c.n == 4u) {
                const std::int32_t off = arg(c, 1).asInt();
                const std::int32_t cnt = arg(c, 2).asInt();
                if (off < 0 || cnt < 0 || static_cast<u4>(off) + static_cast<u4>(cnt) > fim) {
                    vm.lancarExcecao("java/lang/StringIndexOutOfBoundsException", nullptr);
                    return EXCECAO;
                }
                ini = static_cast<u4>(off);
                fim = ini + static_cast<u4>(cnt);
            }
            const u4 tmp = stringDeArray(vm, src, ini, fim);
            if (tmp == REFERENCIA_NULA) {
                return EXCECAO;
            }
            arr = arrayString(vm, tmp);
        } else if (eh(c, "<init>", "(Ljava/lang/StringBuilder;)V") || eh(c, "<init>", "(Ljava/lang/StringBuffer;)V")) {
            const u4 sb = arg(c, 0).asReference();
            if (!vm.exigirNaoNulo(sb)) {
                return EXCECAO;
            }
            const u4 tmp = stringDeBuilder(vm, sb);
            if (tmp == REFERENCIA_NULA) {
                return EXCECAO;
            }
            arr = arrayString(vm, tmp);
        } else {
            return NAO_SIMULADO;
        }
        if (arr == REFERENCIA_NULA && vm.excecaoPendente()) {
            return EXCECAO;
        }
        o.escreverCampo(s, 0u, Value::fromReference(arr));
        return FEITO;
    }
    const u4 n = tamanhoString(vm, s);
    const u4 a = arrayString(vm, s);
    if (eh(c, "length", "()I")) {
        c.retorno = Value::fromInt(static_cast<std::int32_t>(n));
        return FEITO;
    }
    if (eh(c, "isEmpty", "()Z")) {
        c.retorno = Value::fromInt(n == 0u ? 1 : 0);
        return FEITO;
    }
    if (eh(c, "charAt", "(I)C")) {
        const std::int32_t i = arg(c, 0).asInt();
        if (i < 0 || static_cast<u4>(i) >= n) {
            char msg[64];
            std::snprintf(msg, sizeof(msg), "index %ld, length %lu", static_cast<long>(i), static_cast<unsigned long>(n));
            vm.lancarExcecao("java/lang/StringIndexOutOfBoundsException", msg);
            return EXCECAO;
        }
        c.retorno = Value::fromInt(o.lerChar(a, static_cast<u4>(i)));
        return FEITO;
    }
    if (eh(c, "toString", "()Ljava/lang/String;") || eh(c, "intern", "()Ljava/lang/String;")) {
        c.retorno = Value::fromReference(s);
        return FEITO;
    }
    if (eh(c, "equals", "(Ljava/lang/Object;)Z")) {
        const u4 outra = arg(c, 0).asReference();
        c.retorno = Value::fromInt(outra != REFERENCIA_NULA && instancia(vm, outra, "java/lang/String") &&
                                           stringsIguais(vm, s, outra, false)
                                       ? 1
                                       : 0);
        return FEITO;
    }
    if (eh(c, "equalsIgnoreCase", "(Ljava/lang/String;)Z")) {
        const u4 outra = arg(c, 0).asReference();
        c.retorno = Value::fromInt(outra != REFERENCIA_NULA && stringsIguais(vm, s, outra, true) ? 1 : 0);
        return FEITO;
    }
    if (eh(c, "hashCode", "()I")) {
        u4 h = 0u;
        for (u4 i = 0; i < n; ++i) {
            h = 31u * h + o.lerChar(a, i);
        }
        c.retorno = Value::fromInt(inteiroDeBits(h));
        return FEITO;
    }
    if (eh(c, "compareTo", "(Ljava/lang/String;)I") || eh(c, "compareTo", "(Ljava/lang/Object;)I")) {
        const u4 outra = arg(c, 0).asReference();
        if (!vm.exigirNaoNulo(outra)) {
            return EXCECAO;
        }
        const u4 m = tamanhoString(vm, outra);
        const u4 b = arrayString(vm, outra);
        const u4 lim = n < m ? n : m;
        std::int32_t r = static_cast<std::int32_t>(n) - static_cast<std::int32_t>(m);
        for (u4 i = 0; i < lim; ++i) {
            const u2 x = o.lerChar(a, i);
            const u2 y = o.lerChar(b, i);
            if (x != y) {
                r = static_cast<std::int32_t>(x) - static_cast<std::int32_t>(y);
                break;
            }
        }
        c.retorno = Value::fromInt(r);
        return FEITO;
    }
    if (eh(c, "concat", "(Ljava/lang/String;)Ljava/lang/String;")) {
        const u4 outra = arg(c, 0).asReference();
        if (!vm.exigirNaoNulo(outra)) {
            return EXCECAO;
        }
        const u4 sb = novoBuilder(vm);
        if (sb == REFERENCIA_NULA) {
            return EXCECAO;
        }
        DestinoBuilder d(vm, sb);
        if (!anexarString(vm, d, s) || !anexarString(vm, d, outra)) {
            return EXCECAO;
        }
        return retornarString(c, stringDeBuilder(vm, sb));
    }
    if (eh(c, "substring", "(I)Ljava/lang/String;") || eh(c, "substring", "(II)Ljava/lang/String;")) {
        const std::int32_t ini = arg(c, 0).asInt();
        const std::int32_t fim = (c.n == 3u) ? arg(c, 1).asInt() : static_cast<std::int32_t>(n);
        if (ini < 0 || fim > static_cast<std::int32_t>(n) || ini > fim) {
            char msg[80];
            std::snprintf(msg, sizeof(msg), "begin %ld, end %ld, length %lu", static_cast<long>(ini),
                          static_cast<long>(fim), static_cast<unsigned long>(n));
            vm.lancarExcecao("java/lang/StringIndexOutOfBoundsException", msg);
            return EXCECAO;
        }
        return retornarString(c, stringDeArray(vm, a, static_cast<u4>(ini), static_cast<u4>(fim)));
    }
    if (eh(c, "indexOf", "(I)I") || eh(c, "indexOf", "(II)I") || eh(c, "lastIndexOf", "(I)I")) {
        const std::int32_t ch = arg(c, 0).asInt();
        std::int32_t r = -1;
        if (eh(c, "lastIndexOf", nullptr)) {
            for (u4 i = n; i > 0u; --i) {
                if (o.lerChar(a, i - 1u) == static_cast<u4>(ch)) {
                    r = static_cast<std::int32_t>(i - 1u);
                    break;
                }
            }
        } else {
            std::int32_t ini = (c.n == 3u) ? arg(c, 1).asInt() : 0;
            if (ini < 0) {
                ini = 0;
            }
            for (u4 i = static_cast<u4>(ini); i < n; ++i) {
                if (o.lerChar(a, i) == static_cast<u4>(ch)) {
                    r = static_cast<std::int32_t>(i);
                    break;
                }
            }
        }
        c.retorno = Value::fromInt(r);
        return FEITO;
    }
    if (eh(c, "indexOf", "(Ljava/lang/String;)I") || eh(c, "contains", "(Ljava/lang/CharSequence;)Z") ||
        eh(c, "startsWith", "(Ljava/lang/String;)Z") || eh(c, "endsWith", "(Ljava/lang/String;)Z")) {
        const u4 alvo = arg(c, 0).asReference();
        if (!vm.exigirNaoNulo(alvo)) {
            return EXCECAO;
        }
        const u4 m = tamanhoString(vm, alvo);
        if (eh(c, "indexOf", nullptr)) {
            c.retorno = Value::fromInt(indiceDe(vm, s, alvo, 0u));
        } else if (eh(c, "contains", nullptr)) {
            c.retorno = Value::fromInt(indiceDe(vm, s, alvo, 0u) >= 0 ? 1 : 0);
        } else {
            bool ok = m <= n;
            const u4 ini = eh(c, "startsWith", nullptr) ? 0u : n - m;
            const u4 b = arrayString(vm, alvo);
            for (u4 i = 0; ok && i < m; ++i) {
                ok = o.lerChar(a, ini + i) == o.lerChar(b, i);
            }
            c.retorno = Value::fromInt(ok ? 1 : 0);
        }
        return FEITO;
    }
    if (eh(c, "toUpperCase", "()Ljava/lang/String;") || eh(c, "toLowerCase", "()Ljava/lang/String;") ||
        eh(c, "trim", "()Ljava/lang/String;") || eh(c, "replace", "(CC)Ljava/lang/String;")) {
        u4 ini = 0u;
        u4 fim = n;
        if (eh(c, "trim", nullptr)) {
            while (ini < fim && o.lerChar(a, ini) <= ' ') ++ini;
            while (fim > ini && o.lerChar(a, fim - 1u) <= ' ') --fim;
        }
        const u4 novo = stringDeArray(vm, a, ini, fim);
        if (novo == REFERENCIA_NULA) {
            return EXCECAO;
        }
        const u4 na = arrayString(vm, novo);
        const bool maius = eh(c, "toUpperCase", nullptr);
        const bool minus = eh(c, "toLowerCase", nullptr);
        const bool troca = eh(c, "replace", nullptr);
        for (u4 i = 0; i < fim - ini; ++i) {
            u2 ch = o.lerChar(na, i);
            if (maius && ch >= 'a' && ch <= 'z') ch = static_cast<u2>(ch - 32u);
            if (minus && ch >= 'A' && ch <= 'Z') ch = static_cast<u2>(ch + 32u);
            if (troca && ch == static_cast<u2>(arg(c, 0).asInt())) ch = static_cast<u2>(arg(c, 1).asInt());
            o.escreverChar(na, i, ch);
        }
        c.retorno = Value::fromReference(novo);
        return FEITO;
    }
    if (eh(c, "toCharArray", "()[C")) {
        const u4 novo = stringDeArray(vm, a, 0u, n);
        if (novo == REFERENCIA_NULA) {
            return EXCECAO;
        }
        c.retorno = Value::fromReference(arrayString(vm, novo));
        return FEITO;
    }
    return NAO_SIMULADO;
}

/**
 * @brief Métodos estáticos de java/lang/String (valueOf, copyValueOf).
 * @param[in,out] c chamada.
 * @return resultado.
 * @details valueOf(x) = String.valueOf do tipo do descritor.
 */
Resultado tratarStringEstatico(Chamada& c) {
    if ((eh(c, "valueOf", nullptr) || eh(c, "copyValueOf", "([C)Ljava/lang/String;")) && c.n == 1u) {
        char tipo = c.desc[1];
        if (std::strcmp(c.desc, "(Ljava/lang/Object;)Ljava/lang/String;") == 0) {
            tipo = 'L';
        }
        return retornarString(c, stringDeValor(*c.vm, c.args[0], tipo));
    }
    return NAO_SIMULADO;
}

/**
 * @brief Métodos de java/lang/StringBuilder e java/lang/StringBuffer.
 * @param[in,out] c chamada.
 * @return resultado.
 * @details Construtores, append de todos os tipos, toString, length, charAt, reverse,
 * setLength, setCharAt, deleteCharAt e insert(int, String).
 */
Resultado tratarBuilder(Chamada& c) {
    Interpretador& vm = *c.vm;
    AreaObjetos& o = vm.objetos();
    const u4 sb = eu(c);
    if (eh(c, "<init>", nullptr)) {
        std::int32_t cap = 16;
        u4 inicial = REFERENCIA_NULA;
        if (eh(c, "<init>", "(I)V")) {
            cap = arg(c, 0).asInt();
        } else if (eh(c, "<init>", "(Ljava/lang/String;)V") || eh(c, "<init>", "(Ljava/lang/CharSequence;)V")) {
            inicial = arg(c, 0).asReference();
            if (!vm.exigirNaoNulo(inicial)) {
                return EXCECAO;
            }
        } else if (!eh(c, "<init>", "()V")) {
            return NAO_SIMULADO;
        }
        const u4 arr = vm.novoArray(T_CHAR, CLASSE_NENHUMA, 0u, cap);
        if (arr == REFERENCIA_NULA) {
            return EXCECAO;
        }
        o.escreverCampo(sb, 0u, Value::fromReference(arr));
        o.escreverCampo(sb, 1u, Value::fromInt(0));
        if (inicial != REFERENCIA_NULA) {
            DestinoBuilder d(vm, sb);
            if (!anexarObjeto(vm, d, inicial)) {
                return EXCECAO;
            }
        }
        return FEITO;
    }
    const u4 tam = tamanhoBuilder(vm, sb);
    const u4 arr = arrayBuilder(vm, sb);
    if (eh(c, "append", nullptr) && c.n == 2u) {
        DestinoBuilder d(vm, sb);
        char tipo = c.desc[1];
        if (std::strncmp(c.desc, "(Ljava/lang/", 12) == 0) {
            tipo = 'L';
        }
        if (!anexarValor(vm, d, arg(c, 0), tipo)) {
            return EXCECAO;
        }
        c.retorno = Value::fromReference(sb);
        return FEITO;
    }
    if (eh(c, "toString", "()Ljava/lang/String;")) {
        return retornarString(c, stringDeBuilder(vm, sb));
    }
    if (eh(c, "length", "()I")) {
        c.retorno = Value::fromInt(static_cast<std::int32_t>(tam));
        return FEITO;
    }
    if (eh(c, "charAt", "(I)C") || eh(c, "setCharAt", "(IC)V") || eh(c, "deleteCharAt", nullptr)) {
        const std::int32_t i = arg(c, 0).asInt();
        if (i < 0 || static_cast<u4>(i) >= tam) {
            vm.lancarExcecao("java/lang/StringIndexOutOfBoundsException", nullptr);
            return EXCECAO;
        }
        const u4 k = static_cast<u4>(i);
        if (eh(c, "charAt", nullptr)) {
            c.retorno = Value::fromInt(o.lerChar(arr, k));
        } else if (eh(c, "setCharAt", nullptr)) {
            o.escreverChar(arr, k, static_cast<u2>(static_cast<u4>(arg(c, 1).asInt()) & 0xFFFFu));
        } else {
            for (u4 j = k; j + 1u < tam; ++j) {
                o.escreverChar(arr, j, o.lerChar(arr, j + 1u));
            }
            o.escreverCampo(sb, 1u, Value::fromInt(static_cast<std::int32_t>(tam - 1u)));
            c.retorno = Value::fromReference(sb);
        }
        return FEITO;
    }
    if (eh(c, "reverse", nullptr)) {
        for (u4 i = 0; i < tam / 2u; ++i) {
            const u2 x = o.lerChar(arr, i);
            o.escreverChar(arr, i, o.lerChar(arr, tam - 1u - i));
            o.escreverChar(arr, tam - 1u - i, x);
        }
        c.retorno = Value::fromReference(sb);
        return FEITO;
    }
    if (eh(c, "setLength", "(I)V")) {
        const std::int32_t novo = arg(c, 0).asInt();
        if (novo < 0) {
            vm.lancarExcecao("java/lang/StringIndexOutOfBoundsException", nullptr);
            return EXCECAO;
        }
        if (static_cast<u4>(novo) > tam) {
            if (!garantirCapacidade(vm, sb, static_cast<u4>(novo) - tam)) {
                return EXCECAO;
            }
            const u4 a2 = arrayBuilder(vm, sb);
            for (u4 i = tam; i < static_cast<u4>(novo); ++i) {
                o.escreverChar(a2, i, 0u);
            }
        }
        o.escreverCampo(sb, 1u, Value::fromInt(novo));
        return FEITO;
    }
    if (std::strcmp(c.nome, "insert") == 0 && c.n == 3u && std::strncmp(c.desc, "(ILjava/lang/String;)", 21) == 0) {
        const std::int32_t pos = arg(c, 0).asInt();
        if (pos < 0 || static_cast<u4>(pos) > tam) {
            vm.lancarExcecao("java/lang/StringIndexOutOfBoundsException", nullptr);
            return EXCECAO;
        }
        // monta "fim" num builder temporário: texto[pos..] ; trunca e acrescenta valor + fim
        const u4 resto = novoBuilder(vm);
        if (resto == REFERENCIA_NULA) {
            return EXCECAO;
        }
        DestinoBuilder dr(vm, resto);
        if (!anexarArray(vm, dr, arr, static_cast<u4>(pos), tam)) {
            return EXCECAO;
        }
        o.escreverCampo(sb, 1u, Value::fromInt(pos));
        DestinoBuilder d(vm, sb);
        if (!anexarObjeto(vm, d, arg(c, 1).asReference()) ||
            !anexarArray(vm, d, arrayBuilder(vm, resto), 0u, tamanhoBuilder(vm, resto))) {
            return EXCECAO;
        }
        c.retorno = Value::fromReference(sb);
        return FEITO;
    }
    return NAO_SIMULADO;
}

/**
 * @brief Métodos de java/lang/Throwable e subclasses (inclusive exceções do usuário).
 * @param[in,out] c chamada.
 * @return resultado.
 * @details Construtores (com e sem mensagem/causa), getMessage, getLocalizedMessage,
 * toString, printStackTrace.
 */
Resultado tratarThrowable(Chamada& c) {
    Interpretador& vm = *c.vm;
    const u4 t = eu(c);
    if (eh(c, "<init>", nullptr)) {
        u4 msg = REFERENCIA_NULA;
        if (eh(c, "<init>", "(Ljava/lang/String;)V") || eh(c, "<init>", "(Ljava/lang/String;Ljava/lang/Throwable;)V")) {
            msg = arg(c, 0).asReference();
        } else if (eh(c, "<init>", "(Ljava/lang/Throwable;)V")) {
            const u4 causa = arg(c, 0).asReference();
            if (causa != REFERENCIA_NULA) {
                msg = stringDeValor(vm, arg(c, 0), 'L');
                if (msg == REFERENCIA_NULA) {
                    return EXCECAO;
                }
            }
        } else if (!eh(c, "<init>", "()V")) {
            return NAO_SIMULADO;
        }
        vm.objetos().escreverCampo(t, 0u, Value::fromReference(msg));
        return FEITO;
    }
    if (eh(c, "getMessage", "()Ljava/lang/String;") || eh(c, "getLocalizedMessage", "()Ljava/lang/String;")) {
        c.retorno = vm.objetos().lerCampo(t, 0u, 'L');
        return FEITO;
    }
    if (eh(c, "toString", "()Ljava/lang/String;")) {
        const u4 sb = novoBuilder(vm);
        if (sb == REFERENCIA_NULA) {
            return EXCECAO;
        }
        DestinoBuilder d(vm, sb);
        if (!anexarNomeClasse(d, vm.metodos().classe(vm.objetos().classeDe(t)).nome)) {
            return EXCECAO;
        }
        const u4 msg = vm.objetos().lerCampo(t, 0u, 'L').asReference();
        if (msg != REFERENCIA_NULA && (!d.ascii(": ") || !anexarString(vm, d, msg))) {
            return EXCECAO;
        }
        return retornarString(c, stringDeBuilder(vm, sb));
    }
    if (eh(c, "printStackTrace", "()V")) {
        std::fflush(stdout);
        DestinoArquivo d(stderr);
        if (!anexarObjeto(vm, d, t)) {
            return EXCECAO;
        }
        std::fputc('\n', stderr);
        std::fflush(stderr);
        return FEITO;
    }
    return NAO_SIMULADO;
}

/**
 * @brief Métodos de instância das classes empacotadoras (Integer, Long, Double...).
 * @param[in,out] c chamada.
 * @param[in] base nome interno da classe empacotadora.
 * @return resultado.
 * @details xxxValue(), toString(), hashCode(), equals(), compareTo().
 */
Resultado tratarEmpacotadora(Chamada& c, const char* base) {
    Interpretador& vm = *c.vm;
    char tipo = 'I';
    if (std::strcmp(base, "java/lang/Long") == 0) tipo = 'J';
    else if (std::strcmp(base, "java/lang/Double") == 0) tipo = 'D';
    else if (std::strcmp(base, "java/lang/Float") == 0) tipo = 'F';
    else if (std::strcmp(base, "java/lang/Character") == 0) tipo = 'C';
    else if (std::strcmp(base, "java/lang/Boolean") == 0) tipo = 'Z';
    const Value v = vm.objetos().lerCampo(eu(c), 0u, tipo);
    double d = 0.0;
    switch (v.type()) {
    case Value::LONG: d = static_cast<double>(v.asLong()); break;
    case Value::FLOAT: d = static_cast<double>(v.asFloat()); break;
    case Value::DOUBLE: d = v.asDouble(); break;
    default: d = static_cast<double>(v.asInt()); break;
    }
    const bool inteiro = (v.type() == Value::INT || v.type() == Value::LONG);
    const std::int64_t l = (v.type() == Value::LONG) ? v.asLong()
                           : (v.type() == Value::INT) ? static_cast<std::int64_t>(v.asInt())
                                                      : 0;
    if (eh(c, "intValue", "()I") || eh(c, "shortValue", "()S") || eh(c, "byteValue", "()B") ||
        eh(c, "charValue", "()C") || eh(c, "booleanValue", "()Z")) {
        if (inteiro) {
            c.retorno = Value::fromInt(static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::uint64_t>(l))));
        } else {
            c.retorno = Value::fromInt(d != d ? 0 : d >= 2147483647.0 ? 2147483647 : d <= -2147483648.0 ? (-2147483647 - 1) : static_cast<std::int32_t>(d));
        }
        if (eh(c, "shortValue", nullptr)) c.retorno = Value::fromInt(static_cast<std::int16_t>(static_cast<std::uint16_t>(static_cast<std::uint32_t>(c.retorno.asInt()) & 0xFFFFu)));
        if (eh(c, "byteValue", nullptr)) c.retorno = Value::fromInt(static_cast<std::int8_t>(static_cast<std::uint8_t>(static_cast<std::uint32_t>(c.retorno.asInt()) & 0xFFu)));
        return FEITO;
    }
    if (eh(c, "longValue", "()J")) {
        c.retorno = Value::fromLong(inteiro ? l : (d != d ? 0 : d >= 9223372036854775807.0 ? INT64_MAX : d <= -9223372036854775808.0 ? INT64_MIN : static_cast<std::int64_t>(d)));
        return FEITO;
    }
    if (eh(c, "doubleValue", "()D")) {
        c.retorno = Value::fromDouble(d);
        return FEITO;
    }
    if (eh(c, "floatValue", "()F")) {
        c.retorno = Value::fromFloat(static_cast<float>(d));
        return FEITO;
    }
    if (eh(c, "toString", "()Ljava/lang/String;")) {
        return retornarString(c, stringDeValor(vm, v, tipo));
    }
    if (eh(c, "hashCode", "()I")) {
        c.retorno = Value::fromInt(static_cast<std::int32_t>(static_cast<std::uint32_t>(v.bits() ^ (v.bits() >> 32))));
        return FEITO;
    }
    if (eh(c, "equals", "(Ljava/lang/Object;)Z")) {
        const u4 outro = arg(c, 0).asReference();
        bool igual = false;
        if (outro != REFERENCIA_NULA && !vm.objetos().ehArray(outro) &&
            vm.objetos().classeDe(outro) == vm.objetos().classeDe(eu(c))) {
            igual = vm.objetos().lerCampo(outro, 0u, tipo).bits() == v.bits();
        }
        c.retorno = Value::fromInt(igual ? 1 : 0);
        return FEITO;
    }
    if (std::strcmp(c.nome, "compareTo") == 0 && c.n == 2u) {
        const u4 outro = arg(c, 0).asReference();
        if (!vm.exigirNaoNulo(outro)) {
            return EXCECAO;
        }
        const Value w = vm.objetos().lerCampo(outro, 0u, tipo);
        int r = 0;
        if (inteiro) {
            const std::int64_t m = (w.type() == Value::LONG) ? w.asLong() : static_cast<std::int64_t>(w.asInt());
            r = (l < m) ? -1 : (l > m ? 1 : 0);
        } else {
            const double e = (w.type() == Value::FLOAT) ? static_cast<double>(w.asFloat()) : w.asDouble();
            r = (d < e) ? -1 : (d > e ? 1 : 0);
        }
        c.retorno = Value::fromInt(r);
        return FEITO;
    }
    return NAO_SIMULADO;
}

/**
 * @brief Métodos estáticos das empacotadoras (valueOf, parseXxx, toString, Character.isXxx).
 * @param[in,out] c chamada.
 * @return resultado.
 * @details parseInt/parseLong/parseDouble/parseFloat lançam NumberFormatException.
 */
Resultado tratarEmpacotadoraEstatico(Chamada& c) {
    Interpretador& vm = *c.vm;
    const char* k = c.classe;
    const bool ehInteger = std::strcmp(k, "java/lang/Integer") == 0;
    const bool ehLong = std::strcmp(k, "java/lang/Long") == 0;
    const bool ehDouble = std::strcmp(k, "java/lang/Double") == 0;
    const bool ehFloat = std::strcmp(k, "java/lang/Float") == 0;
    const bool ehChar = std::strcmp(k, "java/lang/Character") == 0;
    if (eh(c, "valueOf", nullptr) && c.n == 1u && c.desc[1] != 'L') {
        return retornarString(c, empacotar(vm, k, c.args[0]));
    }
    if (eh(c, "toString", nullptr) && c.n == 1u) {
        return retornarString(c, stringDeValor(vm, c.args[0], c.desc[1]));
    }
    if ((ehInteger || ehLong) &&
        (eh(c, "parseInt", "(Ljava/lang/String;)I") || eh(c, "parseLong", "(Ljava/lang/String;)J") ||
         eh(c, "valueOf", "(Ljava/lang/String;)Ljava/lang/Integer;") || eh(c, "valueOf", "(Ljava/lang/String;)Ljava/lang/Long;"))) {
        const u4 s = c.args[0].asReference();
        char texto[64];
        long long r = 0;
        const long long mn = ehLong ? INT64_MIN : -2147483647LL - 1;
        const long long mx = ehLong ? INT64_MAX : 2147483647LL;
        if (s == REFERENCIA_NULA || !stringParaAscii(vm, s, texto, sizeof(texto)) || !lerInteiro(texto, mn, mx, r)) {
            erroNumero(vm, s);
            return EXCECAO;
        }
        const Value v = ehLong ? Value::fromLong(r) : Value::fromInt(static_cast<std::int32_t>(r));
        if (eh(c, "valueOf", nullptr)) {
            return retornarString(c, empacotar(vm, k, v));
        }
        c.retorno = v;
        return FEITO;
    }
    if ((ehDouble || ehFloat) && (eh(c, "parseDouble", "(Ljava/lang/String;)D") || eh(c, "parseFloat", "(Ljava/lang/String;)F"))) {
        const u4 s = c.args[0].asReference();
        char texto[64];
        char* fim = nullptr;
        if (s == REFERENCIA_NULA || !stringParaAscii(vm, s, texto, sizeof(texto))) {
            erroNumero(vm, s);
            return EXCECAO;
        }
        const double d = std::strtod(texto, &fim);
        if (fim == texto || *fim != '\0') {
            erroNumero(vm, s);
            return EXCECAO;
        }
        c.retorno = ehDouble ? Value::fromDouble(d) : Value::fromFloat(static_cast<float>(d));
        return FEITO;
    }
    if (ehInteger && (eh(c, "toBinaryString", "(I)Ljava/lang/String;") || eh(c, "toHexString", "(I)Ljava/lang/String;") ||
                      eh(c, "toOctalString", "(I)Ljava/lang/String;"))) {
        const u4 v = static_cast<u4>(c.args[0].asInt());
        char buf[40];
        if (eh(c, "toHexString", nullptr)) {
            std::snprintf(buf, sizeof(buf), "%lx", static_cast<unsigned long>(v));
        } else if (eh(c, "toOctalString", nullptr)) {
            std::snprintf(buf, sizeof(buf), "%lo", static_cast<unsigned long>(v));
        } else {
            int p = 0;
            bool comecou = false;
            for (int b = 31; b >= 0; --b) {
                const bool um = ((v >> b) & 1u) != 0u;
                comecou = comecou || um;
                if (comecou) buf[p++] = um ? '1' : '0';
            }
            if (!comecou) buf[p++] = '0';
            buf[p] = '\0';
        }
        return retornarString(c, vm.criarString(buf, std::strlen(buf)));
    }
    if (ehChar && c.n == 1u && c.desc[1] == 'C') {
        const std::int32_t ch = c.args[0].asInt();
        const bool letra = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
        const bool digito = ch >= '0' && ch <= '9';
        if (eh(c, "isDigit", "(C)Z")) { c.retorno = Value::fromInt(digito ? 1 : 0); return FEITO; }
        if (eh(c, "isLetter", "(C)Z")) { c.retorno = Value::fromInt(letra ? 1 : 0); return FEITO; }
        if (eh(c, "isLetterOrDigit", "(C)Z")) { c.retorno = Value::fromInt(letra || digito ? 1 : 0); return FEITO; }
        if (eh(c, "isWhitespace", "(C)Z")) { c.retorno = Value::fromInt(ch == ' ' || (ch >= 9 && ch <= 13) ? 1 : 0); return FEITO; }
        if (eh(c, "isUpperCase", "(C)Z")) { c.retorno = Value::fromInt(ch >= 'A' && ch <= 'Z' ? 1 : 0); return FEITO; }
        if (eh(c, "isLowerCase", "(C)Z")) { c.retorno = Value::fromInt(ch >= 'a' && ch <= 'z' ? 1 : 0); return FEITO; }
        if (eh(c, "toUpperCase", "(C)C")) { c.retorno = Value::fromInt(ch >= 'a' && ch <= 'z' ? ch - 32 : ch); return FEITO; }
        if (eh(c, "toLowerCase", "(C)C")) { c.retorno = Value::fromInt(ch >= 'A' && ch <= 'Z' ? ch + 32 : ch); return FEITO; }
    }
    return NAO_SIMULADO;
}

/**
 * @brief Métodos estáticos de java/lang/Math.
 * @param[in,out] c chamada.
 * @return resultado.
 * @details abs, max, min (int, long, float, double), sqrt, pow, cbrt, floor, ceil, rint,
 * round, sin, cos, tan, asin, acos, atan, atan2, exp, log, log10, hypot, signum e random.
 */
Resultado tratarMath(Chamada& c) {
    const char* d = c.desc;
    if (c.n == 0u && eh(c, "random", "()D")) {
        static std::uint64_t semente = 0x2545F4914F6CDD1Dull ^ static_cast<std::uint64_t>(std::time(nullptr));
        semente ^= semente << 13;
        semente ^= semente >> 7;
        semente ^= semente << 17;
        c.retorno = Value::fromDouble(static_cast<double>(semente >> 11) / 9007199254740992.0);
        return FEITO;
    }
    if (std::strcmp(d, "(I)I") == 0 && eh(c, "abs", nullptr)) {
        const std::int32_t x = c.args[0].asInt();
        c.retorno = Value::fromInt(x < 0 ? static_cast<std::int32_t>(0u - static_cast<std::uint32_t>(x)) : x);
        return FEITO;
    }
    if (std::strcmp(d, "(J)J") == 0 && eh(c, "abs", nullptr)) {
        const std::int64_t x = c.args[0].asLong();
        c.retorno = Value::fromLong(x < 0 ? static_cast<std::int64_t>(0u - static_cast<std::uint64_t>(x)) : x);
        return FEITO;
    }
    if (std::strcmp(d, "(II)I") == 0 && (eh(c, "max", nullptr) || eh(c, "min", nullptr))) {
        const std::int32_t a = c.args[0].asInt();
        const std::int32_t b = c.args[1].asInt();
        c.retorno = Value::fromInt(eh(c, "max", nullptr) ? (a > b ? a : b) : (a < b ? a : b));
        return FEITO;
    }
    if (std::strcmp(d, "(JJ)J") == 0 && (eh(c, "max", nullptr) || eh(c, "min", nullptr))) {
        const std::int64_t a = c.args[0].asLong();
        const std::int64_t b = c.args[1].asLong();
        c.retorno = Value::fromLong(eh(c, "max", nullptr) ? (a > b ? a : b) : (a < b ? a : b));
        return FEITO;
    }
    const bool f = (d[1] == 'F');
    double x = 0.0;
    double y = 0.0;
    if (c.n >= 1u) x = f ? static_cast<double>(c.args[0].asFloat()) : (d[1] == 'D' ? c.args[0].asDouble() : 0.0);
    if (c.n >= 2u) y = f ? static_cast<double>(c.args[1].asFloat()) : (d[1] == 'D' ? c.args[1].asDouble() : 0.0);
    if (d[1] != 'F' && d[1] != 'D') {
        return NAO_SIMULADO;
    }
    double r = 0.0;
    if (eh(c, "abs", nullptr)) r = std::fabs(x);
    else if (eh(c, "max", nullptr)) r = (x != x || y != y) ? (x + y) : (x > y ? x : y);
    else if (eh(c, "min", nullptr)) r = (x != x || y != y) ? (x + y) : (x < y ? x : y);
    else if (eh(c, "sqrt", "(D)D")) r = std::sqrt(x);
    else if (eh(c, "cbrt", "(D)D")) r = std::cbrt(x);
    else if (eh(c, "pow", "(DD)D")) r = std::pow(x, y);
    else if (eh(c, "floor", "(D)D")) r = std::floor(x);
    else if (eh(c, "ceil", "(D)D")) r = std::ceil(x);
    else if (eh(c, "rint", "(D)D")) r = std::nearbyint(x);
    else if (eh(c, "sin", "(D)D")) r = std::sin(x);
    else if (eh(c, "cos", "(D)D")) r = std::cos(x);
    else if (eh(c, "tan", "(D)D")) r = std::tan(x);
    else if (eh(c, "asin", "(D)D")) r = std::asin(x);
    else if (eh(c, "acos", "(D)D")) r = std::acos(x);
    else if (eh(c, "atan", "(D)D")) r = std::atan(x);
    else if (eh(c, "atan2", "(DD)D")) r = std::atan2(x, y);
    else if (eh(c, "exp", "(D)D")) r = std::exp(x);
    else if (eh(c, "log", "(D)D")) r = std::log(x);
    else if (eh(c, "log10", "(D)D")) r = std::log10(x);
    else if (eh(c, "hypot", "(DD)D")) r = std::hypot(x, y);
    else if (eh(c, "signum", nullptr)) r = (x > 0.0) ? 1.0 : (x < 0.0 ? -1.0 : x);
    else if (eh(c, "round", "(D)J")) {
        const double t = std::floor(x + 0.5);
        c.retorno = Value::fromLong(x != x ? 0 : t >= 9223372036854775807.0 ? INT64_MAX : t <= -9223372036854775808.0 ? INT64_MIN : static_cast<std::int64_t>(t));
        return FEITO;
    } else if (eh(c, "round", "(F)I")) {
        const double t = std::floor(x + 0.5);
        c.retorno = Value::fromInt(x != x ? 0 : t >= 2147483647.0 ? 2147483647 : t <= -2147483648.0 ? (-2147483647 - 1) : static_cast<std::int32_t>(t));
        return FEITO;
    } else {
        return NAO_SIMULADO;
    }
    c.retorno = f ? Value::fromFloat(static_cast<float>(r)) : Value::fromDouble(r);
    return FEITO;
}

/**
 * @brief Métodos estáticos de java/lang/System.
 * @param[in,out] c chamada.
 * @return resultado.
 * @details exit, currentTimeMillis, nanoTime, identityHashCode e arraycopy.
 */
Resultado tratarSystem(Chamada& c) {
    Interpretador& vm = *c.vm;
    if (eh(c, "exit", "(I)V")) {
        std::fflush(stdout);
        vm.encerrar(c.args[0].asInt());
        return FEITO;
    }
    if (eh(c, "currentTimeMillis", "()J") || eh(c, "nanoTime", "()J")) {
        const std::int64_t ms = static_cast<std::int64_t>(std::time(nullptr)) * 1000 +
                                static_cast<std::int64_t>(std::clock() * 1000 / CLOCKS_PER_SEC) % 1000;
        c.retorno = Value::fromLong(eh(c, "nanoTime", nullptr) ? ms * 1000000 : ms);
        return FEITO;
    }
    if (eh(c, "identityHashCode", "(Ljava/lang/Object;)I")) {
        const u4 r = c.args[0].asReference();
        c.retorno = Value::fromInt(r == REFERENCIA_NULA ? 0 : static_cast<std::int32_t>(vm.objetos().hashIdentidade(r)));
        return FEITO;
    }
    if (eh(c, "arraycopy", "(Ljava/lang/Object;ILjava/lang/Object;II)V")) {
        const u4 src = c.args[0].asReference();
        const std::int32_t sp = c.args[1].asInt();
        const u4 dst = c.args[2].asReference();
        const std::int32_t dp = c.args[3].asInt();
        const std::int32_t len = c.args[4].asInt();
        if (!vm.exigirNaoNulo(src) || !vm.exigirNaoNulo(dst)) {
            return EXCECAO;
        }
        AreaObjetos& o = vm.objetos();
        if (!o.ehArray(src) || !o.ehArray(dst) || o.tipoElemento(src) != o.tipoElemento(dst)) {
            vm.lancarExcecao(EXC_ARRAY_STORE, "arraycopy: tipos de array incompativeis");
            return EXCECAO;
        }
        if (sp < 0 || dp < 0 || len < 0 || static_cast<std::int64_t>(sp) + len > static_cast<std::int64_t>(o.comprimento(src)) ||
            static_cast<std::int64_t>(dp) + len > static_cast<std::int64_t>(o.comprimento(dst))) {
            vm.lancarExcecao(EXC_INDICE_ARRAY, "arraycopy: last source index out of bounds");
            return EXCECAO;
        }
        const u4 n = static_cast<u4>(len);
        if (src == dst && dp > sp) {
            for (u4 i = n; i > 0u; --i) {
                o.escreverElemento(dst, static_cast<u4>(dp) + i - 1u, o.lerElemento(src, static_cast<u4>(sp) + i - 1u));
            }
        } else {
            const bool referencias = o.tipoElemento(dst) == T_REFERENCIA;
            const std::string destino = referencias ? descritorReferencia(vm, dst).substr(1u) : std::string();
            for (u4 i = 0; i < n; ++i) {
                const Value valor = o.lerElemento(src, static_cast<u4>(sp) + i);
                if (referencias && valor.asReference() != REFERENCIA_NULA &&
                    !tiposReferenciaCompativeis(vm, descritorReferencia(vm, valor.asReference()), destino)) {
                    if (!vm.excecaoPendente()) {
                        vm.lancarExcecao(EXC_ARRAY_STORE, "arraycopy: elemento incompativel");
                    }
                    return EXCECAO;
                }
                o.escreverElemento(dst, static_cast<u4>(dp) + i, valor);
            }
        }
        return FEITO;
    }
    return NAO_SIMULADO;
}

} // namespace

// ------------------------------------------------------------------ interface pública

bool DestinoTexto::ascii(const char* texto) {
    for (const char* p = texto; *p != '\0'; ++p) {
        if (!unidade(static_cast<u2>(static_cast<unsigned char>(*p)))) {
            return false;
        }
    }
    return true;
}

bool proximoCodePointUtf8(const char* s, std::size_t n, std::size_t& pos, u4& cp) {
    if (pos >= n) {
        return false;
    }
    const u1 b0 = static_cast<u1>(s[pos]);
    std::size_t extras = 0u;
    if (b0 < 0x80u) {
        cp = b0;
    } else if ((b0 & 0xE0u) == 0xC0u) {
        cp = b0 & 0x1Fu;
        extras = 1u;
    } else if ((b0 & 0xF0u) == 0xE0u) {
        cp = b0 & 0x0Fu;
        extras = 2u;
    } else if ((b0 & 0xF8u) == 0xF0u) {
        cp = b0 & 0x07u;
        extras = 3u;
    } else {
        cp = 0xFFFDu;
        ++pos;
        return true;
    }
    if (pos + extras >= n) {
        cp = 0xFFFDu;
        pos = n;
        return true;
    }
    for (std::size_t i = 1; i <= extras; ++i) {
        const u1 b = static_cast<u1>(s[pos + i]);
        if ((b & 0xC0u) != 0x80u) {
            cp = 0xFFFDu;
            pos += i;
            return true;
        }
        cp = (cp << 6) | (b & 0x3Fu);
    }
    pos += extras + 1u;
    return true;
}

bool stringIgualUtf8(Interpretador& vm, u4 ref, const char* utf8, std::size_t n) {
    const u4 arr = arrayString(vm, ref);
    const u4 tam = (arr == REFERENCIA_NULA) ? 0u : vm.objetos().comprimento(arr);
    std::size_t pos = 0u;
    u4 cp = 0u;
    u4 i = 0u;
    while (proximoCodePointUtf8(utf8, n, pos, cp)) {
        if (cp > 0xFFFFu) {
            const u4 v = cp - 0x10000u;
            if (i + 2u > tam || vm.objetos().lerChar(arr, i) != 0xD800u + (v >> 10) ||
                vm.objetos().lerChar(arr, i + 1u) != 0xDC00u + (v & 0x3FFu)) {
                return false;
            }
            i += 2u;
        } else {
            if (i >= tam || vm.objetos().lerChar(arr, i) != cp) {
                return false;
            }
            ++i;
        }
    }
    return i == tam;
}

void escreverString(Interpretador& vm, u4 ref, std::FILE* saida) {
    DestinoArquivo d(saida);
    if (ref == REFERENCIA_NULA) {
        d.ascii("null");
        return;
    }
    anexarString(vm, d, ref);
}

bool executarNativo(Interpretador& vm, Frame& f, const char* classe, const char* nome, const char* descritor,
                    TipoInvocacao tipo) {
    Chamada c;
    c.vm = &vm;
    c.classe = classe;
    c.nome = nome;
    c.desc = descritor;
    c.estatico = (tipo == INVOCA_ESTATICA);
    c.retorno = Value();

    // desempilha os argumentos (e o this)
    const std::size_t total = slotsArgumentos(descritor) + (c.estatico ? 0u : 1u);
    Value invertidos[256];
    std::size_t n = 0u;
    std::size_t slots = 0u;
    while (slots < total) {
        invertidos[n] = f.pop();
        slots += invertidos[n].slots();
        ++n;
    }
    c.n = n;
    for (std::size_t i = 0; i < n; ++i) {
        c.args[i] = invertidos[n - 1u - i];
    }

    Resultado r = NAO_SIMULADO;
    if (c.estatico) {
        if (std::strcmp(classe, "java/lang/String") == 0) r = tratarStringEstatico(c);
        else if (std::strcmp(classe, "java/lang/Math") == 0 || std::strcmp(classe, "java/lang/StrictMath") == 0) r = tratarMath(c);
        else if (std::strcmp(classe, "java/lang/System") == 0) r = tratarSystem(c);
        else r = tratarEmpacotadoraEstatico(c);
    } else {
        const u4 receptor = c.args[0].asReference();
        const char* base = vm.objetos().ehArray(receptor) ? "java/lang/Object"
                                                           : baseSintetica(vm, vm.objetos().classeDe(receptor));
        if (std::strcmp(base, "java/lang/String") == 0) r = tratarString(c);
        else if (std::strcmp(base, "java/lang/StringBuilder") == 0 || std::strcmp(base, "java/lang/StringBuffer") == 0) r = tratarBuilder(c);
        else if (std::strcmp(base, "java/io/PrintStream") == 0) r = tratarPrintStream(c);
        else if (instancia(vm, receptor, "java/lang/Throwable")) r = tratarThrowable(c);
        else if (std::strcmp(base, "java/lang/Integer") == 0 || std::strcmp(base, "java/lang/Long") == 0 ||
                 std::strcmp(base, "java/lang/Double") == 0 || std::strcmp(base, "java/lang/Float") == 0 ||
                 std::strcmp(base, "java/lang/Short") == 0 || std::strcmp(base, "java/lang/Byte") == 0 ||
                 std::strcmp(base, "java/lang/Character") == 0 || std::strcmp(base, "java/lang/Boolean") == 0) {
            r = tratarEmpacotadora(c, base);
        }
        if (r == NAO_SIMULADO) {
            r = tratarObject(c);
        }
    }

    if (r == NAO_SIMULADO) {
        // devolve os argumentos à pilha: o chamador decide o erro
        for (std::size_t i = 0; i < n; ++i) {
            f.push(c.args[i]);
        }
        return false;
    }
    if (r == FEITO && tipoRetorno(descritor) != 'V' && !vm.excecaoPendente()) {
        if (c.retorno.type() == Value::TOP) {
            throw ErroExecucao(std::string("metodo simulado sem valor de retorno: ") + classe + "." + nome + descritor);
        }
        vm.pilha().current().push(c.retorno);
    }
    return true;
}

} // namespace jvm
