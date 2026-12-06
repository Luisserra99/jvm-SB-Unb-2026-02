/**
 * @file instr_desvios.cpp
 * @brief Implementação das instruções de desvio e controle (if*, if_icmp*, if_acmp*, goto,
 *        jsr, ret, tableswitch, lookupswitch, ifnull, ifnonnull, goto_w, jsr_w) e da
 *        função registrarDesvios().
 *
 * Nenhuma instrução aloca memória: os switches leem a tabela diretamente do code[] com
 * Frame::readS4(), posicionando o pc com Frame::setPc() quando necessário.
 */
#include "instr_desvios.hpp"

#include <cstddef>
#include <cstdint>

namespace jvm {

/**
 * @brief Confere se ainda há @p bytes bytes de bytecode a partir do pc atual.
 * @param[in] frame frame atual.
 * @param[in] bytes quantidade necessária (calculada em 64 bits).
 * @param[in] msg mensagem do erro.
 * @details Usada pelos switches para validar o tamanho da tabela antes de usá-la, de modo
 * que o reposicionamento do pc com setPc() nunca caia fora do code[].
 * @exception ErroExecucao se o code[] não tiver os bytes pedidos.
 */
static void exigirBytes(const Frame& frame, std::uint64_t bytes, const char* msg) {
    const std::size_t pc = frame.pc();
    const std::size_t tam = frame.codeSize();
    if (pc > tam || static_cast<std::uint64_t>(tam - pc) < bytes) {
        throw ErroExecucao(msg);
    }
}

// ---------------------------------------------------------------------------------------
// if<cond>
// ---------------------------------------------------------------------------------------

DesvioIntZero::DesvioIntZero(u1 opcode, const char* mnemonico) : Instrucao(opcode, mnemonico) {}

void DesvioIntZero::executar(Interpretador& /*vm*/, Frame& frame) const {
    const s2 offset = frame.readS2();
    const s4 valor = frame.popInt();
    if (condicao(valor)) {
        frame.desviar(offset);
    }
}

Ifeq::Ifeq() : DesvioIntZero(0x99u, "ifeq") {}
bool Ifeq::condicao(s4 valor) const { return valor == 0; }

Ifne::Ifne() : DesvioIntZero(0x9Au, "ifne") {}
bool Ifne::condicao(s4 valor) const { return valor != 0; }

Iflt::Iflt() : DesvioIntZero(0x9Bu, "iflt") {}
bool Iflt::condicao(s4 valor) const { return valor < 0; }

Ifge::Ifge() : DesvioIntZero(0x9Cu, "ifge") {}
bool Ifge::condicao(s4 valor) const { return valor >= 0; }

Ifgt::Ifgt() : DesvioIntZero(0x9Du, "ifgt") {}
bool Ifgt::condicao(s4 valor) const { return valor > 0; }

Ifle::Ifle() : DesvioIntZero(0x9Eu, "ifle") {}
bool Ifle::condicao(s4 valor) const { return valor <= 0; }

// ---------------------------------------------------------------------------------------
// if_icmp<cond>
// ---------------------------------------------------------------------------------------

DesvioIntCmp::DesvioIntCmp(u1 opcode, const char* mnemonico) : Instrucao(opcode, mnemonico) {}

void DesvioIntCmp::executar(Interpretador& /*vm*/, Frame& frame) const {
    const s2 offset = frame.readS2();
    const s4 v2 = frame.popInt();
    const s4 v1 = frame.popInt();
    if (condicao(v1, v2)) {
        frame.desviar(offset);
    }
}

IfIcmpeq::IfIcmpeq() : DesvioIntCmp(0x9Fu, "if_icmpeq") {}
bool IfIcmpeq::condicao(s4 v1, s4 v2) const { return v1 == v2; }

IfIcmpne::IfIcmpne() : DesvioIntCmp(0xA0u, "if_icmpne") {}
bool IfIcmpne::condicao(s4 v1, s4 v2) const { return v1 != v2; }

IfIcmplt::IfIcmplt() : DesvioIntCmp(0xA1u, "if_icmplt") {}
bool IfIcmplt::condicao(s4 v1, s4 v2) const { return v1 < v2; }

IfIcmpge::IfIcmpge() : DesvioIntCmp(0xA2u, "if_icmpge") {}
bool IfIcmpge::condicao(s4 v1, s4 v2) const { return v1 >= v2; }

IfIcmpgt::IfIcmpgt() : DesvioIntCmp(0xA3u, "if_icmpgt") {}
bool IfIcmpgt::condicao(s4 v1, s4 v2) const { return v1 > v2; }

IfIcmple::IfIcmple() : DesvioIntCmp(0xA4u, "if_icmple") {}
bool IfIcmple::condicao(s4 v1, s4 v2) const { return v1 <= v2; }

// ---------------------------------------------------------------------------------------
// if_acmp<cond>
// ---------------------------------------------------------------------------------------

DesvioRefCmp::DesvioRefCmp(u1 opcode, const char* mnemonico) : Instrucao(opcode, mnemonico) {}

void DesvioRefCmp::executar(Interpretador& /*vm*/, Frame& frame) const {
    const s2 offset = frame.readS2();
    const std::uint32_t v2 = frame.popReference();
    const std::uint32_t v1 = frame.popReference();
    if (condicao(v1 == v2)) {
        frame.desviar(offset);
    }
}

IfAcmpeq::IfAcmpeq() : DesvioRefCmp(0xA5u, "if_acmpeq") {}
bool IfAcmpeq::condicao(bool iguais) const { return iguais; }

IfAcmpne::IfAcmpne() : DesvioRefCmp(0xA6u, "if_acmpne") {}
bool IfAcmpne::condicao(bool iguais) const { return !iguais; }

// ---------------------------------------------------------------------------------------
// ifnull / ifnonnull
// ---------------------------------------------------------------------------------------

DesvioRefNulo::DesvioRefNulo(u1 opcode, const char* mnemonico) : Instrucao(opcode, mnemonico) {}

void DesvioRefNulo::executar(Interpretador& /*vm*/, Frame& frame) const {
    const s2 offset = frame.readS2();
    const std::uint32_t ref = frame.popReference();
    if (condicao(ref == 0u)) {
        frame.desviar(offset);
    }
}

Ifnull::Ifnull() : DesvioRefNulo(0xC6u, "ifnull") {}
bool Ifnull::condicao(bool nulo) const { return nulo; }

Ifnonnull::Ifnonnull() : DesvioRefNulo(0xC7u, "ifnonnull") {}
bool Ifnonnull::condicao(bool nulo) const { return !nulo; }

// ---------------------------------------------------------------------------------------
// goto, goto_w, jsr, jsr_w, ret
// ---------------------------------------------------------------------------------------

Goto::Goto() : Instrucao(0xA7u, "goto") {}

void Goto::executar(Interpretador& /*vm*/, Frame& frame) const {
    frame.desviar(frame.readS2());
}

GotoW::GotoW() : Instrucao(0xC8u, "goto_w") {}

void GotoW::executar(Interpretador& /*vm*/, Frame& frame) const {
    frame.desviar(frame.readS4());
}

Jsr::Jsr() : Instrucao(0xA8u, "jsr") {}

void Jsr::executar(Interpretador& /*vm*/, Frame& frame) const {
    const s2 offset = frame.readS2();
    frame.push(Value::fromReturnAddress(static_cast<std::uint32_t>(frame.pc())));
    frame.desviar(offset);
}

JsrW::JsrW() : Instrucao(0xC9u, "jsr_w") {}

void JsrW::executar(Interpretador& /*vm*/, Frame& frame) const {
    const s4 offset = frame.readS4();
    frame.push(Value::fromReturnAddress(static_cast<std::uint32_t>(frame.pc())));
    frame.desviar(offset);
}

Ret::Ret() : Instrucao(0xA9u, "ret") {}

void Ret::executar(Interpretador& /*vm*/, Frame& frame) const {
    const std::size_t indice = frame.readU1();
    frame.setPc(frame.loadLocal(indice).asReturnAddress());
}

// ---------------------------------------------------------------------------------------
// tableswitch, lookupswitch
// ---------------------------------------------------------------------------------------

Tableswitch::Tableswitch() : Instrucao(0xAAu, "tableswitch") {}

void Tableswitch::executar(Interpretador& /*vm*/, Frame& frame) const {
    frame.alinhar4();
    const s4 padrao = frame.readS4();
    const s4 low = frame.readS4();
    const s4 high = frame.readS4();
    if (low > high) {
        throw ErroExecucao("tableswitch com low > high");
    }
    // Quantidade de offsets: no máximo 2^32, cabe em 64 bits sem overflow.
    const std::int64_t entradas = static_cast<std::int64_t>(high) - static_cast<std::int64_t>(low) + 1;
    exigirBytes(frame, static_cast<std::uint64_t>(entradas) * 4u, "tableswitch truncado");

    const s4 chave = frame.popInt();
    if (chave < low || chave > high) {
        frame.desviar(padrao);
        return;
    }
    const std::uint64_t posicao = static_cast<std::uint64_t>(
        static_cast<std::int64_t>(chave) - static_cast<std::int64_t>(low));
    // exigirBytes garantiu que pc + 4 * posicao + 4 <= codeSize, logo o setPc é válido.
    frame.setPc(frame.pc() + static_cast<std::size_t>(posicao * 4u));
    frame.desviar(frame.readS4());
}

Lookupswitch::Lookupswitch() : Instrucao(0xABu, "lookupswitch") {}

void Lookupswitch::executar(Interpretador& /*vm*/, Frame& frame) const {
    frame.alinhar4();
    const s4 padrao = frame.readS4();
    const s4 npares = frame.readS4();
    if (npares < 0) {
        throw ErroExecucao("lookupswitch com npairs negativo");
    }
    exigirBytes(frame, static_cast<std::uint64_t>(npares) * 8u, "lookupswitch truncado");

    const s4 chave = frame.popInt();
    for (s4 i = 0; i < npares; ++i) {
        const s4 match = frame.readS4();
        const s4 offset = frame.readS4();
        if (match == chave) {
            frame.desviar(offset);
            return;
        }
    }
    frame.desviar(padrao);
}

// ---------------------------------------------------------------------------------------
// Registro
// ---------------------------------------------------------------------------------------

void registrarDesvios(TabelaInstrucoes& t) {
    static const Ifeq ifeq;
    static const Ifne ifne;
    static const Iflt iflt;
    static const Ifge ifge;
    static const Ifgt ifgt;
    static const Ifle ifle;
    static const IfIcmpeq ifIcmpeq;
    static const IfIcmpne ifIcmpne;
    static const IfIcmplt ifIcmplt;
    static const IfIcmpge ifIcmpge;
    static const IfIcmpgt ifIcmpgt;
    static const IfIcmple ifIcmple;
    static const IfAcmpeq ifAcmpeq;
    static const IfAcmpne ifAcmpne;
    static const Goto instrGoto;
    static const Jsr jsr;
    static const Ret ret;
    static const Tableswitch tableswitch;
    static const Lookupswitch lookupswitch;
    static const Ifnull ifnull;
    static const Ifnonnull ifnonnull;
    static const GotoW gotoW;
    static const JsrW jsrW;

    t.registrar(ifeq);
    t.registrar(ifne);
    t.registrar(iflt);
    t.registrar(ifge);
    t.registrar(ifgt);
    t.registrar(ifle);
    t.registrar(ifIcmpeq);
    t.registrar(ifIcmpne);
    t.registrar(ifIcmplt);
    t.registrar(ifIcmpge);
    t.registrar(ifIcmpgt);
    t.registrar(ifIcmple);
    t.registrar(ifAcmpeq);
    t.registrar(ifAcmpne);
    t.registrar(instrGoto);
    t.registrar(jsr);
    t.registrar(ret);
    t.registrar(tableswitch);
    t.registrar(lookupswitch);
    t.registrar(ifnull);
    t.registrar(ifnonnull);
    t.registrar(gotoW);
    t.registrar(jsrW);
}

} // namespace jvm
