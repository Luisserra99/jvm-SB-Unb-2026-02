# Leitor-exibidor de arquivos .class

Projeto da disciplina **Software Básico (UnB)**: uma JVM para bytecode **Java 2 a 8**,
escrita em **C++11** (GCC, `-std=c++11`, apenas a biblioteca padrão). Esta primeira entrega é o
**leitor-exibidor**: ele lê um arquivo `.class`, monta em memória todas as estruturas da
especificação (JVMS SE 8, capítulo 4) e as exibe no estilo do *jclasslib*, com os índices do
constant pool acompanhados do valor que representam e o bytecode desmontado em mnemônicos.
O interpretador (segunda entrega) vai reutilizar o mesmo modelo jvm::ClassFile.

- Compilar: `make` (ou `g++ -std=c++11 -O2 -Iinclude src/*.cpp -o jvm.exe`).
- Rodar: `bin/jvm -e exemplos_leitor_bytecode/fatorial.class` ou
  `bin/jvm -cp exemplos_leitor_bytecode fatorial -o saida.txt`.
- Detalhes de compilação, ferramentas e testes: arquivo `README.md` na raiz do repositório.

## Organização em módulos

| Módulo | Arquivos | Responsabilidade |
|---|---|---|
| Tipos e erros | tipos.hpp, tipos.cpp | `u1`/`u2`/`u4`, jvm::ClassFormatError (com offset) e jvm::ErroArquivo |
| Leitor de bytes | leitor_bytes.hpp, leitor_bytes.cpp | jvm::LeitorBytes: leitura big-endian, byte a byte, com checagem de limites |
| UTF-8 modificado | utf8_modificado.hpp, utf8_modificado.cpp | decodificação JVMS 4.4.7 (`C0 80`, surrogates de 6 bytes) para UTF-16 e UTF-8 |
| Números Java | numeros_java.hpp, numeros_java.cpp | bits para int/long/float/double e `Float/Double.toString()` do Java |
| Formatação | formatacao.hpp, formatacao.cpp | flags de acesso, versões, hexadecimal, escape de strings, descritores |
| Constant pool | constant_pool.hpp, constant_pool.cpp | jvm::CpInfo, jvm::ConstantPool (leitura e resolução tolerante de índices) |
| Atributos | atributos.hpp, atributos.cpp | jvm::AttributeInfo, jvm::CodeAttribute e os 16 atributos tipados |
| ClassFile | class_file.hpp, class_file.cpp | jvm::ClassFile, jvm::parseClassFile(), jvm::loadClassFile() |
| Opcodes | opcodes.hpp, opcodes.cpp | tabela única dos 256 opcodes (mnemônico + formato dos operandos) |
| Desmontador | desmontador.hpp, desmontador.cpp | jvm::decodificarInstrucao(), jvm::desmontarCodigo(), jvm::formatarInstrucao() |
| Exibidor | exibidor.hpp, exibidor.cpp | jvm::displayClassFile(): todas as seções, escrevendo num `std::ostream` |
| CLI | main.cpp | flags `-e`, `-i`, `-cp`, `-o`, `-h` e códigos de saída |
| Fuzzer | fuzz/fuzz_classfile.cpp | alvo do libFuzzer (`parseClassFile` + `displayClassFile`) |

## Diagrama de comunicação entre os módulos

As setas indicam "chama" ou "usa". A biblioteca (tudo menos `main.cpp`) não escreve em
`std::cout`: o exibidor recebe o `std::ostream` de quem chama.

\dot
digraph modulos {
    rankdir=LR;
    node [shape=box, style="rounded,filled", fillcolor="#eef3fb", fontname="Helvetica", fontsize=10];
    edge [fontname="Helvetica", fontsize=9];
    main      [label="main.cpp\n(CLI)", fillcolor="#fde9d9"];
    fuzz      [label="fuzz_classfile.cpp\n(libFuzzer)", fillcolor="#fde9d9"];
    classfile [label="class_file\nparseClassFile / loadClassFile", URL="\ref class_file.hpp"];
    leitor    [label="leitor_bytes\nLeitorBytes", URL="\ref jvm::LeitorBytes"];
    pool      [label="constant_pool\nConstantPool", URL="\ref jvm::ConstantPool"];
    atrib     [label="atributos\nlerAtributos", URL="\ref atributos.hpp"];
    utf8      [label="utf8_modificado", URL="\ref utf8_modificado.hpp"];
    exib      [label="exibidor\ndisplayClassFile", URL="\ref exibidor.hpp"];
    desm      [label="desmontador", URL="\ref desmontador.hpp"];
    ops       [label="opcodes\ntabela de 256", URL="\ref opcodes.hpp"];
    fmt       [label="formatacao", URL="\ref formatacao.hpp"];
    num       [label="numeros_java", URL="\ref numeros_java.hpp"];
    interp    [label="interpretador\n(fase 2)", style="rounded,dashed"];

    main -> classfile [label="loadClassFile"];
    main -> exib [label="displayClassFile"];
    fuzz -> classfile [label="parseClassFile"];
    fuzz -> exib;
    classfile -> leitor;
    classfile -> pool [label="ler"];
    classfile -> atrib [label="lerAtributos"];
    pool -> leitor;
    pool -> utf8;
    atrib -> leitor;
    atrib -> pool [label="nome do atributo"];
    exib -> pool [label="referencia / resolver"];
    exib -> desm [label="desmontarCodigo\nformatarInstrucao"];
    exib -> fmt;
    exib -> num;
    desm -> ops [label="infoOpcode"];
    desm -> pool;
    pool -> num;
    pool -> fmt;
    interp -> classfile [style=dashed];
    interp -> desm [style=dashed];
    interp -> num [style=dashed, label="println(float/double)"];
}
\enddot

## Diagrama de comunicação entre as funções principais

Caminho de uma execução de `jvm -e Arquivo.class`. Cada função tem, na sua página, o
grafo completo de chamadas e de chamadores gerado pelo Doxygen.

\dot
digraph funcoes {
    rankdir=TB;
    node [shape=box, style="rounded,filled", fillcolor="#f4f4f4", fontname="Helvetica", fontsize=9];
    main -> analisarArgumentos;
    main -> executarExibidor;
    executarExibidor -> montarCaminho;
    executarExibidor -> loadClassFile;
    executarExibidor -> displayClassFile;
    loadClassFile -> lerArquivoBinario;
    loadClassFile -> parseClassFile;
    parseClassFile -> "ConstantPool::ler";
    "ConstantPool::ler" -> "ConstantPool::lerEntrada";
    "ConstantPool::lerEntrada" -> utf8ModificadoParaUtf8;
    parseClassFile -> lerMembros;
    parseClassFile -> lerAtributos;
    lerMembros -> lerAtributos;
    lerAtributos -> decodificarAtributo;
    decodificarAtributo -> lerCode;
    decodificarAtributo -> lerStackMapTable;
    decodificarAtributo -> lerTabelaVariaveis;
    lerCode -> lerAtributos [label="atributos do Code\n(sem novo Code)"];
    displayClassFile -> exibirInformacoesGerais;
    displayClassFile -> exibirConstantPool;
    displayClassFile -> exibirInterfaces;
    displayClassFile -> exibirMembros;
    displayClassFile -> exibirListaAtributos;
    exibirConstantPool -> exibirEntradaPool;
    exibirEntradaPool -> "ConstantPool::referencia";
    "ConstantPool::referencia" -> "ConstantPool::resolver";
    "ConstantPool::resolver" -> formatarDoubleJava;
    "ConstantPool::resolver" -> formatarFloatJava;
    exibirMembros -> exibirListaAtributos;
    exibirListaAtributos -> exibirAtributo;
    exibirAtributo -> exibirCode;
    exibirAtributo -> exibirFrames;
    exibirCode -> exibirBytecode;
    exibirCode -> exibirListaAtributos;
    exibirBytecode -> desmontarCodigo;
    desmontarCodigo -> decodificarInstrucao;
    decodificarInstrucao -> decodificarSwitch;
    decodificarInstrucao -> infoOpcode;
    exibirBytecode -> formatarInstrucao;
    formatarInstrucao -> "ConstantPool::referencia";
    formatarInstrucao -> formatarDestino;
}
\enddot

Pontos importantes do fluxo:

1. **Leitura** (jvm::parseClassFile()): o arquivo inteiro fica num `std::vector<u1>` e é lido
   por um jvm::LeitorBytes. Cada leitura confere os limites; um arquivo truncado gera
   jvm::ClassFormatError com o offset. Toda contagem (`constant_pool_count`, `code_length`,
   `attributes_count`...) é validada contra os bytes restantes **antes** de alocar memória.
2. **Atributos** (jvm::lerAtributos()): cada atributo é lido por um sub-leitor que só enxerga
   `attribute_length` bytes. Se o tamanho passa do fim do arquivo, a leitura falha. Se o
   conteúdo de um atributo conhecido não bate com o tamanho, ele é marcado como malformado e
   exibido em hexadecimal, sem abortar o resto.
3. **Exibição** (jvm::displayClassFile()): todos os índices do pool passam por
   jvm::ConstantPool::referencia(), que devolve `#N <valor>` e nunca falha (índice 0, fora do
   intervalo, slot de continuação de long/double ou tag errada viram marcadores).
4. **Bytecode** (jvm::desmontarCodigo()): a tabela de opcodes diz o formato dos operandos;
   no primeiro opcode inválido ou instrução truncada a desmontagem daquele método para com
   uma marcação de erro, em vez de continuar dessincronizada.

## Principais estruturas de dados

\dot
digraph estruturas {
    rankdir=LR;
    node [shape=record, fontname="Helvetica", fontsize=9, style=filled, fillcolor="#fffbe6"];
    ClassFile [label="{ClassFile|magic, minor/major_version\l|access_flags, this_class, super_class\l|interfaces : vector\<u2\>\l|avisos, origem, tamanhoArquivo\l}", URL="\ref jvm::ClassFile"];
    ConstantPool [label="{ConstantPool|entradas_ : vector\<CpInfo\>\l(indice 0 sem uso)\l}", URL="\ref jvm::ConstantPool"];
    CpInfo [label="{CpInfo|tag, continuacao\l|campos da JVMS por tag\l|utf8Bytes, utf8Texto\l}", URL="\ref jvm::CpInfo"];
    MemberInfo [label="{MemberInfo (field/method)|access_flags, name_index\l|descriptor_index\l}", URL="\ref jvm::MemberInfo"];
    AttributeInfo [label="{AttributeInfo|nome, tipo, attribute_length\l|info (bytes crus), malformado\l|campos tipados por atributo\l}", URL="\ref jvm::AttributeInfo"];
    CodeAttribute [label="{CodeAttribute|max_stack, max_locals\l|code : vector\<u1\>\l|exception_table\l}", URL="\ref jvm::CodeAttribute"];
    StackMapFrame [label="{StackMapFrame|frame_type, offset_delta\l|locals, stack\l}", URL="\ref jvm::StackMapFrame"];
    Instrucao [label="{Instrucao (decodificada)|pc, opcode, tamanho\l|indiceCp, indiceLocal, valor\l|offsetDesvio, pares do switch\l}", URL="\ref jvm::Instrucao"];
    OpcodeInfo [label="{OpcodeInfo[256]|mnemonic, format, operandBytes\l}", URL="\ref jvm::OpcodeInfo"];
    ClassFile -> ConstantPool;
    ConstantPool -> CpInfo [label="1..count-1"];
    ClassFile -> MemberInfo [label="fields, methods"];
    ClassFile -> AttributeInfo [label="attributes"];
    MemberInfo -> AttributeInfo [label="attributes"];
    AttributeInfo -> CodeAttribute [label="code (shared_ptr)"];
    CodeAttribute -> AttributeInfo [label="attributes aninhados"];
    AttributeInfo -> StackMapFrame [label="entries"];
    CodeAttribute -> Instrucao [style=dashed, label="desmontarCodigo"];
    Instrucao -> OpcodeInfo [style=dashed, label="infoOpcode"];
}
\enddot

- **jvm::ClassFile**: espelho da estrutura `ClassFile` da JVMS 4.1, com os mesmos nomes de
  campos. Também guarda o tamanho do arquivo, o caminho de origem, os avisos não fatais
  (versão fora de 46..52, bytes sobrando no fim) e funções de busca pensadas para o
  interpretador (jvm::ClassFile::buscarMetodo(), jvm::obterCode()).
- **jvm::ConstantPool** / **jvm::CpInfo**: vetor indexado de 1 a `constant_pool_count - 1`.
  `CpInfo` é uma estrutura "achatada" com os campos de todas as tags (os nomes são os da
  JVMS: `class_index`, `name_and_type_index`, `high_bytes`...). Entradas Long/Double ocupam
  dois índices; o segundo é marcado como continuação e aparece como
  "(large numeric continued)", como no jclasslib. As strings Utf8 guardam os bytes crus e o
  texto já convertido do UTF-8 modificado para UTF-8 padrão.
- **jvm::MemberInfo** (`FieldInfo`/`MethodInfo`): flags, nome, descritor e atributos.
- **jvm::AttributeInfo**: nome, tamanho, bytes crus e, para os 16 atributos conhecidos
  (ConstantValue, Code, StackMapTable, Exceptions, InnerClasses, EnclosingMethod, Synthetic,
  Signature, SourceFile, SourceDebugExtension, LineNumberTable, LocalVariableTable,
  LocalVariableTypeTable, Deprecated, BootstrapMethods, MethodParameters), os campos
  decodificados. O Code fica num jvm::CodeAttribute separado (estrutura recursiva: ele
  contém uma lista de atributos) e só é decodificado dentro de `method_info`.
- **jvm::StackMapFrame** / **jvm::VerificationTypeInfo**: frames da StackMapTable
  (same, same_locals_1_stack_item, chop, append, full e as versões estendidas).
- **jvm::OpcodeInfo** (tabela de 256 posições em opcodes.cpp): mnemônico oficial e
  jvm::OperandFormat de cada opcode, inclusive os reservados e os inválidos.
- **jvm::Instrucao**: uma instrução decodificada (pc, tamanho, operandos já convertidos com
  sinal, casos dos switches). Serve ao exibidor e ao futuro interpretador.
- **jvm::LeitorBytes**: cursor sobre uma janela do buffer, com offset absoluto para as
  mensagens de erro.

## Robustez e verificação

- Nenhuma leitura fora do buffer: todas passam pelo jvm::LeitorBytes ou conferem os limites
  explicitamente (desmontador). Não há shifts de valores com sinal nem overflow de inteiros
  com sinal (operandos `s2`/`s4` são montados em aritmética sem sinal e convertidos).
- Erros de formato fatais (magic inválido, arquivo truncado, tag desconhecida,
  `attribute_length` maior que o arquivo) geram jvm::ClassFormatError com o offset; a CLI
  imprime a mensagem no stderr e termina com código 1.
- Testado com AddressSanitizer + UndefinedBehaviorSanitizer (`make asan`), libFuzzer
  (`make fuzz`) e cppcheck (`make cppcheck`), e comparado automaticamente com o `javap -v`
  em todos os exemplos (pool, mnemônicos, operandos e tabelas).

## O que ainda não existe

O interpretador (`-i`) ainda não foi implementado: a CLI informa isso no stderr e termina com
código 2. O modelo (jvm::ClassFile), o desmontador (jvm::decodificarInstrucao()) e a
formatação de números (jvm::formatarDoubleJava()) já foram escritos pensando nele.
