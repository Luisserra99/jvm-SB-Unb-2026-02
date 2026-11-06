# jvm-SB-Unb-2026-02 — Leitor-exibidor de arquivos `.class`

Projeto da disciplina **Software Básico (UnB)**: JVM para bytecode **Java 2 a 8** (major 46 a 52)
em **C++11**. Esta entrega é o **leitor-exibidor**: lê um arquivo `.class`, monta em memória todas
as estruturas da especificação (JVMS SE 8, cap. 4) e as exibe no estilo do *jclasslib*:

- índices do constant pool acompanhados da constante representada (`#8 <java/lang/Object>`);
- todas as entradas do pool, com cada campo resolvido (`name_and_type_index : #19 <<init> : ()V>`);
- fields, methods e atributos (16 tipos decodificados, os demais em hexadecimal);
- bytecode desmontado com os mnemônicos oficiais e os operandos que apontam para o pool já
  resolvidos (`invokevirtual #4 <java/io/PrintStream.println : (Ljava/lang/String;)V>`).

O interpretador (`-i`) é a próxima entrega; a arquitetura já separa o modelo (`ClassFile`) do
exibidor para que ele seja reaproveitado.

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
g++ -std=c++11 -O2 -Iinclude -static src\atributos.cpp src\class_file.cpp src\constant_pool.cpp src\desmontador.cpp src\exibidor.cpp src\formatacao.cpp src\leitor_bytes.cpp src\main.cpp src\numeros_java.cpp src\opcodes.cpp src\tipos.cpp src\utf8_modificado.cpp -o jvm.exe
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

## Como rodar

```
jvm [-e | -i] [-cp <dir>] [-o <arquivo>] <arquivo.class | NomeDaClasse>
```

| Opção | Significado |
|---|---|
| `-e`, `--exibir` | leitor-exibidor (padrão quando nenhum modo é informado) |
| `-i`, `--interpretar` | interpretador (**ainda não implementado**: avisa no stderr e sai com código 2) |
| `-cp`, `--classpath <dir>` | diretório onde ler os `.class`; o argumento pode ser o nome da classe, com ou sem `.class` (`pacote.Classe` vira `<dir>/pacote/Classe.class`) |
| `-o`, `--saida <arquivo>` | grava a saída num arquivo (útil para os prints dos slides) |
| `-h`, `--help` | ajuda |

Exemplos:

```sh
bin/jvm -e exemplos_leitor_bytecode/fatorial.class
bin/jvm -cp exemplos_leitor_bytecode tableswitch          # mesmo que .../tableswitch.class
bin/jvm -e -cp exemplos_leitor_bytecode Belote.class -o belote.txt
bin/jvm exemplos_leitor_bytecode/cafebabe.class           # erro: magic invalido, codigo 1
```

No Windows (PowerShell ou `cmd.exe`) o executável é `bin\jvm.exe`:

```bat
bin\jvm.exe -e exemplos_leitor_bytecode\fatorial.class
bin\jvm.exe -e exemplos_leitor_bytecode\Belote.class -o belote.txt
```

Códigos de saída: **0** sucesso; **1** erro de formato do `.class` ou de leitura/escrita;
**2** uso inválido da linha de comando ou funcionalidade não implementada. Mensagens de erro vão
para o stderr; o stdout recebe só a saída do exibidor.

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
src/                implementação (um .cpp por cabeçalho) + main.cpp (CLI)
fuzz/               alvo do libFuzzer (fuzz_classfile.cpp) e instruções do corpus
docs/mainpage.md    página principal do site (diagramas e estruturas de dados)
Doxyfile            configuração do site Doxygen
Makefile            alvos all, debug, asan, fuzz, fuzz-run, cppcheck, docs, teste, clean
tests/reference/    saídas de referência do javap e da JVM real
scripts/            setup_tools_local.sh (instala as ferramentas sem sudo)
```

API principal (pensada também para o fuzzer e para o interpretador):

```cpp
jvm::ClassFile jvm::parseClassFile(const jvm::u1* dados, std::size_t tamanho);
jvm::ClassFile jvm::loadClassFile(const std::string& caminho);
void           jvm::displayClassFile(const jvm::ClassFile& cf, std::ostream& out);
```

## Ferramentas de análise e documentação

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

## O que está implementado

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

- **Interpretador** (`-i`): será a próxima entrega.
- Atributos de anotações (`RuntimeVisibleAnnotations` etc.) e `AnnotationDefault` são exibidos
  como atributos desconhecidos (nome, tamanho e hexadecimal).
- Tags do constant pool fora da tabela 4.4-A da JVMS SE 8 são recusadas como tag desconhecida,
  como pede o escopo Java 2-8.
- O exibidor não faz a verificação de bytecode da JVM (tipos na pilha, destinos de desvio
  coerentes etc.); ele apenas aponta destinos fora do code[] e tipos de pool inesperados.

## Projeto lógico do interpretador (próxima entrega)

O plano de opcodes saiu de uma análise automática dos 19 `.class` válidos de
`exemplos_leitor_bytecode/` (desmontador próprio, conferido contra o javap: 1616 instruções em 52
métodos). Relatório completo e scripts: [scripts/analise_opcodes/ANALISE_OPCODES.md](scripts/analise_opcodes/ANALISE_OPCODES.md)
(`python -X utf8 scripts/analise_opcodes/analise.py` regenera).

| Etapa | Opcodes | O que roda |
|---|---|---|
| 1 (80%) | 88 | 11 programas com `main`, que cobrem 16 dos 19 `.class` (fora: `method_test`, `vetor2`, `vetor_8`) |
| 2 (100%) | +22 = 110 | os 19 `.class` válidos |
| 3 (Java 8) | +81 = 191 | as 188 instruções do Java 8 fora das vermelhas e amarelas de `INSTRUCOES_JVM.md`, mais `pop`, `dup` e `dup2`, que os exemplos usam |
