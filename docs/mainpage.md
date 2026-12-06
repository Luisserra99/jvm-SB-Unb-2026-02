# JVM em C++11: leitor-exibidor e interpretador

Projeto da disciplina **Software Básico (UnB)**: uma JVM para bytecode **Java 2 a 8**,
escrita em **C++11** (GCC, `-std=c++11`, apenas a biblioteca padrão). O programa tem dois modos:

- **Leitor-exibidor** (`-e`): lê um arquivo `.class`, monta em memória todas as estruturas da
  especificação (JVMS SE 8, capítulo 4) e as exibe no estilo do *jclasslib*, com os índices do
  constant pool acompanhados do valor que representam e o bytecode desmontado em mnemônicos.
- **Interpretador** (`-i`): carrega a classe, executa o `main` e as classes que ele usa.
  A memória da JVM (pilha de frames, objetos, arrays e campos estáticos) **não fica numa heap
  em RAM**: fica em arquivos binários do sistema operacional, endereçados por offset
  (jvm::ArquivoMemoria). Cada opcode é uma classe derivada de jvm::Instrucao, despachada por
  uma tabela de 256 ponteiros (jvm::TabelaInstrucoes), sem `switch` gigante.

- Compilar: `make` (ou `g++ -std=c++11 -O2 -Iinclude src/*.cpp -o jvm.exe`); no Windows,
  `make windows` (MinGW-w64) ou o mesmo comando `g++` no MSYS2/MinGW.
- Exibir: `bin/jvm -e exemplos_leitor_bytecode/fatorial.class` ou
  `bin/jvm -cp exemplos_leitor_bytecode fatorial -o saida.txt`.
- Executar: `bin/jvm -i exemplos_leitor_bytecode/FibonacciRec.class` (opções `--trace`,
  `--estatisticas`, `--sem-cache`, `--dir-memoria DIR`, `--manter-arquivos`).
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
| Value | value.hpp, value.cpp | jvm::Value: valor tipado da JVM (int, long, float, double, referência, returnAddress) |
| Memória em arquivo | memoria_arquivo.hpp, memoria_arquivo.cpp | jvm::ArquivoMemoria: região num arquivo binário, alocador sequencial e cache de páginas fixo |
| Frames | frame.hpp, frame.cpp | jvm::Frame e jvm::FrameStack: locais, pilha de operandos e pc gravados no arquivo de frames |
| Área de métodos | area_metodos.hpp, area_metodos.cpp | jvm::AreaMetodos: carga de classes, hierarquia, busca de métodos e campos, estáticos |
| Área de objetos | area_objetos.hpp, area_objetos.cpp | jvm::AreaObjetos: objetos e arrays no arquivo de objetos (referência = offset) |
| Instruções | instrucao.hpp, instrucao.cpp | jvm::Instrucao (base) e jvm::TabelaInstrucoes (256 entradas) |
| Opcodes por família | instr_constantes, instr_locais, instr_aritmetica, instr_conversoes, instr_desvios, instr_arrays, instr_objetos, instr_excecoes e instr_tipos | uma classe por opcode (199 no total) |
| Interpretador | interpretador.hpp, interpretador.cpp | jvm::Interpretador: laço de execução, invocação, retorno, exceções, inicialização de classes |
| API simulada | nativos.hpp, nativos.cpp | `System.out.print/println`, String, StringBuilder, Math, boxes, Throwable (sem a API Java real) |
| CLI | main.cpp | flags `-e`, `-i`, `-cp`, `-o`, `-h`, opções do interpretador e códigos de saída |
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
    interp    [label="interpretador\nInterpretador", URL="\ref jvm::Interpretador", fillcolor="#e2f0d9"];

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
    main -> interp [label="executar"];
    interp -> classfile [label="via AreaMetodos"];
    interp -> ops [label="mnemonico (--trace)"];
    interp -> num [label="println(float/double)"];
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
    Instrucao [label="{InstrucaoDecodificada|pc, opcode, tamanho\l|indiceCp, indiceLocal, valor\l|offsetDesvio, pares do switch\l}", URL="\ref jvm::InstrucaoDecodificada"];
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
- **jvm::InstrucaoDecodificada**: uma instrução decodificada (pc, tamanho, operandos já convertidos com
  sinal, casos dos switches). Serve ao exibidor e ao futuro interpretador.
- **jvm::LeitorBytes**: cursor sobre uma janela do buffer, com offset absoluto para as
  mensagens de erro.

## Arquitetura do interpretador

\dot
digraph interpretador {
    rankdir=LR;
    node [shape=box, style="rounded,filled", fillcolor="#e2f0d9", fontname="Helvetica", fontsize=10];
    edge [fontname="Helvetica", fontsize=9];
    main   [label="main.cpp\nexecutarInterpretador", fillcolor="#fde9d9"];
    vm     [label="Interpretador\nexecutarLaco", URL="\ref jvm::Interpretador"];
    tabela [label="TabelaInstrucoes\n256 ponteiros", URL="\ref jvm::TabelaInstrucoes"];
    instr  [label="199 classes Instrucao\n(9 familias)", URL="\ref jvm::Instrucao"];
    pilha  [label="FrameStack / Frame", URL="\ref jvm::FrameStack"];
    met    [label="AreaMetodos\nClasseRuntime[256]", URL="\ref jvm::AreaMetodos"];
    obj    [label="AreaObjetos", URL="\ref jvm::AreaObjetos"];
    nat    [label="nativos\nexecutarNativo", URL="\ref nativos.hpp"];
    cf     [label="ClassFile\n(leitor)", URL="\ref jvm::ClassFile", fillcolor="#eef3fb"];
    memf   [label="jvm_frames_*.bin", shape=cylinder, fillcolor="#fff2cc"];
    memo   [label="jvm_objetos_*.bin", shape=cylinder, fillcolor="#fff2cc"];
    main -> vm [label="executar"];
    vm -> tabela [label="buscar(opcode)"];
    tabela -> instr;
    instr -> vm [label="invocar, acessarCampo,\nlancarExcecao..."];
    instr -> pilha [label="push/pop, locais"];
    vm -> pilha [label="push/pop de frames"];
    vm -> met [label="carregar, buscarMetodo"];
    met -> cf [label="loadClassFile"];
    met -> obj [label="bloco de estaticos"];
    vm -> obj [label="novoObjeto, novoArray"];
    instr -> obj [label="campos, elementos"];
    vm -> nat [label="metodo da API Java"];
    nat -> obj;
    pilha -> memf [label="ArquivoMemoria"];
    obj -> memo [label="ArquivoMemoria"];
}
\enddot

### Ciclo de execução

\dot
digraph ciclo {
    rankdir=TB;
    node [shape=box, style="rounded,filled", fillcolor="#f4f4f4", fontname="Helvetica", fontsize=9];
    edge [fontname="Helvetica", fontsize=8];
    executar -> abrirMemoria;
    executar -> "AreaMetodos::carregar";
    executar -> empilharMetodo [label="main(String[])"];
    executar -> executarLaco;
    executarLaco -> "Frame::iniciarInstrucao";
    executarLaco -> "TabelaInstrucoes::buscar";
    executarLaco -> "Instrucao::executar";
    executarLaco -> tratarExcecao [label="excecaoPendente()"];
    "Instrucao::executar" -> invocar [label="invoke*"];
    "Instrucao::executar" -> retornar [label="*return"];
    "Instrucao::executar" -> acessarCampo [label="get/put field/static"];
    "Instrucao::executar" -> criarObjeto [label="new"];
    "Instrucao::executar" -> lancarExcecao [label="null, indice, /0..."];
    invocar -> garantirInicializada [label="invokestatic"];
    acessarCampo -> garantirInicializada;
    criarObjeto -> garantirInicializada;
    garantirInicializada -> aplicarConstantValues;
    garantirInicializada -> chamarMetodo [label="<clinit>"];
    invocar -> "AreaMetodos::buscarMetodo";
    invocar -> empilharMetodo;
    invocar -> executarNativo [label="classe da API"];
    executarNativo -> chamarMetodo [label="toString() do usuario"];
    chamarMetodo -> executarLaco [label="laco aninhado"];
    empilharMetodo -> "FrameStack::push";
    retornar -> "FrameStack::pop";
    tratarExcecao -> "FrameStack::pop" [label="desempilha ate achar handler"];
    tratarExcecao -> imprimirExcecaoNaoTratada;
}
\enddot

1. **Laço** (jvm::Interpretador::executarLaco()): lê o opcode no `pc` do frame atual, busca a
   instrução na jvm::TabelaInstrucoes e chama jvm::Instrucao::executar(). As chamadas de
   métodos Java **não** usam recursão em C++: `invoke*` apenas empilha um frame novo e o laço
   continua nele; `*return` desempilha e empurra o valor de retorno no chamador.
2. **Opcodes**: cada um é uma classe (por exemplo jvm::Iadd, jvm::Invokevirtual,
   jvm::Tableswitch), agrupada em nove famílias. Estão implementados 199 opcodes, incluindo
   as operações de pilha, `athrow`, `checkcast` e `instanceof`. Os demais
   (`monitorenter`, `monitorexit`, `invokedynamic` e os reservados) terminam a
   execução com a mensagem `opcode 0xNN (mnemônico) nao implementado por esta JVM`.
3. **Exceções Java**: uma instrução que falha chama jvm::Interpretador::lancarExcecao(), que
   cria o objeto da exceção (`ArithmeticException`, `NullPointerException`,
   `ArrayIndexOutOfBoundsException`...). O laço procura um handler na `exception_table` de
   cada frame, desempilhando até achar; sem handler, imprime
   `Exception in thread "main" ...` no stderr e termina com código 1, como a JVM real.
   jvm::ErroExecucao fica reservado para erros internos (bytecode inválido, opcode fora do
   escopo).
4. **Inicialização de classes**: no primeiro `new`, `getstatic`, `putstatic` ou
   `invokestatic`, os atributos `ConstantValue` são aplicados, a superclasse é inicializada e
   o `<clinit>` executa em um laço limitado aos seus frames. A instrução solicitante só continua
   em caso de sucesso; se falhar, a classe é marcada como errônea e usos posteriores lançam
   `NoClassDefFoundError`.
5. **API Java simulada** (nativos.cpp): só `java/lang/Object` existe como classe base real.
   `System.out/err.print/println`, String, StringBuilder/StringBuffer, as classes
   empacotadoras, Math, Character, System (`arraycopy`, `exit`, `currentTimeMillis`) e
   Throwable são simulados pela própria JVM, escrevendo nos mesmos objetos em arquivo.

## Memória da JVM em arquivos (sem heap)

O interpretador não usa `new`/`malloc` para o estado de execução: a pilha de frames, os
objetos, os arrays e os campos estáticos ficam em dois arquivos binários
(`jvm_frames_XXXXXX.bin` e `jvm_objetos_XXXXXX.bin`), criados no diretório temporário (ou em
`--dir-memoria`) e apagados no fim (salvo `--manter-arquivos`). As estruturas em RAM são
todas de tamanho fixo e estáticas: a tabela de classes (jvm::ClasseRuntime[256]), a tabela
de instruções, a tabela de strings internadas e o cache de páginas.

\dot
digraph memoria {
    rankdir=LR;
    node [shape=record, fontname="Helvetica", fontsize=9, style=filled, fillcolor="#fffbe6"];
    Frames [label="{jvm_frames_*.bin|16 bytes reservados\l|frame 1: cabecalho 32 B\l(anterior, classe, metodo, pc,\lmax_locals, max_stack, sp, 'FRAM')\l|locais: max_locals x 8 B\l|operandos: max_stack x 8 B\l|frame 2 ...\l}", URL="\ref frame.hpp"];
    Objetos [label="{jvm_objetos_*.bin|16 bytes reservados (offset 0 = null)\l|objeto: cabecalho 16 B ('O', classe, slots, hash)\l+ slots de 8 B\l|array: cabecalho 16 B ('A', tipo, comprimento)\l+ elementos no tamanho natural\l|bloco de estaticos de cada classe\l}", URL="\ref area_objetos.hpp"];
    Cache [label="{ArquivoMemoria|cache: 64 molduras x 4 KiB\l(mapeamento direto, write-back)\l|alocador sequencial (bump)\l|valores em big-endian\l}", URL="\ref jvm::ArquivoMemoria"];
    Cache -> Frames;
    Cache -> Objetos;
}
\enddot

- **Slots de 8 bytes** (frames e campos de objetos): tag (jvm::Value::Type), 3 bytes zero e
  4 bytes de dados. Um long/double ocupa dois slots, o segundo marcado como continuação; isso
  permite conferir o tipo a cada leitura e detectar o uso de metade de um long/double.
- **Referências** são offsets no arquivo de objetos (0 = `null`). Arrays de várias dimensões
  são arrays de referências para arrays.
- **Registradores do frame atual** (`pc`, pc da instrução, `sp`) ficam no objeto jvm::Frame
  durante a execução do método e são gravados no cabeçalho quando outro frame é empilhado.
- **Cache de páginas**: evita uma chamada ao sistema por acesso. Com `--sem-cache` toda
  leitura e escrita vai direto ao arquivo (`fseek` + `fread`/`fwrite`), mais lento mas útil
  para inspecionar o comportamento; `--estatisticas` mostra pico de uso e acessos ao disco.
- Não há coletor de lixo: os programas de teste cabem com folga no limite (512 MiB por
  padrão). A profundidade máxima da pilha (4096 frames) gera `StackOverflowError`.

O protótipo de Frame, FrameStack e Value de **Henrique França**
(`contribuicao_frame_jvm/`) foi a base de jvm::Frame, jvm::FrameStack e jvm::Value: a
semântica de locais e operandos (long/double em dois slots, invalidação de metades,
`max_stack` em slots) foi mantida, e o armazenamento passou para o arquivo de frames.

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

## Validação do interpretador

- Os 14 exemplos com `main` de `exemplos_leitor_bytecode/` produzem saída idêntica, byte a
  byte, à do OpenJDK (`tests/reference/run/`); os 5 sem `main` e o `cafebabe.class`
  terminam com código 1 (`make teste-interpretador`).
- Programas extras em `tests/java/` cobrem exceções capturadas e não capturadas, herança e
  interfaces, strings, aritmética de long/float/double e um método com 300 locais,
  `goto_w`, `ldc_w` e `StackOverflowError`.
- `tests/unit/test_frame.cpp` adapta os testes do protótipo de frames para a versão em
  arquivo, com e sem cache (`make teste-unitario`).
- Os mesmos testes passam com ASan/UBSan, com `--sem-cache` e no executável do Windows
  (`make windows`, MinGW-w64, ligação estática).
