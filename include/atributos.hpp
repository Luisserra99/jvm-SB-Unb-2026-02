/**
 * @file atributos.hpp
 * @brief Atributos do .class (JVMS 4.7): estruturas tipadas e leitura.
 *
 * Todo atributo guarda o nome, o tamanho e os bytes crus. Os atributos
 * conhecidos também são decodificados para estruturas tipadas. Se o conteúdo
 * de um atributo conhecido não bater com o attribute_length (faltam bytes,
 * sobram bytes ou há valores impossíveis), o atributo é marcado como
 * malformado e exibido como bytes crus, sem abortar a leitura do arquivo.
 */
#ifndef JVM_ATRIBUTOS_HPP
#define JVM_ATRIBUTOS_HPP

#include <memory>
#include <string>
#include <vector>

#include "constant_pool.hpp"
#include "leitor_bytes.hpp"
#include "tipos.hpp"

namespace jvm {

/**
 * @brief Atributos reconhecidos (identificados pelo nome no constant pool).
 */
enum TipoAtributo {
    ATRIBUTO_DESCONHECIDO,              /**< Nome não reconhecido (ou índice do nome inválido): só bytes crus. */
    ATRIBUTO_CONSTANT_VALUE,            /**< ConstantValue (4.7.2). */
    ATRIBUTO_CODE,                      /**< Code (4.7.3). */
    ATRIBUTO_STACK_MAP_TABLE,           /**< StackMapTable (4.7.4). */
    ATRIBUTO_EXCEPTIONS,                /**< Exceptions (4.7.5). */
    ATRIBUTO_INNER_CLASSES,             /**< InnerClasses (4.7.6). */
    ATRIBUTO_ENCLOSING_METHOD,          /**< EnclosingMethod (4.7.7). */
    ATRIBUTO_SYNTHETIC,                 /**< Synthetic (4.7.8). */
    ATRIBUTO_SIGNATURE,                 /**< Signature (4.7.9). */
    ATRIBUTO_SOURCE_FILE,               /**< SourceFile (4.7.10). */
    ATRIBUTO_SOURCE_DEBUG_EXTENSION,    /**< SourceDebugExtension (4.7.11). */
    ATRIBUTO_LINE_NUMBER_TABLE,         /**< LineNumberTable (4.7.12). */
    ATRIBUTO_LOCAL_VARIABLE_TABLE,      /**< LocalVariableTable (4.7.13). */
    ATRIBUTO_LOCAL_VARIABLE_TYPE_TABLE, /**< LocalVariableTypeTable (4.7.14). */
    ATRIBUTO_DEPRECATED,                /**< Deprecated (4.7.15). */
    ATRIBUTO_BOOTSTRAP_METHODS,         /**< BootstrapMethods (4.7.23). */
    ATRIBUTO_METHOD_PARAMETERS          /**< MethodParameters (4.7.24). */
};

/**
 * @brief Onde a lista de atributos aparece.
 * @details O atributo Code só é decodificado dentro de method_info; em
 * qualquer outro lugar (inclusive dentro de outro Code) vira bytes crus. Isso
 * segue a JVMS e impede recursão sem limite com arquivos maliciosos.
 */
enum ContextoAtributo {
    CONTEXTO_CLASSE,  /**< ClassFile.attributes. */
    CONTEXTO_CAMPO,   /**< field_info.attributes. */
    CONTEXTO_METODO,  /**< method_info.attributes. */
    CONTEXTO_CODE     /**< Code.attributes (atributos aninhados). */
};

/**
 * @brief Converte o nome de um atributo no tipo correspondente.
 * @param[in] nome nome lido do constant pool (por exemplo "LineNumberTable").
 * @return o TipoAtributo, ou ATRIBUTO_DESCONHECIDO.
 * @details Compara com a lista de nomes da JVMS (comparação exata, sensível a maiúsculas).
 */
TipoAtributo tipoAtributoPorNome(const std::string& nome);

/** @brief Uma linha da exception_table do atributo Code (JVMS 4.7.3). */
struct ExceptionTableEntry {
    u2 startPc;    /**< Início (inclusivo) da faixa protegida no code[]. */
    u2 endPc;      /**< Fim (exclusivo) da faixa protegida. */
    u2 handlerPc;  /**< Início do tratador. */
    u2 catchType;  /**< Índice de CONSTANT_Class da exceção tratada; 0 = qualquer (finally). */
};

/** @brief Uma linha da LineNumberTable (JVMS 4.7.12). */
struct LineNumberEntry {
    u2 startPc;     /**< pc onde a linha começa. */
    u2 lineNumber;  /**< Número da linha no arquivo-fonte. */
};

/**
 * @brief Uma linha da LocalVariableTable ou da LocalVariableTypeTable (JVMS 4.7.13/4.7.14).
 * @details As duas tabelas têm o mesmo layout; na LocalVariableTypeTable o
 * campo descriptorIndex guarda o signature_index.
 */
struct LocalVariableEntry {
    u2 startPc;          /**< pc onde a variável passa a existir. */
    u2 length;           /**< Tamanho da faixa em que a variável existe. */
    u2 nameIndex;        /**< Índice do Utf8 com o nome. */
    u2 descriptorIndex;  /**< Índice do Utf8 com o descritor (LVT) ou a assinatura genérica (LVTT). */
    u2 index;            /**< Slot da variável no vetor de locais. */
};

/** @brief Uma linha do atributo InnerClasses (JVMS 4.7.6). */
struct InnerClassEntry {
    u2 innerClassInfoIndex;    /**< CONSTANT_Class da classe interna. */
    u2 outerClassInfoIndex;    /**< CONSTANT_Class da classe externa; 0 se não é membro. */
    u2 innerNameIndex;         /**< Utf8 com o nome simples; 0 se anônima. */
    u2 innerClassAccessFlags;  /**< Flags declaradas no código-fonte. */
};

/** @brief Um método de bootstrap do atributo BootstrapMethods (JVMS 4.7.23). */
struct BootstrapMethodEntry {
    u2 bootstrapMethodRef;               /**< Índice de um CONSTANT_MethodHandle. */
    std::vector<u2> bootstrapArguments;  /**< Índices de constantes passadas ao bootstrap. */
};

/** @brief Um parâmetro do atributo MethodParameters (JVMS 4.7.24). */
struct MethodParameterEntry {
    u2 nameIndex;    /**< Utf8 com o nome do parâmetro; 0 = sem nome. */
    u2 accessFlags;  /**< final, synthetic, mandated. */
};

/** @brief Tags de verification_type_info (JVMS 4.7.4). */
enum TagVerificacao {
    ITEM_Top = 0,                /**< top. */
    ITEM_Integer = 1,            /**< int. */
    ITEM_Float = 2,              /**< float. */
    ITEM_Double = 3,             /**< double (ocupa 2 slots). */
    ITEM_Long = 4,               /**< long (ocupa 2 slots). */
    ITEM_Null = 5,               /**< null. */
    ITEM_UninitializedThis = 6,  /**< this ainda não inicializado (construtor). */
    ITEM_Object = 7,             /**< Objeto; usa cpool_index (CONSTANT_Class). */
    ITEM_Uninitialized = 8       /**< Objeto criado por new ainda não inicializado; usa offset. */
};

/** @brief Um verification_type_info de um frame da StackMapTable. */
struct VerificationTypeInfo {
    u1 tag;    /**< TagVerificacao. */
    u2 valor;  /**< cpool_index (ITEM_Object) ou offset do new (ITEM_Uninitialized); 0 nos demais. */
};

/**
 * @brief Um frame da StackMapTable (JVMS 4.7.4).
 * @details O formato é deduzido de frameType: 0-63 same_frame, 64-127
 * same_locals_1_stack_item_frame, 247 same_locals_1_stack_item_frame_extended,
 * 248-250 chop_frame, 251 same_frame_extended, 252-254 append_frame,
 * 255 full_frame. Os valores 128-246 são reservados (atributo malformado).
 */
struct StackMapFrame {
    u1 frameType;                              /**< Valor de frame_type. */
    u2 offsetDelta;                            /**< offset_delta (explícito ou deduzido de frameType). */
    std::vector<VerificationTypeInfo> locals;  /**< Locais (append_frame e full_frame). */
    std::vector<VerificationTypeInfo> stack;   /**< Pilha (same_locals_1_stack_item* e full_frame). */
};

/**
 * @brief Nome do formato de um frame da StackMapTable.
 * @param[in] frameType valor de frame_type.
 * @return por exemplo "same_frame", "chop_frame" ou "reservado".
 * @details Usa as faixas da JVMS 4.7.4.
 */
std::string nomeTipoFrame(u1 frameType);

struct CodeAttribute;

/**
 * @brief Um attribute_info com o conteúdo bruto e, se conhecido, decodificado.
 *
 * @details Estrutura "achatada": os campos tipados de todos os atributos
 * conhecidos ficam aqui e só o grupo correspondente a tipo é preenchido (os
 * demais ficam vazios ou zerados). O atributo Code é guardado à parte, por
 * ponteiro, porque contém uma lista de AttributeInfo (estrutura recursiva).
 */
struct AttributeInfo {
    u2 attributeNameIndex;  /**< Índice do Utf8 com o nome do atributo. */
    u4 attributeLength;     /**< Tamanho do conteúdo, em bytes. */
    std::size_t offset;     /**< Offset absoluto do início do atributo (attribute_name_index) no arquivo. */
    std::string nome;       /**< Nome resolvido (vazio se o índice não for um Utf8 válido). */
    TipoAtributo tipo;      /**< Tipo reconhecido pelo nome. */
    std::vector<u1> info;   /**< Bytes crus do conteúdo (sempre preenchido). */
    bool malformado;        /**< true se o conteúdo não pôde ser decodificado (exibir só os bytes). */
    std::string erro;       /**< Motivo do malformado (mensagem com offset). */

    u2 constantValueIndex;  /**< ConstantValue: índice da constante. */
    std::shared_ptr<CodeAttribute> code;  /**< Code: conteúdo decodificado (nulo nos demais tipos). */
    std::vector<u2> exceptionIndexTable;  /**< Exceptions: índices de CONSTANT_Class. */
    std::vector<InnerClassEntry> classes; /**< InnerClasses: tabela de classes internas. */
    u2 classIndex;                        /**< EnclosingMethod: CONSTANT_Class da classe envolvente. */
    u2 methodIndex;                       /**< EnclosingMethod: CONSTANT_NameAndType do método (0 = nenhum). */
    u2 signatureIndex;                    /**< Signature: Utf8 com a assinatura genérica. */
    u2 sourceFileIndex;                   /**< SourceFile: Utf8 com o nome do arquivo-fonte. */
    std::string debugExtension;           /**< SourceDebugExtension: texto decodificado (UTF-8 modificado). */
    std::vector<LineNumberEntry> lineNumberTable;        /**< LineNumberTable. */
    std::vector<LocalVariableEntry> localVariableTable;  /**< LocalVariableTable e LocalVariableTypeTable. */
    std::vector<StackMapFrame> entries;                  /**< StackMapTable: frames. */
    std::vector<BootstrapMethodEntry> bootstrapMethods;  /**< BootstrapMethods. */
    std::vector<MethodParameterEntry> parameters;        /**< MethodParameters. */

    /**
     * @brief Cria um atributo vazio (desconhecido, sem conteúdo).
     * @details Zera todos os índices e marca tipo = ATRIBUTO_DESCONHECIDO.
     */
    AttributeInfo();
};

/**
 * @brief Conteúdo decodificado de um atributo Code (JVMS 4.7.3).
 */
struct CodeAttribute {
    u2 maxStack;                                    /**< Profundidade máxima da pilha de operandos. */
    u2 maxLocals;                                   /**< Tamanho do vetor de variáveis locais. */
    std::vector<u1> code;                           /**< Bytecode do método (code_length bytes). */
    std::size_t offsetCode;                         /**< Offset absoluto de code[0] no arquivo. */
    std::vector<ExceptionTableEntry> exceptionTable; /**< Tratadores de exceção. */
    std::vector<AttributeInfo> attributes;          /**< Atributos aninhados (LineNumberTable, StackMapTable...). */

    /**
     * @brief Cria um Code vazio.
     * @details Zera max_stack, max_locals e o offset.
     */
    CodeAttribute();
};

/**
 * @brief Lê attributes_count e a lista de atributos que vem em seguida.
 * @param[in,out] leitor leitor posicionado em attributes_count; avança até depois da lista.
 * @param[in] cp constant pool já lido (para resolver os nomes).
 * @param[in] contexto onde a lista aparece (classe, campo, método ou Code).
 * @param[out] atributos recebe os atributos lidos (o conteúdo anterior é descartado).
 * @details Para cada atributo: lê attribute_name_index e attribute_length,
 * confere que o tamanho cabe nos bytes restantes (senão o arquivo está
 * truncado e a leitura inteira falha), copia os bytes crus e chama
 * decodificarAtributo() sobre um sub-leitor limitado ao attribute_length.
 * Antes de alocar, valida a contagem (no mínimo 6 bytes por atributo).
 * @exception ClassFormatError se a lista estiver truncada.
 */
void lerAtributos(LeitorBytes& leitor, const ConstantPool& cp, ContextoAtributo contexto,
                  std::vector<AttributeInfo>& atributos);

/**
 * @brief Procura o primeiro atributo de um tipo numa lista.
 * @param[in] atributos lista onde procurar.
 * @param[in] tipo tipo desejado.
 * @return ponteiro para o atributo (não malformado), ou nullptr.
 * @details Busca linear; útil para o interpretador achar Code, ConstantValue etc.
 */
const AttributeInfo* buscarAtributo(const std::vector<AttributeInfo>& atributos, TipoAtributo tipo);

} // namespace jvm

#endif // JVM_ATRIBUTOS_HPP
