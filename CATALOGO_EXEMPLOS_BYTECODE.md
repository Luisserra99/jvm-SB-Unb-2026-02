# Catálogo dos exemplos de bytecode Java (`exemplos_leitor_bytecode/`)

Referência para testar o **leitor-exibidor** de `.class` (no estilo do jclasslib) e, depois, o
**interpretador JVM** do grupo (C++11/GCC, disciplina Software Básico, UnB). O professor exige bytecode
Java 2, 6 ou 8. Os exemplos fornecidos têm major 46 (Java 1.2), 50 (Java 6) e 52 (Java 8).

**Como os dados foram obtidos**

- `javap -v -p -c -l -s -constants` (JDK 21) em cada arquivo. A saída completa está em
  `tests/reference/javap/<arquivo>.txt`.
- Um parser independente, escrito em Python no rascunho e não versionado, leu os mesmos bytes.
  Contagens do pool, flags, atributos, tabelas de switch e o **conjunto de opcodes** foram cruzados com o
  javap e batem nos 19 arquivos válidos.
- As classes com `main` foram executadas com `java` (JDK 25), com e sem `-Xverify:none`, e as saídas
  estão em `tests/reference/run/`. Comandos e versões estão em `tests/reference/README.md`. Para
  regenerar tudo: `bash tests/reference/gerar_referencias.sh`.
- Nenhum `.class` foi modificado.

Resumo: são 20 arquivos. **19 são `.class` válidos** (13 com major 46, 1 com major 50, 5 com major 52)
e **1 é caso negativo** (`cafebabe.class`, um executável do Windows). Em todos os 19 o nome do arquivo é
igual ao `this_class`, nenhum usa pacote, todos estendem `java/lang/Object` e nenhum tem tabela de
exceções. Os 19 passam no verificador do HotSpot e terminam com exit code 0 (os que têm `main`).

---

## 1. Tabela-resumo

| Arquivo | Classe | Versão (major.minor / Java) | Tem main? | O que o programa faz | Recursos de bytecode exercitados | Saída esperada (curta) |
|---|---|---|---|---|---|---|
| `Belote.class` | `Belote` | 46.0 / Java 1.2 | sim (precisa de `Carta` e `Jogador`) | Jogo de cartas Belote com 4 jogadores: cria baralho de 52 `Carta`, "embaralha" de forma determinística, distribui, joga 13 rodadas e imprime a pontuação | objetos com construtor com argumentos, campos `private static` de referência (`putstatic`/`getstatic`), `anewarray`, `aaload`/`aastore`, `ifnull`, `aconst_null`, `iload`/`istore`/`aload`/`astore` com índice explícito (4–6), `pop`, `imul`. Maior pool (158) com 32 `String`, uma delas com UTF-8 não-ASCII | 599 linhas, terminando em `Adam` / ` =  ` / `364` / `Bob` / ` =  ` / `0` … `Daniel` / ` =  ` / `0` |
| `Carta.class` | `Carta` | 46.0 / Java 1.2 | não (usada por `Belote`) | Classe de dados: naipe, nome e valor. `printOut()` imprime a carta | campos de instância (`putfield`/`getfield`), construtor `(ILjava/lang/String;I)V`, `new java/lang/String` + `String.<init>()V`, cadeia `if`/`else` com `ifne`/`if_icmpne`/`goto` | nada direto (`printOut` nunca é chamado pelos exemplos) |
| `double_aritmetica.class` | `double_aritmetica` | 46.0 / Java 1.2 | sim | `a=98.24`, `b=134.87`; imprime `a+b`, `a-b`, `a*b`, `a/b`, `-a`, `b%a` | `ldc2_w` Double, `dstore_1`/`dstore_3` (2 slots), `dadd` `dsub` `dmul` `ddiv` `dneg` `drem`, `println(D)` | `233.11`, `-36.63000000000001`, `13249.6288`, `0.7284051308667605`, `-98.24`, `36.63000000000001` |
| `double_cast.class` | `double_cast` | 46.0 / Java 1.2 | sim | Converte `100.6` para float, int e long | `d2f` `d2i` `d2l`, `println(F)`/`(I)`/`(J)` | `100.6`, `100`, `100` |
| `double_logico.class` | `double_logico` | 46.0 / Java 1.2 | sim | Compara `a=1.0` e `b=2.0` com `>`, `<` e `!=` | `dconst_1`, `dcmpl`, `dcmpg`, `ifle`/`ifge`/`ifeq` | `2.0`, `1.0`, `0` |
| `fatorial.class` | `fatorial` | 46.0 / Java 1.2 | sim | `fat(6)` recursivo | `invokestatic` recursivo, `imul`, `isub`, `ifne`, `bipush` | `720` |
| `fibonacci.class` | `fibonacci` | 46.0 / Java 1.2 | sim | Preenche `float[8]` com `fib(i)` recursivo e imprime | `newarray float`, `fastore`/`faload`, `i2f`, `iinc`, `goto`, `if_icmpge`/`eq`/`ne`, campo `static final int` com `ConstantValue` | `0.0` `1.0` `1.0` `2.0` `3.0` `5.0` `8.0` `13.0` (uma por linha) |
| `FibonacciRec.class` | `FibonacciRec` | 46.0 / Java 1.2 | sim | Imprime `fib(1)`…`fib(19)` na mesma linha | `print(String)`/`print(I)` (sem quebra de linha), `ldc` String, recursão dupla, `if_icmpgt` | `Serie De Fibonacci: 1 1 2 3 … 2584 4181 ` (**sem `\n` final**) |
| `interface_test.class` | `interface_test` | 52.0 / Java 8 | sim (precisa de `Somar`, `soma_certo`, `soma_errado`) | Chama `somar(2,2)` pela interface em `soma_certo` e em `soma_errado` e imprime `Somar.pi` | `invokeinterface` (count=3), `InterfaceMethodref`, `new`/`dup`/`invokespecial` de classes do usuário, `ldc2_w` (constante de interface embutida pelo compilador) | `4`, `0`, `3.1415` |
| `Jogador.class` | `Jogador` | 46.0 / Java 1.2 | não (usada por `Belote`) | Jogador com mão de 13 cartas: `addCarta`, `primeiroJogador`, `play(naipe)`, `ganheiRodada` | campo `[LCarta;`, `anewarray`, `arraylength`, `ifnull`/`ifnonnull`, `aconst_null` guardado em array, padrão `this.x++` (`dup`+`getfield`+`putfield`), `invokevirtual` em método próprio, `String` vazia `""` no pool | (via `Belote`) |
| `lookupswitch.class` | `lookupswitch` | 46.0 / Java 1.2 | sim | `chooseFar(x)` com casos esparsos -100, 0 e 100 | `lookupswitch` (2 bytes de padding, chave negativa), `sipush`, `bipush` negativo, `iconst_m1` | `200`, `-1`, `0`, `1`, `200` |
| `method_test.class` | `method_test` | 46.0 / Java 1.2 | sim | 4 sobrecargas estáticas de `Soma`: int, String, double e long (a de long **subtrai**) | sobrecarga (resolução por nome+descritor), `StringBuffer.append`, `ldc2_w` Long e Double, parâmetros de 2 slots (`dload_0`/`dload_2`, `lload_0`/`lload_2`), `lsub`, `lreturn`/`dreturn`/`areturn` | `5`, `abcd`, `65.7`, `-400000000` |
| `multi.class` | `multi` | 46.0 / Java 1.2 | sim | `String[10][10]`: preenche 3 posições e imprime | `multianewarray [[Ljava/lang/String;` dims=2, `aaload`/`aastore` | `teste`, `teste2`, `teste4` |
| `soma_certo.class` | `soma_certo` | 52.0 / Java 8 | não (usada por `interface_test`) | Implementa `Somar.somar(a,b)` como `a+b` | implementação de interface, `iadd` | (via `interface_test`) `4` |
| `soma_errado.class` | `soma_errado` | 52.0 / Java 8 | não (usada por `interface_test`) | Implementa `Somar.somar(a,b)` como `a-b`. **Difere de `soma_certo` em um único opcode** (ver §4.2) | idem, mas `isub` | (via `interface_test`) `0` |
| `Somar.class` | `Somar` | 52.0 / Java 8 | não | Interface com a constante `pi = 3.1415` e o método abstrato `somar(II)I` | `ACC_INTERFACE`/`ACC_ABSTRACT`, método **sem atributo Code**, `ConstantValue` Double, `SourceFile` diferente do nome da classe | — |
| `tableswitch.class` | `tableswitch` | 46.0 / Java 1.2 | sim | `chooseNear(x)` com casos densos 0, 1 e 2 | `tableswitch` (2 bytes de padding, low=0, high=2), `iconst_m1`…`iconst_3` | `-1`, `0`, `1`, `2`, `-1` |
| `vetor2.class` | `vetor2` | 50.0 / Java 6 | sim | Arrays de int, double, long, float, byte, char e short: preenche e imprime | `newarray` de 7 tipos, `*aload`/`*astore` dos 7 tipos, `dup2`, `LocalVariableTable`, `StackMapTable` (full_frame/same), 7 constantes Long/Double (algumas negativas) | 36 linhas: `100000 1 … 9`, `2.0 3.0 -5.0`, `-5 3 6426246 -433242`, `2.0 3.0 -5.0`, `-2 4 0`, `a 0 )`, `15 1000 -2` (com uma linha vazia após cada grupo) |
| `vetor_8.class` | `vetor_8` | 52.0 / Java 8 | sim | Igual a `vetor2`, mas com arrays int, float, int, float, byte, char e short, e imprime também o `length` de cada um | `newarray` de 5 tipos, `arraylength`, `dup2`, `StackMapTable` (full_frame/append/chop), `ldc` Integer | 43 linhas: como em `vetor2`, mas cada grupo termina com o tamanho (`10`, `3`, `4`, `3`, `3`, `3`, `3`) |
| `cafebabe.class` | — | — (magic `0x4D5A9000`) | — | **Não é `.class`**: é um executável PE32 do Windows (i386, MinGW, ~1 MB), aparentemente uma JVM em C/C++ de outro grupo | caso negativo: magic inválido | o leitor deve recusar o arquivo. A JVM real responde `ClassFormatError: Incompatible magic value 1297780736` (exit 1) |

---

## 2. Visão geral por versão e origem

| Major | Java | Arquivos | Observações |
|---|---|---|---|
| 46 | 1.2 | `Belote`, `Carta`, `Jogador`, `double_aritmetica`, `double_cast`, `double_logico`, `fatorial`, `fibonacci`, `FibonacciRec`, `lookupswitch`, `method_test`, `multi`, `tableswitch` | sem `StackMapTable` (o HotSpot usa o verificador antigo, "old format", por inferência de tipos). A concatenação de String usa `StringBuffer`, como no javac ≤ 1.4 |
| 50 | 6 | `vetor2` | o único com `LocalVariableTable` (foi compilado com informação de depuração, como `javac -g`). Já tem `StackMapTable` ("new format") |
| 52 | 8 | `interface_test`, `Somar`, `soma_certo`, `soma_errado`, `vetor_8` | `StackMapTable` só em `vetor_8`, o único dos cinco com desvios. Nenhum usa lambda nem `invokedynamic` |

Observação: o `javac` do JDK 21 não gera major 46 nem 50, pois o menor `--release` aceito é 8.
Para produzir novos exemplos Java 2/6 seria preciso um JDK antigo ou o ECJ.

---

## 3. Detalhes por arquivo

Convenções: as flags aparecem em hexadecimal e por nome (sem o prefixo `ACC_` nas tabelas). Desvios e
switches são mostrados com o **pc de destino absoluto**, como fazem o javap e o jclasslib. "Atributos do
Code" lista os sub-atributos de cada `Code`, com o número de entradas entre parênteses.

### 3.1 `double_aritmetica.class`

**O que faz:** `double a = 98.24, b = 134.87;` e imprime `a+b`, `a-b`, `a*b`, `a/b`, `-a` e `b%a`.

- **this_class:** `double_aritmetica` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 46 → Java 1.2
- **SourceFile:** `double_aritmetica.java`
- **Superclasse:** `java/lang/Object`; **interfaces:** nenhuma
- **access_flags:** `0x0021` (ACC_PUBLIC, ACC_SUPER)
- **Tamanho:** 504 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 31 (índices 1..30; 28 entradas + 2 slot(s) inutilizável(is) após Long/Double)
  - Tipos: Utf8 16, Double 2, Class 4, Fieldref 1, Methodref 2, NameAndType 3
  - **Long/Double (2 slots):** #2 Double `98.24d` (#3 fica vazio), #4 Double `134.87d` (#5 fica vazio)
  - MethodHandle / MethodType / InvokeDynamic: nenhum
- **Campos:** nenhum

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `<init>()V` | `0x0001` PUBLIC | 1 | 1 | 5 | vazia | — | LineNumberTable(1) |
| `main([Ljava/lang/String;)V` | `0x0009` PUBLIC STATIC | 5 | 5 | 62 | vazia | — | LineNumberTable(9) |

- **Atributos presentes no arquivo:** Code, LineNumberTable, SourceFile
- **Opcodes distintos (16; 37 instruções no total):** `aload_0`, `dadd`, `ddiv`, `dload_1`, `dload_3`, `dmul`, `dneg`, `drem`, `dstore_1`, `dstore_3`, `dsub`, `getstatic`, `invokespecial`, `invokevirtual`, `ldc2_w`, `return`

**Saída esperada** (`tests/reference/run/double_aritmetica.stdout`):

```
233.11
-36.63000000000001
13249.6288
0.7284051308667605
-98.24
36.63000000000001
```

**O que testa no leitor-exibidor**
- Duas constantes `Double` no pool (#2 e #4). Os índices #3 e #5 são inutilizáveis, e a numeração do pool
  precisa pular cada um, como o jclasslib mostra com "(large numeric continued)". Sem isso, todos os
  índices seguintes saem deslocados.
- O operando de `ldc2_w #2` deve ser resolvido para o valor `98.24`. Os bytes são IEEE-754 big-endian:
  monte o valor a partir de `high_bytes`/`low_bytes`.
- Os mnemônicos `dstore_1`/`dstore_3`/`dload_1`/`dload_3` têm o índice implícito no opcode.

**O que testa no interpretador**
- Valores de categoria 2: cada `double` ocupa **2 slots** de variável local (`b` fica no slot 3, não no
  2) e 2 posições na pilha de operandos (max_stack = 5).
- `drem` segue o `fmod` do C (o resultado tem o sinal do dividendo), e `dneg` é a negação.
- **Impressão de double no formato Java** (`Double.toString`): a menor representação decimal que faz a
  ida e volta, com pelo menos um dígito depois do ponto. `printf("%g")` produz texto diferente (por
  exemplo, `-36.63` em vez de `-36.63000000000001`). Uma forma de fazer: testar `%.{1..17}g` até que
  `strtod` devolva o mesmo valor, e então ajustar para o formato do Java (notação `E` quando o valor for
  `< 1e-3` ou `>= 1e7`).

### 3.2 `double_cast.class`

**O que faz:** `double d = 100.6;` e imprime `(float) d`, `(int) d` e `(long) d`.

- **this_class:** `double_cast` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 46 → Java 1.2
- **SourceFile:** `double_cast.java`
- **Superclasse:** `java/lang/Object`; **interfaces:** nenhuma
- **access_flags:** `0x0021` (ACC_PUBLIC, ACC_SUPER)
- **Tamanho:** 468 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 35 (índices 1..34; 33 entradas + 1 slot(s) inutilizável(is) após Long/Double)
  - Tipos: Utf8 18, Double 1, Class 4, Fieldref 1, Methodref 4, NameAndType 5
  - **Long/Double (2 slots):** #2 Double `100.6d` (#3 fica vazio)
  - MethodHandle / MethodType / InvokeDynamic: nenhum
- **Campos:** nenhum

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `<init>()V` | `0x0001` PUBLIC | 1 | 1 | 5 | vazia | — | LineNumberTable(1) |
| `main([Ljava/lang/String;)V` | `0x0009` PUBLIC STATIC | 3 | 3 | 29 | vazia | — | LineNumberTable(5) |

- **Atributos presentes no arquivo:** Code, LineNumberTable, SourceFile
- **Opcodes distintos (11; 18 instruções no total):** `aload_0`, `d2f`, `d2i`, `d2l`, `dload_1`, `dstore_1`, `getstatic`, `invokespecial`, `invokevirtual`, `ldc2_w`, `return`

**Saída esperada:**

```
100.6
100
100
```

**O que testa no leitor-exibidor:** uma constante `Double`, que deixa um slot vazio em #3. Também os
Methodrefs `println` com descritores `(F)V`, `(I)V` e `(J)V` (o descritor deve ser exibido).

**O que testa no interpretador:**
- `d2f` arredonda para o float mais próximo, e `println(F)` deve mostrar `100.6`, não `100.599998`. É a
  mesma questão da menor representação, agora com até 9 dígitos.
- `d2i`/`d2l` truncam em direção a zero. NaN, ±Inf e saturação não aparecem neste exemplo.
- O resultado de `d2l` é de categoria 2 na pilha, e `println(J)` o consome.

### 3.3 `double_logico.class`

**O que faz:** `a = 1.0; b = 2.0; if (b > a) println(b); if (a < b) println(a); if (a != b) println(0);`

- **this_class:** `double_logico` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 46 → Java 1.2
- **SourceFile:** `double_logico.java`
- **Superclasse:** `java/lang/Object`; **interfaces:** nenhuma
- **access_flags:** `0x0021` (ACC_PUBLIC, ACC_SUPER)
- **Tamanho:** 476 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 32 (índices 1..31; 30 entradas + 1 slot(s) inutilizável(is) após Long/Double)
  - Tipos: Utf8 17, Double 1, Class 4, Fieldref 1, Methodref 3, NameAndType 4
  - **Long/Double (2 slots):** #2 Double `2.0d` (#3 fica vazio)
  - MethodHandle / MethodType / InvokeDynamic: nenhum
- **Campos:** nenhum

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `<init>()V` | `0x0001` PUBLIC | 1 | 1 | 5 | vazia | — | LineNumberTable(1) |
| `main([Ljava/lang/String;)V` | `0x0009` PUBLIC STATIC | 4 | 5 | 46 | vazia | — | LineNumberTable(6) |

- **Atributos presentes no arquivo:** Code, LineNumberTable, SourceFile
- **Opcodes distintos (17; 29 instruções no total):** `aload_0`, `dcmpg`, `dcmpl`, `dconst_1`, `dload_1`, `dload_3`, `dstore_1`, `dstore_3`, `getstatic`, `iconst_0`, `ifeq`, `ifge`, `ifle`, `invokespecial`, `invokevirtual`, `ldc2_w`, `return`

**Saída esperada:**

```
2.0
1.0
0
```

**O que testa no leitor-exibidor:** os desvios `ifle`, `ifge` e `ifeq` têm offset relativo de 16 bits com
sinal, e o exibidor deve mostrar o destino absoluto (19, 32 e 45). `dconst_1` não tem operando.

**O que testa no interpretador:** `dcmpl` e `dcmpg` empilham -1, 0 ou 1. Eles só diferem quando há NaN
(`dcmpl` → -1, `dcmpg` → 1), o que não ocorre aqui. Testa também a escolha certa do ramo depois da
comparação.

### 3.4 `fatorial.class`

**O que faz:** `println(fat(6))`, onde `fat(n) = n == 0 ? 1 : n * fat(n-1)`.

- **this_class:** `fatorial` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 46 → Java 1.2
- **SourceFile:** `fatorial.java`
- **Superclasse:** `java/lang/Object`; **interfaces:** nenhuma
- **access_flags:** `0x0021` (ACC_PUBLIC, ACC_SUPER)
- **Tamanho:** 474 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 31 (índices 1..30; 30 entradas)
  - Tipos: Utf8 18, Class 4, Fieldref 1, Methodref 3, NameAndType 4
  - Long/Double: nenhum
  - MethodHandle / MethodType / InvokeDynamic: nenhum
- **Campos:** nenhum

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `<init>()V` | `0x0001` PUBLIC | 1 | 1 | 5 | vazia | — | LineNumberTable(1) |
| `main([Ljava/lang/String;)V` | `0x0009` PUBLIC STATIC | 2 | 1 | 12 | vazia | — | LineNumberTable(2) |
| `fat(I)I` | `0x0009` PUBLIC STATIC | 3 | 1 | 15 | vazia | — | LineNumberTable(3) |

- **Atributos presentes no arquivo:** Code, LineNumberTable, SourceFile
- **Opcodes distintos (13; 19 instruções no total):** `aload_0`, `bipush`, `getstatic`, `iconst_1`, `ifne`, `iload_0`, `imul`, `invokespecial`, `invokestatic`, `invokevirtual`, `ireturn`, `isub`, `return`

**Saída esperada:** `720`

**O que testa no leitor-exibidor:** um Methodref para método da própria classe (`fatorial.fat:(I)I`) e
`bipush 6`.

**O que testa no interpretador:** criação e destruição de frames em chamadas `invokestatic` recursivas
(7 níveis), passagem do argumento para o local 0 do novo frame e retorno de `int` com `ireturn` para a
pilha do chamador.

### 3.5 `fibonacci.class`

**O que faz:** `float[] v = new float[8]; for (i = 0; i < 8; i++) v[i] = fib(i);` e imprime os 8
valores. `fib(n)`: `n < 1` → 0; `n == 1 || n == 2` → 1; senão `fib(n-2) + fib(n-1)`. O campo
`public static final int TOTAL = 8` foi embutido pelo compilador como `bipush 8`, e ninguém o lê com
`getstatic`.

- **this_class:** `fibonacci` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 46 → Java 1.2
- **SourceFile:** `fibonacci.java`
- **Superclasse:** `java/lang/Object`; **interfaces:** nenhuma
- **access_flags:** `0x0021` (ACC_PUBLIC, ACC_SUPER)
- **Tamanho:** 614 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 35 (índices 1..34; 34 entradas)
  - Tipos: Utf8 21, Integer 1, Class 4, Fieldref 1, Methodref 3, NameAndType 4
  - Long/Double: nenhum
  - Integer/Float: #10 Integer `8`
  - MethodHandle / MethodType / InvokeDynamic: nenhum

| Campo | Descritor | Flags | ConstantValue |
|---|---|---|---|
| `TOTAL` | `I` | `0x0019` PUBLIC STATIC FINAL | #10 Integer 8 |

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `<init>()V` | `0x0001` PUBLIC | 1 | 1 | 5 | vazia | — | LineNumberTable(1) |
| `main([Ljava/lang/String;)V` | `0x0009` PUBLIC STATIC | 3 | 3 | 51 | vazia | — | LineNumberTable(8) |
| `fib(I)I` | `0x0009` PUBLIC STATIC | 3 | 1 | 33 | vazia | — | LineNumberTable(5) |

- **Atributos presentes no arquivo:** Code, ConstantValue, LineNumberTable, SourceFile
- **Opcodes distintos (27; 55 instruções no total):** `aload_0`, `aload_1`, `astore_1`, `bipush`, `faload`, `fastore`, `getstatic`, `goto`, `i2f`, `iadd`, `iconst_0`, `iconst_1`, `iconst_2`, `if_icmpeq`, `if_icmpge`, `if_icmpne`, `iinc`, `iload_0`, `iload_2`, `invokespecial`, `invokestatic`, `invokevirtual`, `ireturn`, `istore_2`, `isub`, `newarray`, `return`

**Saída esperada:**

```
0.0
1.0
1.0
2.0
3.0
5.0
8.0
13.0
```

**O que testa no leitor-exibidor:** o campo com atributo `ConstantValue` → `#10 Integer 8`. Também
`newarray` com atype 6 (deve ser exibido como `float`, não como o número), `iinc 2 1` com seus dois
operandos e `goto` para trás (offset negativo).

**O que testa no interpretador:** o array de float, `i2f`, `fastore`/`faload`, laços com `goto` para
trás e a impressão de float inteiro como `1.0`. Mostra também que constantes `static final` não exigem
inicializar o campo para o programa funcionar.

### 3.6 `FibonacciRec.class`

**O que faz:** `n = 20; print("Serie De Fibonacci: "); for (i = 1; i < n; i++) { print(fib(i)); print(" "); }`,
com `fib(n) = n <= 2 ? 1 : fib(n-1) + fib(n-2)`.

- **this_class:** `FibonacciRec` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 46 → Java 1.2
- **SourceFile:** `FibonacciRec.java`
- **Superclasse:** `java/lang/Object`; **interfaces:** nenhuma
- **access_flags:** `0x0020` (ACC_SUPER)
- **Tamanho:** 604 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 38 (índices 1..37; 37 entradas)
  - Tipos: Utf8 21, Class 4, String 2, Fieldref 1, Methodref 4, NameAndType 5
  - Long/Double: nenhum
  - String (2): #3 `"Serie De Fibonacci: "`, #7 `" "`
  - MethodHandle / MethodType / InvokeDynamic: nenhum
- **Campos:** nenhum

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `<init>()V` | `0x0000` (acesso de pacote) | 1 | 1 | 5 | vazia | — | LineNumberTable(1) |
| `main([Ljava/lang/String;)V` | `0x0009` PUBLIC STATIC | 2 | 3 | 43 | vazia | — | LineNumberTable(7) |
| `fib(I)I` | `0x0009` PUBLIC STATIC | 3 | 1 | 21 | vazia | — | LineNumberTable(3) |

- **Atributos presentes no arquivo:** Code, LineNumberTable, SourceFile
- **Opcodes distintos (22; 38 instruções no total):** `aload_0`, `bipush`, `getstatic`, `goto`, `iadd`, `iconst_1`, `iconst_2`, `if_icmpge`, `if_icmpgt`, `iinc`, `iload_0`, `iload_1`, `iload_2`, `invokespecial`, `invokestatic`, `invokevirtual`, `ireturn`, `istore_1`, `istore_2`, `isub`, `ldc`, `return`

**Saída esperada** (82 bytes, **sem quebra de linha no final** e com espaço depois do último número):

```
Serie De Fibonacci: 1 1 2 3 5 8 13 21 34 55 89 144 233 377 610 987 1597 2584 4181 
```

**O que testa no leitor-exibidor:** `ldc` de `String`, que deve mostrar o texto (`"Serie De Fibonacci: "`
e `" "`). A classe não é pública (`0x0020`) e o `<init>` tem flags `0x0000`.

**O que testa no interpretador:** `PrintStream.print` sem quebra de linha, em duas sobrecargas
(`(Ljava/lang/String;)V` e `(I)V`). Testa também recursão dupla: são 21.871 chamadas de `fib` no
total, o que exercita a pilha de frames e o desempenho.

### 3.7 `tableswitch.class`

**O que faz:** `chooseNear(i)` com `switch (i) { case 0: return 0; case 1: return 1; case 2: return 2; default: return -1; }`.
O `main` chama com -1, 0, 1, 2 e 3. O construtor imprimiria `Ops!`, mas nunca é chamado.

- **this_class:** `tableswitch` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 46 → Java 1.2
- **SourceFile:** `tableswitch.java`
- **Superclasse:** `java/lang/Object`; **interfaces:** nenhuma
- **access_flags:** `0x0021` (ACC_PUBLIC, ACC_SUPER)
- **Tamanho:** 631 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 36 (índices 1..35; 35 entradas)
  - Tipos: Utf8 20, Class 4, String 1, Fieldref 1, Methodref 4, NameAndType 5
  - Long/Double: nenhum
  - String (1): #3 `"Ops!"`
  - MethodHandle / MethodType / InvokeDynamic: nenhum
- **Campos:** nenhum

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `chooseNear(I)I` | `0x0009` PUBLIC STATIC | 1 | 1 | 36 | vazia | — | LineNumberTable(5) |
| `<init>()V` | `0x0001` PUBLIC | 2 | 1 | 13 | vazia | — | LineNumberTable(3) |
| `main([Ljava/lang/String;)V` | `0x0009` PUBLIC STATIC | 2 | 1 | 51 | vazia | — | LineNumberTable(6) |

- **Atributos presentes no arquivo:** Code, LineNumberTable, SourceFile
- **Opcodes distintos (15; 37 instruções no total):** `aload_0`, `getstatic`, `iconst_0`, `iconst_1`, `iconst_2`, `iconst_3`, `iconst_m1`, `iload_0`, `invokespecial`, `invokestatic`, `invokevirtual`, `ireturn`, `ldc`, `return`, `tableswitch`
- **Switch:** `chooseNear` pc 1: `tableswitch` com 2 byte(s) de padding (00 00), 27 bytes no total; low=0 high=2 default=34 alvos=[28, 30, 32]

**Saída esperada:**

```
-1
0
1
2
-1
```

**O que testa no leitor-exibidor**
- **Padding do `tableswitch`:** o opcode está no pc 1, então há 2 bytes de padding (pcs 2–3) para que
  `default` comece num endereço múltiplo de 4 **contado a partir do início do código do método** (não do
  arquivo). Depois vêm `default`, `low`, `high` e `high-low+1` offsets de 4 bytes, num total de 27 bytes.
  O pc seguinte é 28. Errar o padding desalinha todo o resto do método.
- Os offsets do switch são relativos ao pc do próprio `tableswitch` (1), não ao pc atual.

**O que testa no interpretador:** o cálculo `índice = valor - low`, o uso de `default` quando o valor
está fora de `[low, high]` (com -1 e 3) e a leitura de inteiros de 4 bytes com sinal.

### 3.8 `lookupswitch.class`

**O que faz:** `chooseFar(i)` com `switch (i) { case -100: return -1; case 0: return 0; case 100: return 1; default: return 200; }`.
O `main` chama com -1, -100, 0, 100 e 10000.

- **this_class:** `lookupswitch` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 46 → Java 1.2
- **SourceFile:** `lookupswitch.java`
- **Superclasse:** `java/lang/Object`; **interfaces:** nenhuma
- **access_flags:** `0x0021` (ACC_PUBLIC, ACC_SUPER)
- **Tamanho:** 646 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 36 (índices 1..35; 35 entradas)
  - Tipos: Utf8 20, Class 4, String 1, Fieldref 1, Methodref 4, NameAndType 5
  - Long/Double: nenhum
  - String (1): #3 `"Ops!"`
  - MethodHandle / MethodType / InvokeDynamic: nenhum
- **Campos:** nenhum

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `chooseFar(I)I` | `0x0009` PUBLIC STATIC | 1 | 1 | 46 | vazia | — | LineNumberTable(5) |
| `<init>()V` | `0x0001` PUBLIC | 2 | 1 | 13 | vazia | — | LineNumberTable(3) |
| `main([Ljava/lang/String;)V` | `0x0009` PUBLIC STATIC | 2 | 1 | 55 | vazia | — | LineNumberTable(6) |

- **Atributos presentes no arquivo:** Code, LineNumberTable, SourceFile
- **Opcodes distintos (15; 37 instruções no total):** `aload_0`, `bipush`, `getstatic`, `iconst_0`, `iconst_1`, `iconst_m1`, `iload_0`, `invokespecial`, `invokestatic`, `invokevirtual`, `ireturn`, `ldc`, `lookupswitch`, `return`, `sipush`
- **Switch:** `chooseFar` pc 1: `lookupswitch` com 2 byte(s) de padding (00 00), 35 bytes no total; npairs=3 default=42 pares=[(-100, 36), (0, 38), (100, 40)]

**Saída esperada:**

```
200
-1
0
1
200
```

**O que testa no leitor-exibidor:** o padding do `lookupswitch` (2 bytes, como no `tableswitch`), seguido
de `default`, `npairs` e pares `(chave, offset)` de 4 bytes cada, num total de 35 bytes. A chave -100 é
`0xFFFFFF9C` e precisa ser lida **com sinal**. Testa também `sipush 200`/`sipush 10000` e `bipush -100`
(byte com sinal).

**O que testa no interpretador:** a busca pela chave (os pares vêm ordenados, então dá para usar busca
binária) e o `default` para -1 e 10000. `bipush` deve estender o sinal.

### 3.9 `method_test.class`

**O que faz:** 4 sobrecargas estáticas de `Soma`: `Soma(2,3)` → 5; `Soma("ab","cd")` → `"abcd"`, via
`new StringBuffer().append(a).append(b).toString()`; `Soma(35.35, 30.35)` → 65.7; e
`Soma(300000000L, 700000000L)`, que **subtrai** (`lsub`) e dá -400000000.

- **this_class:** `method_test` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 46 → Java 1.2
- **SourceFile:** `method_test.java`
- **Superclasse:** `java/lang/Object`; **interfaces:** nenhuma
- **access_flags:** `0x0021` (ACC_PUBLIC, ACC_SUPER)
- **Tamanho:** 1027 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 72 (índices 1..71; 67 entradas + 4 slot(s) inutilizável(is) após Long/Double)
  - Tipos: Utf8 31, Long 2, Double 2, Class 5, String 2, Fieldref 1, Methodref 12, NameAndType 12
  - **Long/Double (2 slots):** #9 Double `35.35d` (#10 fica vazio), #11 Double `30.35d` (#12 fica vazio), #15 Long `300000000L` (#16 fica vazio), #17 Long `700000000L` (#18 fica vazio)
  - String (2): #5 `"ab"`, #6 `"cd"`
  - MethodHandle / MethodType / InvokeDynamic: nenhum
- **Campos:** nenhum

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `<init>()V` | `0x0001` PUBLIC | 1 | 1 | 5 | vazia | — | LineNumberTable(1) |
| `main([Ljava/lang/String;)V` | `0x0009` PUBLIC STATIC | 5 | 1 | 55 | vazia | — | LineNumberTable(5) |
| `Soma(II)I` | `0x0009` PUBLIC STATIC | 2 | 2 | 4 | vazia | — | LineNumberTable(1) |
| `Soma(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;` | `0x0009` PUBLIC STATIC | 2 | 2 | 19 | vazia | — | LineNumberTable(1) |
| `Soma(DD)D` | `0x0009` PUBLIC STATIC | 4 | 4 | 4 | vazia | — | LineNumberTable(1) |
| `Soma(JJ)J` | `0x0009` PUBLIC STATIC | 4 | 4 | 4 | vazia | — | LineNumberTable(1) |

- **Atributos presentes no arquivo:** Code, LineNumberTable, SourceFile
- **Opcodes distintos (26; 45 instruções no total):** `aload_0`, `aload_1`, `areturn`, `dadd`, `dload_0`, `dload_2`, `dreturn`, `dup`, `getstatic`, `iadd`, `iconst_2`, `iconst_3`, `iload_0`, `iload_1`, `invokespecial`, `invokestatic`, `invokevirtual`, `ireturn`, `ldc`, `ldc2_w`, `lload_0`, `lload_2`, `lreturn`, `lsub`, `new`, `return`

**Saída esperada:**

```
5
abcd
65.7
-400000000
```

**O que testa no leitor-exibidor**
- 4 constantes de 2 slots (#9 e #11 Double, #15 e #17 Long). Os índices #10, #12, #16 e #18 ficam
  vazios.
- 4 Methodrefs com o **mesmo nome** e descritores diferentes. O exibidor deve mostrar o descritor
  completo, senão as chamadas parecem iguais.
- `ldc2_w` resolvido para um valor `long`, montado com `(high << 32) | low` sem extensão de sinal errada.

**O que testa no interpretador**
- Resolução de método por **nome + descritor**, não só pelo nome.
- Parâmetros de categoria 2: em `Soma(DD)D` o segundo argumento está no slot 2 (`dload_2`) e
  max_locals = 4. O mesmo vale para `Soma(JJ)J`.
- Simulação de `java/lang/StringBuffer` (`<init>`, `append(String)`, `toString`) e de `areturn` com
  referência.
- `println(J)` com um valor negativo.

### 3.10 `multi.class`

**O que faz:** `String[][] m = new String[10][10]; m[0][0] = "teste"; m[0][1] = "teste2"; m[9][5] = "teste4";`
e imprime as três posições.

- **this_class:** `multi` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 46 → Java 1.2
- **SourceFile:** `multi.java`
- **Superclasse:** `java/lang/Object`; **interfaces:** nenhuma
- **access_flags:** `0x0020` (ACC_SUPER)
- **Tamanho:** 540 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 35 (índices 1..34; 34 entradas)
  - Tipos: Utf8 20, Class 5, String 3, Fieldref 1, Methodref 2, NameAndType 3
  - Long/Double: nenhum
  - String (3): #3 `"teste"`, #4 `"teste2"`, #5 `"teste4"`
  - MethodHandle / MethodType / InvokeDynamic: nenhum
- **Campos:** nenhum

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `<init>()V` | `0x0000` (acesso de pacote) | 1 | 1 | 5 | vazia | — | LineNumberTable(1) |
| `main([Ljava/lang/String;)V` | `0x0009` PUBLIC STATIC | 3 | 2 | 66 | vazia | — | LineNumberTable(8) |

- **Atributos presentes no arquivo:** Code, LineNumberTable, SourceFile
- **Opcodes distintos (15; 47 instruções no total):** `aaload`, `aastore`, `aload_0`, `aload_1`, `astore_1`, `bipush`, `getstatic`, `iconst_0`, `iconst_1`, `iconst_5`, `invokespecial`, `invokevirtual`, `ldc`, `multianewarray`, `return`

**Saída esperada:**

```
teste
teste2
teste4
```

**O que testa no leitor-exibidor:** `multianewarray #2 [[Ljava/lang/String; dims=2`. O exibidor deve
mostrar o índice de 2 bytes, a classe resolvida e o byte de dimensões. A classe é um descritor de array
(`[[Ljava/lang/String;`), não um nome comum.

**O que testa no interpretador:** criar um array de arrays (10 sub-arrays de 10 posições, todas `null`),
usar `aaload` que devolve um sub-array e depois `aastore` nele.

### 3.11 `vetor2.class` (Java 6)

**O que faz:** cria `int[10]`, `double[]{2,3,-5}`, `long[]{-5,3,6426246,-433242}`,
`float[]{2,3,-5}`, `byte[3]{-2,4}` (o terceiro elemento fica 0), `char[]{'a','0',')'}` e
`short[]{15,1000,-2}`. Faz `array[i] = i`, depois `array[0] += 100000`, e imprime cada array seguido de
`println()`.

- **this_class:** `vetor2` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 50 → Java 6
- **SourceFile:** `vetor2.java`
- **Superclasse:** `java/lang/Object`; **interfaces:** nenhuma
- **access_flags:** `0x0020` (ACC_SUPER)
- **Tamanho:** 1518 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 88 (índices 1..87; 80 entradas + 7 slot(s) inutilizável(is) após Long/Double)
  - Tipos: Utf8 42, Integer 1, Float 2, Long 4, Double 3, Class 12, Fieldref 1, Methodref 7, NameAndType 8
  - **Long/Double (2 slots):** #16 Double `2.0d` (#17 fica vazio), #18 Double `3.0d` (#19 fica vazio), #20 Double `-5.0d` (#21 fica vazio), #22 Long `-5L` (#23 fica vazio), #24 Long `3L` (#25 fica vazio), #26 Long `6426246L` (#27 fica vazio), #28 Long `-433242L` (#29 fica vazio)
  - Integer/Float: #30 Float `3.0f`, #31 Float `-5.0f`, #32 Integer `100000`
  - MethodHandle / MethodType / InvokeDynamic: nenhum
- **Campos:** nenhum

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `<init>()V` | `0x0000` (acesso de pacote) | 1 | 1 | 5 | vazia | — | LineNumberTable(1), LocalVariableTable(1) |
| `main([Ljava/lang/String;)V` | `0x0009` PUBLIC STATIC | 5 | 9 | 382 | vazia | — | LineNumberTable(40), LocalVariableTable(16), StackMapTable(16: full_frame/same) |

- **Atributos presentes no arquivo:** Code, LineNumberTable, LocalVariableTable, SourceFile, StackMapTable
- **Opcodes distintos (46; 213 instruções no total):** `aload`, `aload_0`, `aload_1`, `aload_2`, `aload_3`, `astore`, `astore_1`, `astore_2`, `astore_3`, `baload`, `bastore`, `bipush`, `caload`, `castore`, `daload`, `dastore`, `dup`, `dup2`, `faload`, `fastore`, `fconst_2`, `getstatic`, `goto`, `iadd`, `iaload`, `iastore`, `iconst_0`, `iconst_1`, `iconst_2`, `iconst_3`, `iconst_4`, `if_icmplt`, `iinc`, `iload`, `invokespecial`, `invokevirtual`, `istore`, `laload`, `lastore`, `ldc`, `ldc2_w`, `newarray`, `return`, `saload`, `sastore`, `sipush`

**Saída esperada** (36 linhas, com uma linha vazia depois de cada grupo):

```
100000
1
2
3
4
5
6
7
8
9

2.0
3.0
-5.0

-5
3
6426246
-433242

2.0
3.0
-5.0

-2
4
0

a
0
)

15
1000
-2

```

**O que testa no leitor-exibidor**
- `newarray` com os atypes 10 (int), 7 (double), 11 (long), 6 (float), 8 (byte), 5 (char) e 9 (short).
  Só falta o 4 (boolean).
- 7 constantes de 2 slots consecutivas (#16 a #29), algumas negativas (`-5.0d`, `-5L`, `-433242L`), além
  de `Float` e `Integer`.
- **`LocalVariableTable`** (o único exemplo que tem): 16 entradas em `main`. A variável `i` (slot 8)
  aparece 8 vezes, com faixas de pc diferentes.
- **`StackMapTable`** com 16 frames (`full_frame` e `same`). Precisa ser decodificado, ou pelo menos
  pulado pelo `attribute_length`.
- `iload`/`aload`/`istore`/`astore` com índice explícito (4 a 8) sem `wide`, e `sipush 1000`.
- Entradas `Class` para descritores de array (`[I`, `[D`, `[J` …), que existem só por causa do
  StackMapTable.

**O que testa no interpretador**
- Os 7 tipos de array primitivo. `baload` e `saload` **estendem o sinal** (-2), `caload` **estende com
  zero**, e `laload`/`daload` empilham valores de categoria 2.
- `dup2` sobre dois valores de categoria 1 (array e índice), no padrão `array[0] += 100000`.
- `println(C)` imprime o caractere e não o código. `println()` sem argumentos imprime só `\n`.
- Os elementos não inicializados de um array valem 0.

### 3.12 `vetor_8.class` (Java 8)

**O que faz:** igual a `vetor2`, mas o primeiro array é inicializado explicitamente com 10 zeros, o
segundo e o quarto são `float[]`, o terceiro é `int[]{-5,3,6426246,-433242}`, e depois de cada array
imprime também o `length`.

- **this_class:** `vetor_8` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 52 → Java 8
- **SourceFile:** `vetor_8.java`
- **Superclasse:** `java/lang/Object`; **interfaces:** nenhuma
- **access_flags:** `0x0020` (ACC_SUPER)
- **Tamanho:** 1279 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 53 (índices 1..52; 52 entradas)
  - Tipos: Utf8 25, Integer 3, Float 2, Class 10, Fieldref 1, Methodref 5, NameAndType 6
  - Long/Double: nenhum
  - Integer/Float: #2 Float `3.0f`, #3 Float `-5.0f`, #4 Integer `6426246`, #5 Integer `-433242`, #6 Integer `100000`
  - MethodHandle / MethodType / InvokeDynamic: nenhum
- **Campos:** nenhum

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `<init>()V` | `0x0000` (acesso de pacote) | 1 | 1 | 5 | vazia | — | LineNumberTable(1) |
| `main([Ljava/lang/String;)V` | `0x0009` PUBLIC STATIC | 4 | 9 | 481 | vazia | — | LineNumberTable(47), StackMapTable(16: append/chop/full_frame) |

- **Atributos presentes no arquivo:** Code, LineNumberTable, SourceFile, StackMapTable
- **Opcodes distintos (43; 285 instruções no total):** `aload`, `aload_0`, `aload_1`, `aload_2`, `aload_3`, `arraylength`, `astore`, `astore_1`, `astore_2`, `astore_3`, `baload`, `bastore`, `bipush`, `caload`, `castore`, `dup`, `dup2`, `faload`, `fastore`, `fconst_2`, `getstatic`, `goto`, `iadd`, `iaload`, `iastore`, `iconst_0`, `iconst_1`, `iconst_2`, `iconst_3`, `iconst_4`, `iconst_5`, `if_icmpge`, `iinc`, `iload`, `invokespecial`, `invokevirtual`, `istore`, `ldc`, `newarray`, `return`, `saload`, `sastore`, `sipush`

**Saída esperada** (43 linhas, com uma linha vazia depois de cada grupo):

```
100000
1
2
3
4
5
6
7
8
9
10

2.0
3.0
-5.0
3

-5
3
6426246
-433242
4

2.0
3.0
-5.0
3

-2
4
0
3

a
0
)
3

15
1000
-2
3

```

**O que testa no leitor-exibidor:** `StackMapTable` com frames `full_frame`, `chop` e `append`,
diferentes dos de `vetor2`. Também constantes `Integer` grandes (`6426246`, `-433242`) carregadas com
`ldc`. É um `.class` de major 52 sem `LocalVariableTable`.

**O que testa no interpretador:** `arraylength` em arrays de 5 tipos primitivos. O resto é igual a
`vetor2`, mas os laços foram gerados em outro estilo: `vetor_8` testa a condição no início (`if_icmpge`
para frente), e `vetor2` salta para o teste no fim (`goto` seguido de `if_icmplt` para trás).

### 3.13 `Somar.class` (interface)

**O que faz:** `interface Somar { double pi = 3.1415; int somar(int a, int b); }`. A interface não é
`public` e o arquivo-fonte se chamava `somar.java`, com minúscula.

- **this_class:** `Somar` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 52 → Java 8
- **SourceFile:** `somar.java` (difere do nome da classe!)
- **Superclasse:** `java/lang/Object`; **interfaces:** nenhuma
- **access_flags:** `0x0600` (ACC_INTERFACE, ACC_ABSTRACT)
- **Tamanho:** 165 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 14 (índices 1..13; 12 entradas + 1 slot(s) inutilizável(is) após Long/Double)
  - Tipos: Utf8 9, Double 1, Class 2
  - **Long/Double (2 slots):** #6 Double `3.1415d` (#7 fica vazio)
  - MethodHandle / MethodType / InvokeDynamic: nenhum

| Campo | Descritor | Flags | ConstantValue |
|---|---|---|---|
| `pi` | `D` | `0x0019` PUBLIC STATIC FINAL | #6 Double 3.1415 |

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `somar(II)I` | `0x0401` PUBLIC ABSTRACT | — | — | — | — (sem Code: abstrato) | — | — |

- **Atributos presentes no arquivo:** ConstantValue, SourceFile
- **Opcodes:** nenhum (não há atributo Code)

**Saída esperada:** não há (não tem `main`). A JVM real responde "Main method not found in class Somar"
(ver `tests/reference/run/Somar.txt`).

**O que testa no leitor-exibidor**
- **Método sem atributo `Code`** (`ACC_ABSTRACT`). O leitor não pode supor que todo método tem código.
- Flags de classe `0x0600` (`ACC_INTERFACE | ACC_ABSTRACT`, sem `ACC_PUBLIC` e sem `ACC_SUPER`).
- Campo `public static final double` com `ConstantValue` Double. O pool tem só 14 entradas, com o
  buraco em #7.
- `SourceFile` (`somar.java`) diferente do `this_class` (`Somar`). Isso não é erro e deve ser exibido
  como está.

**O que testa no interpretador:** carregar uma interface (que não pode ser instanciada) e resolver
`InterfaceMethodref` até ela. `pi` nunca é lido por `getstatic`, porque `interface_test` usa a
constante já embutida.

### 3.14 `soma_certo.class`

**O que faz:** `class soma_certo implements Somar { public int somar(int a, int b) { return a + b; } }`

- **this_class:** `soma_certo` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 52 → Java 8
- **SourceFile:** `soma_certo.java`
- **Superclasse:** `java/lang/Object`; **interfaces:** `Somar`
- **access_flags:** `0x0020` (ACC_SUPER)
- **Tamanho:** 265 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 17 (índices 1..16; 16 entradas)
  - Tipos: Utf8 11, Class 3, Methodref 1, NameAndType 1
  - Long/Double: nenhum
  - MethodHandle / MethodType / InvokeDynamic: nenhum
- **Campos:** nenhum

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `<init>()V` | `0x0000` (acesso de pacote) | 1 | 1 | 5 | vazia | — | LineNumberTable(1) |
| `somar(II)I` | `0x0001` PUBLIC | 2 | 3 | 4 | vazia | — | LineNumberTable(1) |

- **Atributos presentes no arquivo:** Code, LineNumberTable, SourceFile
- **Opcodes distintos (7; 7 instruções no total):** `aload_0`, `iadd`, `iload_1`, `iload_2`, `invokespecial`, `ireturn`, `return`

**Saída esperada:** não há `main`. Via `interface_test`, `somar(2,2)` → `4`.

**O que testa:** no leitor, a lista `interfaces` com um elemento (`Somar`) e um construtor
package-private (`0x0000`). No interpretador, uma classe que implementa interface.

### 3.15 `soma_errado.class`

**O que faz:** `class soma_errado implements Somar { public int somar(int a, int b) { return a - b; } }`.
Os detalhes da diferença estão no §4.2.

- **this_class:** `soma_errado` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 52 → Java 8
- **SourceFile:** `soma_errado.java`
- **Superclasse:** `java/lang/Object`; **interfaces:** `Somar`
- **access_flags:** `0x0020` (ACC_SUPER)
- **Tamanho:** 267 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 17 (índices 1..16; 16 entradas)
  - Tipos: Utf8 11, Class 3, Methodref 1, NameAndType 1
  - Long/Double: nenhum
  - MethodHandle / MethodType / InvokeDynamic: nenhum
- **Campos:** nenhum

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `<init>()V` | `0x0000` (acesso de pacote) | 1 | 1 | 5 | vazia | — | LineNumberTable(1) |
| `somar(II)I` | `0x0001` PUBLIC | 2 | 3 | 4 | vazia | — | LineNumberTable(1) |

- **Atributos presentes no arquivo:** Code, LineNumberTable, SourceFile
- **Opcodes distintos (7; 7 instruções no total):** `aload_0`, `iload_1`, `iload_2`, `invokespecial`, `ireturn`, `isub`, `return`

**Saída esperada:** não há `main`. Via `interface_test`, `somar(2,2)` → `0`.

### 3.16 `interface_test.class`

**O que faz:**

```java
Somar c = new soma_certo(), e = new soma_errado();
Somar s = c; System.out.println(s.somar(2, 2));   // 4
s = e;       System.out.println(s.somar(2, 2));   // 0
System.out.println(Somar.pi);                    // 3.1415 (constante embutida: ldc2_w)
```

- **this_class:** `interface_test` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 52 → Java 8
- **SourceFile:** `interface_test.java`
- **Superclasse:** `java/lang/Object`; **interfaces:** nenhuma
- **access_flags:** `0x0020` (ACC_SUPER)
- **Tamanho:** 578 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 44 (índices 1..43; 42 entradas + 1 slot(s) inutilizável(is) após Long/Double)
  - Tipos: Utf8 22, Double 1, Class 7, Fieldref 1, Methodref 5, InterfaceMethodref 1, NameAndType 5
  - **Long/Double (2 slots):** #10 Double `3.1415d` (#11 fica vazio)
  - MethodHandle / MethodType / InvokeDynamic: nenhum
- **Campos:** nenhum

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `<init>()V` | `0x0000` (acesso de pacote) | 1 | 1 | 5 | vazia | — | LineNumberTable(1) |
| `main([Ljava/lang/String;)V` | `0x0009` PUBLIC STATIC | 4 | 4 | 58 | vazia | — | LineNumberTable(8) |

- **Atributos presentes no arquivo:** Code, LineNumberTable, SourceFile
- **Opcodes distintos (16; 31 instruções no total):** `aload_0`, `aload_1`, `aload_2`, `aload_3`, `astore_1`, `astore_2`, `astore_3`, `dup`, `getstatic`, `iconst_2`, `invokeinterface`, `invokespecial`, `invokevirtual`, `ldc2_w`, `new`, `return`

**Saída esperada:**

```
4
0
3.1415
```

**O que testa no leitor-exibidor:** a constante `InterfaceMethodref` (tag 11), diferente de `Methodref`
(tag 10). Também `invokeinterface #7, 3`: são 4 bytes de operando (índice de 2 bytes, `count` e um byte
0), e o exibidor deve mostrar o `count`.

**O que testa no interpretador**
- **Despacho dinâmico pela classe do objeto receptor.** As duas chamadas (pc 24 e pc 40) usam **a mesma
  entrada do pool (#7)**, mas devem executar métodos diferentes. Se a resolução for guardada em cache
  por entrada do pool, sem levar em conta a classe do receptor, o programa imprime `4` duas vezes.
- `count` = 3 é 1 slot do receptor mais 2 slots de argumentos `int`, e o receptor fica logo abaixo dos
  argumentos na pilha. Use o descritor para saber quantos valores desempilhar; `count` serve só de
  conferência. Testa também carregar sob demanda as três classes auxiliares a partir do mesmo diretório.

### 3.17 `Carta.class`

**O que faz:** `public class Carta { public int naipe; public String nome; public int valor; ... }`. O
construtor `Carta(int naipe, String nome, int valor)` e `printOut()`, que converte o naipe em
`Paus`/`Ouros`/`Copas`/`Espadas` e imprime 3 blocos de texto. **`printOut()` não é chamado por nenhum
exemplo.**

- **this_class:** `Carta` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 46 → Java 1.2
- **SourceFile:** `Carta.java`
- **Superclasse:** `java/lang/Object`; **interfaces:** nenhuma
- **access_flags:** `0x0021` (ACC_PUBLIC, ACC_SUPER)
- **Tamanho:** 904 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 60 (índices 1..59; 59 entradas)
  - Tipos: Utf8 31, Class 5, String 8, Fieldref 4, Methodref 4, NameAndType 7
  - Long/Double: nenhum
  - String (8): #7 `"Paus"`, #8 `"Ouros"`, #9 `"Copas"`, #10 `"Espadas"`, #12 `"O Naipe da carta e: "`, #14 `"\n"`, #15 `"O valor da carta e: "`, #17 `"O nome da carta e: "`
  - MethodHandle / MethodType / InvokeDynamic: nenhum

| Campo | Descritor | Flags | ConstantValue |
|---|---|---|---|
| `naipe` | `I` | `0x0001` PUBLIC | — |
| `nome` | `Ljava/lang/String;` | `0x0001` PUBLIC | — |
| `valor` | `I` | `0x0001` PUBLIC | — |

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `<init>(ILjava/lang/String;I)V` | `0x0001` PUBLIC | 2 | 4 | 20 | vazia | — | LineNumberTable(5) |
| `printOut()V` | `0x0001` PUBLIC | 2 | 2 | 136 | vazia | — | LineNumberTable(19) |

- **Atributos presentes no arquivo:** Code, LineNumberTable, SourceFile
- **Opcodes distintos (21; 72 instruções no total):** `aload_0`, `aload_1`, `aload_2`, `astore_1`, `dup`, `getfield`, `getstatic`, `goto`, `iconst_1`, `iconst_2`, `iconst_3`, `if_icmpne`, `ifne`, `iload_1`, `iload_3`, `invokespecial`, `invokevirtual`, `ldc`, `new`, `putfield`, `return`

**Saída esperada:** não há `main`. É exercitada por `Belote`.

**O que testa no leitor-exibidor:** Fieldrefs da própria classe (`Carta.naipe:I`, `Carta.nome:Ljava/lang/String;`)
e a String `"\n"`, que deve ser exibida escapada ou de forma legível. O método `printOut` tem 136 bytes
de código.

**O que testa no interpretador:** campos de instância (`putfield` no construtor, `getfield` em
`Belote`/`Jogador`). `printOut` usaria `new java/lang/String` + `String.<init>()V`, mas é código morto
nos exemplos atuais. Para testá-lo seria preciso um programa novo.

### 3.18 `Jogador.class`

**O que faz:** `nome`, `pontuacao`, `cardCounter` e `Carta[] cartas = new Carta[13]`, preenchido no
construtor com cartas fictícias `new Carta(1, "", 1)`.
- `addCarta(c)`: `cartas[cardCounter++] = c`.
- `primeiroJogador()`: devolve a primeira carta não nula, troca a posição por `null` e decrementa o
  contador. Devolve `null` se não houver carta.
- `play(naipe)`: devolve a primeira carta do naipe pedido, ou recorre a `primeiroJogador()`.
- `ganheiRodada(Carta[] c)`: soma `c[i].valor` dos 4 elementos em `pontuacao`.

- **this_class:** `Jogador` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 46 → Java 1.2
- **SourceFile:** `Jogador.java`
- **Superclasse:** `java/lang/Object`; **interfaces:** nenhuma
- **access_flags:** `0x0021` (ACC_PUBLIC, ACC_SUPER)
- **Tamanho:** 1089 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 52 (índices 1..51; 51 entradas)
  - Tipos: Utf8 29, Class 3, String 1, Fieldref 6, Methodref 3, NameAndType 9
  - Long/Double: nenhum
  - String (1): #6 `""`
  - MethodHandle / MethodType / InvokeDynamic: nenhum

| Campo | Descritor | Flags | ConstantValue |
|---|---|---|---|
| `nome` | `Ljava/lang/String;` | `0x0001` PUBLIC | — |
| `pontuacao` | `I` | `0x0001` PUBLIC | — |
| `cardCounter` | `I` | `0x0001` PUBLIC | — |
| `cartas` | `[LCarta;` | `0x0001` PUBLIC | — |

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `<init>(Ljava/lang/String;)V` | `0x0001` PUBLIC | 7 | 3 | 60 | vazia | — | LineNumberTable(9) |
| `addCarta(LCarta;)V` | `0x0001` PUBLIC | 3 | 2 | 21 | vazia | — | LineNumberTable(3) |
| `primeiroJogador()LCarta;` | `0x0001` PUBLIC | 5 | 3 | 63 | vazia | — | LineNumberTable(9) |
| `play(I)LCarta;` | `0x0001` PUBLIC | 5 | 4 | 85 | vazia | — | LineNumberTable(10) |
| `ganheiRodada([LCarta;)V` | `0x0001` PUBLIC | 4 | 3 | 29 | vazia | — | LineNumberTable(4) |

- **Atributos presentes no arquivo:** Code, LineNumberTable, SourceFile
- **Opcodes distintos (36; 152 instruções no total):** `aaload`, `aastore`, `aconst_null`, `aload_0`, `aload_1`, `aload_2`, `anewarray`, `areturn`, `arraylength`, `astore_1`, `astore_2`, `bipush`, `dup`, `getfield`, `goto`, `iadd`, `iconst_0`, `iconst_1`, `iconst_4`, `if_icmpge`, `if_icmpne`, `ifnonnull`, `ifnull`, `iinc`, `iload_1`, `iload_2`, `iload_3`, `invokespecial`, `invokevirtual`, `istore_2`, `istore_3`, `isub`, `ldc`, `new`, `putfield`, `return`

**Saída esperada:** não há `main`. É exercitada por `Belote`.

**O que testa no leitor-exibidor**
- A **String vazia**: a `String` #6 aponta para um `Utf8` de comprimento 0, e o leitor não pode falhar
  com isso.
- Os descritores `[LCarta;` (campo), `()LCarta;` e `([LCarta;)V` (métodos).

**O que testa no interpretador**
- `ifnull`/`ifnonnull`, guardar `aconst_null` num array e `arraylength`.
- O padrão `this.x++`/`this.x--` (`aload_0`, `dup`, `getfield`, `iconst_1`, `iadd`/`isub`, `putfield`).
- `invokevirtual` de um método da própria classe (`primeiroJogador`) e `areturn` de `null`.

### 3.19 `Belote.class`

**O que faz:**
- O construtor monta os nomes dos jogadores (`Adam`, `Bob`, `Charlie`, `Daniel`) e das cartas (`As` …
  `Rei`), cria `jogadores = new Jogador[4]` e `baralho = new Carta[52]` (campos `private static`) e
  imprime os nomes.
- Em seguida imprime 52 nomes de carta. Por um bug do programa original ele imprime `baralho[i]` em vez
  de `baralho[i*13+j]`, por isso aparece `As`×13, `Dois`×13, `Tres`×13 e `Quatro`×13.
- `shuffle` troca cada posição com a 51 (determinístico, sem aleatoriedade), e as cartas são
  distribuídas, 13 para cada jogador.
- `printStatus` imprime a mão de cada jogador.
- `main` joga as rodadas até `primeiroJogador()` devolver `null` e imprime a pontuação. Adam vence as
  13 rodadas e fica com 364 = 4 × (1+…+13).

- **this_class:** `Belote` — bate com o nome do arquivo? sim; sem pacote
- **Versão:** minor 0, major 46 → Java 1.2
- **SourceFile:** `Belote.java`
- **Superclasse:** `java/lang/Object`; **interfaces:** nenhuma
- **access_flags:** `0x0021` (ACC_PUBLIC, ACC_SUPER)
- **Tamanho:** 2764 bytes; bytes sobrando após o último atributo: 0
- **constant_pool_count:** 158 (índices 1..157; 157 entradas)
  - Tipos: Utf8 76, Class 7, String 32, Fieldref 9, Methodref 13, NameAndType 20
  - Long/Double: nenhum
  - String (32): #1 `"Paus"`, #2 `"Ouros"`, #3 `"Copas"`, #4 `"Espadas"`, #6 `"\nCartas de "`, #10 `"\n"`, #13 `" de "`, #18 `"Adam"`, #19 `"Bob"`, #20 `"Charlie"`, #21 `"Daniel"`, #22 `"As"` … (+20; lista completa em `tests/reference/javap/Belote.txt`)
  - MethodHandle / MethodType / InvokeDynamic: nenhum

| Campo | Descritor | Flags | ConstantValue |
|---|---|---|---|
| `jogadores` | `[LJogador;` | `0x000A` PRIVATE STATIC | — |
| `baralho` | `[LCarta;` | `0x000A` PRIVATE STATIC | — |

| Método | Flags | max_stack | max_locals | code_length | Exception table | Exceptions | Atributos do Code |
|---|---|---|---|---|---|---|---|
| `retornaNome(I)Ljava/lang/String;` | `0x0009` PUBLIC STATIC | 2 | 1 | 33 | vazia | — | LineNumberTable(9) |
| `printStatus()V` | `0x0009` PUBLIC STATIC | 3 | 2 | 115 | vazia | — | LineNumberTable(12) |
| `<init>()V` | `0x0001` PUBLIC | 8 | 5 | 289 | vazia | — | LineNumberTable(22) |
| `shuffle([LCarta;)V` | `0x0009` PUBLIC STATIC | 5 | 4 | 44 | vazia | — | LineNumberTable(8) |
| `main([Ljava/lang/String;)V` | `0x0009` PUBLIC STATIC | 7 | 7 | 457 | vazia | — | LineNumberTable(46) |

- **Atributos presentes no arquivo:** Code, LineNumberTable, SourceFile
- **Opcodes distintos (50; 487 instruções no total):** `aaload`, `aastore`, `aconst_null`, `aload`, `aload_0`, `aload_1`, `aload_2`, `anewarray`, `areturn`, `astore`, `astore_1`, `astore_2`, `bipush`, `dup`, `getfield`, `getstatic`, `goto`, `iadd`, `iconst_0`, `iconst_1`, `iconst_2`, `iconst_3`, `iconst_4`, `iconst_5`, `if_icmpeq`, `if_icmpge`, `if_icmple`, `if_icmpne`, `ifne`, `ifnull`, `iinc`, `iload`, `iload_0`, `iload_1`, `iload_2`, `iload_3`, `imul`, `invokespecial`, `invokestatic`, `invokevirtual`, `istore`, `istore_0`, `istore_1`, `istore_2`, `istore_3`, `ldc`, `new`, `pop`, `putstatic`, `return`

**Saída esperada:** 599 linhas, exit 0, determinística. Arquivo exato:
`tests/reference/run/Belote.stdout` (md5 `da5d4b6528050a293931cd9407c1650e`). Início e fim:

```
Adam
Bob
Charlie
Daniel
As
As
...            (52 nomes de carta)
Quatro

Cartas de 
Adam


Rei
 de 
Espadas
As
 de 
Paus
...
 comecou jogando

As cartas jogadas foram: 
Adam
 jogou 
...
PontuaÃ§Ã£o dos jogadores.

Adam
 =  
364
Bob
 =  
0
Charlie
 =  
0
Daniel
 =  
0
```

**O que testa no leitor-exibidor**
- O maior pool (158 entradas), começando por `String` em #1 em vez do habitual `Methodref`.
- **UTF-8 não-ASCII:** o `Utf8` #131 tem os bytes `50 6f 6e 74 75 61 c3 83 c2 a7 c3 83 c2 a3 6f …`. O
  texto original "Pontuação" foi codificado duas vezes (UTF-8 lido como Latin-1 e gravado de novo em
  UTF-8), por isso tanto o javap quanto a JVM mostram `PontuaÃ§Ã£o`. O leitor deve decodificar *modified
  UTF-8* com sequências de 2 bytes e exibir o mesmo resultado, sem cortar a string nem quebrar o
  terminal.
- Strings com `\n` embutido, como `"\nCartas de "`, `" comecou jogando\n"` e `"\n\n"`.
- Métodos longos: `main` tem 457 bytes e `<init>` tem 289. `iload`/`aload`/`astore` aparecem com índice
  explícito (4, 5, 6).

**O que testa no interpretador**
- A interação entre 3 classes carregadas do mesmo diretório e a criação de objetos com construtores com
  argumentos.
- Campos `static` de referência (`putstatic` no construtor, `getstatic` em métodos estáticos). Não há
  `<clinit>`: os campos começam `null` até o construtor rodar.
- Arrays de objetos dentro de objetos (`jogadores[i].cartas[j].nome`) e laços aninhados.
- `pop` descartando o retorno de `retornaNome`.
- Saída longa, boa para comparar com `diff`. Os `\n` dentro das strings devem sair como quebras de linha
  reais. Os bytes de `PontuaÃ§Ã£o` devem sair exatamente como estão no pool (`c3 83 c2 a7 c3 83 c2 a3`),
  convertendo o modified UTF-8 para UTF-8 comum. Num console Windows com outra codificação a aparência
  pode mudar.

---

## 4. Casos negativos e especiais

### 4.1 `cafebabe.class`: não é um arquivo de classe

- Tem 1.075.122 bytes. `file` informa `PE32 executable for MS Windows 4.00 (console), Intel i386 (stripped to external PDB), 8 sections`.
- Os primeiros bytes são `4D 5A 90 00` ("MZ"), então o magic lido é `0x4D5A9000` e não `0xCAFEBABE`.
- As strings internas (`libgcc_s_dw2-1.dll`, `java_ldc`, `Erro no carregamento da classe`,
  `inner_class_info_index = ` …) indicam que é uma JVM/leitor em C/C++ compilado com MinGW, talvez de
  um grupo de anos anteriores, renomeado para `.class`. Ele **não** é igual ao `exemplo_JVM_Projeto_SB/jvm.exe`
  (outro md5, PE32+ x86-64).
- **Não foi executado como programa.** Foi só entregue ao carregador de classes da JVM real:
  `java.lang.ClassFormatError: Incompatible magic value 1297780736 in class file cafebabe`, exit 1.
  1297780736 é `0x4D5A9000` em decimal.
- O `javap` não confere o magic e só falha mais adiante:
  `Error: error while reading constant pool for cafebabe.class: unexpected tag at #1: 0`. Ele leu
  minor=0x0300, major=0x0000 e constant_pool_count=0x0400 (1024), e o primeiro byte de tag é 0x00.

**Comportamento esperado do leitor-exibidor:** ler os 4 primeiros bytes, comparar com `0xCAFEBABE` e
**parar** com uma mensagem clara (por exemplo, `magic inválido: 0x4D5A9000 (esperado 0xCAFEBABE)`) e
exit code diferente de 0. Ele não deve tentar interpretar o resto. Nas outras validações (fim de arquivo
inesperado, índice fora do pool, tag desconhecida) não deve haver crash nem leitura além do buffer. Este
arquivo de 1 MB também serve como entrada inicial de corpus para o libFuzzer.

**Comportamento esperado do interpretador:** recusar a carga antes de executar qualquer coisa, como o
`ClassFormatError` da JVM real.

### 4.2 `soma_certo` × `soma_errado`: um opcode de diferença, sem corrupção

**Comparação byte a byte**

- Os tamanhos diferem: 265 contra 267 bytes. `cmp -l` acusa 112 posições diferentes e EOF em
  `soma_certo` depois do byte 265, mas quase tudo é **deslocamento**. Duas strings do pool têm um
  caractere a mais em `soma_errado`:
  - `Utf8 #12`: `soma_certo.java` (15 bytes) contra `soma_errado.java` (16 bytes), usado pelo `SourceFile`.
    O primeiro byte diferente (posição 96 do `cmp`, offset 0x5F) é o comprimento desse Utf8: `0x0F`
    contra `0x10`.
  - `Utf8 #14`: `soma_certo` (10) contra `soma_errado` (11), usado pelo `this_class`.
- Trocando essas duas strings pelas de `soma_certo`, os arquivos ficam com 265 bytes e **diferem em um
  único byte**, no código de `somar(II)I`, pc 2:
  - `soma_certo.class`: o código `1b 1c 60 ac` (`iload_1 iload_2 iadd ireturn`) começa no offset `0xEB`,
    e o byte que muda está em **`0xED` = `0x60` (`iadd`)**.
  - `soma_errado.class`: o código `1b 1c 64 ac` (`iload_1 iload_2 isub ireturn`) começa no offset `0xED`,
    e o byte que muda está em **`0xEF` = `0x64` (`isub`)**.
- O `diff` dos dois javap (sem as 3 linhas de cabeçalho) confirma isso: só mudam o nome da classe, o
  `SourceFile` e a linha `2: iadd` → `2: isub`. `constant_pool_count` (17), flags, `max_stack`=2,
  `max_locals`=3, `code_length`=4 e `LineNumberTable` são idênticos.

**Não é corrupção nem bytecode ilegal**

- O arquivo é estruturalmente válido e consistente: não sobram bytes, os índices do pool são válidos e a
  pilha está correta (`isub` consome dois `int` e produz um, como `iadd`).
- **Passa no verificador.** Com `java -Xlog:verification=info` aparecem `Verifying class soma_errado with new format`,
  `Verifying method soma_errado.somar(II)I` e `End class verification for: soma_errado`, sem erro. Com
  ou sem `-Xverify:none` a saída é a mesma.
- O "errado" é **semântico**: um método chamado `somar` que subtrai. Provavelmente é proposital, para
  que `interface_test` mostre que cada implementação da interface roda o seu próprio código: 2+2 = `4`
  e 2-2 = `0`. Algo parecido acontece em `method_test`, onde `Soma(long,long)` também subtrai.

**Comportamento esperado**

- **Leitor-exibidor:** exibir `soma_errado.class` normalmente, sem aviso de erro, mostrando `isub` no pc 2
  de `somar`. Um bom teste é verificar que a única diferença na saída do leitor para os dois arquivos é
  `iadd` contra `isub`, além dos nomes.
- **Interpretador:** carregar e executar normalmente. `interface_test` deve imprimir `4`, `0` e `3.1415`.
  Se imprimir `4`, `4` (ou `0`, `0`), o despacho de `invokeinterface` está errado, por exemplo com cache
  por entrada do pool e não pela classe do receptor (§3.16).

### 4.3 Outras peculiaridades que merecem teste

| Arquivo | Peculiaridade | Por que importa |
|---|---|---|
| `Somar` | `SourceFile` = `somar.java`, diferente do nome da classe | não validar nem "corrigir" o valor |
| `Somar` | método abstrato sem `Code` | o leitor não pode supor que todo método tem `Code` |
| `Jogador` | `Utf8` de comprimento 0 (string `""`) | caso de borda na leitura de Utf8 |
| `Belote` | UTF-8 com bytes ≥ 0x80 (texto codificado duas vezes) | decodificação de modified UTF-8 e impressão byte a byte |
| `Belote`, `vetor2` | pool em ordem pouco usual: `Belote` começa com `String` em #1, `vetor2` alterna `Class`/`Utf8` desde #1 (os outros começam com o `Methodref` de `Object.<init>`) | o leitor não deve depender da ordem das entradas |
| `vetor2`, `vetor_8` | entradas `Class` para descritores de array (`[I`, `[Ljava/lang/String;`) | exibir o nome sem tentar convertê-lo como se fosse uma classe |
| `fibonacci`, `Somar` | `static final` com `ConstantValue` embutido pelo compilador (`bipush 8`, `ldc2_w 3.1415`) | o interpretador não precisa ler o campo, mas o leitor deve mostrar o `ConstantValue` |
| `tableswitch`, `lookupswitch` | construtor imprime `Ops!`, mas nunca é chamado | a saída **não** deve conter `Ops!` |
| `Carta` | `printOut()` nunca é chamado | precisa de outro programa para ser testado no interpretador |
| `FibonacciRec` | saída sem `\n` final | comparar byte a byte (`.stdout`) e não por linhas |
| `method_test`, `soma_errado` | métodos "Soma"/"somar" que subtraem | a saída esperada é a da tabela, não a "intuitiva" |
| `FibonacciRec`, `multi`, `vetor2`, `vetor_8`, `interface_test`, `soma_*` | classe não pública (`0x0020`) e `<init>` com flags `0x0000` | exibir "flags: 0x0000" sem quebrar e aceitar `main` em classe não pública |

---

## 5. Classes e métodos da API Java que o interpretador precisa simular

Pela regra da disciplina, só `Object` pode vir da API, e `print`/`println` devem ser simulados. Esta é a
lista completa das referências externas usadas pelos 19 exemplos:

| Referência | Usada em |
|---|---|
| `getstatic java/lang/System.out:Ljava/io/PrintStream;` | todos os que imprimem |
| `PrintStream.println:(Ljava/lang/String;)V` | Belote, Carta, lookupswitch, method_test, multi, tableswitch |
| `PrintStream.println:(I)V` | Belote, Carta, double_cast, double_logico, fatorial, interface_test, lookupswitch, method_test, tableswitch, vetor2, vetor_8 |
| `PrintStream.println:(D)V` | double_aritmetica, double_logico, interface_test, method_test, vetor2 |
| `PrintStream.println:(F)V` | double_cast, fibonacci, vetor2, vetor_8 |
| `PrintStream.println:(J)V` | double_cast, method_test, vetor2 |
| `PrintStream.println:(C)V` | vetor2, vetor_8 |
| `PrintStream.println:()V` | vetor2, vetor_8 |
| `PrintStream.print:(Ljava/lang/String;)V`, `print:(I)V` | FibonacciRec |
| `java/lang/StringBuffer`: `new`, `<init>()V`, `append:(Ljava/lang/String;)Ljava/lang/StringBuffer;`, `toString:()Ljava/lang/String;` | method_test |
| `java/lang/String`: `new`, `<init>()V`; `anewarray java/lang/String`; `multianewarray [[Ljava/lang/String;` | Carta; Belote; multi |
| `invokespecial java/lang/Object.<init>:()V` | todos os construtores |

Código Java 8 novo que concatene strings (`"a" + x`) vai gerar `java/lang/StringBuilder` (`append` de
vários tipos e `toString`), que também precisará ser simulado.

---

## 6. Cobertura

### 6.1 Recursos × arquivos

| Recurso | Arquivos | Observação |
|---|---|---|
| Constante **Long** (2 slots) | method_test (2), vetor2 (4) | inclui valores negativos em vetor2 |
| Constante **Double** (2 slots) | double_aritmetica (2), double_cast, double_logico, interface_test, method_test (2), Somar, vetor2 (3) | |
| Constante Integer / Float | fibonacci (Integer), vetor2 (Float×2, Integer), vetor_8 (Float×2, Integer×3) | |
| Constante String / Utf8 vazio / Utf8 não-ASCII | 8 arquivos / Jogador / Belote | |
| MethodHandle, MethodType, InvokeDynamic | — | **nenhum** |
| `ConstantValue` | fibonacci (int), Somar (double) | nenhum de long, float ou String |
| `LocalVariableTable` | vetor2 | |
| `StackMapTable` | vetor2 (full/same), vetor_8 (full/append/chop) | tipos `same_locals_1_stack_item*` e `same_frame_extended` não aparecem |
| `InnerClasses`, `BootstrapMethods`, `Signature`, `Exceptions`, `EnclosingMethod`, `Deprecated`, anotações | — | **nenhum** |
| Interface / implementação / `invokeinterface` | Somar, soma_certo, soma_errado, interface_test | |
| Herança de classe do usuário (`extends`), reescrita, `super.m()` | — | **nenhum**: todos estendem `Object` diretamente |
| Classe abstrata (não interface), métodos `private`/`protected`/`final`/`synchronized`/`native` | — | **nenhum** |
| Campos de instância | Carta, Jogador, Belote (acesso) | |
| Campos `static` do usuário | Belote (`private static`), fibonacci/Somar (`static final` embutidos) | **sem `<clinit>`** |
| Construtor com argumentos | Carta, Jogador, Belote | |
| Sobrecarga | method_test | |
| Recursão | fatorial, fibonacci, FibonacciRec | |
| `tableswitch` / `lookupswitch` | tableswitch / lookupswitch | os dois com padding de 2 bytes |
| Arrays primitivos | fibonacci (float), vetor2 (7 tipos), vetor_8 (5 tipos) | **boolean (atype 4) nunca aparece** |
| Arrays de referência | Belote, Jogador (`anewarray`), multi (`multianewarray`) | multidimensional só de `String`; **nenhum primitivo multidimensional** |
| `null` (`aconst_null`, `ifnull`, `ifnonnull`) | Belote, Jogador | |
| Locais de categoria 2 | double_aritmetica, double_cast, double_logico, method_test | |
| Índice de local explícito (`iload n` etc.) | Belote, vetor2, vetor_8 | nunca > 255, então não há `wide` |
| Exceções (`athrow`, exception_table) | — | **nenhum** |
| `StringBuffer` / `String` | method_test / Carta | |

### 6.2 Opcodes × arquivos

Cobertos: **110 de 202** opcodes definidos (0x00–0xC9, incluindo `invokedynamic`). Abreviações: Bel = Belote, Car = Carta, Jog = Jogador, dAr = double_aritmetica, dCa = double_cast, dLo = double_logico, fat = fatorial, fib = fibonacci, fRe = FibonacciRec, ifT = interface_test, lsw = lookupswitch, mTe = method_test, mul = multi, sCe = soma_certo, sEr = soma_errado, Som = Somar, tsw = tableswitch, v2 = vetor2, v8 = vetor_8.

| Grupo | Opcode | Mnemônico | Arquivos que o contêm |
|---|---|---|---|
| Constantes | `0x01` | `aconst_null` | Bel, Jog |
| Constantes | `0x02` | `iconst_m1` | lsw, tsw |
| Constantes | `0x03` | `iconst_0` | Bel, dLo, fib, Jog, lsw, mul, tsw, v2, v8 |
| Constantes | `0x04` | `iconst_1` | Bel, Car, fat, fib, fRe, Jog, lsw, mul, tsw, v2, v8 |
| Constantes | `0x05` | `iconst_2` | Bel, Car, fib, fRe, ifT, mTe, tsw, v2, v8 |
| Constantes | `0x06` | `iconst_3` | Bel, Car, mTe, tsw, v2, v8 |
| Constantes | `0x07` | `iconst_4` | Bel, Jog, v2, v8 |
| Constantes | `0x08` | `iconst_5` | Bel, mul, v8 |
| Constantes | `0x0D` | `fconst_2` | v2, v8 |
| Constantes | `0x0F` | `dconst_1` | dLo |
| Constantes | `0x10` | `bipush` | Bel, fat, fib, fRe, Jog, lsw, mul, v2, v8 |
| Constantes | `0x11` | `sipush` | lsw, v2, v8 |
| Constantes | `0x12` | `ldc` | Bel, Car, fRe, Jog, lsw, mTe, mul, tsw, v2, v8 |
| Constantes | `0x14` | `ldc2_w` | dAr, dCa, dLo, ifT, mTe, v2 |
| Loads | `0x15` | `iload` | Bel, v2, v8 |
| Loads | `0x19` | `aload` | Bel, v2, v8 |
| Loads | `0x1A` | `iload_0` | Bel, fat, fib, fRe, lsw, mTe, tsw |
| Loads | `0x1B` | `iload_1` | Bel, Car, fRe, Jog, mTe, sCe, sEr |
| Loads | `0x1C` | `iload_2` | Bel, fib, fRe, Jog, sCe, sEr |
| Loads | `0x1D` | `iload_3` | Bel, Car, Jog |
| Loads | `0x1E` | `lload_0` | mTe |
| Loads | `0x20` | `lload_2` | mTe |
| Loads | `0x26` | `dload_0` | mTe |
| Loads | `0x27` | `dload_1` | dAr, dCa, dLo |
| Loads | `0x28` | `dload_2` | mTe |
| Loads | `0x29` | `dload_3` | dAr, dLo |
| Loads | `0x2A` | `aload_0` | Bel, Car, dAr, dCa, dLo, fat, fib, fRe, ifT, Jog, lsw, mTe, mul, sCe, sEr, tsw, v2, v8 |
| Loads | `0x2B` | `aload_1` | Bel, Car, fib, ifT, Jog, mTe, mul, v2, v8 |
| Loads | `0x2C` | `aload_2` | Bel, Car, ifT, Jog, v2, v8 |
| Loads | `0x2D` | `aload_3` | ifT, v2, v8 |
| Loads | `0x2E` | `iaload` | v2, v8 |
| Loads | `0x2F` | `laload` | v2 |
| Loads | `0x30` | `faload` | fib, v2, v8 |
| Loads | `0x31` | `daload` | v2 |
| Loads | `0x32` | `aaload` | Bel, Jog, mul |
| Loads | `0x33` | `baload` | v2, v8 |
| Loads | `0x34` | `caload` | v2, v8 |
| Loads | `0x35` | `saload` | v2, v8 |
| Stores | `0x36` | `istore` | Bel, v2, v8 |
| Stores | `0x3A` | `astore` | Bel, v2, v8 |
| Stores | `0x3B` | `istore_0` | Bel |
| Stores | `0x3C` | `istore_1` | Bel, fRe |
| Stores | `0x3D` | `istore_2` | Bel, fib, fRe, Jog |
| Stores | `0x3E` | `istore_3` | Bel, Jog |
| Stores | `0x48` | `dstore_1` | dAr, dCa, dLo |
| Stores | `0x4A` | `dstore_3` | dAr, dLo |
| Stores | `0x4C` | `astore_1` | Bel, Car, fib, ifT, Jog, mul, v2, v8 |
| Stores | `0x4D` | `astore_2` | Bel, ifT, Jog, v2, v8 |
| Stores | `0x4E` | `astore_3` | ifT, v2, v8 |
| Stores | `0x4F` | `iastore` | v2, v8 |
| Stores | `0x50` | `lastore` | v2 |
| Stores | `0x51` | `fastore` | fib, v2, v8 |
| Stores | `0x52` | `dastore` | v2 |
| Stores | `0x53` | `aastore` | Bel, Jog, mul |
| Stores | `0x54` | `bastore` | v2, v8 |
| Stores | `0x55` | `castore` | v2, v8 |
| Stores | `0x56` | `sastore` | v2, v8 |
| Pilha | `0x57` | `pop` | Bel |
| Pilha | `0x59` | `dup` | Bel, Car, ifT, Jog, mTe, v2, v8 |
| Pilha | `0x5C` | `dup2` | v2, v8 |
| Aritmética/lógica | `0x60` | `iadd` | Bel, fib, fRe, Jog, mTe, sCe, v2, v8 |
| Aritmética/lógica | `0x63` | `dadd` | dAr, mTe |
| Aritmética/lógica | `0x64` | `isub` | fat, fib, fRe, Jog, sEr |
| Aritmética/lógica | `0x65` | `lsub` | mTe |
| Aritmética/lógica | `0x67` | `dsub` | dAr |
| Aritmética/lógica | `0x68` | `imul` | Bel, fat |
| Aritmética/lógica | `0x6B` | `dmul` | dAr |
| Aritmética/lógica | `0x6F` | `ddiv` | dAr |
| Aritmética/lógica | `0x73` | `drem` | dAr |
| Aritmética/lógica | `0x77` | `dneg` | dAr |
| Aritmética/lógica | `0x84` | `iinc` | Bel, fib, fRe, Jog, v2, v8 |
| Conversões | `0x86` | `i2f` | fib |
| Conversões | `0x8E` | `d2i` | dCa |
| Conversões | `0x8F` | `d2l` | dCa |
| Conversões | `0x90` | `d2f` | dCa |
| Comparações e desvios | `0x97` | `dcmpl` | dLo |
| Comparações e desvios | `0x98` | `dcmpg` | dLo |
| Comparações e desvios | `0x99` | `ifeq` | dLo |
| Comparações e desvios | `0x9A` | `ifne` | Bel, Car, fat |
| Comparações e desvios | `0x9C` | `ifge` | dLo |
| Comparações e desvios | `0x9E` | `ifle` | dLo |
| Comparações e desvios | `0x9F` | `if_icmpeq` | Bel, fib |
| Comparações e desvios | `0xA0` | `if_icmpne` | Bel, Car, fib, Jog |
| Comparações e desvios | `0xA1` | `if_icmplt` | v2 |
| Comparações e desvios | `0xA2` | `if_icmpge` | Bel, fib, fRe, Jog, v8 |
| Comparações e desvios | `0xA3` | `if_icmpgt` | fRe |
| Comparações e desvios | `0xA4` | `if_icmple` | Bel |
| Comparações e desvios | `0xA7` | `goto` | Bel, Car, fib, fRe, Jog, v2, v8 |
| Switch e retorno | `0xAA` | `tableswitch` | tsw |
| Switch e retorno | `0xAB` | `lookupswitch` | lsw |
| Switch e retorno | `0xAC` | `ireturn` | fat, fib, fRe, lsw, mTe, sCe, sEr, tsw |
| Switch e retorno | `0xAD` | `lreturn` | mTe |
| Switch e retorno | `0xAF` | `dreturn` | mTe |
| Switch e retorno | `0xB0` | `areturn` | Bel, Jog, mTe |
| Switch e retorno | `0xB1` | `return` | Bel, Car, dAr, dCa, dLo, fat, fib, fRe, ifT, Jog, lsw, mTe, mul, sCe, sEr, tsw, v2, v8 |
| Campos e métodos | `0xB2` | `getstatic` | Bel, Car, dAr, dCa, dLo, fat, fib, fRe, ifT, lsw, mTe, mul, tsw, v2, v8 |
| Campos e métodos | `0xB3` | `putstatic` | Bel |
| Campos e métodos | `0xB4` | `getfield` | Bel, Car, Jog |
| Campos e métodos | `0xB5` | `putfield` | Car, Jog |
| Campos e métodos | `0xB6` | `invokevirtual` | Bel, Car, dAr, dCa, dLo, fat, fib, fRe, ifT, Jog, lsw, mTe, mul, tsw, v2, v8 |
| Campos e métodos | `0xB7` | `invokespecial` | Bel, Car, dAr, dCa, dLo, fat, fib, fRe, ifT, Jog, lsw, mTe, mul, sCe, sEr, tsw, v2, v8 |
| Campos e métodos | `0xB8` | `invokestatic` | Bel, fat, fib, fRe, lsw, mTe, tsw |
| Campos e métodos | `0xB9` | `invokeinterface` | ifT |
| Objetos, arrays e outros | `0xBB` | `new` | Bel, Car, ifT, Jog, mTe |
| Objetos, arrays e outros | `0xBC` | `newarray` | fib, v2, v8 |
| Objetos, arrays e outros | `0xBD` | `anewarray` | Bel, Jog |
| Objetos, arrays e outros | `0xBE` | `arraylength` | Jog, v8 |
| Objetos, arrays e outros | `0xC5` | `multianewarray` | mul |
| Objetos, arrays e outros | `0xC6` | `ifnull` | Bel, Jog |
| Objetos, arrays e outros | `0xC7` | `ifnonnull` | Jog |

**Opcodes que nenhum exemplo contém (92):**

- **Constantes** (7): `nop`, `lconst_0`, `lconst_1`, `fconst_0`, `fconst_1`, `dconst_0`, `ldc_w`
- **Loads** (9): `lload`, `fload`, `dload`, `lload_1`, `lload_3`, `fload_0`, `fload_1`, `fload_2`, `fload_3`
- **Stores** (14): `lstore`, `fstore`, `dstore`, `lstore_0`, `lstore_1`, `lstore_2`, `lstore_3`, `fstore_0`, `fstore_1`, `fstore_2`, `fstore_3`, `dstore_0`, `dstore_2`, `astore_0`
- **Pilha** (6): `pop2`, `dup_x1`, `dup_x2`, `dup2_x1`, `dup2_x2`, `swap`
- **Aritmética/lógica** (26): `ladd`, `fadd`, `fsub`, `lmul`, `fmul`, `idiv`, `ldiv`, `fdiv`, `irem`, `lrem`, `frem`, `ineg`, `lneg`, `fneg`, `ishl`, `lshl`, `ishr`, `lshr`, `iushr`, `lushr`, `iand`, `land`, `ior`, `lor`, `ixor`, `lxor`
- **Conversões** (11): `i2l`, `i2d`, `l2i`, `l2f`, `l2d`, `f2i`, `f2l`, `f2d`, `i2b`, `i2c`, `i2s`
- **Comparações e desvios** (9): `lcmp`, `fcmpl`, `fcmpg`, `iflt`, `ifgt`, `if_acmpeq`, `if_acmpne`, `jsr`, `ret`
- **Switch e retorno** (1): `freturn`
- **Campos e métodos** (1): `invokedynamic`
- **Objetos, arrays e outros** (8): `athrow`, `checkcast`, `instanceof`, `monitorenter`, `monitorexit`, `wide`, `goto_w`, `jsr_w`

### 6.3 Lacunas relevantes

Em ordem de importância, considerando os critérios de avaliação ("instruções cat. 1 e 2; arrays
(todas); strings; métodos estáticos e dinâmicos; atributos de classe e de instância; herança,
polimorfismo e reescrita; objetos, tratamento de exceções, simular impressão"):

1. **Tratamento de exceções.** Nenhum exemplo tem `athrow`, `exception_table` não vazia nem atributo
   `Exceptions`. Também não há exceções implícitas: divisão inteira por zero (`idiv`/`irem`/`ldiv`/`lrem`),
   índice fora do array, `null` dereferenciado, `checkcast` inválido. Isso é critério de nota explícito.
2. **Herança, polimorfismo e reescrita entre classes.** Não há `extends` de classe do usuário, método
   sobrescrito, `super.metodo()` (`invokespecial` não-construtor), classe abstrata, `protected`,
   `instanceof`, `checkcast` nem `if_acmpeq`/`if_acmpne`. O único polimorfismo é via interface.
3. **Inicialização de classe.** Não há `<clinit>`, então a ordem de inicialização estática nunca é
   testada.
4. **Aritmética e conversões incompletas.** Faltam:
   - int: `idiv`, `irem`, `ineg`, `ishl`, `ishr`, `iushr`, `iand`, `ior`, `ixor`, `i2b`, `i2c`, `i2s`,
     `i2l`, `i2d`, `iflt`, `ifgt`;
   - long: só existe `lsub`. Faltam `ladd`, `lmul`, `ldiv`, `lrem`, `lneg`, shifts, `land`/`lor`/`lxor`,
     `lcmp`, `l2i`/`l2f`/`l2d` e `lconst_*`;
   - float: nenhuma operação aritmética (`fadd` …), nem `fcmpl`/`fcmpg` ou `f2*`;
   - double: só faltam `dconst_0` e `i2d`/`f2d`/`l2d`.
5. **Manipulação de pilha:** `dup_x1`, `dup_x2`, `dup2_x1`, `dup2_x2`, `pop2` e `swap`. As formas de
   `dup2`/`pop2` com valores de categoria 2 são onde mais aparecem bugs.
6. **Arrays:** `multianewarray` de tipos primitivos (`[[I`, `[[[D`), dimensão parcial (`new long[3][]` →
   `anewarray [J`), `boolean[]` (atype 4) e `checkcast` para array.
7. **Codificações longas:** `wide` (locais > 255 ou `iinc` fora de -128..127), `ldc_w` (pool > 255
   entradas, já que o maior exemplo tem 158) e `goto_w`. Também `jsr`/`ret`/`jsr_w`, que são válidos só
   em major < 51. O javac moderno não os gera; só com JDK ≤ 1.4 ou montagem manual.
8. **Java 8 propriamente dito:** `invokedynamic` (lambdas), `BootstrapMethods`, `MethodHandle`/`MethodType`,
   métodos `default` e `static` em interface (`invokestatic` com `InterfaceMethodref`), `Signature`
   (genéricos), `InnerClasses`/`EnclosingMethod`.
9. **Sincronização:** `monitorenter`/`monitorexit` e o flag `ACC_SYNCHRONIZED`.
10. Detalhes menores: `nop`; as variantes `_n` que faltam (`fload_0..3`, `fstore_*`, `lstore_*`,
    `astore_0`, `dstore_0`/`dstore_2`); `freturn`; campos `long`/`double` (categoria 2 em
    `getfield`/`putfield`/`getstatic`/`putstatic`); `println(Z)`.

### 6.4 Programas sugeridos para cobrir as lacunas

Os programas abaixo usam só `Object`, `System.out.print*` e, nos casos indicados, as classes de exceção
mínimas. Todos foram compilados (`javac --release 8`, JDK 21) e executados (JDK 25) **no diretório de
rascunho**, só para confirmar a saída e os opcodes indicados. **Nenhum `.class` novo foi adicionado ao
repositório.** Compilação sugerida: `javac --release 8 -Xlint:-options -d <saida> X.java` (gera major 52).

| Programa | Lacunas do §6.3 que cobre |
|---|---|
| A) `Excecoes` | 1 |
| B) `Heranca` | 2, 3 (e `if_acmpeq`) |
| C) `Aritmetica` | 4, `wide iinc`, `freturn`, `fload_0/1` |
| D) `Pilha` | 5 (menos `swap`), campos `long` |
| E) `Matrizes` | 6 |
| F) `Java8` | 8, 9 e os atributos que faltam |
| G) `Grande` (gerado) | 7 (`ldc_w`, `wide iload/istore`, `goto_w`) |

Juntando os exemplos atuais e estes 7 programas, a cobertura passa de 110 para **183 dos 202 opcodes**.
Continuariam de fora: `nop`, `swap`, `jsr`, `ret`, `jsr_w`, `if_acmpne` e algumas variantes `_n`
(`lload_3`, `fload_2/3`, `fstore_0..3`, `lstore_0/2/3`, `dstore_0/2`, `astore_0`). As variantes `_n`
podem ser cobertas criando métodos `static` com parâmetros `long`/`float`/`double` em posições
diferentes. `jsr`/`ret`/`jsr_w`/`swap`/`nop` exigiriam bytecode montado à mão ou um compilador antigo.

#### A) `Excecoes.java`: athrow, exception_table, `Exceptions`, finally, exceções implícitas

```java
class MinhaExcecao extends Exception {
    int codigo;
    MinhaExcecao(int c) { codigo = c; }
}

public class Excecoes {
    static int divide(int a, int b) { return a / b; }          // idiv: b == 0 -> ArithmeticException implícita

    static void lanca(int x) throws MinhaExcecao {              // atributo Exceptions
        if (x > 2) throw new MinhaExcecao(x);                   // new + athrow
        System.out.println(x);
    }

    static int profundo(int n) throws MinhaExcecao {            // exceção atravessa vários frames
        if (n == 0) throw new MinhaExcecao(77);
        return profundo(n - 1) + 1;
    }

    public static void main(String[] args) {
        try { lanca(1); lanca(5); System.out.println(0); }
        catch (MinhaExcecao e) { System.out.println(e.codigo); } // exception_table com catch_type
        try { System.out.println(divide(10, 0)); }
        catch (ArithmeticException e) { System.out.println(-1); }
        int[] v = new int[2];
        try { v[3] = 1; }
        catch (ArrayIndexOutOfBoundsException e) { System.out.println(-2); }
        finally { System.out.println(99); }                      // entrada catch_type = any (0)
        try { profundo(3); }
        catch (MinhaExcecao e) { System.out.println(e.codigo); }
        Excecoes nulo = null;
        try { nulo.hashCode(); }
        catch (NullPointerException e) { System.out.println(-3); }
    }
}
```

Saída: `1`, `5`, `-1`, `-2`, `99`, `77`, `-3`. Gera `athrow`, 7 entradas de exception table (duas
`any`), o atributo `Exceptions` e `StackMapTable` com `same_locals_1_stack_item`. O interpretador vai
precisar de versões mínimas de `Throwable`/`Exception`/`ArithmeticException`/`ArrayIndexOutOfBoundsException`/`NullPointerException`.

#### B) `Heranca.java`: extends, abstract, reescrita, super, `<clinit>`, instanceof, checkcast

```java
abstract class Animal {
    static int total;                                  // atributo de classe
    static { total = 100; }                            // <clinit>
    protected int patas;                               // atributo de instância herdado
    Animal(int p) { patas = p; total++; }
    abstract int som();                                // método abstrato
    int descreve() { return patas * 100 + som(); }     // invokevirtual polimórfico
}

class Cachorro extends Animal {
    Cachorro() { super(4); }                           // invokespecial no construtor da superclasse
    int som() { return 1; }
}

class Passaro extends Animal {
    Passaro() { super(2); }
    int som() { return 2; }
    int descreve() { return super.descreve() + 10; }   // reescrita + invokespecial super.metodo
}

public class Heranca {
    public static void main(String[] args) {
        Animal[] zoo = { new Cachorro(), new Passaro() };
        for (int i = 0; i < zoo.length; i++)
            System.out.println(zoo[i].descreve());
        System.out.println(Animal.total);
        Object o = zoo[1];
        if (o instanceof Passaro) {                    // instanceof
            Passaro p = (Passaro) o;                   // checkcast
            System.out.println(p.patas);
        }
        if (zoo[0] != o) System.out.println(1);        // if_acmpeq
    }
}
```

Saída: `401`, `212`, `102`, `2`, `1`.

#### C) `Aritmetica.java`: int, long e float completos, conversões, `wide iinc`

```java
public class Aritmetica {
    static long fatL(int n) {                      // lconst_1, i2l, lmul, lreturn
        long r = 1L;
        for (int i = 2; i <= n; i++) r *= i;
        return r;
    }
    static float media(float a, float b) { return (a + b) / 2f; }   // fload_0/1, freturn

    public static void main(String[] args) {
        int a = 17, b = -5, c = 0x0F0F, x = 200;
        System.out.println(a / b);                 // idiv   -3
        System.out.println(a % b);                 // irem    2
        System.out.println(-a);                    // ineg  -17
        System.out.println(a << 3);                // ishl  136
        System.out.println(b >> 1);                // ishr   -3
        System.out.println(b >>> 28);              // iushr  15
        System.out.println(c & a);                 // iand    1
        System.out.println(c | a);                 // ior  3871
        System.out.println(c ^ a);                 // ixor 3870
        System.out.println((byte) x);              // i2b   -56
        System.out.println((short) (x * 350));     // i2s  4464
        System.out.println((char) (x - 135));      // i2c     A
        if (b >= 0) System.out.println(0);         // iflt
        if (b <= 0) System.out.println(1);         // ifgt
        long z = 0L, l = 1L << 40, m = 3L;         // lconst_0, ldc2_w Long
        System.out.println(l + m + z);             // ladd
        System.out.println(l / m);                 // ldiv
        System.out.println(l % m);                 // lrem
        System.out.println(-m);                    // lneg
        System.out.println(l >> 20);               // lshr
        System.out.println(-l >>> 60);             // lushr
        System.out.println(m << 2);                // lshl
        System.out.println(l & 0xFFL | m ^ 1L);    // land, lor, lxor
        System.out.println(l > m);                 // lcmp
        System.out.println((int) l);               // l2i     0
        System.out.println(fatL(20));              // 2432902008176640000
        float f = 1.5f, g = 0f;                    // fconst_0
        System.out.println(f + 2f);                // fadd (fconst_2)
        System.out.println(f * f - 1f);            // fmul, fsub (fconst_1)
        System.out.println(f / 4f);                // fdiv
        System.out.println(f % 1f);                // frem
        System.out.println(-f);                    // fneg
        System.out.println(f / g);                 // Infinity
        System.out.println(g / g < 1f);            // NaN com fcmpg -> false
        System.out.println(f > g);                 // fcmpl
        System.out.println(media(f, 2.5f));        // 2.0
        System.out.println((int) f + (long) f);    // f2i, f2l
        double d = f, dz = 0.0;                    // f2d, dconst_0
        System.out.println(d + a + dz);            // i2d, dadd
        System.out.println((float) l);             // l2f
        System.out.println((double) l);            // l2d
        double big = 1e10;
        System.out.println((int) big);             // d2i satura em 2147483647
        int w = 0;
        w += 1000;                                 // wide iinc
        System.out.println(w);
    }
}
```

Saída (uma por linha): `-3 2 -17 136 -3 15 1 3871 3870 -56 4464 A 1 1099511627779 366503875925 1 -3 1048576 15 12 2 true 0 2432902008176640000 3.5 1.25 0.375 0.5 -1.5 Infinity false true 2.0 2 18.5 1.0995116E12 1.099511627776E12 2147483647 1000`.
Gera 93 opcodes distintos, inclusive `wide`. Testa também `println(Z)`, `println(C)` e a notação `E`
na impressão de float e double.

#### D) `Pilha.java`: `dup_x1`, `dup_x2`, `dup2_x1`, `dup2_x2`, `pop2`

```java
public class Pilha {
    int a, b;
    long x, y;
    static long dobro(long v) { return v * 2; }
    public static void main(String[] args) {
        Pilha p = new Pilha();
        p.a = p.b = 7;                       // dup_x1
        p.x = p.y = 5L;                      // dup2_x1 (e campos long: categoria 2 em putfield/getfield)
        int[] ia = new int[1];
        long[] la = new long[1];
        int r = ia[0] = 3;                   // dup_x2
        long s = la[0] = 9L;                 // dup2_x2
        dobro(4L);                           // pop2 (retorno long descartado)
        System.out.println(p.a + p.b + r);
        System.out.println(p.x + p.y + s + la[0]);
    }
}
```

Saída: `17`, `28`. `swap` e `nop` não são gerados pelo javac nesses padrões. Para testá-los seria preciso
montar o bytecode à mão (Jasmin/ASM) ou editar um `.class` com cuidado.

#### E) `Matrizes.java`: multianewarray primitivo, dimensão parcial, boolean[], checkcast de array

```java
public class Matrizes {
    public static void main(String[] args) {
        int[][] m = new int[3][4];                  // multianewarray [[I dims=2
        for (int i = 0; i < m.length; i++)
            for (int j = 0; j < m[i].length; j++)
                m[i][j] = i * 10 + j;
        System.out.println(m[2][3]);                // 23
        double[][][] cubo = new double[2][2][2];    // multianewarray [[[D dims=3
        cubo[1][1][1] = 0.5;
        System.out.println(cubo[1][1][1] + cubo[0][0][0]);
        long[][] tri = new long[3][];               // anewarray [J (dimensão parcial)
        for (int i = 0; i < tri.length; i++) tri[i] = new long[i + 1];
        tri[2][2] = 9L;
        System.out.println(tri[2].length + tri[2][2]);
        boolean[] flags = new boolean[2];           // newarray boolean (atype 4), usa bastore/baload
        flags[1] = true;
        System.out.println(flags[1]);
        char[][] nomes = { {'o', 'i'}, {'!'} };     // anewarray [C com inicializador
        System.out.println(nomes[0][1]);
        Object[] objs = new Object[1];
        objs[0] = m;                                // array é Object
        int[][] volta = (int[][]) objs[0];          // checkcast [[I
        System.out.println(volta[1][1]);
    }
}
```

Saída: `23`, `0.5`, `12`, `true`, `i`, `11`.

#### F) `Java8.java`: só para o leitor-exibidor (invokedynamic, BootstrapMethods, MethodHandle/MethodType, InnerClasses, Signature, Deprecated, synchronized, ConstantValue de todos os tipos)

```java
import java.io.Serializable;

interface Op {
    int aplica(int x);
    default int duasVezes(int x) { return aplica(aplica(x)); }   // método default (Java 8)
    static Op identidade() { return new Op() {                    // método static em interface + classe anônima
        public int aplica(int x) { return x; } }; }
}

public class Java8<T extends Serializable> {                      // atributo Signature (genéricos)
    public static final int    CI = 1234567;                      // ConstantValue Integer
    public static final long   CL = 1234567890123L;               // ConstantValue Long
    public static final float  CF = 2.5f;                         // ConstantValue Float
    public static final String CS = "constante";                  // ConstantValue String
    private T valor;
    private static int contador;

    static class No { int v; No prox; }                           // InnerClasses

    @Deprecated
    static synchronized void incrementa() { contador++; }         // ACC_SYNCHRONIZED + Deprecated/RuntimeVisibleAnnotations

    static void bloco(Object trava) {
        synchronized (trava) { contador += 10; }                  // monitorenter/monitorexit + tabela de exceção "any"
    }

    public static void main(String[] args) throws Exception {     // atributo Exceptions
        Op dobro = x -> x * 2;                                    // invokedynamic + BootstrapMethods + MethodHandle/MethodType
        System.out.println(dobro.aplica(21));
        System.out.println(dobro.duasVezes(5));                   // invokeinterface em método default
        System.out.println(Op.identidade().aplica(8));            // invokestatic com InterfaceMethodref
        incrementa();
        bloco(new Object());
        System.out.println(contador);
        No n = new No(); n.v = 3;
        System.out.println(n.v + CI);
    }
}
```

Saída: `42`, `20`, `8`, `11`, `1234570`. Gera 4 arquivos: `Java8.class`, `Java8$No.class`, `Op.class`
e `Op$1.class` (este com `EnclosingMethod`). O `Java8.class` tem `InvokeDynamic`, `MethodHandle` (REF_invokeStatic), `MethodType`, `BootstrapMethods`,
`InnerClasses` (`MethodHandles$Lookup`, `Java8$No`), `Signature`, `Deprecated`,
`RuntimeVisibleAnnotations`, `Exceptions`, `monitorenter`/`monitorexit` e `ConstantValue` Integer, Long,
Float e String. **Interpretar** o lambda exigiria simular `LambdaMetafactory`, o que está fora do
escopo "só `Object`". Vale como teste do leitor e, se o grupo quiser, de uma simulação simplificada do
bootstrap.

#### G) `Grande.java` (gerado): `ldc_w`, `wide iload/istore` e `goto_w`

```sh
cat > gera_grande.py <<'EOF'
import sys
n = int(sys.argv[1]) if len(sys.argv) > 1 else 300
laco = len(sys.argv) > 2
print("public class Grande {")
print("    public static void main(String[] args) {")
for i in range(n):
    print(f"        int v{i} = {100000 + i};")      # n constantes Integer distintas -> ldc_w; n locais -> wide
print("        int soma = 0;")
if laco: print("        for (int k = 0; k < 2; k++) {")
for i in range(n):
    print(f"        soma += v{i};")
if laco: print("        }")
print("        System.out.println(soma);")
print("    }")
print("}")
EOF
python3 gera_grande.py 300 > Grande.java          # pool com 327 entradas: ldc_w + wide istore/iload; saída 30044850
python3 gera_grande.py 2800 laco > Grande.java    # método com 54770 bytes: aparece goto_w; saída 567837200
```

Com o leitor-exibidor, convém incluir também os casos negativos fabricados: arquivo truncado no meio do
pool, tag de constante inválida, índice de pool fora do intervalo, `attribute_length` maior que o
arquivo e major > 52 (por exemplo, um `.class` do JDK 21 sem `--release`, major 65), que deveria ser
recusado ou avisado, já que a especificação do trabalho é Java 2 a 8.

---

## 7. Comparação com `exemplo_JVM_Projeto_SB/`

`md5sum *.class` nos dois diretórios: **os 20 arquivos `.class` são idênticos** (mesmos nomes e mesmos
md5). `exemplo_JVM_Projeto_SB/` contém, além deles, um projeto de exemplo (`classfile.cpp`,
`disassembler.cpp`, `interpreter.cpp`, `jvm.cpp`, `leitor.cpp`, `Makefile` com `-std=c++11 -Wall -Wextra`,
binários `jvm`/`jvm.exe`/`*.o`). O `jvm.exe` desse diretório **não** é o mesmo binário que `cafebabe.class`.

| Arquivo | md5 |
|---|---|
| Belote.class | `c8771de039e0c9ed70a22432af773932` |
| cafebabe.class | `21f9f14f997ec64bc8f87049a6cda244` |
| Carta.class | `e607b4dea54e3881f8c64d693b40518d` |
| double_aritmetica.class | `d3ea2048abd4c90059f579f79fa7c040` |
| double_cast.class | `5da20317bd5912fc7088dce87bfc6a99` |
| double_logico.class | `d5c8ed35b2e1f4139404441ea5c35c01` |
| fatorial.class | `c34423e67289b28aaf6648e0dc69925c` |
| fibonacci.class | `2c3b424ca7d7cb68cebe81a5a6c05f83` |
| FibonacciRec.class | `ae95361669c90f0f8655ca86da369b77` |
| interface_test.class | `1f320948dcc2cd0074bee731d6d8b18e` |
| Jogador.class | `f80fd2babe8b63f3766b70f854dbbcee` |
| lookupswitch.class | `5e63d2e5bd18934befee517f09ddb1a7` |
| method_test.class | `a851f82d023e74667ad695e0f0500ec1` |
| multi.class | `6137b7294ff4df4da9ac184670511bf7` |
| soma_certo.class | `259752a9ae1122ebc20b2d9f5dbfd2dc` |
| soma_errado.class | `a11a86487a3826c536084ae2df2e2eb3` |
| Somar.class | `25155e40d86272a1fce8e52bdd7c2727` |
| tableswitch.class | `848eca254629eae93e6513db0875bf04` |
| vetor2.class | `f3cd4ef28f024e1080facaf9fd6e909a` |
| vetor_8.class | `e517bc9d1abe63cab84057ec29f9c8d4` |

---

## 8. Artefatos de referência

- `tests/reference/javap/<arquivo>.txt`: javap completo dos 20 arquivos (`cafebabe.txt` contém só o erro).
- `tests/reference/run/<arquivo>.txt`: execução com stdout, stderr e exit code, para os 20 arquivos.
- `tests/reference/run/<arquivo>.stdout`: stdout exato das 14 classes com `main`.
- `tests/reference/README.md`: comandos exatos e versões.
- `tests/reference/gerar_referencias.sh`: regenera `javap/` e `run/`.
