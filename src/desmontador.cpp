/**
 * @file desmontador.cpp
 * @brief Implementação da decodificação e da formatação das instruções.
 */
#include "desmontador.hpp"

#include "formatacao.hpp"
#include "opcodes.hpp"

namespace jvm {

InstrucaoDecodificada::InstrucaoDecodificada()
    : pc(0),
      opcode(0),
      tamanho(0),
      opcodeModificado(0),
      indiceCp(0),
      indiceLocal(0),
      valor(0),
      offsetDesvio(0),
      low(0),
      high(0) {
    bytesFixos[0] = 0;
    bytesFixos[1] = 0;
}

ResultadoDesmontagem::ResultadoDesmontagem() : status(INSTRUCAO_OK), pcErro(0) {}

/**
 * @brief Lê um u2 big-endian de uma posição já validada.
 * @param[in] p ponteiro para o primeiro byte (o chamador garante 2 bytes válidos).
 * @return o valor sem sinal.
 * @details Monta os bytes em unsigned int, sem shifts de valores com sinal.
 */
static u2 lerU2Em(const u1* p) {
    return static_cast<u2>((static_cast<unsigned int>(p[0]) << 8) | static_cast<unsigned int>(p[1]));
}

/**
 * @brief Lê um s2 (u2 em complemento de 2) de uma posição já validada.
 * @param[in] p ponteiro para o primeiro byte.
 * @return o valor com sinal (-32768 a 32767).
 * @details Converte o u2 subtraindo 65536 quando o bit de sinal está ligado
 * (conversão aritmética, sem comportamento dependente de implementação).
 */
static std::int32_t lerS2Em(const u1* p) {
    const std::int32_t v = static_cast<std::int32_t>(lerU2Em(p));
    return (v >= 0x8000) ? v - 0x10000 : v;
}

/**
 * @brief Lê um s4 big-endian de uma posição já validada.
 * @param[in] p ponteiro para o primeiro byte (o chamador garante 4 bytes válidos).
 * @return o valor com sinal.
 * @details Monta os 32 bits em u4 e converte para int32_t em 64 bits
 * (subtraindo 2^32 quando o bit de sinal está ligado).
 */
static std::int32_t lerS4Em(const u1* p) {
    const u4 u = (static_cast<u4>(p[0]) << 24) | (static_cast<u4>(p[1]) << 16) |
                 (static_cast<u4>(p[2]) << 8) | static_cast<u4>(p[3]);
    const std::int64_t v = static_cast<std::int64_t>(u);
    return static_cast<std::int32_t>(v >= 0x80000000LL ? v - 0x100000000LL : v);
}

/**
 * @brief Converte um byte em s1 (complemento de 2).
 * @param[in] b byte lido.
 * @return valor de -128 a 127.
 * @details Subtrai 256 quando b >= 128.
 */
static std::int32_t s1(u1 b) {
    const std::int32_t v = b;
    return (v >= 0x80) ? v - 0x100 : v;
}

/**
 * @brief Decodifica tableswitch ou lookupswitch.
 * @param[in] codigo início do code[].
 * @param[in] tamanhoCodigo code_length.
 * @param[in,out] ins instrução com pc e opcode definidos; recebe default, chaves e tamanho.
 * @param[in] ehTable true para tableswitch, false para lookupswitch.
 * @return INSTRUCAO_OK, INSTRUCAO_TRUNCADA ou INSTRUCAO_SWITCH_INVALIDO.
 * @details O padding é `(4 - (pc + 1) % 4) % 4` bytes, relativo ao início do
 * code[]. Depois vêm default (s4) e low/high (tableswitch) ou npairs
 * (lookupswitch). O total de bytes da tabela é calculado em 64 bits e
 * conferido com o fim do code[] ANTES de alocar o vetor de pares.
 */
static StatusInstrucao decodificarSwitch(const u1* codigo, std::size_t tamanhoCodigo,
                                         InstrucaoDecodificada& ins, bool ehTable) {
    const std::uint64_t pc = ins.pc;
    const std::uint64_t padding = (4u - (pc + 1u) % 4u) % 4u;
    const std::uint64_t base = pc + 1u + padding;
    const std::uint64_t cabecalho = ehTable ? 12u : 8u;
    if (base + cabecalho > tamanhoCodigo) {
        return INSTRUCAO_TRUNCADA;
    }
    const std::size_t b = static_cast<std::size_t>(base);
    ins.offsetDesvio = lerS4Em(codigo + b);
    std::uint64_t quantidade = 0;
    if (ehTable) {
        ins.low = lerS4Em(codigo + b + 4);
        ins.high = lerS4Em(codigo + b + 8);
        if (ins.low > ins.high) {
            return INSTRUCAO_SWITCH_INVALIDO;
        }
        quantidade = static_cast<std::uint64_t>(static_cast<std::int64_t>(ins.high) -
                                                static_cast<std::int64_t>(ins.low) + 1);
    } else {
        const std::int32_t npares = lerS4Em(codigo + b + 4);
        if (npares < 0) {
            return INSTRUCAO_SWITCH_INVALIDO;
        }
        quantidade = static_cast<std::uint64_t>(npares);
    }
    const std::uint64_t bytesPorCaso = ehTable ? 4u : 8u;
    const std::uint64_t fim = base + cabecalho + quantidade * bytesPorCaso;
    if (fim > tamanhoCodigo) {
        return INSTRUCAO_TRUNCADA;
    }
    ins.pares.reserve(static_cast<std::size_t>(quantidade));
    std::size_t p = b + static_cast<std::size_t>(cabecalho);
    for (std::uint64_t i = 0; i < quantidade; ++i) {
        ParSwitch par;
        if (ehTable) {
            par.chave = static_cast<std::int32_t>(static_cast<std::int64_t>(ins.low) +
                                                  static_cast<std::int64_t>(i));
            par.offset = lerS4Em(codigo + p);
            p += 4;
        } else {
            par.chave = lerS4Em(codigo + p);
            par.offset = lerS4Em(codigo + p + 4);
            p += 8;
        }
        ins.pares.push_back(par);
    }
    ins.tamanho = static_cast<u4>(fim - pc);
    return INSTRUCAO_OK;
}

StatusInstrucao decodificarInstrucao(const u1* codigo, std::size_t tamanhoCodigo, u4 pc,
                                     InstrucaoDecodificada& saida) {
    saida = InstrucaoDecodificada();
    saida.pc = pc;
    if (codigo == nullptr || pc >= tamanhoCodigo) {
        return INSTRUCAO_TRUNCADA;
    }
    const u1 op = codigo[pc];
    saida.opcode = op;
    const OpcodeInfo& info = infoOpcode(op);
    const std::size_t disponivel = tamanhoCodigo - pc;  // bytes a partir do opcode
    const u1* p = codigo + pc;

    switch (info.format) {
    case OperandFormat::NONE:
    case OperandFormat::RESERVED:
        saida.tamanho = 1;
        return INSTRUCAO_OK;
    case OperandFormat::INVALID:
        saida.tamanho = 1;
        return INSTRUCAO_OPCODE_INVALIDO;
    case OperandFormat::TABLESWITCH:
        return decodificarSwitch(codigo, tamanhoCodigo, saida, true);
    case OperandFormat::LOOKUPSWITCH:
        return decodificarSwitch(codigo, tamanhoCodigo, saida, false);
    case OperandFormat::WIDE: {
        if (disponivel < 2) {
            return INSTRUCAO_TRUNCADA;
        }
        saida.opcodeModificado = p[1];
        if (!permitidoComWide(p[1])) {
            return INSTRUCAO_WIDE_INVALIDO;
        }
        const std::size_t total = (p[1] == OPCODE_IINC) ? 6u : 4u;
        if (disponivel < total) {
            return INSTRUCAO_TRUNCADA;
        }
        saida.indiceLocal = lerU2Em(p + 2);
        if (p[1] == OPCODE_IINC) {
            saida.valor = lerS2Em(p + 4);
        }
        saida.tamanho = static_cast<u4>(total);
        return INSTRUCAO_OK;
    }
    default:
        break;
    }

    // Formatos de tamanho fixo: 1 + operandBytes.
    const std::size_t total = 1u + static_cast<std::size_t>(info.operandBytes);
    if (disponivel < total) {
        return INSTRUCAO_TRUNCADA;
    }
    switch (info.format) {
    case OperandFormat::S1: saida.valor = s1(p[1]); break;
    case OperandFormat::S2: saida.valor = lerS2Em(p + 1); break;
    case OperandFormat::U1_CP: saida.indiceCp = p[1]; break;
    case OperandFormat::U2_CP: saida.indiceCp = lerU2Em(p + 1); break;
    case OperandFormat::U1_LOCAL: saida.indiceLocal = p[1]; break;
    case OperandFormat::IINC:
        saida.indiceLocal = p[1];
        saida.valor = s1(p[2]);
        break;
    case OperandFormat::BRANCH2: saida.offsetDesvio = lerS2Em(p + 1); break;
    case OperandFormat::BRANCH4: saida.offsetDesvio = lerS4Em(p + 1); break;
    case OperandFormat::INVOKEINTERFACE:
        saida.indiceCp = lerU2Em(p + 1);
        saida.valor = p[3];
        saida.bytesFixos[0] = p[4];
        break;
    case OperandFormat::INVOKEDYNAMIC:
        saida.indiceCp = lerU2Em(p + 1);
        saida.bytesFixos[0] = p[3];
        saida.bytesFixos[1] = p[4];
        break;
    case OperandFormat::NEWARRAY: saida.valor = p[1]; break;
    case OperandFormat::MULTIANEWARRAY:
        saida.indiceCp = lerU2Em(p + 1);
        saida.valor = p[3];
        break;
    default:
        break;
    }
    saida.tamanho = static_cast<u4>(total);
    return INSTRUCAO_OK;
}

ResultadoDesmontagem desmontarCodigo(const std::vector<u1>& codigo) {
    ResultadoDesmontagem r;
    const u1* dados = codigo.empty() ? nullptr : &codigo[0];
    std::size_t pc = 0;
    while (pc < codigo.size()) {
        InstrucaoDecodificada ins;
        const StatusInstrucao st = decodificarInstrucao(dados, codigo.size(), static_cast<u4>(pc), ins);
        if (st != INSTRUCAO_OK) {
            r.status = st;
            r.pcErro = static_cast<u4>(pc);
            break;
        }
        pc += ins.tamanho;
        r.instrucoes.push_back(ins);
    }
    return r;
}

std::string descreverStatus(StatusInstrucao status) {
    switch (status) {
    case INSTRUCAO_OK: return "ok";
    case INSTRUCAO_OPCODE_INVALIDO: return "opcode invalido (nao atribuido na JVMS)";
    case INSTRUCAO_TRUNCADA: return "instrucao truncada (os operandos passam do fim do code[])";
    case INSTRUCAO_SWITCH_INVALIDO: return "switch invalido (low > high ou npairs < 0)";
    case INSTRUCAO_WIDE_INVALIDO: return "wide seguido de opcode que nao aceita wide";
    }
    return "erro desconhecido";
}

std::string formatarDestino(u4 pc, std::int32_t offset, std::size_t tamanhoCodigo) {
    const long long alvo = static_cast<long long>(pc) + static_cast<long long>(offset);
    std::string r = textoComSinal(alvo) + " (" + (offset >= 0 ? "+" : "") + textoComSinal(offset) + ")";
    if (alvo < 0 || static_cast<unsigned long long>(alvo) >= tamanhoCodigo) {
        r += " [destino fora do code]";
    }
    return r;
}

std::vector<std::string> formatarInstrucao(const InstrucaoDecodificada& ins, const ConstantPool& cp,
                                           std::size_t tamanhoCodigo) {
    std::vector<std::string> linhas;
    const OpcodeInfo& info = infoOpcode(ins.opcode);
    std::string s = info.mnemonic;
    switch (info.format) {
    case OperandFormat::NONE:
        break;
    case OperandFormat::RESERVED:
        s += " [opcode reservado: nao deveria aparecer em .class]";
        break;
    case OperandFormat::INVALID:
        s += " [opcode invalido " + hex(ins.opcode, 2) + "]";
        break;
    case OperandFormat::S1:
    case OperandFormat::S2:
        s += " " + textoComSinal(ins.valor);
        break;
    case OperandFormat::U1_CP:
    case OperandFormat::U2_CP:
        s += " " + cp.referencia(ins.indiceCp, tagsCpEsperadas(ins.opcode));
        break;
    case OperandFormat::U1_LOCAL:
        s += " " + texto(ins.indiceLocal);
        break;
    case OperandFormat::IINC:
        s += " " + texto(ins.indiceLocal) + " by " + textoComSinal(ins.valor);
        break;
    case OperandFormat::BRANCH2:
    case OperandFormat::BRANCH4:
        s += " " + formatarDestino(ins.pc, ins.offsetDesvio, tamanhoCodigo);
        break;
    case OperandFormat::TABLESWITCH:
    case OperandFormat::LOOKUPSWITCH: {
        const bool ehTable = (info.format == OperandFormat::TABLESWITCH);
        if (ehTable) {
            s += " " + textoComSinal(ins.low) + " to " + textoComSinal(ins.high);
        } else {
            s += " " + texto(ins.pares.size());
        }
        linhas.push_back(s);
        for (std::size_t i = 0; i < ins.pares.size(); ++i) {
            linhas.push_back(textoComSinal(ins.pares[i].chave) + ": " +
                             formatarDestino(ins.pc, ins.pares[i].offset, tamanhoCodigo));
        }
        linhas.push_back("default: " + formatarDestino(ins.pc, ins.offsetDesvio, tamanhoCodigo));
        return linhas;
    }
    case OperandFormat::WIDE:
        s += " " + std::string(infoOpcode(ins.opcodeModificado).mnemonic) + " " +
             texto(ins.indiceLocal);
        if (ins.opcodeModificado == OPCODE_IINC) {
            s += " by " + textoComSinal(ins.valor);
        }
        break;
    case OperandFormat::INVOKEINTERFACE:
        s += " " + cp.referencia(ins.indiceCp, tagsCpEsperadas(ins.opcode)) + " count " +
             textoComSinal(ins.valor);
        if (ins.bytesFixos[0] != 0) {
            s += " [4o byte = " + hex(ins.bytesFixos[0], 2) + ", deveria ser 0]";
        }
        break;
    case OperandFormat::INVOKEDYNAMIC:
        s += " " + cp.referencia(ins.indiceCp, tagsCpEsperadas(ins.opcode));
        if (ins.bytesFixos[0] != 0 || ins.bytesFixos[1] != 0) {
            s += " [bytes 3-4 = " + hex(ins.bytesFixos[0], 2) + " " + hex(ins.bytesFixos[1], 2) +
                 ", deveriam ser 0]";
        }
        break;
    case OperandFormat::NEWARRAY: {
        const char* nome = nomeTipoArray(static_cast<u1>(ins.valor));
        s += " " + textoComSinal(ins.valor) + " (" + (nome != nullptr ? nome : "atype invalido") + ")";
        break;
    }
    case OperandFormat::MULTIANEWARRAY:
        s += " " + cp.referencia(ins.indiceCp, tagsCpEsperadas(ins.opcode)) + " dim " +
             textoComSinal(ins.valor);
        break;
    }
    linhas.push_back(s);
    return linhas;
}

} // namespace jvm
