/**
 * @file frame.cpp
 * @brief Implementação de Frame e FrameStack sobre o arquivo da pilha de frames.
 *
 * Baseada no protótipo de Henrique França (contribuicao_frame_jvm/src/frame.cpp): as regras
 * de limites, de slots de long/double e de invalidação de locais são as mesmas; o
 * armazenamento passou de std::vector para o arquivo (ArquivoMemoria).
 */
#include "frame.hpp"

#include <cstdio>
#include <string>

namespace jvm {

/** @brief Marca gravada no cabeçalho de cada frame ('FRAM'). */
static const u4 MARCA_FRAME = 0x4652414Du;

/**
 * @brief Lança ErroExecucao com uma mensagem e um número.
 * @param[in] msg texto.
 * @param[in] n número acrescentado à mensagem.
 * @details Atalho para as mensagens de limite do frame.
 */
static void erroFrame(const char* msg, unsigned long n) {
    char buf[200];
    std::snprintf(buf, sizeof(buf), "%s (%lu)", msg, n);
    throw ErroExecucao(buf);
}

Value lerValorSlots(ArquivoMemoria& mem, u4 offset, std::size_t limiteSlots) {
    if (limiteSlots == 0u) {
        throw ErroExecucao("leitura de slot inexistente");
    }
    u1 b[16];
    const bool dois = limiteSlots >= 2u;
    mem.ler(offset, b, dois ? 16u : 8u);
    const u1 tag = b[0];
    const u4 alto = (static_cast<u4>(b[4]) << 24) | (static_cast<u4>(b[5]) << 16) |
                    (static_cast<u4>(b[6]) << 8) | static_cast<u4>(b[7]);
    if (tag == SLOT_CONTINUACAO) {
        throw ErroExecucao("leitura da segunda metade de um long/double");
    }
    if (tag > static_cast<u1>(Value::RETURN_ADDRESS)) {
        erroFrame("tag de slot invalida", tag);
    }
    const Value::Type tipo = static_cast<Value::Type>(tag);
    if (tipo == Value::LONG || tipo == Value::DOUBLE) {
        if (!dois || b[8] != SLOT_CONTINUACAO) {
            throw ErroExecucao("valor categoria 2 inconsistente (segunda metade ausente)");
        }
        const u4 baixo = (static_cast<u4>(b[12]) << 24) | (static_cast<u4>(b[13]) << 16) |
                         (static_cast<u4>(b[14]) << 8) | static_cast<u4>(b[15]);
        return Value::fromBits(tipo, (static_cast<std::uint64_t>(alto) << 32) | baixo);
    }
    return Value::fromBits(tipo, alto);
}

void gravarValorSlots(ArquivoMemoria& mem, u4 offset, const Value& v) {
    u1 b[16] = {0};
    const std::uint64_t bits = v.bits();
    u4 primeiro = static_cast<u4>(bits & 0xFFFFFFFFu);
    u4 segundo = 0u;
    if (v.isCategory2()) {
        primeiro = static_cast<u4>(bits >> 32);
        segundo = static_cast<u4>(bits & 0xFFFFFFFFu);
    }
    b[0] = static_cast<u1>(v.type());
    b[4] = static_cast<u1>(primeiro >> 24);
    b[5] = static_cast<u1>((primeiro >> 16) & 0xFFu);
    b[6] = static_cast<u1>((primeiro >> 8) & 0xFFu);
    b[7] = static_cast<u1>(primeiro & 0xFFu);
    if (v.isCategory2()) {
        b[8] = SLOT_CONTINUACAO;
        b[12] = static_cast<u1>(segundo >> 24);
        b[13] = static_cast<u1>((segundo >> 16) & 0xFFu);
        b[14] = static_cast<u1>((segundo >> 8) & 0xFFu);
        b[15] = static_cast<u1>(segundo & 0xFFu);
        mem.escrever(offset, b, 16u);
    } else {
        mem.escrever(offset, b, 8u);
    }
}

// ---------------------------------------------------------------------------------- Frame

Frame::Frame()
    : mem_(nullptr), base_(0u), classe_(0u), metodo_(0u), codigo_(nullptr), tamCodigo_(0u),
      pc_(0u), pcInstrucao_(0u), maxLocals_(0u), maxStack_(0u), sp_(0u) {}

std::size_t Frame::pc() const {
    return pc_;
}

void Frame::setPc(std::size_t newPc) {
    if (newPc >= tamCodigo_) {
        erroFrame("pc fora do bytecode", static_cast<unsigned long>(newPc));
    }
    pc_ = static_cast<u4>(newPc);
}

std::size_t Frame::pcInstrucao() const {
    return pcInstrucao_;
}

void Frame::iniciarInstrucao() {
    pcInstrucao_ = pc_;
}

void Frame::desviar(std::int32_t deslocamento) {
    const std::int64_t destino = static_cast<std::int64_t>(pcInstrucao_) + deslocamento;
    if (destino < 0 || destino >= static_cast<std::int64_t>(tamCodigo_)) {
        erroFrame("destino de desvio fora do bytecode", static_cast<unsigned long>(destino));
    }
    pc_ = static_cast<u4>(destino);
}

void Frame::alinhar4() {
    while ((pc_ & 3u) != 0u) {
        ++pc_;
    }
}

std::size_t Frame::codeSize() const {
    return tamCodigo_;
}

std::uint8_t Frame::readU1() {
    if (pc_ >= tamCodigo_) {
        throw ErroExecucao("fim inesperado do bytecode");
    }
    return codigo_[pc_++];
}

std::int8_t Frame::readS1() {
    return static_cast<std::int8_t>(readU1());
}

std::uint16_t Frame::readU2() {
    if (tamCodigo_ - pc_ < 2u || pc_ > tamCodigo_) {
        throw ErroExecucao("operando u2 truncado");
    }
    const std::uint16_t v = static_cast<std::uint16_t>((static_cast<std::uint16_t>(codigo_[pc_]) << 8) |
                                                       static_cast<std::uint16_t>(codigo_[pc_ + 1u]));
    pc_ += 2u;
    return v;
}

std::int16_t Frame::readS2() {
    return static_cast<std::int16_t>(readU2());
}

std::int32_t Frame::readS4() {
    if (pc_ > tamCodigo_ || tamCodigo_ - pc_ < 4u) {
        throw ErroExecucao("operando s4 truncado");
    }
    const u4 v = (static_cast<u4>(codigo_[pc_]) << 24) | (static_cast<u4>(codigo_[pc_ + 1u]) << 16) |
                 (static_cast<u4>(codigo_[pc_ + 2u]) << 8) | static_cast<u4>(codigo_[pc_ + 3u]);
    pc_ += 4u;
    return static_cast<std::int32_t>(v);
}

u4 Frame::localOffset(std::size_t i) const {
    return base_ + TAM_CABECALHO_FRAME + static_cast<u4>(i) * TAM_SLOT;
}

u4 Frame::stackOffset(std::size_t i) const {
    return base_ + TAM_CABECALHO_FRAME + (static_cast<u4>(maxLocals_) + static_cast<u4>(i)) * TAM_SLOT;
}

void Frame::push(const Value& value) {
    if (mem_ == nullptr) {
        throw ErroExecucao("push sem frame");
    }
    if (value.type() == Value::TOP) {
        throw ErroExecucao("nao e permitido empilhar TOP");
    }
    const std::size_t slots = value.slots();
    if (slots > static_cast<std::size_t>(maxStack_ - sp_)) {
        erroFrame("max_stack excedido", maxStack_);
    }
    gravarValorSlots(*mem_, stackOffset(sp_), value);
    sp_ = static_cast<u2>(sp_ + slots);
}

Value Frame::pop() {
    if (sp_ == 0u) {
        throw ErroExecucao("pilha de operandos vazia");
    }
    const u1 tagTopo = mem_->lerU1(stackOffset(sp_ - 1u));
    if (tagTopo == SLOT_CONTINUACAO) {
        if (sp_ < 2u) {
            throw ErroExecucao("long/double incompleto na pilha de operandos");
        }
        const Value v = lerValorSlots(*mem_, stackOffset(sp_ - 2u), 2u);
        sp_ = static_cast<u2>(sp_ - 2u);
        return v;
    }
    const Value v = lerValorSlots(*mem_, stackOffset(sp_ - 1u), 1u);
    sp_ = static_cast<u2>(sp_ - 1u);
    return v;
}

Value Frame::peek() const {
    if (sp_ == 0u) {
        throw ErroExecucao("pilha de operandos vazia");
    }
    const u1 tagTopo = mem_->lerU1(stackOffset(sp_ - 1u));
    if (tagTopo == SLOT_CONTINUACAO) {
        if (sp_ < 2u) {
            throw ErroExecucao("long/double incompleto na pilha de operandos");
        }
        return lerValorSlots(*mem_, stackOffset(sp_ - 2u), 2u);
    }
    return lerValorSlots(*mem_, stackOffset(sp_ - 1u), 1u);
}

bool Frame::topIsCategory2() const {
    if (sp_ == 0u) {
        throw ErroExecucao("pilha de operandos vazia");
    }
    return mem_->lerU1(stackOffset(sp_ - 1u)) == SLOT_CONTINUACAO;
}

std::uint32_t Frame::referenceBelow(std::size_t slotsAcima) const {
    if (slotsAcima >= sp_) {
        erroFrame("pilha de operandos sem o objeto receptor", static_cast<unsigned long>(slotsAcima));
    }
    const std::size_t indice = sp_ - 1u - slotsAcima;
    return lerValorSlots(*mem_, stackOffset(indice), 1u).asReference();
}

void Frame::pushInt(std::int32_t v) { push(Value::fromInt(v)); }
void Frame::pushLong(std::int64_t v) { push(Value::fromLong(v)); }
void Frame::pushFloat(float v) { push(Value::fromFloat(v)); }
void Frame::pushDouble(double v) { push(Value::fromDouble(v)); }
void Frame::pushReference(std::uint32_t ref) { push(Value::fromReference(ref)); }
std::int32_t Frame::popInt() { return pop().asInt(); }
std::int64_t Frame::popLong() { return pop().asLong(); }
float Frame::popFloat() { return pop().asFloat(); }
double Frame::popDouble() { return pop().asDouble(); }
std::uint32_t Frame::popReference() { return pop().asReference(); }

std::size_t Frame::operandSlotsUsed() const {
    return sp_;
}

void Frame::clearOperands() {
    sp_ = 0u;
}

void Frame::checkLocalIndex(std::size_t index) const {
    if (index >= maxLocals_) {
        erroFrame("indice de variavel local invalido", static_cast<unsigned long>(index));
    }
}

u1 Frame::localTag(std::size_t i) const {
    return mem_->lerU1(localOffset(i));
}

void Frame::clearWideValueAt(std::size_t index) {
    if (index >= maxLocals_) {
        return;
    }
    static const u1 vazio[TAM_SLOT] = {0};
    const u1 tag = localTag(index);
    if (tag == static_cast<u1>(Value::LONG) || tag == static_cast<u1>(Value::DOUBLE)) {
        mem_->escrever(localOffset(index), vazio, TAM_SLOT);
        if (index + 1u < maxLocals_) {
            mem_->escrever(localOffset(index + 1u), vazio, TAM_SLOT);
        }
    } else if (tag == SLOT_CONTINUACAO && index > 0u) {
        mem_->escrever(localOffset(index - 1u), vazio, TAM_SLOT);
        mem_->escrever(localOffset(index), vazio, TAM_SLOT);
    }
}

void Frame::storeLocal(std::size_t index, const Value& value) {
    checkLocalIndex(index);
    if (value.type() == Value::TOP) {
        throw ErroExecucao("nao e permitido armazenar TOP");
    }
    const std::size_t slots = value.slots();
    if (slots == 2u && index + 1u >= maxLocals_) {
        throw ErroExecucao("valor long/double ultrapassa max_locals");
    }
    clearWideValueAt(index);
    if (slots == 2u) {
        clearWideValueAt(index + 1u);
    }
    gravarValorSlots(*mem_, localOffset(index), value);
}

Value Frame::loadLocal(std::size_t index) const {
    checkLocalIndex(index);
    const u1 tag = localTag(index);
    if (tag == static_cast<u1>(Value::TOP) || tag == SLOT_CONTINUACAO) {
        erroFrame("variavel local nao inicializada ou segundo slot de long/double",
                  static_cast<unsigned long>(index));
    }
    return lerValorSlots(*mem_, localOffset(index), maxLocals_ - index);
}

// cppcheck-suppress unusedFunction ; interface do protótipo, usada em tests/unit/test_frame.cpp
std::size_t Frame::localCount() const {
    return maxLocals_;
}

// cppcheck-suppress unusedFunction ; usada em tests/unit/test_frame.cpp
std::size_t Frame::maxStack() const {
    return maxStack_;
}

u2 Frame::classId() const {
    return classe_;
}

u2 Frame::methodIndex() const {
    return metodo_;
}

u4 Frame::fileOffset() const {
    return base_;
}

bool Frame::valid() const {
    return mem_ != nullptr;
}

// ----------------------------------------------------------------------------- FrameStack

FrameStack::FrameStack() : mem_(nullptr), fonte_(nullptr), atual_(), profundidade_(0u), maximo_(0u), pico_(0u) {}

void FrameStack::iniciar(ArquivoMemoria* mem, const FonteCodigo* fonte, std::size_t profundidadeMaxima) {
    mem_ = mem;
    fonte_ = fonte;
    maximo_ = profundidadeMaxima;
    profundidade_ = 0u;
    pico_ = 0u;
    atual_ = Frame();
}

void FrameStack::salvarAtual() {
    if (profundidade_ == 0u) {
        return;
    }
    u1 b[12];
    const u4 vals[2] = {atual_.pc_, atual_.pcInstrucao_};
    for (int i = 0; i < 2; ++i) {
        b[i * 4] = static_cast<u1>(vals[i] >> 24);
        b[i * 4 + 1] = static_cast<u1>((vals[i] >> 16) & 0xFFu);
        b[i * 4 + 2] = static_cast<u1>((vals[i] >> 8) & 0xFFu);
        b[i * 4 + 3] = static_cast<u1>(vals[i] & 0xFFu);
    }
    mem_->escrever(atual_.base_ + 8u, b, 8u);
    mem_->escreverU2(atual_.base_ + 20u, atual_.sp_);
}

void FrameStack::carregar(u4 base) {
    u1 h[TAM_CABECALHO_FRAME];
    mem_->ler(base, h, TAM_CABECALHO_FRAME);
    const u4 marca = (static_cast<u4>(h[28]) << 24) | (static_cast<u4>(h[29]) << 16) |
                     (static_cast<u4>(h[30]) << 8) | static_cast<u4>(h[31]);
    if (marca != MARCA_FRAME) {
        throw ErroExecucao("cabecalho de frame corrompido no arquivo da pilha");
    }
    Frame f;
    f.mem_ = mem_;
    f.base_ = base;
    f.classe_ = static_cast<u2>((h[4] << 8) | h[5]);
    f.metodo_ = static_cast<u2>((h[6] << 8) | h[7]);
    f.pc_ = (static_cast<u4>(h[8]) << 24) | (static_cast<u4>(h[9]) << 16) |
            (static_cast<u4>(h[10]) << 8) | static_cast<u4>(h[11]);
    f.pcInstrucao_ = (static_cast<u4>(h[12]) << 24) | (static_cast<u4>(h[13]) << 16) |
                     (static_cast<u4>(h[14]) << 8) | static_cast<u4>(h[15]);
    f.maxLocals_ = static_cast<u2>((h[16] << 8) | h[17]);
    f.maxStack_ = static_cast<u2>((h[18] << 8) | h[19]);
    f.sp_ = static_cast<u2>((h[20] << 8) | h[21]);
    if (fonte_ == nullptr || !fonte_->obterCodigo(f.classe_, f.metodo_, f.codigo_, f.tamCodigo_)) {
        throw ErroExecucao("metodo sem atributo Code na pilha de frames");
    }
    atual_ = f;
}

bool FrameStack::push(u2 classe, u2 metodo, u2 maxLocals, u2 maxStack) {
    if (mem_ == nullptr) {
        throw ErroExecucao("pilha de frames nao iniciada");
    }
    if (profundidade_ >= maximo_) {
        return false;
    }
    const u4 tamanho = TAM_CABECALHO_FRAME + (static_cast<u4>(maxLocals) + static_cast<u4>(maxStack)) * TAM_SLOT;
    u4 base = 0u;
    salvarAtual();
    if (!mem_->alocar(tamanho, base)) {
        return false;
    }
    const u4 anterior = (profundidade_ > 0u) ? atual_.base_ : 0u;
    u1 h[TAM_CABECALHO_FRAME] = {0};
    const u4 prof = static_cast<u4>(profundidade_ + 1u);
    h[0] = static_cast<u1>(anterior >> 24);
    h[1] = static_cast<u1>((anterior >> 16) & 0xFFu);
    h[2] = static_cast<u1>((anterior >> 8) & 0xFFu);
    h[3] = static_cast<u1>(anterior & 0xFFu);
    h[4] = static_cast<u1>(classe >> 8);
    h[5] = static_cast<u1>(classe & 0xFFu);
    h[6] = static_cast<u1>(metodo >> 8);
    h[7] = static_cast<u1>(metodo & 0xFFu);
    h[16] = static_cast<u1>(maxLocals >> 8);
    h[17] = static_cast<u1>(maxLocals & 0xFFu);
    h[18] = static_cast<u1>(maxStack >> 8);
    h[19] = static_cast<u1>(maxStack & 0xFFu);
    h[24] = static_cast<u1>(prof >> 24);
    h[25] = static_cast<u1>((prof >> 16) & 0xFFu);
    h[26] = static_cast<u1>((prof >> 8) & 0xFFu);
    h[27] = static_cast<u1>(prof & 0xFFu);
    h[28] = 0x46u;
    h[29] = 0x52u;
    h[30] = 0x41u;
    h[31] = 0x4Du;
    mem_->escrever(base, h, TAM_CABECALHO_FRAME);
    carregar(base);
    ++profundidade_;
    if (profundidade_ > pico_) {
        pico_ = profundidade_;
    }
    return true;
}

void FrameStack::pop() {
    if (profundidade_ == 0u) {
        throw ErroExecucao("pilha de frames vazia");
    }
    const u4 base = atual_.base_;
    const u4 anterior = mem_->lerU4(base);
    --profundidade_;
    mem_->liberarAte(base);
    if (profundidade_ == 0u) {
        atual_ = Frame();
    } else {
        carregar(anterior);
    }
}

Frame& FrameStack::current() {
    if (profundidade_ == 0u) {
        throw ErroExecucao("nao existe frame atual");
    }
    return atual_;
}

const Frame& FrameStack::current() const {
    if (profundidade_ == 0u) {
        throw ErroExecucao("nao existe frame atual");
    }
    return atual_;
}

bool FrameStack::empty() const {
    return profundidade_ == 0u;
}

std::size_t FrameStack::size() const {
    return profundidade_;
}

std::size_t FrameStack::maxDepthReached() const {
    return pico_;
}

} // namespace jvm
