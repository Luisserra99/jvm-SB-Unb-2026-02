/**
 * @file atributos.cpp
 * @brief Implementação da leitura e decodificação dos atributos (JVMS 4.7).
 */
#include "atributos.hpp"

#include <algorithm>
#include <utility>

#include "formatacao.hpp"
#include "utf8_modificado.hpp"

namespace jvm {

AttributeInfo::AttributeInfo()
    : attributeNameIndex(0),
      attributeLength(0),
      offset(0),
      tipo(ATRIBUTO_DESCONHECIDO),
      malformado(false),
      constantValueIndex(0),
      classIndex(0),
      methodIndex(0),
      signatureIndex(0),
      sourceFileIndex(0) {}

CodeAttribute::CodeAttribute() : maxStack(0), maxLocals(0), offsetCode(0) {}

/**
 * @brief Associação entre o nome de um atributo e o seu tipo.
 */
struct NomeAtributo {
    const char* nome;   /**< Nome exato do atributo na JVMS. */
    TipoAtributo tipo;  /**< Tipo correspondente. */
};

/** @brief Atributos reconhecidos pelo leitor (JVMS SE 8, seção 4.7). */
static const NomeAtributo TABELA_ATRIBUTOS[] = {
    {"ConstantValue", ATRIBUTO_CONSTANT_VALUE},
    {"Code", ATRIBUTO_CODE},
    {"StackMapTable", ATRIBUTO_STACK_MAP_TABLE},
    {"Exceptions", ATRIBUTO_EXCEPTIONS},
    {"InnerClasses", ATRIBUTO_INNER_CLASSES},
    {"EnclosingMethod", ATRIBUTO_ENCLOSING_METHOD},
    {"Synthetic", ATRIBUTO_SYNTHETIC},
    {"Signature", ATRIBUTO_SIGNATURE},
    {"SourceFile", ATRIBUTO_SOURCE_FILE},
    {"SourceDebugExtension", ATRIBUTO_SOURCE_DEBUG_EXTENSION},
    {"LineNumberTable", ATRIBUTO_LINE_NUMBER_TABLE},
    {"LocalVariableTable", ATRIBUTO_LOCAL_VARIABLE_TABLE},
    {"LocalVariableTypeTable", ATRIBUTO_LOCAL_VARIABLE_TYPE_TABLE},
    {"Deprecated", ATRIBUTO_DEPRECATED},
    {"BootstrapMethods", ATRIBUTO_BOOTSTRAP_METHODS},
    {"MethodParameters", ATRIBUTO_METHOD_PARAMETERS},
    {nullptr, ATRIBUTO_DESCONHECIDO}};

TipoAtributo tipoAtributoPorNome(const std::string& nome) {
    for (const NomeAtributo* a = TABELA_ATRIBUTOS; a->nome != nullptr; ++a) {
        if (nome == a->nome) {
            return a->tipo;
        }
    }
    return ATRIBUTO_DESCONHECIDO;
}

std::string nomeTipoFrame(u1 frameType) {
    if (frameType <= 63) {
        return "same_frame";
    }
    if (frameType <= 127) {
        return "same_locals_1_stack_item_frame";
    }
    if (frameType <= 246) {
        return "reservado";
    }
    if (frameType == 247) {
        return "same_locals_1_stack_item_frame_extended";
    }
    if (frameType <= 250) {
        return "chop_frame";
    }
    if (frameType == 251) {
        return "same_frame_extended";
    }
    if (frameType <= 254) {
        return "append_frame";
    }
    return "full_frame";
}

/**
 * @brief Lê um verification_type_info.
 * @param[in,out] leitor leitor posicionado no byte da tag.
 * @param[out] v recebe a tag e, para Object/Uninitialized, o u2 seguinte.
 * @details Tags 0 a 6 não têm dados extras; 7 (Object) tem cpool_index e
 * 8 (Uninitialized) tem o offset do new. Tags maiores que 8 são inválidas.
 * @exception ClassFormatError se faltar byte ou a tag for inválida.
 */
static void lerTipoVerificacao(LeitorBytes& leitor, VerificationTypeInfo& v) {
    const std::size_t offsetTag = leitor.offsetAbsoluto();
    v.tag = leitor.lerU1("verification_type_info.tag");
    v.valor = 0;
    if (v.tag == ITEM_Object) {
        v.valor = leitor.lerU2("Object_variable_info.cpool_index");
    } else if (v.tag == ITEM_Uninitialized) {
        v.valor = leitor.lerU2("Uninitialized_variable_info.offset");
    } else if (v.tag > ITEM_Uninitialized) {
        throw ClassFormatError("verification_type_info com tag invalida " + texto(v.tag),
                               offsetTag);
    }
}

/**
 * @brief Lê n verification_type_info seguidos.
 * @param[in,out] leitor leitor posicionado no primeiro item.
 * @param[in] n quantidade de itens.
 * @param[out] lista recebe os itens.
 * @param[in] campo nome da contagem (para a mensagem de erro).
 * @details Valida a contagem (no mínimo 1 byte por item) antes de reservar
 * memória e chama lerTipoVerificacao() n vezes.
 * @exception ClassFormatError se faltarem bytes.
 */
static void lerListaVerificacao(LeitorBytes& leitor, std::size_t n,
                                std::vector<VerificationTypeInfo>& lista, const char* campo) {
    leitor.exigirContagem(n, 1, campo);
    lista.clear();
    lista.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        VerificationTypeInfo v;
        lerTipoVerificacao(leitor, v);
        lista.push_back(v);
    }
}

/**
 * @brief Decodifica o conteúdo de um atributo StackMapTable.
 * @param[in,out] leitor sub-leitor limitado ao attribute_length.
 * @param[out] a atributo cujo campo entries é preenchido.
 * @details Lê number_of_entries e, para cada frame, frame_type; conforme a
 * faixa de frame_type (ver StackMapFrame) lê offset_delta explícito, os
 * locais e/ou os itens de pilha. frame_type reservado (128-246) é erro.
 * @exception ClassFormatError se o conteúdo estiver inconsistente.
 */
static void lerStackMapTable(LeitorBytes& leitor, AttributeInfo& a) {
    const u2 n = leitor.lerU2("number_of_entries");
    leitor.exigirContagem(n, 1, "number_of_entries");
    a.entries.reserve(n);
    for (u4 i = 0; i < n; ++i) {
        StackMapFrame f;
        const std::size_t offsetFrame = leitor.offsetAbsoluto();
        f.frameType = leitor.lerU1("frame_type");
        const u1 t = f.frameType;
        if (t <= 63) {
            f.offsetDelta = t;
        } else if (t <= 127) {
            f.offsetDelta = static_cast<u2>(t - 64);
            lerListaVerificacao(leitor, 1, f.stack, "stack");
        } else if (t <= 246) {
            throw ClassFormatError("frame_type reservado " + texto(t) + " na StackMapTable",
                                   offsetFrame);
        } else if (t == 247) {
            f.offsetDelta = leitor.lerU2("offset_delta");
            lerListaVerificacao(leitor, 1, f.stack, "stack");
        } else if (t <= 251) {
            f.offsetDelta = leitor.lerU2("offset_delta");
        } else if (t <= 254) {
            f.offsetDelta = leitor.lerU2("offset_delta");
            lerListaVerificacao(leitor, static_cast<std::size_t>(t - 251), f.locals, "locals");
        } else {
            f.offsetDelta = leitor.lerU2("offset_delta");
            const u2 nLocais = leitor.lerU2("number_of_locals");
            lerListaVerificacao(leitor, nLocais, f.locals, "number_of_locals");
            const u2 nPilha = leitor.lerU2("number_of_stack_items");
            lerListaVerificacao(leitor, nPilha, f.stack, "number_of_stack_items");
        }
        a.entries.push_back(f);
    }
}

/**
 * @brief Decodifica o conteúdo de um atributo Code.
 * @param[in,out] leitor sub-leitor limitado ao attribute_length.
 * @param[in] cp constant pool (para os atributos aninhados).
 * @param[out] a atributo cujo campo code é preenchido.
 * @details Lê max_stack, max_locals, code_length e o code[] (a checagem de
 * limites acontece antes da alocação), a exception_table (8 bytes por linha)
 * e os atributos aninhados com lerAtributos() no contexto CONTEXTO_CODE.
 * @exception ClassFormatError se o conteúdo estiver inconsistente.
 */
static void lerCode(LeitorBytes& leitor, const ConstantPool& cp, AttributeInfo& a) {
    std::shared_ptr<CodeAttribute> c = std::make_shared<CodeAttribute>();
    c->maxStack = leitor.lerU2("max_stack");
    c->maxLocals = leitor.lerU2("max_locals");
    const u4 tamanhoCodigo = leitor.lerU4("code_length");
    c->offsetCode = leitor.offsetAbsoluto();
    leitor.lerBytes(tamanhoCodigo, c->code, "code");
    const u2 nExcecoes = leitor.lerU2("exception_table_length");
    leitor.exigirContagem(nExcecoes, 8, "exception_table_length");
    c->exceptionTable.reserve(nExcecoes);
    for (u4 i = 0; i < nExcecoes; ++i) {
        ExceptionTableEntry e;
        e.startPc = leitor.lerU2("start_pc");
        e.endPc = leitor.lerU2("end_pc");
        e.handlerPc = leitor.lerU2("handler_pc");
        e.catchType = leitor.lerU2("catch_type");
        c->exceptionTable.push_back(e);
    }
    lerAtributos(leitor, cp, CONTEXTO_CODE, c->attributes);
    a.code = c;
}

/**
 * @brief Lê uma LocalVariableTable ou LocalVariableTypeTable.
 * @param[in,out] leitor sub-leitor limitado ao attribute_length.
 * @param[out] tabela recebe as linhas (10 bytes cada).
 * @details Lê a contagem, valida contra os bytes restantes e lê os 5 campos u2 de cada linha.
 * @exception ClassFormatError se faltarem bytes.
 */
static void lerTabelaVariaveis(LeitorBytes& leitor, std::vector<LocalVariableEntry>& tabela) {
    const u2 n = leitor.lerU2("local_variable_table_length");
    leitor.exigirContagem(n, 10, "local_variable_table_length");
    tabela.reserve(n);
    for (u4 i = 0; i < n; ++i) {
        LocalVariableEntry v;
        v.startPc = leitor.lerU2("start_pc");
        v.length = leitor.lerU2("length");
        v.nameIndex = leitor.lerU2("name_index");
        v.descriptorIndex = leitor.lerU2("descriptor_index/signature_index");
        v.index = leitor.lerU2("index");
        tabela.push_back(v);
    }
}

/**
 * @brief Decodifica o conteúdo de um atributo conhecido.
 * @param[in,out] leitor sub-leitor limitado ao attribute_length.
 * @param[in] cp constant pool.
 * @param[in] contexto onde o atributo aparece.
 * @param[in,out] a atributo com nome e tipo já definidos; recebe os campos tipados.
 * @details Um switch por tipo lê os campos na ordem da JVMS. No fim, exige
 * que o conteúdo tenha sido consumido por inteiro (bytes sobrando também é
 * inconsistência com o attribute_length). O Code fora de method_info é
 * marcado como malformado sem ser lido (evita recursão sem limite).
 * @exception ClassFormatError se o conteúdo estiver inconsistente.
 */
static void decodificarAtributo(LeitorBytes& leitor, const ConstantPool& cp,
                                ContextoAtributo contexto, AttributeInfo& a) {
    switch (a.tipo) {
    case ATRIBUTO_DESCONHECIDO:
        return;
    case ATRIBUTO_CONSTANT_VALUE:
        a.constantValueIndex = leitor.lerU2("constantvalue_index");
        break;
    case ATRIBUTO_CODE:
        if (contexto != CONTEXTO_METODO) {
            a.malformado = true;
            a.erro = "atributo Code fora de method_info (exibido como bytes crus)";
            return;
        }
        lerCode(leitor, cp, a);
        break;
    case ATRIBUTO_STACK_MAP_TABLE:
        lerStackMapTable(leitor, a);
        break;
    case ATRIBUTO_EXCEPTIONS: {
        const u2 n = leitor.lerU2("number_of_exceptions");
        leitor.exigirContagem(n, 2, "number_of_exceptions");
        a.exceptionIndexTable.reserve(n);
        for (u4 i = 0; i < n; ++i) {
            a.exceptionIndexTable.push_back(leitor.lerU2("exception_index_table"));
        }
        break;
    }
    case ATRIBUTO_INNER_CLASSES: {
        const u2 n = leitor.lerU2("number_of_classes");
        leitor.exigirContagem(n, 8, "number_of_classes");
        a.classes.reserve(n);
        for (u4 i = 0; i < n; ++i) {
            InnerClassEntry e;
            e.innerClassInfoIndex = leitor.lerU2("inner_class_info_index");
            e.outerClassInfoIndex = leitor.lerU2("outer_class_info_index");
            e.innerNameIndex = leitor.lerU2("inner_name_index");
            e.innerClassAccessFlags = leitor.lerU2("inner_class_access_flags");
            a.classes.push_back(e);
        }
        break;
    }
    case ATRIBUTO_ENCLOSING_METHOD:
        a.classIndex = leitor.lerU2("class_index");
        a.methodIndex = leitor.lerU2("method_index");
        break;
    case ATRIBUTO_SYNTHETIC:
    case ATRIBUTO_DEPRECATED:
        break;
    case ATRIBUTO_SIGNATURE:
        a.signatureIndex = leitor.lerU2("signature_index");
        break;
    case ATRIBUTO_SOURCE_FILE:
        a.sourceFileIndex = leitor.lerU2("sourcefile_index");
        break;
    case ATRIBUTO_SOURCE_DEBUG_EXTENSION: {
        std::vector<u1> bytes;
        leitor.lerBytes(leitor.restante(), bytes, "debug_extension");
        utf8ModificadoParaUtf8(bytes.empty() ? nullptr : &bytes[0], bytes.size(),
                               a.debugExtension);
        break;
    }
    case ATRIBUTO_LINE_NUMBER_TABLE: {
        const u2 n = leitor.lerU2("line_number_table_length");
        leitor.exigirContagem(n, 4, "line_number_table_length");
        a.lineNumberTable.reserve(n);
        for (u4 i = 0; i < n; ++i) {
            LineNumberEntry e;
            e.startPc = leitor.lerU2("start_pc");
            e.lineNumber = leitor.lerU2("line_number");
            a.lineNumberTable.push_back(e);
        }
        break;
    }
    case ATRIBUTO_LOCAL_VARIABLE_TABLE:
    case ATRIBUTO_LOCAL_VARIABLE_TYPE_TABLE:
        lerTabelaVariaveis(leitor, a.localVariableTable);
        break;
    case ATRIBUTO_BOOTSTRAP_METHODS: {
        const u2 n = leitor.lerU2("num_bootstrap_methods");
        leitor.exigirContagem(n, 4, "num_bootstrap_methods");
        a.bootstrapMethods.reserve(n);
        for (u4 i = 0; i < n; ++i) {
            BootstrapMethodEntry b;
            b.bootstrapMethodRef = leitor.lerU2("bootstrap_method_ref");
            const u2 nArgs = leitor.lerU2("num_bootstrap_arguments");
            leitor.exigirContagem(nArgs, 2, "num_bootstrap_arguments");
            b.bootstrapArguments.reserve(nArgs);
            for (u4 j = 0; j < nArgs; ++j) {
                b.bootstrapArguments.push_back(leitor.lerU2("bootstrap_arguments"));
            }
            a.bootstrapMethods.push_back(b);
        }
        break;
    }
    case ATRIBUTO_METHOD_PARAMETERS: {
        const u1 n = leitor.lerU1("parameters_count");
        leitor.exigirContagem(n, 4, "parameters_count");
        a.parameters.reserve(n);
        for (u4 i = 0; i < n; ++i) {
            MethodParameterEntry p;
            p.nameIndex = leitor.lerU2("name_index");
            p.accessFlags = leitor.lerU2("access_flags");
            a.parameters.push_back(p);
        }
        break;
    }
    }
    if (!leitor.fim()) {
        throw ClassFormatError("sobram " + texto(leitor.restante()) + " bytes no fim do atributo " +
                                   a.nome + " (attribute_length = " + texto(a.attributeLength) +
                                   ")",
                               leitor.offsetAbsoluto());
    }
}

/**
 * @brief Descarta os campos tipados de um atributo (usado quando ele é malformado).
 * @param[in,out] a atributo a limpar; nome, tamanho e bytes crus são mantidos.
 * @details Zera os índices e esvazia vetores e o ponteiro do Code, para que
 * nenhuma informação parcial seja exibida ou usada pelo interpretador.
 */
static void limparCamposTipados(AttributeInfo& a) {
    a.constantValueIndex = 0;
    a.code.reset();
    a.exceptionIndexTable.clear();
    a.classes.clear();
    a.classIndex = 0;
    a.methodIndex = 0;
    a.signatureIndex = 0;
    a.sourceFileIndex = 0;
    a.debugExtension.clear();
    a.lineNumberTable.clear();
    a.localVariableTable.clear();
    a.entries.clear();
    a.bootstrapMethods.clear();
    a.parameters.clear();
}

void lerAtributos(LeitorBytes& leitor, const ConstantPool& cp, ContextoAtributo contexto,
                  std::vector<AttributeInfo>& atributos) {
    const u2 n = leitor.lerU2("attributes_count");
    leitor.exigirContagem(n, 6, "attributes_count");
    atributos.clear();
    atributos.reserve(n);
    for (u4 i = 0; i < n; ++i) {
        AttributeInfo a;
        a.offset = leitor.offsetAbsoluto();
        a.attributeNameIndex = leitor.lerU2("attribute_name_index");
        const std::size_t offsetTamanho = leitor.offsetAbsoluto();
        a.attributeLength = leitor.lerU4("attribute_length");
        const std::string* nome = cp.textoUtf8(a.attributeNameIndex);
        a.nome = (nome != nullptr) ? *nome : std::string();
        a.tipo = (nome != nullptr) ? tipoAtributoPorNome(*nome) : ATRIBUTO_DESCONHECIDO;
        if (a.attributeLength > leitor.restante()) {
            throw ClassFormatError("attribute_length = " + texto(a.attributeLength) +
                                       " do atributo '" + escaparTexto(a.nome, false) +
                                       "' ultrapassa o fim dos dados (restam " +
                                       texto(leitor.restante()) + " bytes)",
                                   offsetTamanho);
        }
        LeitorBytes conteudo = leitor.extrairSubLeitor(a.attributeLength, "info");
        LeitorBytes copia = conteudo;
        copia.lerBytes(a.attributeLength, a.info, "info");
        try {
            decodificarAtributo(conteudo, cp, contexto, a);
        } catch (const ClassFormatError& erro) {
            limparCamposTipados(a);
            a.malformado = true;
            a.erro = erro.what();
        }
        atributos.push_back(std::move(a));
    }
}

const AttributeInfo* buscarAtributo(const std::vector<AttributeInfo>& atributos,
                                    TipoAtributo tipo) {
    const std::vector<AttributeInfo>::const_iterator it =
        std::find_if(atributos.begin(), atributos.end(), [tipo](const AttributeInfo& a) {
            return a.tipo == tipo && !a.malformado;
        });
    return (it != atributos.end()) ? &*it : nullptr;
}

} // namespace jvm
