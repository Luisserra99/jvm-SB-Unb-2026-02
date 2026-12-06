/**
 * @file instr_arrays.hpp
 * @brief Instruções de arrays: xaload, xastore, newarray, anewarray, arraylength e multianewarray.
 *
 * Os arrays ficam na área de objetos (AreaObjetos, em arquivo). Cada opcode é uma classe
 * concreta com uma única instância estática, registrada por registrarArrays():
 *
 * | Opcode | Classe | Efeito na pilha |
 * |---|---|---|
 * | 0x2E iaload | Iaload | ..., arrayref, index -> ..., value |
 * | 0x2F laload | Laload | ..., arrayref, index -> ..., value |
 * | 0x30 faload | Faload | ..., arrayref, index -> ..., value |
 * | 0x31 daload | Daload | ..., arrayref, index -> ..., value |
 * | 0x32 aaload | Aaload | ..., arrayref, index -> ..., value |
 * | 0x33 baload | Baload | ..., arrayref, index -> ..., value |
 * | 0x34 caload | Caload | ..., arrayref, index -> ..., value |
 * | 0x35 saload | Saload | ..., arrayref, index -> ..., value |
 * | 0x4F iastore | Iastore | ..., arrayref, index, value -> ... |
 * | 0x50 lastore | Lastore | ..., arrayref, index, value -> ... |
 * | 0x51 fastore | Fastore | ..., arrayref, index, value -> ... |
 * | 0x52 dastore | Dastore | ..., arrayref, index, value -> ... |
 * | 0x53 aastore | Aastore | ..., arrayref, index, value -> ... |
 * | 0x54 bastore | Bastore | ..., arrayref, index, value -> ... |
 * | 0x55 castore | Castore | ..., arrayref, index, value -> ... |
 * | 0x56 sastore | Sastore | ..., arrayref, index, value -> ... |
 * | 0xBC newarray | Newarray | ..., count -> ..., arrayref |
 * | 0xBD anewarray | Anewarray | ..., count -> ..., arrayref |
 * | 0xBE arraylength | Arraylength | ..., arrayref -> ..., length |
 * | 0xC5 multianewarray | Multianewarray | ..., count1, ..., countN -> ..., arrayref |
 *
 * Nenhuma instrução aloca memória dinâmica: os nomes de classe são copiados para buffers
 * locais de tamanho fixo e os comprimentos de multianewarray ficam num vetor local.
 */
#ifndef JVM_INSTR_ARRAYS_HPP
#define JVM_INSTR_ARRAYS_HPP

#include <cstddef>
#include <cstdint>

#include "instrucao.hpp"
#include "tipos.hpp"
#include "value.hpp"

namespace jvm {

// ====================================================================== bases intermediárias

/**
 * @brief Base das instruções que leem ou escrevem elementos de array (xaload/xastore).
 *
 * @details Guarda o tipo de elemento esperado pela instrução (e um tipo alternativo, usado
 * por baload/bastore, que aceitam byte[] e boolean[]) e oferece a conferência do tipo do
 * array (JVMS 6.5: "arrayref must be of type reference and must refer to an array whose
 * components are of type ...").
 */
class InstrucaoAcessoArray : public Instrucao {
public:
    /**
     * @brief Cria a instrução.
     * @param[in] opcode opcode.
     * @param[in] mnemonico mnemônico.
     * @param[in] tipoElemento TipoElementoArray esperado.
     * @param[in] tipoAlternativo outro TipoElementoArray aceito (igual a @p tipoElemento
     *            quando só um tipo é aceito).
     * @details Não aloca memória.
     */
    InstrucaoAcessoArray(u1 opcode, const char* mnemonico, u1 tipoElemento, u1 tipoAlternativo);

protected:
    /**
     * @brief Confere se o array tem o tipo de elemento da instrução.
     * @param[in,out] vm interpretador (acesso à área de objetos).
     * @param[in] ref referência não nula para um array.
     * @details Lê o tipo gravado no cabeçalho do array e compara com os dois tipos aceitos.
     * @exception ErroExecucao se o tipo não bater (bytecode inconsistente, que o
     *            verificador da JVM real rejeitaria).
     */
    void conferirTipoArray(Interpretador& vm, u4 ref) const;

private:
    u1 tipoElemento_;     /**< Tipo de elemento esperado. */
    u1 tipoAlternativo_;  /**< Outro tipo aceito (byte/boolean). */
};

/**
 * @brief Base das instruções xaload (iaload, laload, ..., saload).
 *
 * @details Pilha: ..., arrayref, index -> ..., value.
 */
class InstrucaoLoadArray : public InstrucaoAcessoArray {
public:
    /**
     * @brief Cria a instrução.
     * @param[in] opcode opcode.
     * @param[in] mnemonico mnemônico.
     * @param[in] tipoElemento TipoElementoArray esperado.
     * @param[in] tipoAlternativo outro tipo aceito (ou o mesmo).
     * @details Não aloca memória.
     */
    InstrucaoLoadArray(u1 opcode, const char* mnemonico, u1 tipoElemento, u1 tipoAlternativo);
    /**
     * @brief Lê um elemento do array e o empilha.
     * @param[in,out] vm interpretador.
     * @param[in,out] frame frame atual.
     * @details Algoritmo:
     *  1. index = popInt(); arrayref = popReference();
     *  2. vm.conferirAcessoArray(): NullPointerException se arrayref é null,
     *     ArrayIndexOutOfBoundsException se index < 0 ou index >= length (retorna);
     *  3. confere o tipo do array (conferirTipoArray());
     *  4. empilha AreaObjetos::lerElemento(), que já faz a extensão de sinal de byte/short,
     *     a extensão sem sinal de char e devolve long/double como um Value de categoria 2.
     * @exception ErroExecucao se os operandos ou o tipo do array forem inconsistentes.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief Base das instruções xastore (iastore, lastore, ..., sastore).
 *
 * @details Pilha: ..., arrayref, index, value -> ....
 */
class InstrucaoStoreArray : public InstrucaoAcessoArray {
public:
    /**
     * @brief Cria a instrução.
     * @param[in] opcode opcode.
     * @param[in] mnemonico mnemônico.
     * @param[in] tipoElemento TipoElementoArray esperado.
     * @param[in] tipoAlternativo outro tipo aceito (ou o mesmo).
     * @param[in] tipoValor tipo do Value esperado no topo da pilha (INT para
     *            boolean/byte/char/short/int).
     * @details Não aloca memória.
     */
    InstrucaoStoreArray(u1 opcode, const char* mnemonico, u1 tipoElemento, u1 tipoAlternativo,
                        Value::Type tipoValor);
    /**
     * @brief Grava o valor do topo da pilha no array.
     * @param[in,out] vm interpretador.
     * @param[in,out] frame frame atual.
     * @details Usa prepararStore() e depois AreaObjetos::escreverElemento(), que trunca o
     * int para 8 bits (byte/boolean) ou 16 bits (char/short), como a JVMS manda.
     * @exception ErroExecucao se os operandos ou o tipo do array forem inconsistentes.
     */
    void executar(Interpretador& vm, Frame& frame) const override;

protected:
    /**
     * @brief Desempilha e confere os operandos de um xastore.
     * @param[in,out] vm interpretador.
     * @param[in,out] frame frame atual.
     * @param[out] valor valor a gravar.
     * @param[out] ref referência do array.
     * @param[out] indice índice (já conferido, convertido para sem sinal).
     * @return true se a gravação pode prosseguir; false se uma exceção Java ficou
     *         pendente (NullPointerException ou ArrayIndexOutOfBoundsException).
     * @details Algoritmo: valor = pop() (o tipo precisa ser o da instrução);
     * index = popInt(); arrayref = popReference(); vm.conferirAcessoArray();
     * conferirTipoArray().
     * @exception ErroExecucao se o valor ou o array tiverem tipo errado.
     */
    bool prepararStore(Interpretador& vm, Frame& frame, Value& valor, u4& ref, u4& indice) const;

private:
    Value::Type tipoValor_;  /**< Tipo do valor esperado na pilha. */
};

/**
 * @brief Base de anewarray e multianewarray: interpreta descritores de tipo array.
 */
class InstrucaoCriaArrayReferencia : public Instrucao {
public:
    /**
     * @brief Cria a instrução.
     * @param[in] opcode opcode.
     * @param[in] mnemonico mnemônico.
     * @details Não aloca memória.
     */
    InstrucaoCriaArrayReferencia(u1 opcode, const char* mnemonico);

protected:
    /**
     * @brief Interpreta um nome de classe de array ("[I", "[[Ljava/lang/String;").
     * @param[in,out] vm interpretador (carrega a classe-base).
     * @param[in] nome nome interno começando com '['.
     * @param[out] dimensoes quantidade de '[' do nome (1 a 255).
     * @param[out] tipoBase TipoElementoArray da base (T_REFERENCIA se a base é uma classe).
     * @param[out] classeBase id da classe-base (carregada sem inicializar), ou
     *             CLASSE_NENHUMA se a base é primitiva.
     * @return true se deu certo; false se a classe-base não existe
     *         (NoClassDefFoundError pendente).
     * @details Algoritmo:
     *  1. conta os '[' iniciais;
     *  2. se o resto é "L<nome>;", copia &lt;nome&gt; para um buffer local de
     *     TAM_MAX_NOME_CLASSE bytes e chama vm.carregarClasse();
     *  3. senão o resto deve ser exatamente um caractere primitivo (B, C, D, F, I, J, S, Z).
     * @exception ErroExecucao se o descritor for malformado.
     */
    bool resolverDescritorArray(Interpretador& vm, const char* nome, u1& dimensoes, u1& tipoBase,
                                u2& classeBase) const;
};

// ====================================================================== xaload

/** @brief iaload (0x2E): lê um int de int[]. @details Pilha: ..., arrayref, index -> ..., value. */
class Iaload : public InstrucaoLoadArray {
public:
    /** @brief Cria a instrução. @details Tipo esperado: T_INT. */
    Iaload();
};

/** @brief laload (0x2F): lê um long de long[]. @details Pilha: ..., arrayref, index -> ..., value (categoria 2). */
class Laload : public InstrucaoLoadArray {
public:
    /** @brief Cria a instrução. @details Tipo esperado: T_LONG. */
    Laload();
};

/** @brief faload (0x30): lê um float de float[]. @details Pilha: ..., arrayref, index -> ..., value. */
class Faload : public InstrucaoLoadArray {
public:
    /** @brief Cria a instrução. @details Tipo esperado: T_FLOAT. */
    Faload();
};

/** @brief daload (0x31): lê um double de double[]. @details Pilha: ..., arrayref, index -> ..., value (categoria 2). */
class Daload : public InstrucaoLoadArray {
public:
    /** @brief Cria a instrução. @details Tipo esperado: T_DOUBLE. */
    Daload();
};

/** @brief aaload (0x32): lê uma referência de um array de referências. @details Pilha: ..., arrayref, index -> ..., value. */
class Aaload : public InstrucaoLoadArray {
public:
    /** @brief Cria a instrução. @details Tipo esperado: T_REFERENCIA. */
    Aaload();
};

/**
 * @brief baload (0x33): lê um byte de byte[] ou um boolean de boolean[].
 * @details Pilha: ..., arrayref, index -> ..., value. O byte é estendido com sinal para int.
 */
class Baload : public InstrucaoLoadArray {
public:
    /** @brief Cria a instrução. @details Tipos aceitos: T_BYTE e T_BOOLEAN. */
    Baload();
};

/**
 * @brief caload (0x34): lê um char de char[].
 * @details Pilha: ..., arrayref, index -> ..., value. O char é estendido sem sinal para int.
 */
class Caload : public InstrucaoLoadArray {
public:
    /** @brief Cria a instrução. @details Tipo esperado: T_CHAR. */
    Caload();
};

/**
 * @brief saload (0x35): lê um short de short[].
 * @details Pilha: ..., arrayref, index -> ..., value. O short é estendido com sinal para int.
 */
class Saload : public InstrucaoLoadArray {
public:
    /** @brief Cria a instrução. @details Tipo esperado: T_SHORT. */
    Saload();
};

// ====================================================================== xastore

/** @brief iastore (0x4F): grava um int em int[]. @details Pilha: ..., arrayref, index, value -> .... */
class Iastore : public InstrucaoStoreArray {
public:
    /** @brief Cria a instrução. @details Array T_INT, valor INT. */
    Iastore();
};

/** @brief lastore (0x50): grava um long em long[]. @details Pilha: ..., arrayref, index, value -> ... (value de categoria 2). */
class Lastore : public InstrucaoStoreArray {
public:
    /** @brief Cria a instrução. @details Array T_LONG, valor LONG. */
    Lastore();
};

/** @brief fastore (0x51): grava um float em float[]. @details Pilha: ..., arrayref, index, value -> .... */
class Fastore : public InstrucaoStoreArray {
public:
    /** @brief Cria a instrução. @details Array T_FLOAT, valor FLOAT. */
    Fastore();
};

/** @brief dastore (0x52): grava um double em double[]. @details Pilha: ..., arrayref, index, value -> ... (value de categoria 2). */
class Dastore : public InstrucaoStoreArray {
public:
    /** @brief Cria a instrução. @details Array T_DOUBLE, valor DOUBLE. */
    Dastore();
};

/**
 * @brief aastore (0x53): grava uma referência num array de referências.
 * @details Pilha: ..., arrayref, index, value -> .... Além de NullPointerException e
 * ArrayIndexOutOfBoundsException, lança ArrayStoreException quando o valor não é
 * compatível com o tipo dos componentes do array.
 */
class Aastore : public InstrucaoStoreArray {
public:
    /** @brief Cria a instrução. @details Array T_REFERENCIA, valor REFERENCE. */
    Aastore();
    /**
     * @brief Grava a referência, conferindo a compatibilidade de tipos.
     * @param[in,out] vm interpretador.
     * @param[in,out] frame frame atual.
     * @details Algoritmo:
     *  1. prepararStore() (NullPointerException / ArrayIndexOutOfBoundsException);
     *  2. se o valor não é null, verifica a compatibilidade (JVMS 6.5.aastore):
     *     - array cujo elemento não é array (dimensoesElemento == 0) e cuja classe de
     *       elemento não é java/lang/Object (id 0): o valor precisa ser um objeto (não array)
     *       de uma subclasse ou implementação dessa classe (AreaMetodos::ehSubclasse());
     *       arrays só são aceitos se o elemento for java/lang/Cloneable ou java/io/Serializable;
     *     - array cujo elemento é array (dimensoesElemento > 0): o valor precisa ser array;
     *  3. incompatível: lança ArrayStoreException com o nome da classe do valor
     *     ("java.lang.Integer", "[I", "[Ljava.lang.String;");
     *  4. compatível: AreaObjetos::escreverElemento().
     * @exception ErroExecucao se os operandos forem inconsistentes.
     */
    void executar(Interpretador& vm, Frame& frame) const override;

private:
    /**
     * @brief Diz se @p valor pode ser guardado no array @p ref.
     * @param[in,out] vm interpretador.
     * @param[in] ref array de referências.
     * @param[in] valor referência não nula.
     * @return true se a atribuição é válida.
     * @details Ver executar().
     */
    static bool compativel(Interpretador& vm, u4 ref, u4 valor);
    /**
     * @brief Monta o nome Java (com '.') da classe de um objeto ou array.
     * @param[in,out] vm interpretador.
     * @param[in] ref referência não nula.
     * @param[out] destino buffer.
     * @param[in] tamanho tamanho do buffer (o texto é truncado se não couber).
     * @details Objetos: nome da classe com '/' trocado por '.'. Arrays: um '[' por dimensão
     * seguido de "L<classe>;" ou do caractere primitivo. Para arrays de arrays de primitivos
     * (o cabeçalho não guarda o primitivo da base) desce pelo elemento 0 até achar o array
     * de primitivos; se não houver elemento, usa '?'.
     */
    static void nomeClasseJava(Interpretador& vm, u4 ref, char* destino, std::size_t tamanho);
};

/** @brief bastore (0x54): grava um byte em byte[] ou um boolean em boolean[]. @details Pilha: ..., arrayref, index, value -> .... O int é truncado para 8 bits. */
class Bastore : public InstrucaoStoreArray {
public:
    /** @brief Cria a instrução. @details Arrays T_BYTE ou T_BOOLEAN, valor INT. */
    Bastore();
};

/** @brief castore (0x55): grava um char em char[]. @details Pilha: ..., arrayref, index, value -> .... O int é truncado para 16 bits. */
class Castore : public InstrucaoStoreArray {
public:
    /** @brief Cria a instrução. @details Array T_CHAR, valor INT. */
    Castore();
};

/** @brief sastore (0x56): grava um short em short[]. @details Pilha: ..., arrayref, index, value -> .... O int é truncado para 16 bits. */
class Sastore : public InstrucaoStoreArray {
public:
    /** @brief Cria a instrução. @details Array T_SHORT, valor INT. */
    Sastore();
};

// ====================================================================== criação e tamanho

/**
 * @brief newarray (0xBC): cria um array de tipo primitivo.
 * @details Operando: u1 atype (4 = boolean ... 11 = long, JVMS tabela 6.5.newarray-A).
 * Pilha: ..., count -> ..., arrayref.
 */
class Newarray : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0xBC. */
    Newarray();
    /**
     * @brief Cria o array com os elementos zerados.
     * @param[in,out] vm interpretador.
     * @param[in,out] frame frame atual.
     * @details Algoritmo: lê atype; count = popInt(); vm.novoArray(atype, CLASSE_NENHUMA,
     * 0, count), que lança NegativeArraySizeException (count < 0) ou OutOfMemoryError;
     * empilha a referência.
     * @exception ErroExecucao se atype não estiver entre 4 e 11.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief anewarray (0xBD): cria um array de referências (classe, interface ou array).
 * @details Operando: u2 índice de CONSTANT_Class (tipo do componente).
 * Pilha: ..., count -> ..., arrayref (todos os elementos null).
 */
class Anewarray : public InstrucaoCriaArrayReferencia {
public:
    /** @brief Cria a instrução. @details Opcode 0xBD. */
    Anewarray();
    /**
     * @brief Cria o array.
     * @param[in,out] vm interpretador.
     * @param[in,out] frame frame atual.
     * @details Algoritmo:
     *  1. lê o índice; count = popInt(); nome = vm.nomeClasseCp();
     *  2. se o nome começa com '[' (componente é array, por exemplo "[I" em new int[n][]),
     *     o elemento tem tantas dimensões quantos '[' e a classe-base vem de
     *     resolverDescritorArray(); senão o componente é a própria classe (carregada com
     *     vm.carregarClasse(), sem &lt;clinit&gt;) e o elemento tem 0 dimensões;
     *  3. vm.novoArray(T_REFERENCIA, classe, dimensões, count) (NegativeArraySizeException
     *     se count < 0) e empilha a referência.
     * @exception ErroExecucao se o descritor for malformado.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/**
 * @brief arraylength (0xBE): comprimento de um array.
 * @details Pilha: ..., arrayref -> ..., length.
 */
class Arraylength : public Instrucao {
public:
    /** @brief Cria a instrução. @details Opcode 0xBE. */
    Arraylength();
    /**
     * @brief Empilha o comprimento do array.
     * @param[in,out] vm interpretador.
     * @param[in,out] frame frame atual.
     * @details arrayref = popReference(); NullPointerException se for null; empilha
     * AreaObjetos::comprimento() como int.
     * @exception ErroExecucao se a referência não for um array.
     */
    void executar(Interpretador& vm, Frame& frame) const override;
};

/** @brief Quantidade máxima de dimensões de um array (JVMS 4.4.1). */
const std::size_t MAX_DIMENSOES_ARRAY = 255u;

/**
 * @brief multianewarray (0xC5): cria um array multidimensional.
 * @details Operandos: u2 índice de CONSTANT_Class (tipo array, por exemplo "[[I") e u1
 * dimensões (>= 1 e <= quantidade de '[' do tipo).
 * Pilha: ..., count1, [count2, ...] -> ..., arrayref (count1 é a dimensão mais externa).
 */
class Multianewarray : public InstrucaoCriaArrayReferencia {
public:
    /** @brief Cria a instrução. @details Opcode 0xC5. */
    Multianewarray();
    /**
     * @brief Cria o array e, recursivamente, os sub-arrays das dimensões pedidas.
     * @param[in,out] vm interpretador.
     * @param[in,out] frame frame atual.
     * @details Algoritmo:
     *  1. lê índice e dimensões (N); interpreta o tipo com resolverDescritorArray()
     *     (total de dimensões D, tipo e classe da base); exige 1 <= N <= D;
     *  2. desempilha os N comprimentos num vetor local (o último desempilhado é o da
     *     1ª dimensão); se algum for negativo lança NegativeArraySizeException antes de
     *     alocar qualquer coisa;
     *  3. criarNivel(0) cria o array externo; cada nível k < N-1 preenche seus elementos
     *     com arrays do nível k+1; os elementos do nível N-1 ficam com o valor padrão
     *     (0 ou null, por exemplo new int[3][] deixa 3 nulls);
     *  4. empilha a referência do array externo.
     * @exception ErroExecucao se o descritor ou o número de dimensões forem inválidos.
     */
    void executar(Interpretador& vm, Frame& frame) const override;

private:
    /** @brief Forma do array a criar (parâmetros fixos durante a recursão). */
    struct Forma {
        const std::int32_t* comprimentos; /**< Comprimento de cada dimensão criada. */
        u1 dimensoesCriadas;              /**< N: dimensões com comprimento dado. */
        u1 dimensoesTotal;                /**< D: quantidade de '[' do tipo. */
        u1 tipoBase;                      /**< TipoElementoArray da base. */
        u2 classeBase;                    /**< Classe-base ou CLASSE_NENHUMA. */
    };
    /**
     * @brief Cria o array do nível @p nivel e os seus sub-arrays.
     * @param[in,out] vm interpretador.
     * @param[in] forma forma do array.
     * @param[in] nivel nível (0 = array externo).
     * @return a referência, ou REFERENCIA_NULA com exceção pendente (OutOfMemoryError).
     * @details O elemento do nível k tem De = D - k - 1 dimensões: se De == 0 o tipo do
     * elemento é o da base, senão T_REFERENCIA. Recursão de profundidade no máximo N (<= 255).
     */
    static u4 criarNivel(Interpretador& vm, const Forma& forma, u1 nivel);
};

} // namespace jvm

#endif // JVM_INSTR_ARRAYS_HPP
