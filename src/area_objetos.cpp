/**
 * @file area_objetos.cpp
 * @brief Implementação da área de objetos em arquivo.
 */
#include "area_objetos.hpp"

#include <cstdio>
#include <string>

namespace jvm {

AreaObjetos::AreaObjetos() : mem_(nullptr), criados_(0u) {}

void AreaObjetos::iniciar(ArquivoMemoria* mem) {
    mem_ = mem;
    criados_ = 0u;
}

/**
 * @brief Grava um u4 big-endian num buffer.
 * @param[out] b destino (4 bytes).
 * @param[in] v valor.
 * @details Auxiliar dos cabeçalhos.
 */
static void poeU4(u1* b, u4 v) {
    b[0] = static_cast<u1>(v >> 24);
    b[1] = static_cast<u1>((v >> 16) & 0xFFu);
    b[2] = static_cast<u1>((v >> 8) & 0xFFu);
    b[3] = static_cast<u1>(v & 0xFFu);
}

/**
 * @brief Lê um u4 big-endian de um buffer.
 * @param[in] b origem (4 bytes).
 * @return o valor.
 * @details Auxiliar dos cabeçalhos.
 */
static u4 tiraU4(const u1* b) {
    return (static_cast<u4>(b[0]) << 24) | (static_cast<u4>(b[1]) << 16) |
           (static_cast<u4>(b[2]) << 8) | static_cast<u4>(b[3]);
}

/**
 * @brief Hash de identidade derivado do offset (embaralhado para parecer com o do Java).
 * @param[in] ref offset do objeto.
 * @return valor de 31 bits.
 * @details Função de mistura de inteiros (variação do "murmur finalizer").
 */
static u4 misturar(u4 ref) {
    u4 h = ref * 0x9E3779B1u;
    h ^= h >> 15;
    h *= 0x85EBCA77u;
    h ^= h >> 13;
    return h & 0x7FFFFFFFu;
}

u4 AreaObjetos::novoObjeto(u2 classe, u2 slots) {
    const u4 tamanho = TAM_CABECALHO_OBJETO + static_cast<u4>(slots) * TAM_SLOT;
    u4 ref = 0u;
    if (!mem_->alocar(tamanho, ref)) {
        return REFERENCIA_NULA;
    }
    u1 h[TAM_CABECALHO_OBJETO] = {0};
    h[0] = MARCA_OBJETO;
    h[2] = static_cast<u1>(classe >> 8);
    h[3] = static_cast<u1>(classe & 0xFFu);
    poeU4(h + 4, slots);
    poeU4(h + 8, misturar(ref));
    mem_->escrever(ref, h, TAM_CABECALHO_OBJETO);
    ++criados_;
    return ref;
}

u4 AreaObjetos::novoArray(u1 tipoElemento, u2 classeElemento, u1 dimensoesElemento, u4 comprimento) {
    const u4 tam = tamanhoElemento(tipoElemento);
    if (comprimento > (0x7FFFFFFFu - TAM_CABECALHO_OBJETO) / tam) {
        return REFERENCIA_NULA;
    }
    u4 ref = 0u;
    if (!mem_->alocar(TAM_CABECALHO_OBJETO + comprimento * tam, ref)) {
        return REFERENCIA_NULA;
    }
    u1 h[TAM_CABECALHO_OBJETO] = {0};
    h[0] = MARCA_ARRAY;
    h[1] = tipoElemento;
    h[2] = static_cast<u1>(classeElemento >> 8);
    h[3] = static_cast<u1>(classeElemento & 0xFFu);
    poeU4(h + 4, comprimento);
    poeU4(h + 8, misturar(ref));
    h[14] = tipoElemento;
    h[15] = dimensoesElemento;
    mem_->escrever(ref, h, TAM_CABECALHO_OBJETO);
    ++criados_;
    return ref;
}

bool AreaObjetos::valida(u4 ref) {
    if (ref == REFERENCIA_NULA || mem_ == nullptr || ref >= mem_->usado() ||
        mem_->usado() - ref < TAM_CABECALHO_OBJETO) {
        return false;
    }
    const u1 marca = mem_->lerU1(ref);
    return marca == MARCA_OBJETO || marca == MARCA_ARRAY;
}

void AreaObjetos::cabecalho(u4 ref, u1* h) {
    if (!valida(ref)) {
        char msg[80];
        std::snprintf(msg, sizeof(msg), "referencia invalida (0x%08lX)", static_cast<unsigned long>(ref));
        throw ErroExecucao(msg);
    }
    mem_->ler(ref, h, TAM_CABECALHO_OBJETO);
}

bool AreaObjetos::ehArray(u4 ref) {
    u1 h[TAM_CABECALHO_OBJETO];
    cabecalho(ref, h);
    return h[0] == MARCA_ARRAY;
}

u2 AreaObjetos::classeDe(u4 ref) {
    u1 h[TAM_CABECALHO_OBJETO];
    cabecalho(ref, h);
    return static_cast<u2>((h[2] << 8) | h[3]);
}

void AreaObjetos::dadosArray(u4 ref, u1& tipo, u4& comp) {
    u1 h[TAM_CABECALHO_OBJETO];
    cabecalho(ref, h);
    if (h[0] != MARCA_ARRAY) {
        throw ErroExecucao("operacao de array sobre um objeto que nao e array");
    }
    tipo = h[1];
    comp = tiraU4(h + 4);
}

u1 AreaObjetos::tipoElemento(u4 ref) {
    u1 tipo = 0u;
    u4 comp = 0u;
    dadosArray(ref, tipo, comp);
    return tipo;
}

u1 AreaObjetos::dimensoesElemento(u4 ref) {
    u1 h[TAM_CABECALHO_OBJETO];
    cabecalho(ref, h);
    if (h[0] != MARCA_ARRAY) {
        throw ErroExecucao("operacao de array sobre um objeto que nao e array");
    }
    return h[15];
}

u1 AreaObjetos::tipoBase(u4 ref) {
    u1 h[TAM_CABECALHO_OBJETO];
    cabecalho(ref, h);
    if (h[0] != MARCA_ARRAY) {
        throw ErroExecucao("operacao de array sobre um objeto que nao e array");
    }
    return h[14];
}

void AreaObjetos::definirTipoBase(u4 ref, u1 tipo) {
    if (!ehArray(ref)) {
        throw ErroExecucao("operacao de array sobre um objeto que nao e array");
    }
    mem_->escreverU1(ref + 14u, tipo);
}

u4 AreaObjetos::comprimento(u4 ref) {
    u1 tipo = 0u;
    u4 comp = 0u;
    dadosArray(ref, tipo, comp);
    return comp;
}

u4 AreaObjetos::hashIdentidade(u4 ref) {
    u1 h[TAM_CABECALHO_OBJETO];
    cabecalho(ref, h);
    return tiraU4(h + 8);
}

Value AreaObjetos::lerCampo(u4 ref, u2 slot, char tipoDescritor) {
    u1 h[TAM_CABECALHO_OBJETO];
    cabecalho(ref, h);
    const u4 slots = tiraU4(h + 4);
    if (h[0] != MARCA_OBJETO || slot >= slots) {
        throw ErroExecucao("leitura de campo inexistente no objeto");
    }
    const u4 off = ref + TAM_CABECALHO_OBJETO + static_cast<u4>(slot) * TAM_SLOT;
    if (mem_->lerU1(off) == static_cast<u1>(Value::TOP)) {
        switch (tipoDescritor) {
        case 'J': return Value::fromLong(0);
        case 'F': return Value::fromFloat(0.0f);
        case 'D': return Value::fromDouble(0.0);
        case 'L':
        case '[': return Value::fromReference(REFERENCIA_NULA);
        default: return Value::fromInt(0);
        }
    }
    return lerValorSlots(*mem_, off, slots - slot);
}

void AreaObjetos::escreverCampo(u4 ref, u2 slot, const Value& v) {
    u1 h[TAM_CABECALHO_OBJETO];
    cabecalho(ref, h);
    const u4 slots = tiraU4(h + 4);
    if (h[0] != MARCA_OBJETO || static_cast<u4>(slot) + v.slots() > slots) {
        throw ErroExecucao("escrita de campo inexistente no objeto");
    }
    gravarValorSlots(*mem_, ref + TAM_CABECALHO_OBJETO + static_cast<u4>(slot) * TAM_SLOT, v);
}

Value AreaObjetos::lerElemento(u4 ref, u4 indice) {
    u1 tipo = 0u;
    u4 comp = 0u;
    dadosArray(ref, tipo, comp);
    if (indice >= comp) {
        throw ErroExecucao("indice de array fora dos limites");
    }
    const u4 tam = tamanhoElemento(tipo);
    const u4 off = ref + TAM_CABECALHO_OBJETO + indice * tam;
    switch (tipo) {
    case T_BOOLEAN:
    case T_BYTE:
        return Value::fromInt(static_cast<std::int8_t>(mem_->lerU1(off)));
    case T_CHAR:
        return Value::fromInt(static_cast<std::int32_t>(mem_->lerU2(off)));
    case T_SHORT:
        return Value::fromInt(static_cast<std::int16_t>(mem_->lerU2(off)));
    case T_INT:
        return Value::fromInt(static_cast<std::int32_t>(mem_->lerU4(off)));
    case T_FLOAT:
        return Value::fromBits(Value::FLOAT, mem_->lerU4(off));
    case T_LONG:
        return Value::fromBits(Value::LONG, mem_->lerU8(off));
    case T_DOUBLE:
        return Value::fromBits(Value::DOUBLE, mem_->lerU8(off));
    default:
        return Value::fromReference(mem_->lerU4(off));
    }
}

void AreaObjetos::escreverElemento(u4 ref, u4 indice, const Value& v) {
    u1 tipo = 0u;
    u4 comp = 0u;
    dadosArray(ref, tipo, comp);
    if (indice >= comp) {
        throw ErroExecucao("indice de array fora dos limites");
    }
    const u4 tam = tamanhoElemento(tipo);
    const u4 off = ref + TAM_CABECALHO_OBJETO + indice * tam;
    switch (tipo) {
    case T_BOOLEAN:
    case T_BYTE:
        mem_->escreverU1(off, static_cast<u1>(static_cast<u4>(v.asInt()) & 0xFFu));
        break;
    case T_CHAR:
    case T_SHORT:
        mem_->escreverU2(off, static_cast<u2>(static_cast<u4>(v.asInt()) & 0xFFFFu));
        break;
    case T_INT:
        mem_->escreverU4(off, static_cast<u4>(v.asInt()));
        break;
    case T_FLOAT:
        (void)v.asFloat();
        mem_->escreverU4(off, static_cast<u4>(v.bits()));
        break;
    case T_LONG:
        (void)v.asLong();
        mem_->escreverU8(off, v.bits());
        break;
    case T_DOUBLE:
        (void)v.asDouble();
        mem_->escreverU8(off, v.bits());
        break;
    default:
        mem_->escreverU4(off, v.asReference());
        break;
    }
}

u2 AreaObjetos::lerChar(u4 ref, u4 indice) {
    u1 tipo = 0u;
    u4 comp = 0u;
    dadosArray(ref, tipo, comp);
    if (indice >= comp || tamanhoElemento(tipo) != 2u) {
        throw ErroExecucao("leitura de char invalida");
    }
    return mem_->lerU2(ref + TAM_CABECALHO_OBJETO + indice * 2u);
}

void AreaObjetos::escreverChar(u4 ref, u4 indice, u2 c) {
    u1 tipo = 0u;
    u4 comp = 0u;
    dadosArray(ref, tipo, comp);
    if (indice >= comp || tamanhoElemento(tipo) != 2u) {
        throw ErroExecucao("escrita de char invalida");
    }
    mem_->escreverU2(ref + TAM_CABECALHO_OBJETO + indice * 2u, c);
}

u4 AreaObjetos::tamanhoElemento(u1 tipo) {
    switch (tipo) {
    case T_BOOLEAN:
    case T_BYTE: return 1u;
    case T_CHAR:
    case T_SHORT: return 2u;
    case T_INT:
    case T_FLOAT:
    case T_REFERENCIA: return 4u;
    case T_LONG:
    case T_DOUBLE: return 8u;
    default: break;
    }
    throw ErroExecucao("tipo de elemento de array invalido");
}

u1 AreaObjetos::tipoDeDescritor(char c) {
    switch (c) {
    case 'Z': return T_BOOLEAN;
    case 'C': return T_CHAR;
    case 'F': return T_FLOAT;
    case 'D': return T_DOUBLE;
    case 'B': return T_BYTE;
    case 'S': return T_SHORT;
    case 'I': return T_INT;
    case 'J': return T_LONG;
    case 'L':
    case '[': return T_REFERENCIA;
    default: return 0u;
    }
}

char AreaObjetos::descritorDeTipo(u1 tipo) {
    switch (tipo) {
    case T_BOOLEAN: return 'Z';
    case T_CHAR: return 'C';
    case T_FLOAT: return 'F';
    case T_DOUBLE: return 'D';
    case T_BYTE: return 'B';
    case T_SHORT: return 'S';
    case T_INT: return 'I';
    case T_LONG: return 'J';
    default: return 'L';
    }
}

unsigned long AreaObjetos::quantidadeCriados() const {
    return criados_;
}

} // namespace jvm
