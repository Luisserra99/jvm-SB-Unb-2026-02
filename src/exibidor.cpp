/**
 * @file exibidor.cpp
 * @brief Implementação do exibidor de ClassFile (saída no estilo do jclasslib).
 */
#include "exibidor.hpp"

#include <algorithm>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "constant_pool.hpp"
#include "desmontador.hpp"
#include "formatacao.hpp"
#include "numeros_java.hpp"
#include "opcodes.hpp"

namespace jvm {

/** @brief Máximo de bytes mostrados em hexadecimal para atributos desconhecidos/malformados. */
static const std::size_t LIMITE_HEX = 256;
/** @brief Moldura do cabeçalho. */
static const char* const LINHA_DUPLA =
    "================================================================================";
/** @brief Moldura das seções. */
static const char* const LINHA_SIMPLES =
    "--------------------------------------------------------------------------------";

/**
 * @brief Gera uma string de espaços.
 * @param[in] n quantidade de espaços.
 * @return string com n espaços.
 * @details Usada para os recuos.
 */
static std::string espacos(std::size_t n) {
    return std::string(n, ' ');
}

/**
 * @brief Alinha um texto à direita numa largura.
 * @param[in] t texto.
 * @param[in] largura largura mínima.
 * @return t com espaços à esquerda até a largura (ou t, se já for maior).
 * @details Usada nas colunas numéricas (pc, índices).
 */
static std::string alinharDireita(const std::string& t, std::size_t largura) {
    return (t.size() >= largura) ? t : espacos(largura - t.size()) + t;
}

/**
 * @brief Quantidade de dígitos decimais de um número.
 * @param[in] n número.
 * @return quantidade de dígitos (1 para n = 0).
 * @details Divide por 10 até zerar.
 */
static std::size_t digitos(unsigned long long n) {
    std::size_t d = 1;
    while (n >= 10u) {
        n /= 10u;
        ++d;
    }
    return d;
}

/**
 * @brief Bloco de campos "rotulo : valor" com os dois-pontos alinhados.
 *
 * @details Os campos são acumulados com adicionar() e escritos de uma vez por
 * escrever(), que calcula a largura do maior rótulo do bloco.
 */
class BlocoCampos {
public:
    /**
     * @brief Acrescenta um campo ao bloco.
     * @param[in] rotulo nome do campo (por exemplo "max_stack").
     * @param[in] valor valor já formatado.
     * @return o próprio bloco, para encadear chamadas.
     * @details Apenas guarda o par no vetor interno.
     */
    BlocoCampos& adicionar(const std::string& rotulo, const std::string& valor) {
        campos_.push_back(std::make_pair(rotulo, valor));
        return *this;
    }

    /**
     * @brief Escreve os campos alinhados.
     * @param[out] out fluxo de saída.
     * @param[in] recuo espaços antes de cada rótulo.
     * @details Calcula a largura do maior rótulo e escreve cada campo como
     * `recuo + rotulo + espaços + " : " + valor`. Esvazia o bloco depois.
     */
    void escrever(std::ostream& out, std::size_t recuo) {
        std::size_t largura = 0;
        for (std::size_t i = 0; i < campos_.size(); ++i) {
            if (campos_[i].first.size() > largura) {
                largura = campos_[i].first.size();
            }
        }
        for (std::size_t i = 0; i < campos_.size(); ++i) {
            out << espacos(recuo) << campos_[i].first
                << espacos(largura - campos_[i].first.size()) << " : " << campos_[i].second << '\n';
        }
        campos_.clear();
    }

private:
    std::vector<std::pair<std::string, std::string> > campos_; /**< Pares (rótulo, valor) na ordem de inserção. */
};

/**
 * @brief Escreve o título de uma seção entre molduras.
 * @param[out] out fluxo de saída.
 * @param[in] titulo texto do título (ASCII, maiúsculas).
 * @details Uma linha em branco, a moldura, o título e outra moldura.
 */
static void escreverSecao(std::ostream& out, const std::string& titulo) {
    out << '\n' << LINHA_SIMPLES << '\n' << ' ' << titulo << '\n' << LINHA_SIMPLES << '\n';
}

/**
 * @brief Referência ao pool que aceita o índice 0 com um significado próprio.
 * @param[in] cp constant pool.
 * @param[in] indice índice (0 permitido).
 * @param[in] tags tags aceitas para índices diferentes de 0.
 * @param[in] textoZero significado do 0 (por exemplo "any" ou "nenhuma").
 * @return "#0 <textoZero>" ou a referência normal.
 * @details Usada em catch_type, super_class, outer_class_info_index etc.
 */
static std::string referenciaOpcional(const ConstantPool& cp, u2 indice, u4 tags,
                                      const char* textoZero) {
    if (indice == 0) {
        return std::string("#0 <") + textoZero + ">";
    }
    return cp.referencia(indice, tags);
}

/**
 * @brief Nome simples de uma classe a partir do nome interno ("java/lang/String" -> "String").
 * @param[in] nomeInterno nome com '/'.
 * @return a parte depois da última '/'.
 * @details Usado para mostrar construtores como na sintaxe Java.
 */
static std::string nomeSimples(const std::string& nomeInterno) {
    const std::size_t barra = nomeInterno.rfind('/');
    return (barra == std::string::npos) ? nomeInterno : nomeInterno.substr(barra + 1);
}

/**
 * @brief Troca '/' por '.' (nome interno para nome Java).
 * @param[in] nomeInterno nome com '/'.
 * @return nome com '.'.
 * @details Cópia caractere a caractere.
 */
static std::string nomeComPontos(const std::string& nomeInterno) {
    std::string r = nomeInterno;
    for (std::size_t i = 0; i < r.size(); ++i) {
        if (r[i] == '/') {
            r[i] = '.';
        }
    }
    return r;
}

/**
 * @brief Monta a declaração Java da classe ("public class X extends Y implements Z").
 * @param[in] cf arquivo .class.
 * @return a declaração em uma linha.
 * @details Usa as flags public/final/abstract, a flag interface para escolher
 * entre "class" e "interface", e resolve super_class e as interfaces.
 */
static std::string declaracaoClasse(const ClassFile& cf) {
    const ConstantPool& cp = cf.constantPool;
    std::string r;
    const bool ehInterface = (cf.accessFlags & 0x0200) != 0;
    if ((cf.accessFlags & 0x0001) != 0) {
        r += "public ";
    }
    if ((cf.accessFlags & 0x0010) != 0) {
        r += "final ";
    }
    if ((cf.accessFlags & 0x0400) != 0 && !ehInterface) {
        r += "abstract ";
    }
    r += ehInterface ? "interface " : "class ";
    r += nomeComPontos(cp.resolverClasse(cf.thisClass));
    if (cf.superClass != 0 && !ehInterface) {
        r += " extends " + nomeComPontos(cp.resolverClasse(cf.superClass));
    }
    for (std::size_t i = 0; i < cf.interfaces.size(); ++i) {
        r += (i == 0) ? (ehInterface ? " extends " : " implements ") : ", ";
        r += nomeComPontos(cp.resolverClasse(cf.interfaces[i]));
    }
    return r;
}

/**
 * @brief Exibe o cabeçalho e a seção "INFORMACOES GERAIS".
 * @param[in] cf arquivo .class.
 * @param[out] out fluxo de saída.
 * @details Mostra a origem, o tamanho, magic, versões (com o nome do Java),
 * constant_pool_count, flags, this/super (índice + nome), contagens, a
 * declaração equivalente em Java e os avisos da leitura.
 */
static void exibirInformacoesGerais(const ClassFile& cf, std::ostream& out) {
    const ConstantPool& cp = cf.constantPool;
    out << LINHA_DUPLA << '\n';
    out << " LEITOR-EXIBIDOR DE ARQUIVOS .CLASS\n";
    if (!cf.origem.empty()) {
        out << " arquivo : " << cf.origem << '\n';
    }
    out << " tamanho : " << texto(cf.tamanhoArquivo) << " bytes\n";
    out << LINHA_DUPLA << '\n';

    escreverSecao(out, "INFORMACOES GERAIS");
    BlocoCampos b;
    std::string versao = texto(cf.majorVersion) + " [" + nomeVersaoJava(cf.majorVersion) + "]";
    if (!versaoNoEscopo(cf.majorVersion)) {
        versao += " (fora do escopo Java 2-8)";
    }
    b.adicionar("magic", hex(cf.magic, 8))
        .adicionar("minor_version", texto(cf.minorVersion))
        .adicionar("major_version", versao)
        .adicionar("constant_pool_count", texto(cp.count()))
        .adicionar("access_flags", formatarFlags(cf.accessFlags, FLAGS_CLASSE))
        .adicionar("this_class", cp.referencia(cf.thisClass, bitTag(CONSTANT_Class)))
        .adicionar("super_class", referenciaOpcional(cp, cf.superClass, bitTag(CONSTANT_Class),
                                                     "nenhuma (so java/lang/Object)"))
        .adicionar("interfaces_count", texto(cf.interfaces.size()))
        .adicionar("fields_count", texto(cf.fields.size()))
        .adicionar("methods_count", texto(cf.methods.size()))
        .adicionar("attributes_count", texto(cf.attributes.size()))
        .adicionar("declaracao (Java)", declaracaoClasse(cf));
    b.escrever(out, 2);
    for (std::size_t i = 0; i < cf.avisos.size(); ++i) {
        out << "  AVISO: " << cf.avisos[i] << '\n';
    }
}

/**
 * @brief Tags aceitas no reference_index de um MethodHandle, conforme o reference_kind.
 * @param[in] tipo reference_kind (1 a 9).
 * @return conjunto de tags (OU de bitTag()).
 * @details JVMS 4.4.8: 1-4 exigem Fieldref; 5 e 8 exigem Methodref; 6 e 7
 * aceitam Methodref ou InterfaceMethodref; 9 exige InterfaceMethodref.
 */
static u4 tagsDoReferenceKind(u1 tipo) {
    if (tipo >= 1 && tipo <= 4) {
        return bitTag(CONSTANT_Fieldref);
    }
    if (tipo == 5 || tipo == 8) {
        return bitTag(CONSTANT_Methodref);
    }
    if (tipo == 6 || tipo == 7) {
        return bitTag(CONSTANT_Methodref) | bitTag(CONSTANT_InterfaceMethodref);
    }
    if (tipo == 9) {
        return bitTag(CONSTANT_InterfaceMethodref);
    }
    return 0;
}

/**
 * @brief Exibe uma entrada do constant pool com todos os seus campos.
 * @param[in] cp constant pool.
 * @param[in] indice índice da entrada (1 a count - 1).
 * @param[in] largura largura do índice entre colchetes (para alinhar).
 * @param[out] out fluxo de saída.
 * @details Escreve o título `[N] CONSTANT_Xxx_info` e, num bloco alinhado,
 * os campos da tag com os valores resolvidos (`#N <valor>`). Utf8 mostra o
 * tamanho em bytes e o texto entre aspas; números mostram os bytes em hex e
 * o valor; o slot depois de Long/Double aparece como "(large numeric continued)".
 */
static void exibirEntradaPool(const ConstantPool& cp, u2 indice, std::size_t largura,
                              std::ostream& out) {
    const CpInfo* e = cp.slot(indice);
    const std::string prefixo = "  [" + alinharDireita(texto(indice), largura) + "] ";
    if (e == nullptr || e->continuacao) {
        out << prefixo << "(large numeric continued)\n";
        return;
    }
    out << prefixo << nomeEstruturaTag(e->tag) << '\n';
    const u4 utf8 = bitTag(CONSTANT_Utf8);
    BlocoCampos b;
    switch (e->tag) {
    case CONSTANT_Utf8:
        b.adicionar("length", texto(e->utf8Bytes.size()))
            .adicionar("bytes", "\"" + escaparTexto(e->utf8Texto, true) + "\"");
        if (!e->utf8Valido) {
            b.adicionar("aviso", "UTF-8 modificado invalido (bytes trocados por U+FFFD)");
        }
        break;
    case CONSTANT_Integer:
        b.adicionar("bytes", hex(e->bytes, 8)).adicionar("valor", textoComSinal(e->valorInteger()));
        break;
    case CONSTANT_Float:
        b.adicionar("bytes", hex(e->bytes, 8)).adicionar("valor", formatarFloatJava(e->valorFloat()));
        break;
    case CONSTANT_Long:
        b.adicionar("high_bytes", hex(e->highBytes, 8))
            .adicionar("low_bytes", hex(e->lowBytes, 8))
            .adicionar("valor", formatarLong(e->valorLong()));
        break;
    case CONSTANT_Double:
        b.adicionar("high_bytes", hex(e->highBytes, 8))
            .adicionar("low_bytes", hex(e->lowBytes, 8))
            .adicionar("valor", formatarDoubleJava(e->valorDouble()));
        break;
    case CONSTANT_Class:
        b.adicionar("name_index", cp.referencia(e->nameIndex, utf8));
        break;
    case CONSTANT_String:
        b.adicionar("string_index", cp.referencia(e->stringIndex, utf8));
        break;
    case CONSTANT_Fieldref:
    case CONSTANT_Methodref:
    case CONSTANT_InterfaceMethodref:
        b.adicionar("class_index", cp.referencia(e->classIndex, bitTag(CONSTANT_Class)))
            .adicionar("name_and_type_index",
                       cp.referencia(e->nameAndTypeIndex, bitTag(CONSTANT_NameAndType)));
        break;
    case CONSTANT_NameAndType:
        b.adicionar("name_index", cp.referencia(e->nameIndex, utf8))
            .adicionar("descriptor_index", cp.referencia(e->descriptorIndex, utf8));
        break;
    case CONSTANT_MethodHandle:
        b.adicionar("reference_kind",
                    texto(e->referenceKind) + " [" + nomeReferenceKind(e->referenceKind) + "]")
            .adicionar("reference_index",
                       cp.referencia(e->referenceIndex, tagsDoReferenceKind(e->referenceKind)));
        break;
    case CONSTANT_MethodType:
        b.adicionar("descriptor_index", cp.referencia(e->descriptorIndex, utf8));
        break;
    case CONSTANT_InvokeDynamic:
        b.adicionar("bootstrap_method_attr_index", texto(e->bootstrapMethodAttrIndex))
            .adicionar("name_and_type_index",
                       cp.referencia(e->nameAndTypeIndex, bitTag(CONSTANT_NameAndType)));
        break;
    default:
        break;
    }
    b.escrever(out, 8 + largura);
}

/**
 * @brief Exibe a seção "CONSTANT POOL".
 * @param[in] cp constant pool.
 * @param[out] out fluxo de saída.
 * @details Chama exibirEntradaPool() para os índices 1 a count - 1, com o
 * índice alinhado pela quantidade de dígitos do maior índice.
 */
static void exibirConstantPool(const ConstantPool& cp, std::ostream& out) {
    const u2 n = cp.count();
    escreverSecao(out, "CONSTANT POOL (constant_pool_count = " + texto(n) + ", entradas #1 a #" +
                           texto(n > 0 ? n - 1u : 0u) + ")");
    if (n <= 1) {
        out << "  (vazio)\n";
        return;
    }
    const std::size_t largura = digitos(static_cast<unsigned long long>(n) - 1u);
    for (u4 i = 1; i < n; ++i) {
        exibirEntradaPool(cp, static_cast<u2>(i), largura, out);
    }
}

/**
 * @brief Exibe a seção "INTERFACES".
 * @param[in] cf arquivo .class.
 * @param[out] out fluxo de saída.
 * @details Uma linha por interface com o índice e o nome resolvido.
 */
static void exibirInterfaces(const ClassFile& cf, std::ostream& out) {
    escreverSecao(out, "INTERFACES (interfaces_count = " + texto(cf.interfaces.size()) + ")");
    if (cf.interfaces.empty()) {
        out << "  (nenhuma)\n";
        return;
    }
    for (std::size_t i = 0; i < cf.interfaces.size(); ++i) {
        out << "  [" << i << "] "
            << cf.constantPool.referencia(cf.interfaces[i], bitTag(CONSTANT_Class)) << '\n';
    }
}

static void exibirListaAtributos(const ConstantPool& cp, const std::vector<AttributeInfo>& lista,
                                 std::size_t recuo, std::ostream& out);

/**
 * @brief Descreve um verification_type_info da StackMapTable.
 * @param[in] cp constant pool.
 * @param[in] v item de verificação.
 * @return por exemplo "int", "top", "class #78 <[Ljava/lang/String;>" ou
 *         "uninitialized (new no pc 10)".
 * @details Um switch pela tag (JVMS 4.7.4).
 */
static std::string descreverTipoVerificacao(const ConstantPool& cp, const VerificationTypeInfo& v) {
    switch (v.tag) {
    case ITEM_Top: return "top";
    case ITEM_Integer: return "int";
    case ITEM_Float: return "float";
    case ITEM_Double: return "double";
    case ITEM_Long: return "long";
    case ITEM_Null: return "null";
    case ITEM_UninitializedThis: return "uninitialized_this";
    case ITEM_Object: return "class " + cp.referencia(v.valor, bitTag(CONSTANT_Class));
    case ITEM_Uninitialized: return "uninitialized (new no pc " + texto(v.valor) + ")";
    default: break;
    }
    return "<tag invalida " + texto(v.tag) + ">";
}

/**
 * @brief Exibe uma lista de verification_type_info, um por linha.
 * @param[in] cp constant pool.
 * @param[in] rotulo "locals" ou "stack".
 * @param[in] lista itens.
 * @param[in] recuo recuo das linhas.
 * @param[out] out fluxo de saída.
 * @details Escreve `rotulo (n):` e depois `[k] tipo` para cada item.
 */
static void exibirListaVerificacao(const ConstantPool& cp, const char* rotulo,
                                   const std::vector<VerificationTypeInfo>& lista,
                                   std::size_t recuo, std::ostream& out) {
    out << espacos(recuo) << rotulo << " (" << lista.size() << ")"
        << (lista.empty() ? " : []" : ":") << '\n';
    for (std::size_t i = 0; i < lista.size(); ++i) {
        out << espacos(recuo + 2) << "[" << i << "] " << descreverTipoVerificacao(cp, lista[i]) << '\n';
    }
}

/**
 * @brief Exibe os frames de uma StackMapTable.
 * @param[in] cp constant pool.
 * @param[in] frames frames decodificados.
 * @param[in] recuo recuo dos frames.
 * @param[out] out fluxo de saída.
 * @details Para cada frame mostra o formato, frame_type, offset_delta e o pc
 * absoluto a que ele se aplica (o primeiro é offset_delta; os seguintes são
 * pc_anterior + offset_delta + 1, JVMS 4.7.4), além dos locais e da pilha
 * quando o formato os tem.
 */
static void exibirFrames(const ConstantPool& cp, const std::vector<StackMapFrame>& frames,
                         std::size_t recuo, std::ostream& out) {
    long long pc = -1;
    for (std::size_t i = 0; i < frames.size(); ++i) {
        const StackMapFrame& f = frames[i];
        pc = (i == 0) ? static_cast<long long>(f.offsetDelta) : pc + f.offsetDelta + 1;
        out << espacos(recuo) << "[" << i << "] " << nomeTipoFrame(f.frameType)
            << " (frame_type = " << static_cast<unsigned int>(f.frameType) << ")\n";
        BlocoCampos b;
        b.adicionar("offset_delta", texto(f.offsetDelta) + " (pc " + textoComSinal(pc) + ")");
        if (f.frameType >= 248 && f.frameType <= 250) {
            b.adicionar("locais removidos", texto(251u - f.frameType));
        }
        b.escrever(out, recuo + 6);
        const bool temLocais = f.frameType >= 252;
        const bool temPilha = (f.frameType >= 64 && f.frameType <= 127) || f.frameType == 247 ||
                              f.frameType == 255;
        if (temLocais) {
            exibirListaVerificacao(cp, "locals", f.locals, recuo + 6, out);
        }
        if (temPilha) {
            exibirListaVerificacao(cp, "stack", f.stack, recuo + 6, out);
        }
    }
}

/**
 * @brief Exibe o bytecode de um Code desmontado, uma instrução por linha.
 * @param[in] cp constant pool.
 * @param[in] codigo bytes do code[].
 * @param[in] recuo recuo das linhas.
 * @param[out] out fluxo de saída.
 * @details Chama desmontarCodigo() e, para cada instrução, formatarInstrucao().
 * O pc fica alinhado à direita. As linhas extras dos switches ("chave: destino")
 * ficam com os dois-pontos alinhados. Se a desmontagem parar num erro
 * (opcode inválido, instrução truncada...), escreve uma marcação com o pc,
 * o opcode e quantos bytes deixaram de ser exibidos.
 */
static void exibirBytecode(const ConstantPool& cp, const std::vector<u1>& codigo,
                           std::size_t recuo, std::ostream& out) {
    const ResultadoDesmontagem r = desmontarCodigo(codigo);
    const unsigned long long maiorPc =
        codigo.empty() ? 0u : static_cast<unsigned long long>(codigo.size()) - 1u;
    const std::size_t largura = std::max<std::size_t>(3u, digitos(maiorPc));
    for (std::size_t i = 0; i < r.instrucoes.size(); ++i) {
        const Instrucao& ins = r.instrucoes[i];
        const std::vector<std::string> linhas = formatarInstrucao(ins, cp, codigo.size());
        out << espacos(recuo) << alinharDireita(texto(ins.pc), largura) << ": " << linhas[0] << '\n';
        if (linhas.size() > 1) {
            std::size_t chaveMaxima = 0;
            for (std::size_t k = 1; k < linhas.size(); ++k) {
                const std::size_t p = linhas[k].find(':');
                if (p != std::string::npos && p > chaveMaxima) {
                    chaveMaxima = p;
                }
            }
            for (std::size_t k = 1; k < linhas.size(); ++k) {
                const std::size_t p = linhas[k].find(':');
                const std::size_t pad = (p != std::string::npos && p < chaveMaxima) ? chaveMaxima - p : 0;
                out << espacos(recuo + largura + 6 + pad) << linhas[k] << '\n';
            }
        }
    }
    if (r.status != INSTRUCAO_OK) {
        const u1 op = (r.pcErro < codigo.size()) ? codigo[r.pcErro] : 0;
        out << espacos(recuo) << alinharDireita(texto(r.pcErro), largura) << ": <ERRO: "
            << descreverStatus(r.status) << "; opcode " << hex(op, 2) << " ("
            << infoOpcode(op).mnemonic << ")>\n";
        out << espacos(recuo) << "  decodificacao interrompida: "
            << texto(codigo.size() - r.pcErro) << " byte(s) do code[] a partir do pc "
            << texto(r.pcErro) << " nao foram exibidos\n";
    }
}

/**
 * @brief Exibe o conteúdo de um atributo Code.
 * @param[in] cp constant pool.
 * @param[in] c Code decodificado.
 * @param[in,out] cabecalho bloco com attribute_name_index/attribute_length, completado e escrito aqui.
 * @param[in] recuo recuo dos campos.
 * @param[out] out fluxo de saída.
 * @details Mostra max_stack, max_locals e code_length; o bytecode desmontado
 * (exibirBytecode()); a exception_table com catch_type resolvido ("any" para
 * 0); e os atributos aninhados (LineNumberTable, LocalVariableTable,
 * StackMapTable...).
 */
static void exibirCode(const ConstantPool& cp, const CodeAttribute& c, BlocoCampos& cabecalho,
                       std::size_t recuo, std::ostream& out) {
    cabecalho.adicionar("max_stack", texto(c.maxStack))
        .adicionar("max_locals", texto(c.maxLocals))
        .adicionar("code_length", texto(c.code.size()));
    cabecalho.escrever(out, recuo);
    if (c.code.empty() || c.code.size() > 65535u) {
        out << espacos(recuo) << "AVISO: code_length deveria estar entre 1 e 65535\n";
    }
    out << espacos(recuo) << "bytecode:\n";
    exibirBytecode(cp, c.code, recuo + 2, out);

    BlocoCampos b;
    b.adicionar("exception_table_length", texto(c.exceptionTable.size()));
    b.escrever(out, recuo);
    if (!c.exceptionTable.empty()) {
        out << espacos(recuo + 2) << "Nr.  start_pc  end_pc  handler_pc  catch_type\n";
        for (std::size_t i = 0; i < c.exceptionTable.size(); ++i) {
            const ExceptionTableEntry& e = c.exceptionTable[i];
            char t[96];
            std::snprintf(t, sizeof(t), "%-4s %8u  %6u  %10u  ", ("[" + texto(i) + "]").c_str(),
                          static_cast<unsigned int>(e.startPc), static_cast<unsigned int>(e.endPc),
                          static_cast<unsigned int>(e.handlerPc));
            out << espacos(recuo + 2) << t
                << referenciaOpcional(cp, e.catchType, bitTag(CONSTANT_Class), "any") << '\n';
        }
    }
    b.adicionar("attributes_count", texto(c.attributes.size()));
    b.escrever(out, recuo);
    exibirListaAtributos(cp, c.attributes, recuo, out);
}

/**
 * @brief Exibe uma LocalVariableTable ou LocalVariableTypeTable.
 * @param[in] cp constant pool.
 * @param[in] tabela linhas da tabela.
 * @param[in] ehTipos true para LocalVariableTypeTable (a última coluna é signature).
 * @param[in] recuo recuo das linhas.
 * @param[out] out fluxo de saída.
 * @details Uma linha por variável: start_pc, length, index, nome e descritor
 * (ou assinatura genérica), estes dois como referências ao pool.
 */
static void exibirTabelaVariaveis(const ConstantPool& cp, const std::vector<LocalVariableEntry>& tabela,
                                  bool ehTipos, std::size_t recuo, std::ostream& out) {
    if (tabela.empty()) {
        return;
    }
    out << espacos(recuo) << "Nr.  start_pc  length  index  name_index / "
        << (ehTipos ? "signature_index" : "descriptor_index") << '\n';
    for (std::size_t i = 0; i < tabela.size(); ++i) {
        const LocalVariableEntry& v = tabela[i];
        char t[96];
        std::snprintf(t, sizeof(t), "%-4s %8u  %6u  %5u  ", ("[" + texto(i) + "]").c_str(),
                      static_cast<unsigned int>(v.startPc), static_cast<unsigned int>(v.length),
                      static_cast<unsigned int>(v.index));
        out << espacos(recuo) << t << cp.referencia(v.nameIndex, bitTag(CONSTANT_Utf8)) << "  "
            << cp.referencia(v.descriptorIndex, bitTag(CONSTANT_Utf8)) << '\n';
    }
}

/**
 * @brief Exibe um atributo (cabeçalho e conteúdo).
 * @param[in] cp constant pool.
 * @param[in] a atributo.
 * @param[in] posicao posição do atributo na lista (para o título "[k] Nome").
 * @param[in] recuo recuo do título; os campos ficam 6 espaços mais para dentro.
 * @param[out] out fluxo de saída.
 * @details Escreve o título com o nome, attribute_name_index e
 * attribute_length e, conforme o tipo, os campos decodificados (ver cada caso
 * do switch). Atributos desconhecidos mostram os bytes em hexadecimal
 * (limitados a LIMITE_HEX); os malformados mostram o motivo e os bytes.
 */
static void exibirAtributo(const ConstantPool& cp, const AttributeInfo& a, std::size_t posicao,
                           std::size_t recuo, std::ostream& out) {
    const std::string nome =
        a.nome.empty() ? cp.resolverUtf8(a.attributeNameIndex) : escaparTexto(a.nome, false);
    out << espacos(recuo) << "[" << posicao << "] " << nome << '\n';
    const std::size_t r = recuo + 6;
    const u4 utf8 = bitTag(CONSTANT_Utf8);
    const u4 classe = bitTag(CONSTANT_Class);
    BlocoCampos b;
    b.adicionar("attribute_name_index", cp.referencia(a.attributeNameIndex, utf8))
        .adicionar("attribute_length", texto(a.attributeLength));

    if (a.malformado || a.tipo == ATRIBUTO_DESCONHECIDO) {
        b.escrever(out, r);
        if (a.malformado) {
            out << espacos(r) << "AVISO: atributo malformado: " << a.erro << '\n';
            out << espacos(r) << "(conteudo exibido em hexadecimal)\n";
        } else {
            out << espacos(r) << "(atributo nao reconhecido; conteudo em hexadecimal)\n";
        }
        const std::vector<std::string> linhas = linhasHex(a.info, LIMITE_HEX);
        for (std::size_t i = 0; i < linhas.size(); ++i) {
            out << espacos(r + 2) << linhas[i] << '\n';
        }
        return;
    }

    switch (a.tipo) {
    case ATRIBUTO_DESCONHECIDO:
        break;
    case ATRIBUTO_CONSTANT_VALUE:
        b.adicionar("constantvalue_index",
                    cp.referencia(a.constantValueIndex,
                                  bitTag(CONSTANT_Integer) | bitTag(CONSTANT_Float) |
                                      bitTag(CONSTANT_Long) | bitTag(CONSTANT_Double) |
                                      bitTag(CONSTANT_String)));
        b.escrever(out, r);
        break;
    case ATRIBUTO_CODE:
        if (a.code) {
            exibirCode(cp, *a.code, b, r, out);
        } else {
            b.escrever(out, r);
        }
        break;
    case ATRIBUTO_STACK_MAP_TABLE:
        b.adicionar("number_of_entries", texto(a.entries.size()));
        b.escrever(out, r);
        exibirFrames(cp, a.entries, r + 2, out);
        break;
    case ATRIBUTO_EXCEPTIONS:
        b.adicionar("number_of_exceptions", texto(a.exceptionIndexTable.size()));
        b.escrever(out, r);
        for (std::size_t i = 0; i < a.exceptionIndexTable.size(); ++i) {
            out << espacos(r + 2) << "[" << i << "] "
                << cp.referencia(a.exceptionIndexTable[i], classe) << '\n';
        }
        break;
    case ATRIBUTO_INNER_CLASSES:
        b.adicionar("number_of_classes", texto(a.classes.size()));
        b.escrever(out, r);
        for (std::size_t i = 0; i < a.classes.size(); ++i) {
            const InnerClassEntry& c = a.classes[i];
            out << espacos(r + 2) << "[" << i << "]\n";
            b.adicionar("inner_class_info_index", cp.referencia(c.innerClassInfoIndex, classe))
                .adicionar("outer_class_info_index",
                           referenciaOpcional(cp, c.outerClassInfoIndex, classe,
                                              "nenhuma (classe local, anonima ou de topo)"))
                .adicionar("inner_name_index",
                           referenciaOpcional(cp, c.innerNameIndex, utf8, "anonima"))
                .adicionar("inner_class_access_flags",
                           formatarFlags(c.innerClassAccessFlags, FLAGS_CLASSE_INTERNA));
            b.escrever(out, r + 6);
        }
        break;
    case ATRIBUTO_ENCLOSING_METHOD:
        b.adicionar("class_index", cp.referencia(a.classIndex, classe))
            .adicionar("method_index",
                       referenciaOpcional(cp, a.methodIndex, bitTag(CONSTANT_NameAndType),
                                          "nenhum (nao esta dentro de um metodo)"));
        b.escrever(out, r);
        break;
    case ATRIBUTO_SYNTHETIC:
    case ATRIBUTO_DEPRECATED:
        b.escrever(out, r);
        break;
    case ATRIBUTO_SIGNATURE:
        b.adicionar("signature_index", cp.referencia(a.signatureIndex, utf8));
        b.escrever(out, r);
        break;
    case ATRIBUTO_SOURCE_FILE:
        b.adicionar("sourcefile_index", cp.referencia(a.sourceFileIndex, utf8));
        b.escrever(out, r);
        break;
    case ATRIBUTO_SOURCE_DEBUG_EXTENSION:
        b.adicionar("debug_extension", "\"" + escaparTexto(a.debugExtension, true) + "\"");
        b.escrever(out, r);
        break;
    case ATRIBUTO_LINE_NUMBER_TABLE:
        b.adicionar("line_number_table_length", texto(a.lineNumberTable.size()));
        b.escrever(out, r);
        if (!a.lineNumberTable.empty()) {
            out << espacos(r + 2) << "Nr.  start_pc  line_number\n";
            for (std::size_t i = 0; i < a.lineNumberTable.size(); ++i) {
                char t[64];
                std::snprintf(t, sizeof(t), "%-4s %8u  %11u", ("[" + texto(i) + "]").c_str(),
                              static_cast<unsigned int>(a.lineNumberTable[i].startPc),
                              static_cast<unsigned int>(a.lineNumberTable[i].lineNumber));
                out << espacos(r + 2) << t << '\n';
            }
        }
        break;
    case ATRIBUTO_LOCAL_VARIABLE_TABLE:
        b.adicionar("local_variable_table_length", texto(a.localVariableTable.size()));
        b.escrever(out, r);
        exibirTabelaVariaveis(cp, a.localVariableTable, false, r + 2, out);
        break;
    case ATRIBUTO_LOCAL_VARIABLE_TYPE_TABLE:
        b.adicionar("local_variable_type_table_length", texto(a.localVariableTable.size()));
        b.escrever(out, r);
        exibirTabelaVariaveis(cp, a.localVariableTable, true, r + 2, out);
        break;
    case ATRIBUTO_BOOTSTRAP_METHODS:
        b.adicionar("num_bootstrap_methods", texto(a.bootstrapMethods.size()));
        b.escrever(out, r);
        for (std::size_t i = 0; i < a.bootstrapMethods.size(); ++i) {
            const BootstrapMethodEntry& m = a.bootstrapMethods[i];
            out << espacos(r + 2) << "[" << i << "]\n";
            b.adicionar("bootstrap_method_ref",
                        cp.referencia(m.bootstrapMethodRef, bitTag(CONSTANT_MethodHandle)))
                .adicionar("num_bootstrap_arguments", texto(m.bootstrapArguments.size()));
            b.escrever(out, r + 6);
            for (std::size_t k = 0; k < m.bootstrapArguments.size(); ++k) {
                out << espacos(r + 8) << "[" << k << "] " << cp.referencia(m.bootstrapArguments[k])
                    << '\n';
            }
        }
        break;
    case ATRIBUTO_METHOD_PARAMETERS:
        b.adicionar("parameters_count", texto(a.parameters.size()));
        b.escrever(out, r);
        for (std::size_t i = 0; i < a.parameters.size(); ++i) {
            const MethodParameterEntry& p = a.parameters[i];
            out << espacos(r + 2) << "[" << i << "] name_index: "
                << referenciaOpcional(cp, p.nameIndex, utf8, "sem nome")
                << "  access_flags: " << formatarFlags(p.accessFlags, FLAGS_PARAMETRO) << '\n';
        }
        break;
    }
}

/**
 * @brief Exibe uma lista de atributos.
 * @param[in] cp constant pool.
 * @param[in] lista atributos.
 * @param[in] recuo recuo dos títulos.
 * @param[out] out fluxo de saída.
 * @details Chama exibirAtributo() para cada item, na ordem do arquivo.
 */
static void exibirListaAtributos(const ConstantPool& cp, const std::vector<AttributeInfo>& lista,
                                 std::size_t recuo, std::ostream& out) {
    for (std::size_t i = 0; i < lista.size(); ++i) {
        exibirAtributo(cp, lista[i], i, recuo, out);
    }
}

/**
 * @brief Associa um bit de access_flags à palavra-chave Java de campo e de método.
 */
struct ModificadorJava {
    u2 bit;              /**< Máscara do bit (por exemplo 0x0008). */
    const char* campo;   /**< Palavra-chave num campo, ou nullptr se não existe. */
    const char* metodo;  /**< Palavra-chave num método, ou nullptr se não existe. */
};

/**
 * @brief Modificadores Java de um campo ou método, para a linha "declaracao (Java)".
 * @param[in] flags access_flags do membro.
 * @param[in] ehMetodo true para method_info, false para field_info.
 * @return por exemplo "public static final"; vazio se não houver modificador.
 * @details Só entram as flags que são palavras-chave do código-fonte, na ordem da
 * JVMS; ACC_STRICT vira "strictfp". bridge, varargs, synthetic, enum e bits
 * desconhecidos não são modificadores Java e continuam visíveis na linha access_flags.
 */
static std::string modificadoresJava(u2 flags, bool ehMetodo) {
    static const ModificadorJava TABELA[] = {
        {0x0001, "public", "public"},  {0x0002, "private", "private"},
        {0x0004, "protected", "protected"}, {0x0008, "static", "static"},
        {0x0010, "final", "final"},    {0x0020, nullptr, "synchronized"},
        {0x0040, "volatile", nullptr}, {0x0080, "transient", nullptr},
        {0x0100, nullptr, "native"},   {0x0400, nullptr, "abstract"},
        {0x0800, nullptr, "strictfp"}};
    std::string r;
    for (std::size_t i = 0; i < sizeof(TABELA) / sizeof(TABELA[0]); ++i) {
        const char* nome = ehMetodo ? TABELA[i].metodo : TABELA[i].campo;
        if (nome != nullptr && (flags & TABELA[i].bit) != 0) {
            r += (r.empty() ? "" : " ");
            r += nome;
        }
    }
    return r;
}

/**
 * @brief Exibe a seção "FIELDS" ou "METHODS".
 * @param[in] cf arquivo .class.
 * @param[in] membros fields ou methods.
 * @param[in] ehMetodo true para methods (muda as flags e a declaração).
 * @param[out] out fluxo de saída.
 * @details Para cada membro: título "[k] nome descritor", name_index,
 * descriptor_index, access_flags (hex + nomes), a declaração equivalente em
 * Java (construtores com o nome da classe e `<clinit>` como "static {}") e os
 * atributos.
 */
static void exibirMembros(const ClassFile& cf, const std::vector<MemberInfo>& membros, bool ehMetodo,
                          std::ostream& out) {
    const ConstantPool& cp = cf.constantPool;
    const char* titulo = ehMetodo ? "METHODS (methods_count = " : "FIELDS (fields_count = ";
    escreverSecao(out, titulo + texto(membros.size()) + ")");
    if (membros.empty()) {
        out << (ehMetodo ? "  (nenhum metodo)\n" : "  (nenhum campo)\n");
        return;
    }
    const u4 utf8 = bitTag(CONSTANT_Utf8);
    for (std::size_t i = 0; i < membros.size(); ++i) {
        const MemberInfo& m = membros[i];
        const std::string nome = cp.resolverUtf8(m.nameIndex);
        const std::string descritor = cp.resolverUtf8(m.descriptorIndex);
        const ContextoFlags contexto = ehMetodo ? FLAGS_METODO : FLAGS_CAMPO;
        const std::string flags = modificadoresJava(m.accessFlags, ehMetodo);
        std::string declaracao;
        if (ehMetodo) {
            if (nome == "<clinit>") {
                declaracao = "static {}";
            } else if (nome == "<init>") {
                declaracao = assinaturaMetodoJava(flags, nomeComPontos(nomeSimples(cf.nomeClasse())),
                                                  descritor, true);
            } else {
                declaracao = assinaturaMetodoJava(flags, nome, descritor, false);
            }
        } else {
            bool ok = false;
            const std::string tipo = descritorCampoParaJava(descritor, ok);
            declaracao = (flags.empty() ? std::string() : flags + " ") + tipo + " " + nome;
        }
        out << "\n  [" << i << "] " << nome << " " << descritor << '\n';
        BlocoCampos b;
        b.adicionar("name_index", cp.referencia(m.nameIndex, utf8))
            .adicionar("descriptor_index", cp.referencia(m.descriptorIndex, utf8))
            .adicionar("access_flags", formatarFlags(m.accessFlags, contexto))
            .adicionar("declaracao (Java)", declaracao)
            .adicionar("attributes_count", texto(m.attributes.size()));
        b.escrever(out, 8);
        exibirListaAtributos(cp, m.attributes, 8, out);
    }
}

void displayClassFile(const ClassFile& cf, std::ostream& out) {
    exibirInformacoesGerais(cf, out);
    exibirConstantPool(cf.constantPool, out);
    exibirInterfaces(cf, out);
    exibirMembros(cf, cf.fields, false, out);
    exibirMembros(cf, cf.methods, true, out);
    escreverSecao(out, "ATTRIBUTES (attributes_count = " + texto(cf.attributes.size()) + ")");
    if (cf.attributes.empty()) {
        out << "  (nenhum atributo)\n";
    }
    exibirListaAtributos(cf.constantPool, cf.attributes, 2, out);
    out << '\n' << LINHA_DUPLA << '\n';
}

} // namespace jvm
