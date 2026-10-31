# Relatório de testes — leitor-exibidor

Data: 2026-10-31 · Base: commit `085ef6b` (branch `leitor-exibidor`) mais as mudanças descritas na
seção 7, ainda não commitadas. Este relatório registra só o que foi **executado** neste ambiente.
O fuzzing, o cppcheck completo e a cobertura gcov estão em `reports/RELATORIO_ANALISE.md` e não
foram repetidos aqui. O cppcheck só foi rodado de novo para validar a correção.

## 1. Ambiente

| Item | Versão |
|---|---|
| SO | Linux 7.0.0-38-generic x86_64 (Ubuntu), `/bin/sh` = dash |
| Compilador | g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0, flags do `Makefile` (`-std=c++11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion`) |
| Sanitizers | `bin/jvm_asan`: g++ `-fsanitize=address,undefined -fno-sanitize-recover=all -D_GLIBCXX_ASSERTIONS`, `ASAN_OPTIONS=detect_leaks=1` |
| Gabarito | javap 21.0.12.1 (`/home/luis/.local/opt/jvm-sb-tools/bin/javap`), saídas em `tests/reference/javap/` |
| Classes extras | javac 21 com `--release 8` |
| Outras | cppcheck 2.19.0, clang++ 21.1.8 (não usado aqui), Python 3.14.4 |

## 2. Como rodar

```sh
make teste-javap            # = sh tests/rodar_testes.sh
make teste-javap ASAN=1     # também compila bin/jvm_asan e roda os 20 exemplos com ele
sh tests/rodar_testes.sh    # direto; variáveis opcionais PYTHON=, MAKE=, ASAN=1

# só o comparador (sempre com -I; -B evita criar tests/__pycache__/)
python3 -I -B tests/comparar_javap.py bin/jvm --todos exemplos_leitor_bytecode tests/reference/javap
python3 -I -B tests/comparar_javap.py -v bin/jvm exemplos_leitor_bytecode/vetor2.class tests/reference/javap/vetor2.txt
```

`tests/rodar_testes.sh` (shell POSIX, testado com dash):

1. compila (`make all`; com `ASAN=1`, também `make asan`);
2. roda `bin/jvm -e` em cada arquivo de `exemplos_leitor_bytecode/` e grava stdout+stderr em
   `tests/saidas/<nome>.txt`. Confere o código de saída (0 nos 19 válidos, 1 em `cafebabe.class`),
   que o stderr dos válidos está vazio e que o stdout do caso de erro está vazio;
3. com `ASAN=1`, repete o passo 2 com `bin/jvm_asan` e exige o mesmo código, o mesmo stdout e o
   mesmo stderr;
4. roda `tests/comparar_javap.py` contra `tests/reference/javap/`;
5. imprime o resumo `PASSOU`/`FALHOU` e sai com 0 se tudo passou, 1 se houve falha. A falha foi
   provocada de propósito com `PYTHON=nao_existe`, e o script saiu com 1.

`make teste`, o alvo antigo, continua igual e passa.

`tests/saidas/*.txt` são as saídas usadas nos slides. Nos 19 válidos o arquivo é o stdout exato.
Em `cafebabe.txt` está a mensagem de erro, que vai para o stderr, porque o stdout fica vazio.

### O que o comparador confere

`tests/comparar_javap.py` (a docstring detalha tudo) lê a nossa saída e a do javap e compara **valores**.
Cada diferença cai numa categoria:

- **pool**: índice, tipo e valor de cada entrada; `constant_pool_count`; o slot
  `(large numeric continued)` depois de cada Long/Double; o texto de Integer/Long/Float/Double
  igual ao do javap, ou seja, igual a `Float.toString`/`Double.toString` do Java.
- **instruções**: max_stack/max_locals; a sequência (pc, mnemônico); operandos numéricos; casos de
  switch; tipo do `newarray`; coerência entre o destino absoluto e o relativo `(+n)`; presença ou
  ausência de `Code`.
- **índices**: toda ocorrência `#n <...>` da nossa saída (pool, instruções, atributos) tem de
  mostrar a constante que o pool **do javap** tem em `#n`. A resolução é recalculada pelo script a
  partir do pool do javap. `#0` só é aceito nos campos em que a JVMS permite 0 (catch_type "any",
  outer_class_info_index etc.).
- **atributos**: LineNumberTable, LocalVariableTable, LocalVariableTypeTable, exception_table,
  StackMapTable (frame_type, offset_delta, pc absoluto, locals, stack), Exceptions, ConstantValue,
  SourceFile.
- **classe**: versões, flags, this/super, contagens, declaração da classe, seção INTERFACES,
  flags/descritores/declaração de cada campo e método.

Tolerância única, documentada no script: o javap corta espaços no fim da linha. Por isso um Utf8
como `"Serie De Fibonacci: "`, que tem o espaço nos bytes do `.class` (conferido com `xxd`), aparece
sem ele no javap. O comparador aceita e conta esses casos em `utf8_com_espaco_final` (10 nos exemplos).

**O comparador também foi testado.** Um `bin/jvm` falso, que passa a saída real por `sed`, gerou 11
mutações, e todas foram detectadas:

- `iadd`→`isub`;
- `#4`→`#5` num invokevirtual;
- `35.35`→`35.350`;
- `(large numeric continued)` removido;
- destino `default` alterado;
- linha da LineNumberTable alterada;
- max_locals alterado;
- descritor resolvido alterado;
- flags de método alteradas;
- major 46→47;
- interface trocada na seção INTERFACES.

## 3. Resultado por arquivo (`exemplos_leitor_bytecode/`)

Executado com `bin/jvm` e com `bin/jvm_asan`: os mesmos códigos e as mesmas saídas, nenhum erro
de sanitizer e nenhum vazamento. Colunas do javap: **P** = pool, **I** = instruções,
**Í** = índices `#n <...>`, **A** = atributos, **C** = classe/membros (OK = nenhuma diferença).
"refs" é o número de ocorrências `#n <...>` conferidas.

| Arquivo | Código | P | I | Í | A | C | Pool / métodos / instruções / operandos de pool / refs | Linhas da saída | Recursos verificados manualmente |
|---|---|---|---|---|---|---|---|---|---|
| Belote | 0 | OK | OK | OK | OK | OK | 157 / 5 / 487 / 179 / 330 | 1183 | UTF-8 não-ASCII (`PontuaÃ§Ã£o`, bytes `c3 83 c2 a7` preservados, como no javap e na JVM); `iload 4`, `aload 5`, `istore 6` com índice explícito; `putstatic`/`getstatic` de `[LJogador;`/`[LCarta;`; `pop`, `imul`, `aaload`/`aastore` |
| Carta | 0 | OK | OK | OK | OK | OK | 59 / 2 / 72 / 40 / 101 | 371 | campos `public int/String` (`putfield`/`getfield`), `ifne`/`if_icmpne`/`goto` com destino e relativo |
| double_aritmetica | 0 | OK | OK | OK | OK | OK | 28 / 2 / 37 / 15 / 43 | 222 | Double em 2 slots (#2/#3, #4/#5 "(large numeric continued)"), `dstore_1`/`dstore_3`, `dadd dsub dmul ddiv dneg drem` |
| double_cast | 0 | OK | OK | OK | OK | OK | 33 / 2 / 18 / 8 / 44 | 212 | `100.6` em 2 slots, `d2f d2i d2l` |
| double_logico | 0 | OK | OK | OK | OK | OK | 30 / 2 / 29 / 8 / 40 | 215 | `dconst_1`, `dcmpl` (2), `dcmpg`, `ifle`/`ifge`/`ifeq` |
| fatorial | 0 | OK | OK | OK | OK | OK | 30 / 3 / 19 / 5 / 41 | 223 | `bipush 6`, `invokestatic #3 <fatorial.fat : (I)I>` recursivo, `ifne 6 (+5)`, `isub`, `imul` |
| fibonacci | 0 | OK | OK | OK | OK | OK | 34 / 3 / 55 / 6 / 46 | 289 | `newarray 6 (float)`, `fastore`/`faload`, `i2f`, `iinc 2 by 1`, `if_icmpge`; ConstantValue `TOTAL` = `#10 <8>` (Integer), flags `0x0019 [public static final]` |
| FibonacciRec | 0 | OK | OK | OK | OK | OK | 37 / 3 / 38 / 12 / 54 | 266 | classe `0x0020 [super]` (sem public); `print(String)`/`print(I)`; `if_icmpgt 7 (+5)`; String `" "` (espaço) |
| interface_test | 0 | OK | OK | OK | OK | OK | 42 / 2 / 31 / 14 / 57 | 252 | `CONSTANT_InterfaceMethodref_info`; `invokeinterface #7 <Somar.somar : (II)I> count 3` (2 vezes); Double 3.1415 em 2 slots; major 52 → Java 8 |
| Jogador | 0 | OK | OK | OK | OK | OK | 51 / 5 / 152 / 37 / 109 | 517 | Utf8 vazio (`length : 0`, `bytes : ""`, `ldc #6 <>`); `anewarray #4 <Carta>`, `arraylength`, `ifnull`/`ifnonnull`, `aconst_null` |
| lookupswitch | 0 | OK | OK | OK | OK | OK | 35 / 3 / 37 / 19 / 60 | 267 | `lookupswitch 3` no pc 1: chaves `-100`, `0`, `100` e `default` com destino absoluto e relativo (36/38/40/42); padding de 2 bytes conferido pelo pc seguinte (1+1+2+8+3·8 = 36); `bipush -100`, `sipush 200`/`10000`, `iconst_m1` |
| method_test | 0 | OK | OK | OK | OK | OK | 67 / 6 / 45 / 24 / 109 | 432 | Double #9/#11 e Long #15/#17, cada um com "(large numeric continued)" no slot seguinte; `ldc2_w #9 <35.35>`, `ldc2_w #15 <300000000>`; `dload_0`/`dload_2`, `lload_0`/`lload_2`, `lsub`; 4 sobrecargas de `Soma` com descritores distintos; major 46 → Java 1.2 |
| multi | 0 | OK | OK | OK | OK | OK | 34 / 2 / 47 / 11 / 43 | 241 | `multianewarray #2 <[[Ljava/lang/String;> dim 2`, `aaload`/`aastore` |
| soma_certo | 0 | OK | OK | OK | OK | OK | 16 / 2 / 7 / 1 / 21 | 145 | `implements Somar` (INTERFACES `[0] #4 <Somar>`), `2: iadd` |
| soma_errado | 0 | OK | OK | OK | OK | OK | 16 / 2 / 7 / 1 / 21 | 145 | `diff` com soma_certo: além dos nomes/tamanho, a única diferença no bytecode é `2: iadd` → `2: isub` |
| Somar | 0 | OK | OK | OK | OK | OK | 12 / 1 / 0 / 0 / 12 | 102 | `0x0600 [interface abstract]`, declaração `interface Somar`; método `0x0401 [public abstract]` com `attributes_count : 0` (sem Code); ConstantValue `pi` = `#6 <3.1415>` (Double, #7 continuação); SourceFile `somar.java` (≠ nome da classe) |
| tableswitch | 0 | OK | OK | OK | OK | OK | 35 / 3 / 37 / 19 / 60 | 267 | `tableswitch 0 to 2` no pc 1: casos 0/1/2 → 28/30/32, `default` → 34, com relativos; padding de 2 bytes conferido pelo pc seguinte (1+1+2+12+3·4 = 28) |
| vetor2 | 0 | OK | OK | OK | OK | OK | 80 / 2 / 213 / 39 / 140 | 661 | major 50 → Java 6; `newarray` de 7 tipos (int, double, long, float, byte, char, short); LocalVariableTable (16 entradas em main, `this` em `<init>`); StackMapTable 1 full_frame + 15 same_frame com `offset_delta` e `pc` absoluto; Long/Double negativos (`-5`, `-433242`, `-5.0`) |
| vetor_8 | 0 | OK | OK | OK | OK | OK | 52 / 2 / 285 / 50 / 105 | 639 | major 52; `newarray` (int, float, byte, char, short); StackMapTable 1 full_frame + 7 append_frame + 8 chop_frame ("locais removidos : 1"); `arraylength` |
| cafebabe | **1** | — | — | — | — | — | (o javap também falha) | 1 (stderr) | stderr: `magic invalido: 0x4D5A9000 (esperado 0xCAFEBABE); o arquivo nao e um .class`, offset 0; stdout vazio |

Totais: **19/19 idênticos ao javap**. São 848 entradas de pool, 11 campos, 52 métodos, 1616 instruções,
488 operandos de pool e 1436 referências `#n <...>`. Em todos os 19 aparecem o SourceFile e a
versão com o nome do Java: 46 → `Java 1.2` em 13 arquivos, 50 → `Java 6` em 1 e 52 → `Java 8` em 5,
como no catálogo. Nenhuma saída tem tabulação, espaço no fim da linha ou caractere de controle.
A linha mais longa tem 117 colunas (method_test, descritor de `Soma(String,String)`).

## 4. CLI

Executado com o binário final. "stdout" = bytes no stdout. Em todos os casos de erro o stdout ficou
vazio e a mensagem foi para o stderr.

| Caso | Código | stdout | stderr |
|---|---|---|---|
| `-e exemplos_leitor_bytecode/fatorial.class` | 0 | saída completa, idêntica a `tests/saidas/fatorial.txt` | vazio |
| `--exibir ...` / sem modo (`jvm arquivo.class`) | 0 | idêntica ao `-e` | vazio |
| `-cp exemplos_leitor_bytecode fatorial` | 0 | idêntica ao `-e` | vazio |
| `-cp exemplos_leitor_bytecode fatorial.class` / `-cp dir/ fatorial` / `--classpath` | 0 | idêntica ao `-e` (sem `//`) | vazio |
| `-e -cp <dir> pacote.fatorial` | 0 | lê `<dir>/pacote/fatorial.class` | vazio |
| opções depois do alvo (`fatorial -cp dir -e`) | 0 | saída completa | vazio |
| `fatorial` sem `.class` e sem `-cp`, no diretório do arquivo | 0 | saída completa | vazio |
| `-o arquivo` / `--saida arquivo` | 0 | vazio; o arquivo é idêntico à saída do `-e` | vazio |
| `-o` em diretório inexistente | 1 | vazio | `nao foi possivel criar o arquivo de saida '...'` |
| `cafebabe.class -o x.txt` | 1 | vazio; **x.txt não é criado** | magic inválido |
| `-o /dev/full` / stdout em `/dev/full` | 1 | — | `erro ao escrever o arquivo de saida '/dev/full'` / `erro ao escrever na saida padrao` |
| `-h`, `--help`, `-h arquivo` | 0 | ajuda (1103 bytes) | vazio |
| `-i arquivo`, `--interpretar arquivo` | **2** | vazio | `o interpretador (-i) ainda nao foi implementado nesta versao; use -e ...` |
| arquivo inexistente / `-cp /nao/existe fatorial` | 1 | vazio | `nao foi possivel abrir o arquivo '...'` |
| diretório no lugar do arquivo | 1 | vazio | `erro de leitura no arquivo 'exemplos_leitor_bytecode'` |
| sem argumentos / `-i` sem alvo | 2 | vazio | `nenhum arquivo .class informado` + ajuda |
| `-x` (opção desconhecida) | 2 | vazio | `opcao desconhecida: -x` + ajuda |
| `-e -i` juntos | 2 | vazio | `escolha apenas um modo (-e ou -i)` + ajuda |
| `-cp`/`-o` sem valor | 2 | vazio | `a opcao -cp exige um valor` + ajuda |
| dois alvos | 2 | vazio | `informe apenas um arquivo .class (recebido 'a' e 'b')` + ajuda |
| `'exemplos_leitor_bytecode\fatorial.class'` (Linux) | 1 | vazio | `nao foi possivel abrir o arquivo 'exemplos_leitor_bytecode\fatorial.class'` |
| `-cp 'exemplos_leitor_bytecode\' fatorial` (Linux) | 1 | vazio | idem: o separador `/` **não** é duplicado depois de `\` |
| `-` sozinho | 1 | vazio | `nao foi possivel abrir o arquivo '-'` |

Com `\`: no Linux a barra invertida é um caractere comum de nome de arquivo, então o código 1 é o
comportamento correto aqui. O teste só mostra que o caminho é montado sem `/` extra e que o erro é
limpo. O caso que importa, o Windows, **não foi testado** (seção 8). `bin/jvm_asan` também foi
rodado com `-cp ... -o`, `-x`, `-i` e arquivo inexistente: códigos 0/2/2/1 e nenhum erro de sanitizer.

## 5. Cobertura extra (classes fora de `exemplos_leitor_bytecode/`)

Rodadas com `tests/comparar_javap.py` e com `bin/jvm_asan`. Ficam no rascunho e não fazem parte do
repositório.

| Conjunto | Arquivos | Resultado javap | O que exercita |
|---|---|---|---|
| `impl/java8/` (javac `--release 8`) | Abstrata, Extras, Extras$1, Extras$Aninhada, Extras$Interna, Grande | **6/6 OK**: 1271 entradas de pool, 26 métodos, 20916 instruções | `invokedynamic` (2) com BootstrapMethods/MethodHandle; `wide iinc` (4), `wide iload` (6453), `wide istore` (3047); `goto_w` (2); `ldc_w` (177); exception_table com catch_type e `any`; Exceptions (throws); InnerClasses (com `#0` permitido); EnclosingMethod; Signature/LocalVariableTypeTable; MethodParameters; `monitorenter`/`monitorexit`, `athrow`, `checkcast`, `instanceof`; StackMapTable append/chop/same_locals_1_stack_item; métodos bridge/synthetic/varargs/native |
| `impl/sint/ok/` (sintéticos com javap) | Switches, Versao45, Versao65 | **3/3 OK** | switches sintéticos; major 45 (`Java 1.1`, "fora do escopo Java 2-8") e 65 (`Java 21`, com aviso) |
| `testes/novas/` (criadas neste teste) | Cor (enum), Marca (`@interface`), Filha (interface que estende 3, com `default` e `static`), Final (`final strictfp`, ConstantValue byte/short/char/long MIN/float NaN/double +Inf/MAX/1.0E-5/1.0E7f, String com `\u0001 \u007f \u0085 é 中 😀 \u0000 ' "`, lookupswitch com chaves negativas e `Integer.MAX_VALUE`, tableswitch -3..-1, `long[1][2][]`, try/catch múltiplo) | antes da correção: **1/4** (só Marca); depois: **4/4 OK** (178 entradas de pool, 15 métodos, 86 instruções) | ver bug 7.1 |
| `impl/sint/*.class` (robustez) | AttrGrande, LongFim, PoolZero, SoMagic, TagRuim, Vazio | código 1 com mensagem de formato e offset | entradas inválidas |
| idem | OpInvalido, Truncado, Sintetico | código 0, com `<ERRO: ...>`/`AVISO` no método afetado | opcode inválido, instruções truncadas, switch inválido, atributos desconhecidos |

ASan/UBSan nos 25 arquivos extras: nenhum erro e nenhum código diferente de 0/1.

## 6. Verificação manual: divergências e problemas de apresentação

Nenhuma divergência de valor foi encontrada nos 19 exemplos. Pontos de apresentação registrados.
Nenhum deles muda valores e nenhum foi corrigido, exceto 7.1:

1. **Padding dos switches não é mostrado.** O desmontador calcula o padding certo, como prova o pc
   da instrução seguinte (28 e 36), mas a saída não diz "padding: 2 bytes". O javap também não
   mostra. Se o professor pedir, o valor está em `src/desmontador.cpp:91`.
2. **Strings dentro de `<...>` não têm aspas.** O espaço final de `" "` e de `"Serie De Fibonacci: "`
   fica invisível em `ldc #7 < >`, e a String vazia aparece como `ldc #6 <>`. Na entrada Utf8 do
   pool o valor aparece entre aspas (`bytes : " "`). É o estilo do jclasslib.
3. **"declaracao (Java)"** usa os tipos apagados: sem genéricos (`public Extras(java.lang.Comparable)`),
   varargs como `java.lang.String[]` e sem a palavra `default` em métodos de interface. Isso é
   válido em Java, mas difere do javap, que usa a Signature. O comparador marca esses membros como
   "declaração não comparada".
4. `-cp dir pacote.Classe.class` vira `dir/pacote.Classe.class`. Com `.class` no fim, os pontos não
   viram `/`. Isso está documentado no código e no `-h`.

## 7. Bugs encontrados e corrigidos

### 7.1 Linha "declaracao (Java)" de campos e métodos com palavras que não são Java

- **Sintoma**: a declaração era montada com `nomesFlags()`, a mesma lista de flags da linha
  `access_flags`. Por isso saíam declarações inválidas:
  - `public static final enum Cor VERMELHO` (ACC_ENUM);
  - `protected static strict double calc(double)`, onde a palavra-chave Java é `strictfp`;
  - `public bridge synthetic int compareTo(java.lang.Object)`;
  - `public static varargs void varargs(java.lang.String[])`;
  - `final synthetic Extras this$0`.

  Não aparecia nos 19 exemplos, que não têm essas flags. Apareceu em Cor, Final, Abstrata, Extras,
  Extras$1 e Extras$Interna.
- **Correção** (mínima, C++11, Doxygen):
  - `src/exibidor.cpp:769`: `struct ModificadorJava`;
  - `src/exibidor.cpp:784`: `static std::string modificadoresJava(u2 flags, bool ehMetodo)`, que
    escreve só as palavras-chave do código-fonte, na ordem da JVMS, com ACC_STRICT → `strictfp`;
  - `src/exibidor.cpp:829`: `exibirMembros()` passa a usá-la no lugar de `nomesFlags()`.

  A linha `access_flags` não mudou: continua `0x0089 [public static varargs]`, com todas as flags.
- **Validação**:
  - `make clean all debug asan`: 0 warnings;
  - `make cppcheck`: código 0, sem achados;
  - `make teste`: passou;
  - `ASAN=1 sh tests/rodar_testes.sh`: PASSOU, 20/20 com ASan;
  - comparador: 19/19 nos exemplos, 6/6 em java8, 3/3 em sint/ok e 4/4 nas novas;
  - as 19 saídas de `tests/saidas/` ficaram byte a byte iguais às de antes da correção.

Nenhum outro bug foi encontrado.

## 8. Limitações

- **Windows não testado.** Não há MinGW neste ambiente. O `wine` está instalado, mas não há
  compilador para gerar o `.exe`. Também não foram testados os caminhos com `\` no Windows, o
  `SetConsoleOutputCP(CP_UTF8)` nem o `mingw32-make`.
- O comparador depende do formato atual da nossa saída: rótulos como `bytecode:`, `[n] CONSTANT_X_info`
  e `offset_delta : n (pc m)`. Se o formato mudar, `tests/comparar_javap.py` precisa acompanhar.
- O javap é o gabarito, com as limitações dele: corta espaços finais (seção 2), não lista os slots
  de continuação e não mostra o padding. Os valores que o javap não mostra foram conferidos à mão
  (seção 3) ou por consistência (pc seguinte, destino absoluto = pc + relativo).
- Nenhuma classe major 47, 48, 49 ou 51 foi testada: os exemplos têm só 46, 50 e 52, e o javac 21
  não gera versões abaixo de 52. Os nomes `Java 1.3`/`1.4`/`5`/`7` foram conferidos só por leitura de
  `nomeVersaoJava()` (`src/formatacao.cpp`).
- Anotações (`RuntimeVisibleAnnotations`, `AnnotationDefault`) aparecem como atributos desconhecidos
  em hexadecimal, como diz o README. O comparador não confere o conteúdo deles.

## 9. Arquivos

- `tests/rodar_testes.sh`: regressão (seção 2).
- `tests/comparar_javap.py`: comparador com o javap.
- `tests/saidas/*.txt`: 20 saídas do exibidor (prints dos slides).
- `Makefile`: novo alvo `teste-javap`; `make teste` sem mudança.
- `.gitignore`: `__pycache__/` e `*.pyc`.
- `src/exibidor.cpp`: correção 7.1.
