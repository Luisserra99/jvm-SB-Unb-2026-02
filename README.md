# jvm-SB-Unb-2026-02: JVM em C++11 (leitor-exibidor e interpretador)

Projeto da disciplina **Software Básico (UnB)**: JVM para bytecode **Java 2 a 8** (major 46 a 52)
em **C++11**. O programa tem dois modos.

**Interpretador** (`-i`): executa o `main` de uma classe e das classes que ela usa.
- A memória da JVM **não fica numa heap em RAM**. A pilha de frames, os objetos, os arrays e
  os campos estáticos ficam em arquivos binários do sistema operacional, endereçados por offset.
- Cada opcode é uma **classe** C++ derivada de `jvm::Instrucao`, despachada por uma tabela
  de 256 ponteiros, sem `switch`.
- Roda no Linux e no Windows.

**Leitor-exibidor** (`-e`): lê um arquivo `.class`, monta em memória todas as estruturas da
especificação (JVMS SE 8, cap. 4) e as exibe no estilo do *jclasslib*:

- índices do constant pool acompanhados da constante representada (`#8 <java/lang/Object>`);
- todas as entradas do pool, com cada campo resolvido (`name_and_type_index : #19 <<init> : ()V>`);
- fields, methods e atributos (16 tipos decodificados, os demais em hexadecimal);
- bytecode desmontado com os mnemônicos oficiais e os operandos que apontam para o pool já
  resolvidos (`invokevirtual #4 <java/io/PrintStream.println : (Ljava/lang/String;)V>`).

O interpretador reaproveita o mesmo modelo (`ClassFile`) que o exibidor.

## Compilador e opções de compilação

- Desenvolvido e testado com **GCC 15.2** (`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`) no Linux x86-64
  e com **GCC 16.2.0** (`g++ (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r3) 16.2.0`,
  pacote WinLibs) no Windows 11.
- Padrão: **`-std=c++11`** (nada de C++14 ou posterior), apenas a biblioteca padrão.
- Opções do build oficial (`make`):
  `g++ -std=c++11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -O2 -Iinclude`
  O código compila **sem nenhum warning** com essas opções, nos dois compiladores.
  No Windows o link acrescenta **`-static`** (veja a seção do Windows abaixo).
- Única dependência de plataforma: no Windows, `SetConsoleOutputCP(CP_UTF8)` (dentro de
  `#ifdef _WIN32`) para que strings não-ASCII do constant pool apareçam corretamente no console.
  Os rótulos da saída são ASCII sem acentos.

### Linux

```sh
make            # gera bin/jvm
make teste      # roda bin/jvm nos 20 exemplos e confere os códigos de saída (shell POSIX)
make teste-javap # compila, roda os exemplos e compara a saida com o javap (ASAN=1 usa o binario com sanitizers)
make teste-interpretador  # roda os programas no interpretador e compara com a saida da JVM real (ASAN=1 idem)
make teste-unitario       # testes de Frame/FrameStack em arquivo (com ASan/UBSan)
make windows              # compilacao cruzada: bin/jvm.exe com MinGW-w64 (MINGWXX=x86_64-w64-mingw32-g++-posix)
```

### Windows 10/11 (MinGW-w64)

Com o MinGW-w64 (por exemplo WinLibs ou MSYS2 UCRT64) no `PATH`. Para instalar o WinLibs:
`winget install BrechtSanders.WinLibs.POSIX.UCRT` (abra um terminal novo depois, para o `PATH`
ser atualizado).

```bat
mingw32-make            REM gera bin\jvm.exe (o Makefile detecta Windows_NT e o cmd.exe)
```

ou, sem make, a partir da raiz do repositório:

```bat
g++ -std=c++11 -O2 -Iinclude -static src/*.cpp -o jvm.exe
```

Se o seu g++ não expandir o curinga `src/*.cpp`, rode o mesmo comando num terminal
MSYS2/Git Bash ou liste os arquivos:

```bat
g++ -std=c++11 -O2 -Iinclude -static src\area_metodos.cpp src\area_objetos.cpp src\atributos.cpp src\class_file.cpp src\constant_pool.cpp src\desmontador.cpp src\exibidor.cpp src\formatacao.cpp src\frame.cpp src\instr_aritmetica.cpp src\instr_arrays.cpp src\instr_constantes.cpp src\instr_conversoes.cpp src\instr_desvios.cpp src\instr_excecoes.cpp src\instr_locais.cpp src\instr_objetos.cpp src\instr_tipos.cpp src\instrucao.cpp src\interpretador.cpp src\leitor_bytes.cpp src\main.cpp src\memoria_arquivo.cpp src\nativos.cpp src\numeros_java.cpp src\opcodes.cpp src\tipos.cpp src\utf8_modificado.cpp src\value.cpp -o jvm.exe
```

**Por que `-static`.** Sem ele, o `jvm.exe` depende de DLLs do MinGW (`libstdc++-6.dll`,
`libgcc_s_seh-1.dll`, `libwinpthread-1.dll`) e o Windows usa a primeira que encontrar no `PATH`. Se
outro programa instalado trouxer uma cópia diferente (por exemplo o gnuplot, ou outra versão do GCC)
e ela vier antes da do MinGW, o programa **encerra ao abrir o `.class`, sem imprimir nada nem criar
o arquivo de `-o`** (violação de acesso, código de saída `-1073741819`, ou `0xC0000005`); só o
`--help` ainda funciona. O `Makefile` já passa `-static` no Windows, e o executável resultante não
precisa de nenhuma DLL do MinGW nem do MinGW instalado. Se você compilar por conta própria e o
programa não imprimir nada, recompile com `-static`.

**Teste no Windows 11** (GCC 16.2.0, WinLibs): `mingw32-make` compila sem warnings; o
`bin\jvm.exe` roda no PowerShell, no `cmd.exe` e no Git Bash; e os 20 exemplos de
`exemplos_leitor_bytecode/` dão o código de saída esperado (`mingw32-make teste` num terminal com
`sh`, como o Git Bash). O código usa só a biblioteca padrão, abre os arquivos em modo binário e
aceita caminhos com `/` ou `\`.

**Interpretador no Windows.** O `bin/jvm.exe` do interpretador foi gerado por compilação cruzada
(`make windows`, MinGW-w64 GCC 13 posix, `-static`, sem warnings) e testado com o Wine:
- os 14 exemplos com `main` e os programas de `tests/java/` dão saída idêntica à do Linux;
- os arquivos de memória são criados em `%TEMP%` e apagados no fim.

O código do interpretador usa só `fopen`/`fseek`/`fread`/`fwrite` em modo binário, sem
chamadas específicas de sistema. Os arquivos de memória gravam os valores em big-endian, por
isso têm o mesmo conteúdo nos dois sistemas. Para rodar os testes no Windows, use um terminal
com `sh` (Git Bash):

Após as correções de inicialização de classes e arraycopy, a bateria
ampliada foi validada nos seguintes ambientes:

- Linux, com GCC 14.2: 32/32 testes do interpretador aprovados.
- Windows, com MinGW GCC 8.1.0: 32/32 testes do interpretador aprovados,
  20/20 testes de códigos de saída do leitor-exibidor e 19/19
  comparações estruturais com o javap.

As comparações de texto normalizam quebras de linha.

```sh
JVM=bin/jvm.exe sh tests/rodar_interpretador.sh
```

## Como rodar

```
jvm [-e | -i] [-cp <dir>] [-o <arquivo>] [opções do interpretador] <arquivo.class | NomeDaClasse> [args do main]
```

| Opção | Significado |
|---|---|
| `-e`, `--exibir` | leitor-exibidor (padrão quando nenhum modo é informado) |
| `-i`, `--interpretar` | interpretador: executa o `main`; os argumentos depois da classe vão para o `String[] args` |
| `-cp`, `--classpath <dir>` | diretório onde ler os `.class`; o argumento pode ser o nome da classe, com ou sem `.class` (`pacote.Classe` vira `<dir>/pacote/Classe.class`) |
| `-o`, `--saida <arquivo>` | grava a saída num arquivo (útil para os prints dos slides) |
| `-h`, `--help` | ajuda |
| `--dir-memoria <dir>` | (`-i`) diretório dos arquivos de memória; padrão `TMPDIR`/`TEMP`/`TMP` |
| `--manter-arquivos` | (`-i`) não apaga `jvm_frames_*.bin` e `jvm_objetos_*.bin` no fim, para inspeção |
| `--sem-cache` | (`-i`) toda leitura/escrita da memória vai direto ao arquivo (`fseek`+`fread`/`fwrite`) |
| `--trace` | (`-i`) imprime no stderr cada instrução: `[prof @offset] Classe.metodo pc: mnemonico sp=N` |
| `--estatisticas` | (`-i`) imprime no stderr instruções executadas, frames, objetos, pico de memória e acessos ao disco |

Exemplos:

```sh
bin/jvm -e exemplos_leitor_bytecode/fatorial.class
bin/jvm -cp exemplos_leitor_bytecode tableswitch          # mesmo que .../tableswitch.class
bin/jvm -e -cp exemplos_leitor_bytecode Belote.class -o belote.txt
bin/jvm exemplos_leitor_bytecode/cafebabe.class           # erro: magic invalido, codigo 1
bin/jvm -i exemplos_leitor_bytecode/FibonacciRec.class    # executa o main
bin/jvm -i -cp exemplos_leitor_bytecode Belote            # carrega Carta e Jogador do mesmo diretorio
bin/jvm -i --estatisticas --sem-cache exemplos_leitor_bytecode/fatorial.class
```

No Windows (PowerShell ou `cmd.exe`) o executável é `bin\jvm.exe`:

```bat
bin\jvm.exe -e exemplos_leitor_bytecode\fatorial.class
bin\jvm.exe -e exemplos_leitor_bytecode\Belote.class -o belote.txt
bin\jvm.exe -i -cp exemplos_leitor_bytecode Belote
```

Códigos de saída:
- **0**: sucesso.
- **1**: erro de formato do `.class`, erro de leitura/escrita, exceção Java não tratada
  (`Exception in thread "main" java.lang.X: msg` no stderr, como a JVM real) ou erro interno
  do interpretador.
- **2**: uso inválido da linha de comando.
- `System.exit(n)` devolve `n`.

Mensagens de erro vão para o stderr; o stdout recebe só a saída do exibidor ou do programa Java.

### Exemplo de saída (trechos de `tableswitch.class`)

```
--------------------------------------------------------------------------------
 CONSTANT POOL (constant_pool_count = 36, entradas #1 a #35)
--------------------------------------------------------------------------------
  [ 1] CONSTANT_Methodref_info
          class_index         : #8 <java/lang/Object>
          name_and_type_index : #19 <<init> : ()V>
  [ 2] CONSTANT_Fieldref_info
          class_index         : #20 <java/lang/System>
          name_and_type_index : #21 <out : Ljava/io/PrintStream;>
  [ 3] CONSTANT_String_info
          string_index : #22 <Ops!>
...
  [0] chooseNear (I)I
        name_index        : #9 <chooseNear>
        descriptor_index  : #10 <(I)I>
        access_flags      : 0x0009 [public static]
        declaracao (Java) : public static int chooseNear(int)
        attributes_count  : 1
        [0] Code
              attribute_name_index : #11 <Code>
              attribute_length     : 76
              max_stack            : 1
              max_locals           : 1
              code_length          : 36
              bytecode:
                  0: iload_0
                  1: tableswitch 0 to 2
                               0: 28 (+27)
                               1: 30 (+29)
                               2: 32 (+31)
                         default: 34 (+33)
                 28: iconst_0
                 29: ireturn
```

A saída tem as seções **INFORMACOES GERAIS** (magic, versões com o nome do Java,
constant_pool_count, access_flags em hex + nomes, this/super_class, contagens), **CONSTANT POOL**,
**INTERFACES**, **FIELDS**, **METHODS** e **ATTRIBUTES** da classe.

## Estrutura do código

```
include/            cabeçalhos (API documentada com Doxygen)
  tipos.hpp           u1/u2/u4, ClassFormatError (com offset), ErroArquivo
  leitor_bytes.hpp    LeitorBytes: leitura big-endian byte a byte com checagem de limites
  utf8_modificado.hpp UTF-8 modificado da JVM -> UTF-16 / UTF-8
  numeros_java.hpp    bits -> int/long/float/double; Float/Double.toString() do Java
  formatacao.hpp      flags de acesso, versões, hex, escape de strings, descritores
  constant_pool.hpp   CpInfo, ConstantPool (leitura + resolução tolerante de índices)
  atributos.hpp       AttributeInfo, CodeAttribute, StackMapFrame e afins
  class_file.hpp      ClassFile, parseClassFile(), loadClassFile()
  opcodes.hpp         tabela dos 256 opcodes (mnemônico + formato dos operandos)
  desmontador.hpp     decodificação e formatação das instruções
  exibidor.hpp        displayClassFile(ClassFile, std::ostream&)
  value.hpp           Value: valor tipado da JVM (int, long, float, double, referência)
  memoria_arquivo.hpp ArquivoMemoria: região de memória num arquivo binário + cache de páginas
  frame.hpp           Frame e FrameStack: locais, pilha de operandos e pc no arquivo de frames
  area_metodos.hpp    AreaMetodos: carga de classes, hierarquia, métodos, campos, estáticos
  area_objetos.hpp    AreaObjetos: objetos e arrays no arquivo de objetos (referência = offset)
  instrucao.hpp       Instrucao (base de cada opcode) e TabelaInstrucoes (256 entradas)
  instr_*.hpp         uma classe por opcode, em 7 famílias (constantes, locais, aritmética,
                      conversões, desvios, arrays, objetos/invocação)
  interpretador.hpp   Interpretador: laço, invocação, retorno, exceções, <clinit>
  nativos.hpp         API Java simulada (System.out, String, StringBuilder, Math, boxes...)
src/                implementação (um .cpp por cabeçalho) + main.cpp (CLI)
fuzz/               alvo do libFuzzer (fuzz_classfile.cpp) e instruções do corpus
docs/mainpage.md    página principal do site (diagramas e estruturas de dados)
Doxyfile            configuração do site Doxygen
Makefile            alvos all, debug, asan, fuzz, fuzz-run, cppcheck, docs, teste, teste-javap,
                    teste-interpretador, teste-unitario, windows, clean
tests/reference/    saídas de referência do javap e da JVM real
tests/java/         programas extras para o interpretador (fontes, .class e saídas esperadas)
tests/unit/         testes unitários de Frame/FrameStack
tests/rodar_interpretador.sh  roda os exemplos e os extras no interpretador e compara
contribuicao_frame_jvm/       protótipo original de Frame/FrameStack/Value (Henrique França)
scripts/            setup_tools_local.sh (instala as ferramentas sem sudo)
```

API principal (pensada também para o fuzzer e para o interpretador):

```cpp
jvm::ClassFile jvm::parseClassFile(const jvm::u1* dados, std::size_t tamanho);
jvm::ClassFile jvm::loadClassFile(const std::string& caminho);
void           jvm::displayClassFile(const jvm::ClassFile& cf, std::ostream& out);
```

## Ferramentas de análise e documentação

A documentação técnica completa do projeto está disponível online,
gerada com Doxygen e Graphviz. Contempla as estruturas de dados,
classes, funções, parâmetros, retornos, dependências e diagramas
de comunicação entre os componentes da JVM.

**[Acessar a documentação técnica completa](https://luisserra99.github.io/jvm-SB-Unb-2026-02/)**

As ferramentas extras podem ser instaladas sem sudo com `sh scripts/setup_tools_local.sh`
(instala em `~/.local/opt/jvm-sb-tools`); depois:
`export PATH="$HOME/.local/opt/jvm-sb-tools/bin:$PATH"`.

| Comando | O que faz |
|---|---|
| `make asan` | `bin/jvm_asan`: GCC com `-fsanitize=address,undefined -fno-sanitize-recover=all -D_GLIBCXX_ASSERTIONS` |
| `make fuzz` | `bin/fuzz_classfile`: clang++ com `-fsanitize=fuzzer,address,undefined` (veja `fuzz/corpus_seed/README.md`) |
| `make fuzz-run FUZZ_TEMPO=60` | copia os exemplos para `fuzz/corpus/` e roda o fuzzer pelo tempo indicado |
| `make cppcheck` | `cppcheck --enable=all --std=c++11 --inline-suppr --suppress=missingIncludeSystem --check-level=exhaustive ...` |
| `make docs` | site Doxygen em `docs/site/html/index.html` (com grafos de chamada e de chamadores) |

**Observação:** o libFuzzer só existe no **clang**, por isso o alvo `fuzz` usa `clang++`. O build
oficial (o que é entregue e avaliado) continua sendo o do **GCC**; o build de fuzzing é separado
e não altera nenhum fonte.

## Interpretador

### Arquitetura

```
main.cpp -> Interpretador::executar
              |- AreaMetodos   carrega .class (ClassFile), monta hierarquia, acha métodos/campos
              |- FrameStack    frames no arquivo jvm_frames_*.bin
              |- AreaObjetos   objetos, arrays e estáticos no arquivo jvm_objetos_*.bin
              '- executarLaco: opcode -> TabelaInstrucoes[opcode]->executar(vm, frame)
```

- **Uma classe por opcode.** Cada uma das 199 instruções é uma classe C++ (`Iadd`,
  `Invokevirtual`, `Tableswitch`, ...). As classes são registradas numa tabela de 256 ponteiros e
  agrupadas em famílias (`instr_constantes`, `instr_locais`, `instr_aritmetica`,
  `instr_conversoes`, `instr_desvios`, `instr_arrays`, `instr_objetos`, `instr_excecoes` e `instr_tipos`).
- **Sem recursão em C++ para chamadas Java.** `invoke*` empilha um frame e o laço continua nele;
  `*return` desempilha. `StackOverflowError` ao passar de 4096 frames.
- **Exceções Java.** `ArithmeticException` (`/ by zero`), `NullPointerException`,
  `ArrayIndexOutOfBoundsException`, `NegativeArraySizeException`, etc. são objetos de verdade:
  - procuradas na `exception_table`, desempilhando frames até achar um handler;
  - sem handler, a mensagem sai no stderr e o código de saída é 1.
- **Inicialização de classes.** `ConstantValue` e `<clinit>` são tratados no primeiro uso ativo. Falhas marcam a classe como errônea; usos posteriores lançam `NoClassDefFoundError`.
- **Herança e interfaces.** `invokevirtual`/`invokeinterface` com busca na hierarquia e métodos
  `default` do Java 8; `invokespecial` para construtores, `super` e métodos privados.

### Memória em arquivos (sem heap)

O interpretador não usa `new`/`malloc` para o estado de execução. As estruturas em RAM têm
tamanho fixo e duração estática: tabela de 256 classes, tabela de instruções, tabela de strings
internadas e um cache de páginas de 256 KiB por região. O resto fica em dois arquivos:

| Arquivo | Conteúdo |
|---|---|
| `jvm_frames_XXXXXX.bin` | pilha de frames: cabeçalho de 32 bytes (frame anterior, classe, método, pc, max_locals, max_stack, sp, marca `FRAM`), locais e pilha de operandos em slots de 8 bytes |
| `jvm_objetos_XXXXXX.bin` | objetos (cabeçalho `O` + slots de 8 bytes), arrays (cabeçalho `A` + elementos no tamanho natural) e o bloco de campos estáticos de cada classe; uma referência Java é o offset do bloco (0 = `null`) |

Detalhes do formato:
- Os valores são gravados em big-endian.
- Cada slot guarda a tag do tipo; com ela, o interpretador confere tipos em toda leitura.
- long/double ocupam dois slots.
- O cache usa 64 molduras de 4 KiB, mapeamento direto e escrita adiada. `--sem-cache` o
  desliga: FibonacciRec leva 0,1 s com cache e cerca de 2 s sem.
- Os arquivos ficam no diretório temporário e são apagados no fim. Com
  `--manter-arquivos --dir-memoria .` eles ficam para inspeção (por exemplo com `xxd`).

O protótipo de `Frame`, `FrameStack` e `Value` de **Henrique França** (`contribuicao_frame_jvm/`)
foi a base da implementação. A semântica foi mantida:
- long/double em dois slots;
- invalidação de metade de long/double;
- `max_stack` contado em slots;
- leitura big-endian dos operandos.

O armazenamento passou para o arquivo, e os testes dele foram adaptados em `tests/unit/test_frame.cpp`.

### Opcodes

**Implementados (199).** Os 187 opcodes marcados em branco/creme em `INSTRUCOES_JVM.md`, mais
`pop`, `dup`, `dup2`, as demais operações de pilha, `athrow`, `checkcast` e `instanceof`:
- constantes, `ldc`/`ldc_w`/`ldc2_w`;
- loads/stores (inclusive `wide`);
- aritmética int/long/float/double, conversões e comparações;
- desvios, `goto_w`, `tableswitch`/`lookupswitch`, `jsr`/`ret`;
- arrays (inclusive `multianewarray`), campos, `new` e os quatro `invoke*` estáticos;
- todos os `*return`.

**Fora do escopo:**
- os amarelos `monitorenter` e `monitorexit`;
- `invokedynamic`;
- os vermelhos `breakpoint`, `impdep1` e `impdep2`.

Esses opcodes encerram a execução com `opcode 0xNN (mnemonico) nao implementado por esta JVM`
(código 1).

### API Java simulada

Só `java/lang/Object` é tratada como classe real da API; o resto é simulado dentro da JVM, sobre
os mesmos objetos em arquivo:
- `System.out`/`System.err`: `print`/`println`/`flush` de todos os tipos. float e double saem
  como no Java.
- `String`: `length`, `charAt`, `equals`, `compareTo`, `substring`, `indexOf`, `concat`, `trim`,
  `toUpperCase`, `replace`, `toCharArray`, `valueOf` e concatenação com `+`.
- `StringBuilder`/`StringBuffer`: `append`, `insert`, `reverse`, `toString`, ...
- `Integer`/`Long`/`Double`/`Float`/`Character`/`Boolean`: boxing, `parseX`, `valueOf`,
  `toString`.
- `Math`.
- `System`: `exit`, `arraycopy`, `currentTimeMillis`, `nanoTime`.
- `Throwable` e a hierarquia de exceções.

`toString()` de classes do usuário é chamado quando o objeto é impresso ou concatenado.

### Validação

- **Exemplos** (`make teste-interpretador`):
  - os 14 `.class` com `main` de `exemplos_leitor_bytecode/` dão saída **idêntica, byte a byte**,
    à do OpenJDK (`tests/reference/run/`), com código 0 e stderr vazio;
  - os 5 sem `main` e o `cafebabe.class` dão código 1.
- **Programas extras** (`tests/java/`, compilados com `javac --release 8`; saída esperada gerada
  pela JVM real). Todos passam:
  - exceções capturadas, `finally` e exceção não tratada;
  - herança e interfaces;
  - strings e StringBuilder;
  - aritmética de long/float/double com casos-limite;
  - um método com 300 locais (`wide`), `goto_w`, `ldc_w` e `StackOverflowError`.
- **Testes unitários** de Frame/FrameStack: com e sem cache.
- **Outras configurações:** a bateria anterior (26/26) passou com ASan/UBSan
  (`ASAN=1 make teste-interpretador`), com `OPCOES_JVM=--sem-cache` e com o `jvm.exe` no
  Windows (Wine).
- **Build e análise:** `make` sem warnings, `make cppcheck` sem achados.

## O que está implementado no leitor-exibidor

- Leitura completa do `.class` a partir de um buffer em memória, big-endian e independente da
  endianness do computador, com checagem de limites em toda leitura. Arquivo truncado ou
  corrompido gera erro de formato com o offset; contagens são validadas antes de qualquer alocação.
- Magic (`cafebabe.class`, que é um executável do Windows, é recusado com mensagem clara e
  código 1), versões com o nome do Java (45 = 1.1 ... 52 = 8; acima de 52 exibe com aviso
  "fora do escopo Java 2-8").
- Constant pool com todas as tags do Java 8 (1, 3-12, 15, 16, 18); Long/Double ocupando dois
  slots ("(large numeric continued)"); tag desconhecida é erro de formato.
- Resolução tolerante de índices: índice 0, fora do intervalo, slot de continuação ou tag errada
  aparecem como `<indice invalido>` / `[tipo inesperado: ...]`, sem travar.
- UTF-8 modificado (inclusive `C0 80` e surrogates de 6 bytes) convertido para UTF-8 padrão;
  bytes inválidos viram U+FFFD; caracteres de controle são escapados (`\n`, `\t`, `\uXXXX`).
- Float/Double exibidos como no Java (`Float.toString`/`Double.toString`: `2.0`, `1.0E10`,
  `0.30000000000000004`, `NaN`, `-0.0`, `4.9E-324`), num módulo reaproveitável pelo interpretador.
- Atributos decodificados: ConstantValue, Code (max_stack, max_locals, bytecode, exception_table
  com catch_type ou "any", atributos aninhados), Exceptions, InnerClasses, EnclosingMethod,
  Synthetic, Signature, SourceFile, SourceDebugExtension, LineNumberTable, LocalVariableTable,
  LocalVariableTypeTable, Deprecated, StackMapTable (todos os tipos de frame e
  verification_type_info), BootstrapMethods e MethodParameters. Desconhecidos: nome, tamanho e
  bytes em hexadecimal. Atributo conhecido com conteúdo inconsistente com o `attribute_length`:
  aviso e bytes em hexadecimal.
- Desmontador com **todos os 256 opcodes** (inclusive `invokedynamic`, `breakpoint`,
  `impdep1/2`): tableswitch/lookupswitch (padding relativo ao início do code[]), wide (iinc e
  loads/stores), invokeinterface, invokedynamic, multianewarray, newarray (com o nome do tipo),
  iinc, bipush/sipush com sinal e desvios com destino absoluto e relativo (`ifle 12 (+8)`).
  Opcode inválido ou instrução truncada: marcação de erro e fim seguro da desmontagem do método.

### Validação feita

- Os 19 `.class` válidos de `exemplos_leitor_bytecode/` foram comparados automaticamente com o
  `javap -v` (`tests/reference/javap/`): índices, tipos e valores das 848 entradas do pool,
  sequência (pc, mnemônico) das 1616 instruções dos 52 métodos, índices de pool dos 488 operandos,
  operandos numéricos, casos de switch, LineNumberTable, LocalVariableTable e StackMapTable:
  **19/19 idênticos**. O mesmo teste em classes extras geradas com `javac --release 8`
  (lambdas/invokedynamic, classes internas, genéricos, exceções, `wide`, `ldc_w`, `goto_w`)
  também deu 100%.
- Binário com ASan/UBSan nos 20 exemplos e em ~4400 arquivos truncados/corrompidos: nenhum erro
  de sanitizer; libFuzzer sem falhas; cppcheck sem achados.

## O que não está implementado

- **Interpretador**: os opcodes fora do escopo listados acima. Também não há:
  - threads e sincronização;
  - coletor de lixo (a área de objetos cresce até o limite de 512 MiB);
  - reflexão, carregamento de classes da API Java real e verificação de bytecode.
- Atributos de anotações (`RuntimeVisibleAnnotations` etc.) e `AnnotationDefault` são exibidos
  como atributos desconhecidos (nome, tamanho e hexadecimal).
- Tags do constant pool fora da tabela 4.4-A da JVMS SE 8 são recusadas como tag desconhecida,
  como pede o escopo Java 2-8.
- O exibidor não faz a verificação de bytecode da JVM (tipos na pilha, destinos de desvio
  coerentes etc.); ele apenas aponta destinos fora do code[] e tipos de pool inesperados.

## Projeto lógico do interpretador (plano inicial)

O plano de opcodes saiu de uma análise automática dos 19 `.class` válidos de
`exemplos_leitor_bytecode/` (desmontador próprio, conferido contra o javap: 1616 instruções em 52
métodos). Relatório completo e scripts: [scripts/analise_opcodes/ANALISE_OPCODES.md](scripts/analise_opcodes/ANALISE_OPCODES.md)
(`python -X utf8 scripts/analise_opcodes/analise.py` regenera).

| Etapa | Opcodes | O que roda |
|---|---|---|
| 1 (80%) | 88 | 11 programas com `main`, que cobrem 16 dos 19 `.class` (fora: `method_test`, `vetor2`, `vetor_8`) |
| 2 (100%) | +22 = 110 | os 19 `.class` válidos |
| 3 (Java 8) | +81 = 191 | as 188 instruções do Java 8 fora das vermelhas e amarelas de `INSTRUCOES_JVM.md`, mais `pop`, `dup` e `dup2`, que os exemplos usam |

Na implementação o `invokedynamic` ficou fora do escopo (decisão do grupo). Depois foram adicionados
outros nove opcodes, totalizando **199**. O projeto lógico também previa uma heap em RAM; ela foi substituída
pelos arquivos de memória descritos acima.
