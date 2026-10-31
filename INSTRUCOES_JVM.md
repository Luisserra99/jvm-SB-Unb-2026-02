# Instruções da JVM: referência do grupo (JVM SE 8)

Referência gerada a partir do PDF do professor `intrucoes_jvm.pdf` ("Sumário das Instruções da JVM", slides 91 e 92) e da *The Java Virtual Machine Specification, Java SE 8 Edition* (cap. 4.9/4.10 para formatos e restrições, cap. 6 para a semântica e cap. 7 para a tabela de opcodes e as categorias). Projeto: leitor-exibidor de `.class` e interpretador JVM em C++11 (bytecode Java 2 a 8).

## Sumário

1. [Resumo: cores, legenda e contagens](#1-resumo-cores-legenda-e-contagens)
2. [Instruções por cor](#2-instruções-por-cor)
3. [Tabela completa de opcodes](#3-tabela-completa-de-opcodes)
4. [Notas para o disassembler (leitor-exibidor)](#4-notas-para-o-disassembler-leitor-exibidor)
5. [Notas para o interpretador (fase futura)](#5-notas-para-o-interpretador-fase-futura)

## 1. Resumo: cores, legenda e contagens

### 1.1 Como as cores foram identificadas

A cor de cada uma das 256 células foi determinada de três formas independentes. As três deram o mesmo resultado:

1. **Leitura visual** das duas páginas renderizadas, com recortes ampliados (200 dpi) da linha `5` (página 1) e das linhas `b` a `f` (página 2).
2. **Amostragem de pixels**: as páginas foram renderizadas com `pdftoppm -r 200`, as linhas da grade da tabela foram detectadas automaticamente (Python + Pillow) e, em cada célula, calculou-se a cor de fundo dominante, ignorando o texto preto. A cor dominante cobre 93% a 100% dos pixels de cada célula, e os quatro cantos de cada célula têm sempre a mesma cor.
3. **Objetos vetoriais do PDF**: os content streams foram descomprimidos e os preenchimentos (`r g b rg` + `re`/`f`) foram lidos. Só existem estas cores de preenchimento na tabela: `#FFFFCC`, `#FFFFFF`, `#FFC000`, `#F96A1B` e `#FF0000` (mais o azul `#08A1D9` e o laranja da decoração do slide). As faixas de retângulos coincidem com as células da amostragem.

Paleta encontrada:

| Cor | Hex | Células | Interpretação / status |
|---|---|---|---|
| creme (amarelo bem claro) | `#FFFFCC` | 119 (todas as da página 1, exceto `0x57`–`0x5F`) | fundo padrão da página 1: **implementar** |
| branco | `#FFFFFF` | 68 (página 2) | fundo padrão da página 2: **implementar** |
| **amarelo** (âmbar/ouro) | `#FFC000` | 14 | **NÃO implementar** |
| **vermelho** | `#FF0000` | 3 | **NÃO implementar**: são os 3 opcodes "em destaque", reservados (ver legenda) |
| laranja | `#F96A1B` | 52 | células vazias: `0xBA` e `0xCB`–`0xFD` (sem instrução no PDF) |

O creme `#FFFFCC` da página 1 não é o "amarelo" das células a não implementar: ele é o fundo de todas as instruções básicas (`iadd`, `iload` etc.). O amarelo é o tom âmbar `#FFC000`, bem mais saturado. Ele aparece em 9 células da página 1 e em 5 da página 2.

### 1.2 Legenda transcrita do PDF

O PDF tem um único texto explicativo, no rodapé do slide 92 (página 2):

> "Os três opcode em destaque são reservados pela Sun."

Os "três opcode em destaque" são as três células vermelhas: `0xCA breakpoint`, `0xFE impdep1` e `0xFF impdep2`. Os demais textos do PDF são o título "Sumário das Instruções da JVM" (nas duas páginas), os cabeçalhos `0`–`f` (nibble baixo, colunas) e `0`–`f` (nibble alto, linhas) e os números de slide 91 e 92. O PDF **não** explica o amarelo nem o laranja e **não** menciona categorias. A expressão "cat. 1 e 2" vem de `orientacoes_avaliacao_jvm.txt` ("Interpretar as instruções cat. 1 e 2") e, pela terminologia da JVMS (§2.11.1, Tabela 2.11.1-B), deve se referir às **categorias computacionais** 1 (int, float, reference, returnAddress) e 2 (long, double). Ver a seção 5.2.

### 1.3 Contagens

| Status | Quantidade |
|---|---|
| implementar (creme + branco) | 187 |
| NÃO implementar: amarelo | 14 |
| NÃO implementar: vermelho | 3 |
| `0xBA` (`invokedynamic`): célula laranja vazia, fora do PDF | 1 |
| `0xCB`–`0xFD`: laranja, não usados | 51 |
| **Total de células** | **256** |

Opcodes definidos na JVMS SE 8: 202 instruções (`0x00`–`0xC9`) + 3 reservados (`0xCA`, `0xFE`, `0xFF`) = 205. Dos 202, 187 estão marcados para implementar, 14 em amarelo e 1 (`invokedynamic`) não aparece no PDF.

Por categoria (JVMS cap. 7):

| Categoria | Faixa | Implementar | NÃO (amarelo) | NÃO (vermelho) | Fora do PDF |
|---|---|---|---|---|---|
| constantes | `0x00–0x14` | 21 | 0 | 0 | 0 |
| loads | `0x15–0x35` | 33 | 0 | 0 | 0 |
| stores | `0x36–0x56` | 33 | 0 | 0 | 0 |
| pilha | `0x57–0x5F` | 0 | 9 | 0 | 0 |
| aritmética | `0x60–0x84` | 37 | 0 | 0 | 0 |
| conversões | `0x85–0x93` | 15 | 0 | 0 | 0 |
| comparações | `0x94–0xA6` | 19 | 0 | 0 | 0 |
| controle | `0xA7–0xB1` | 11 | 0 | 0 | 0 |
| referências/objetos | `0xB2–0xC3` | 12 | 5 | 0 | 1 |
| estendidas | `0xC4–0xC9` | 6 | 0 | 0 | 0 |
| reservadas | `0xCA, 0xFE, 0xFF` | 0 | 0 | 3 | 0 |

### 1.4 Atenção: o amarelo inclui instruções que o javac gera com frequência

A marcação amarela inclui `dup`, `pop`, `dup2`, `athrow`, `checkcast` e `instanceof`. Implicações práticas:

- `new X()` sempre compila para `new` / **`dup`** / `invokespecial <init>`. A concatenação de strings do Java 8 (`new StringBuilder` / **`dup`** / ...) também usa `dup`. Uma chamada cujo retorno é descartado gera **`pop`**.
- Nos `.class` de exemplo do professor (`exemplos_leitor_bytecode/`) aparecem `dup` em 7 arquivos (Belote, Carta, Jogador, interface_test, method_test, vetor2, vetor_8), `dup2` em 2 (vetor2, vetor_8) e `pop` em 1 (Belote). Nenhum usa `athrow`, `checkcast`, `instanceof`, `monitorenter`/`monitorexit`, `invokedynamic`, `wide` ou `jsr`/`ret`.
- `orientacoes_avaliacao_jvm.txt` exige "objetos, tratamento de exceções, herança, polimorfismo". Isso normalmente pede `dup` (objetos), `athrow` (exceções lançadas pelo programa) e `checkcast`/`instanceof` (casts e polimorfismo).

**Recomendação:** confirmar com o professor se o amarelo quer dizer "não precisa implementar" ou se tem outro significado. Mesmo que o amarelo não seja exigido, `pop` e `dup` custam pouco e são quase obrigatórios para rodar os exemplos com objetos. **O leitor-exibidor precisa decodificar e exibir todos os opcodes, inclusive os amarelos e `invokedynamic`.**

## 2. Instruções por cor

### 2.1 Vermelho (`#FF0000`): NÃO implementar (3)

| Opcode | Dec | Mnemônico | Observação |
|---|---|---|---|
| `0xCA` | 202 | `breakpoint` | reservado ("em destaque", legenda do slide 92); não pode aparecer num `.class` válido |
| `0xFE` | 254 | `impdep1` | reservado ("em destaque", legenda do slide 92); não pode aparecer num `.class` válido |
| `0xFF` | 255 | `impdep2` | reservado ("em destaque", legenda do slide 92); não pode aparecer num `.class` válido |

### 2.2 Amarelo (`#FFC000`): NÃO implementar (14)

| Opcode | Dec | Mnemônico | Categoria | Grafia no PDF |
|---|---|---|---|---|
| `0x57` | 87 | `pop` | pilha | pop |
| `0x58` | 88 | `pop2` | pilha | pop2 |
| `0x59` | 89 | `dup` | pilha | dup |
| `0x5A` | 90 | `dup_x1` | pilha | dup_x1 |
| `0x5B` | 91 | `dup_x2` | pilha | dup_x2 |
| `0x5C` | 92 | `dup2` | pilha | dup2 |
| `0x5D` | 93 | `dup2_x1` | pilha | dup2_x1 |
| `0x5E` | 94 | `dup2_x2` | pilha | dup2_x2 |
| `0x5F` | 95 | `swap` | pilha | swap |
| `0xBF` | 191 | `athrow` | referências/objetos | athrow |
| `0xC0` | 192 | `checkcast` | referências/objetos | check cast |
| `0xC1` | 193 | `instanceof` | referências/objetos | instance of |
| `0xC2` | 194 | `monitorenter` | referências/objetos | monitor enter |
| `0xC3` | 195 | `monitorexit` | referências/objetos | monitor exit |

### 2.3 Laranja (`#F96A1B`): células vazias, sem instrução no PDF (52)

| Opcode | Dec | Na JVMS SE 8 | Observação |
|---|---|---|---|
| `0xBA` | 186 | `invokedynamic` | O slide segue a tabela antiga (JVMS 2ª ed., em que 186 era `xxxunusedxxx`). `invokedynamic` existe a partir do Java 7 (classfile ≥ 51) e aparece no Java 8 com lambdas. **O leitor-exibidor deve decodificá-lo** (5 bytes); interpretá-lo não é exigido. |
| `0xCB`–`0xFD` | 203–253 | não atribuídos | 51 opcodes inválidos; um `.class` válido nunca os contém. O leitor deve reportar "opcode inválido". |

### 2.4 Creme (`#FFFFCC`, página 1) e branco (`#FFFFFF`, página 2): implementar (187)

Todos os opcodes de `0x00` a `0xC9`, exceto os 14 amarelos e `0xBA`. Faixas:

- Creme (página 1): `0x00`–`0x56`, `0x60`–`0x7F` (119 instruções).
- Branco (página 2): `0x80`–`0xB9`, `0xBB`–`0xBE`, `0xC4`–`0xC9` (68 instruções).

## 3. Tabela completa de opcodes

### 3.1 Convenções

- **Operandos**: bytes que vêm depois do opcode no `code[]`, sempre **big-endian**. `u1`/`u2` = sem sinal; `s1`/`s2`/`s4` = com sinal (complemento de 2).
- **Pilha**: `antes → depois`, com o topo à direita; o restante da pilha (`...`) é omitido. `ref` = referência, `arrayref` = referência a array. `cat1`/`cat2` = categoria computacional (long e double são cat. 2). "sem alteração" = a instrução não mexe na pilha.
- **Desvios**: `offset` é somado ao endereço do **próprio opcode** do desvio (não ao endereço da instrução seguinte). `pc` = índice do opcode no `code[]` do método.
- **Status no PDF**: derivado da cor medida de cada célula (seção 1.1).

### 3.2 Divergências entre o PDF e a especificação

As posições (opcode) das 201 instruções que aparecem no PDF batem com a JVMS SE 8 (a 202ª, `invokedynamic`, não aparece). As diferenças de grafia são estas (a tabela abaixo usa a grafia oficial, em minúsculas):

| Opcode | No PDF | Oficial | Tipo |
|---|---|---|---|
| `0x11` | Sipush | `sipush` | letra inicial maiúscula |
| `0x31` | Daload | `daload` | letra inicial maiúscula |
| `0x51` | Fastore | `fastore` | letra inicial maiúscula |
| `0x91` | I2b | `i2b` | `I` maiúsculo no lugar de `i` |
| `0xA5` | if_acmp eg | `if_acmpeq` | erro de digitação (`eg` em vez de `eq`) |
| `0xB1` | Return | `return` | letra inicial maiúscula |
| `0xBA` | (célula vazia, laranja) | `invokedynamic` | instrução do Java 7+ ausente na tabela antiga |

Muitos nomes aparecem quebrados em duas linhas no slide ("aconst_ / null", "get / static", "table / switch", "invokein / terface", "multi / anew / array", "ifnon / null", "break / point", "impdep / 1" etc.). Isso é só diagramação, não divergência.

### 3.3 Tabela

| Opcode (hex / dec) | Mnemônico | Categoria | Operandos | Pilha (antes → depois) | Modo de execução | Constant pool? | Status no PDF |
|---|---|---|---|---|---|---|---|
| `0x00` / 0 | `nop` | constantes | — (0 bytes) | sem alteração | Não faz nada; pc avança 1. | não | implementar |
| `0x01` / 1 | `aconst_null` | constantes | — (0 bytes) | → ref(null) | Empilha a referência `null`. | não | implementar |
| `0x02` / 2 | `iconst_m1` | constantes | — (0 bytes) | → int | Empilha o int −1. | não | implementar |
| `0x03` / 3 | `iconst_0` | constantes | — (0 bytes) | → int | Empilha o int 0. | não | implementar |
| `0x04` / 4 | `iconst_1` | constantes | — (0 bytes) | → int | Empilha o int 1. | não | implementar |
| `0x05` / 5 | `iconst_2` | constantes | — (0 bytes) | → int | Empilha o int 2. | não | implementar |
| `0x06` / 6 | `iconst_3` | constantes | — (0 bytes) | → int | Empilha o int 3. | não | implementar |
| `0x07` / 7 | `iconst_4` | constantes | — (0 bytes) | → int | Empilha o int 4. | não | implementar |
| `0x08` / 8 | `iconst_5` | constantes | — (0 bytes) | → int | Empilha o int 5. | não | implementar |
| `0x09` / 9 | `lconst_0` | constantes | — (0 bytes) | → long | Empilha o long 0 (cat. 2). | não | implementar |
| `0x0A` / 10 | `lconst_1` | constantes | — (0 bytes) | → long | Empilha o long 1 (cat. 2). | não | implementar |
| `0x0B` / 11 | `fconst_0` | constantes | — (0 bytes) | → float | Empilha o float 0.0. | não | implementar |
| `0x0C` / 12 | `fconst_1` | constantes | — (0 bytes) | → float | Empilha o float 1.0. | não | implementar |
| `0x0D` / 13 | `fconst_2` | constantes | — (0 bytes) | → float | Empilha o float 2.0. | não | implementar |
| `0x0E` / 14 | `dconst_0` | constantes | — (0 bytes) | → double | Empilha o double 0.0 (cat. 2). | não | implementar |
| `0x0F` / 15 | `dconst_1` | constantes | — (0 bytes) | → double | Empilha o double 1.0 (cat. 2). | não | implementar |
| `0x10` / 16 | `bipush` | constantes | 1 byte: `s1 byte com sinal` (−128..127) | → int | Estende o byte com sinal para int e empilha. | não | implementar |
| `0x11` / 17 | `sipush` (PDF: "Sipush") | constantes | 2 bytes: `s2` = (byte1<<8) \| byte2, com sinal (−32768..32767) | → int | Estende o short com sinal para int e empilha. | não | implementar |
| `0x12` / 18 | `ldc` | constantes | 1 byte: `u1 índice no constant pool` → constante de cat. 1 | → valor (cat. 1) | Empilha a constante: int (Integer), float (Float), referência a String interned (String), referência a Class (Class, classfile ≥ 49), MethodType/MethodHandle (classfile ≥ 51). | sim: CONSTANT_Integer, CONSTANT_Float, CONSTANT_String, CONSTANT_Class, CONSTANT_MethodType, CONSTANT_MethodHandle | implementar |
| `0x13` / 19 | `ldc_w` | constantes | 2 bytes: `u2 índice no constant pool` → constante de cat. 1 | → valor (cat. 1) | Igual a `ldc`, mas com índice de 16 bits (usado quando o índice > 255). | sim: CONSTANT_Integer, CONSTANT_Float, CONSTANT_String, CONSTANT_Class, CONSTANT_MethodType, CONSTANT_MethodHandle | implementar |
| `0x14` / 20 | `ldc2_w` | constantes | 2 bytes: `u2 índice no constant pool` → CONSTANT_Long ou CONSTANT_Double | → long ou double | Empilha a constante de cat. 2 (long/double). Não existe `ldc2` com índice u1. | sim: CONSTANT_Long, CONSTANT_Double | implementar |
| `0x15` / 21 | `iload` | loads | 1 byte: `u1 índice de variável local` (com `wide`: `u2`) | → int | Empilha a variável local[índice] do tipo int. | não | implementar |
| `0x16` / 22 | `lload` | loads | 1 byte: `u1 índice de variável local` (com `wide`: `u2`) | → long | Empilha a variável local[índice] do tipo long (cat. 2: lê local[n] e local[n+1]). | não | implementar |
| `0x17` / 23 | `fload` | loads | 1 byte: `u1 índice de variável local` (com `wide`: `u2`) | → float | Empilha a variável local[índice] do tipo float. | não | implementar |
| `0x18` / 24 | `dload` | loads | 1 byte: `u1 índice de variável local` (com `wide`: `u2`) | → double | Empilha a variável local[índice] do tipo double (cat. 2: lê local[n] e local[n+1]). | não | implementar |
| `0x19` / 25 | `aload` | loads | 1 byte: `u1 índice de variável local` (com `wide`: `u2`) | → ref | Empilha a variável local[índice] do tipo referência (não pode carregar returnAddress). | não | implementar |
| `0x1A` / 26 | `iload_0` | loads | — (0 bytes) | → int | Empilha local[0] (int). Forma curta de `iload 0`. | não | implementar |
| `0x1B` / 27 | `iload_1` | loads | — (0 bytes) | → int | Empilha local[1] (int). Forma curta de `iload 1`. | não | implementar |
| `0x1C` / 28 | `iload_2` | loads | — (0 bytes) | → int | Empilha local[2] (int). Forma curta de `iload 2`. | não | implementar |
| `0x1D` / 29 | `iload_3` | loads | — (0 bytes) | → int | Empilha local[3] (int). Forma curta de `iload 3`. | não | implementar |
| `0x1E` / 30 | `lload_0` | loads | — (0 bytes) | → long | Empilha local[0] e local[1] (cat. 2) (long). Forma curta de `lload 0`. | não | implementar |
| `0x1F` / 31 | `lload_1` | loads | — (0 bytes) | → long | Empilha local[1] e local[2] (cat. 2) (long). Forma curta de `lload 1`. | não | implementar |
| `0x20` / 32 | `lload_2` | loads | — (0 bytes) | → long | Empilha local[2] e local[3] (cat. 2) (long). Forma curta de `lload 2`. | não | implementar |
| `0x21` / 33 | `lload_3` | loads | — (0 bytes) | → long | Empilha local[3] e local[4] (cat. 2) (long). Forma curta de `lload 3`. | não | implementar |
| `0x22` / 34 | `fload_0` | loads | — (0 bytes) | → float | Empilha local[0] (float). Forma curta de `fload 0`. | não | implementar |
| `0x23` / 35 | `fload_1` | loads | — (0 bytes) | → float | Empilha local[1] (float). Forma curta de `fload 1`. | não | implementar |
| `0x24` / 36 | `fload_2` | loads | — (0 bytes) | → float | Empilha local[2] (float). Forma curta de `fload 2`. | não | implementar |
| `0x25` / 37 | `fload_3` | loads | — (0 bytes) | → float | Empilha local[3] (float). Forma curta de `fload 3`. | não | implementar |
| `0x26` / 38 | `dload_0` | loads | — (0 bytes) | → double | Empilha local[0] e local[1] (cat. 2) (double). Forma curta de `dload 0`. | não | implementar |
| `0x27` / 39 | `dload_1` | loads | — (0 bytes) | → double | Empilha local[1] e local[2] (cat. 2) (double). Forma curta de `dload 1`. | não | implementar |
| `0x28` / 40 | `dload_2` | loads | — (0 bytes) | → double | Empilha local[2] e local[3] (cat. 2) (double). Forma curta de `dload 2`. | não | implementar |
| `0x29` / 41 | `dload_3` | loads | — (0 bytes) | → double | Empilha local[3] e local[4] (cat. 2) (double). Forma curta de `dload 3`. | não | implementar |
| `0x2A` / 42 | `aload_0` | loads | — (0 bytes) | → ref | Empilha local[0] (referência). Forma curta de `aload 0`. | não | implementar |
| `0x2B` / 43 | `aload_1` | loads | — (0 bytes) | → ref | Empilha local[1] (referência). Forma curta de `aload 1`. | não | implementar |
| `0x2C` / 44 | `aload_2` | loads | — (0 bytes) | → ref | Empilha local[2] (referência). Forma curta de `aload 2`. | não | implementar |
| `0x2D` / 45 | `aload_3` | loads | — (0 bytes) | → ref | Empilha local[3] (referência). Forma curta de `aload 3`. | não | implementar |
| `0x2E` / 46 | `iaload` | loads | — (0 bytes) | arrayref, índice:int → int | Empilha arrayref[índice] de um array de int. Exceções: NullPointerException (arrayref nulo), ArrayIndexOutOfBoundsException. | não | implementar |
| `0x2F` / 47 | `laload` | loads | — (0 bytes) | arrayref, índice:int → long | Empilha arrayref[índice] de um array de long. Exceções: NullPointerException (arrayref nulo), ArrayIndexOutOfBoundsException. | não | implementar |
| `0x30` / 48 | `faload` | loads | — (0 bytes) | arrayref, índice:int → float | Empilha arrayref[índice] de um array de float. Exceções: NullPointerException (arrayref nulo), ArrayIndexOutOfBoundsException. | não | implementar |
| `0x31` / 49 | `daload` (PDF: "Daload") | loads | — (0 bytes) | arrayref, índice:int → double | Empilha arrayref[índice] de um array de double. Exceções: NullPointerException (arrayref nulo), ArrayIndexOutOfBoundsException. | não | implementar |
| `0x32` / 50 | `aaload` | loads | — (0 bytes) | arrayref, índice:int → ref | Empilha arrayref[índice] de um array de referência. Exceções: NullPointerException (arrayref nulo), ArrayIndexOutOfBoundsException. | não | implementar |
| `0x33` / 51 | `baload` | loads | — (0 bytes) | arrayref, índice:int → int | Empilha arrayref[índice] de um array de byte/boolean. O byte é estendido com sinal para int (também usado para boolean[]). Exceções: NullPointerException (arrayref nulo), ArrayIndexOutOfBoundsException. | não | implementar |
| `0x34` / 52 | `caload` | loads | — (0 bytes) | arrayref, índice:int → int | Empilha arrayref[índice] de um array de char. O char é estendido com zeros para int. Exceções: NullPointerException (arrayref nulo), ArrayIndexOutOfBoundsException. | não | implementar |
| `0x35` / 53 | `saload` | loads | — (0 bytes) | arrayref, índice:int → int | Empilha arrayref[índice] de um array de short. O short é estendido com sinal para int. Exceções: NullPointerException (arrayref nulo), ArrayIndexOutOfBoundsException. | não | implementar |
| `0x36` / 54 | `istore` | stores | 1 byte: `u1 índice de variável local` (com `wide`: `u2`) | int → | Desempilha um int e grava em local[índice]. | não | implementar |
| `0x37` / 55 | `lstore` | stores | 1 byte: `u1 índice de variável local` (com `wide`: `u2`) | long → | Desempilha um long e grava em local[índice] (cat. 2: grava local[n] e local[n+1]). | não | implementar |
| `0x38` / 56 | `fstore` | stores | 1 byte: `u1 índice de variável local` (com `wide`: `u2`) | float → | Desempilha um float e grava em local[índice]. | não | implementar |
| `0x39` / 57 | `dstore` | stores | 1 byte: `u1 índice de variável local` (com `wide`: `u2`) | double → | Desempilha um double e grava em local[índice] (cat. 2: grava local[n] e local[n+1]). | não | implementar |
| `0x3A` / 58 | `astore` | stores | 1 byte: `u1 índice de variável local` (com `wide`: `u2`) | ref → | Desempilha um referência e grava em local[índice] (aceita referência ou returnAddress, usado com jsr/ret). | não | implementar |
| `0x3B` / 59 | `istore_0` | stores | — (0 bytes) | int → | Desempilha int e grava em local[0]. Forma curta de `istore 0`. | não | implementar |
| `0x3C` / 60 | `istore_1` | stores | — (0 bytes) | int → | Desempilha int e grava em local[1]. Forma curta de `istore 1`. | não | implementar |
| `0x3D` / 61 | `istore_2` | stores | — (0 bytes) | int → | Desempilha int e grava em local[2]. Forma curta de `istore 2`. | não | implementar |
| `0x3E` / 62 | `istore_3` | stores | — (0 bytes) | int → | Desempilha int e grava em local[3]. Forma curta de `istore 3`. | não | implementar |
| `0x3F` / 63 | `lstore_0` | stores | — (0 bytes) | long → | Desempilha long e grava em local[0] e local[1] (cat. 2). Forma curta de `lstore 0`. | não | implementar |
| `0x40` / 64 | `lstore_1` | stores | — (0 bytes) | long → | Desempilha long e grava em local[1] e local[2] (cat. 2). Forma curta de `lstore 1`. | não | implementar |
| `0x41` / 65 | `lstore_2` | stores | — (0 bytes) | long → | Desempilha long e grava em local[2] e local[3] (cat. 2). Forma curta de `lstore 2`. | não | implementar |
| `0x42` / 66 | `lstore_3` | stores | — (0 bytes) | long → | Desempilha long e grava em local[3] e local[4] (cat. 2). Forma curta de `lstore 3`. | não | implementar |
| `0x43` / 67 | `fstore_0` | stores | — (0 bytes) | float → | Desempilha float e grava em local[0]. Forma curta de `fstore 0`. | não | implementar |
| `0x44` / 68 | `fstore_1` | stores | — (0 bytes) | float → | Desempilha float e grava em local[1]. Forma curta de `fstore 1`. | não | implementar |
| `0x45` / 69 | `fstore_2` | stores | — (0 bytes) | float → | Desempilha float e grava em local[2]. Forma curta de `fstore 2`. | não | implementar |
| `0x46` / 70 | `fstore_3` | stores | — (0 bytes) | float → | Desempilha float e grava em local[3]. Forma curta de `fstore 3`. | não | implementar |
| `0x47` / 71 | `dstore_0` | stores | — (0 bytes) | double → | Desempilha double e grava em local[0] e local[1] (cat. 2). Forma curta de `dstore 0`. | não | implementar |
| `0x48` / 72 | `dstore_1` | stores | — (0 bytes) | double → | Desempilha double e grava em local[1] e local[2] (cat. 2). Forma curta de `dstore 1`. | não | implementar |
| `0x49` / 73 | `dstore_2` | stores | — (0 bytes) | double → | Desempilha double e grava em local[2] e local[3] (cat. 2). Forma curta de `dstore 2`. | não | implementar |
| `0x4A` / 74 | `dstore_3` | stores | — (0 bytes) | double → | Desempilha double e grava em local[3] e local[4] (cat. 2). Forma curta de `dstore 3`. | não | implementar |
| `0x4B` / 75 | `astore_0` | stores | — (0 bytes) | ref → | Desempilha referência e grava em local[0]. Forma curta de `astore 0`. | não | implementar |
| `0x4C` / 76 | `astore_1` | stores | — (0 bytes) | ref → | Desempilha referência e grava em local[1]. Forma curta de `astore 1`. | não | implementar |
| `0x4D` / 77 | `astore_2` | stores | — (0 bytes) | ref → | Desempilha referência e grava em local[2]. Forma curta de `astore 2`. | não | implementar |
| `0x4E` / 78 | `astore_3` | stores | — (0 bytes) | ref → | Desempilha referência e grava em local[3]. Forma curta de `astore 3`. | não | implementar |
| `0x4F` / 79 | `iastore` | stores | — (0 bytes) | arrayref, índice:int, valor:int → | arrayref[índice] ← valor (array de int). Exceções: NullPointerException, ArrayIndexOutOfBoundsException. | não | implementar |
| `0x50` / 80 | `lastore` | stores | — (0 bytes) | arrayref, índice:int, valor:long → | arrayref[índice] ← valor (array de long). Exceções: NullPointerException, ArrayIndexOutOfBoundsException. | não | implementar |
| `0x51` / 81 | `fastore` (PDF: "Fastore") | stores | — (0 bytes) | arrayref, índice:int, valor:float → | arrayref[índice] ← valor (array de float). Exceções: NullPointerException, ArrayIndexOutOfBoundsException. | não | implementar |
| `0x52` / 82 | `dastore` | stores | — (0 bytes) | arrayref, índice:int, valor:double → | arrayref[índice] ← valor (array de double). Exceções: NullPointerException, ArrayIndexOutOfBoundsException. | não | implementar |
| `0x53` / 83 | `aastore` | stores | — (0 bytes) | arrayref, índice:int, valor:ref → | arrayref[índice] ← valor (array de referência). ArrayStoreException se o tipo do valor não for compatível com o tipo dos componentes. Exceções: NullPointerException, ArrayIndexOutOfBoundsException. | não | implementar |
| `0x54` / 84 | `bastore` | stores | — (0 bytes) | arrayref, índice:int, valor:int → | arrayref[índice] ← valor (array de byte/boolean). Trunca o int para 8 bits (também usado para boolean[]). Exceções: NullPointerException, ArrayIndexOutOfBoundsException. | não | implementar |
| `0x55` / 85 | `castore` | stores | — (0 bytes) | arrayref, índice:int, valor:int → | arrayref[índice] ← valor (array de char). Trunca o int para 16 bits (char). Exceções: NullPointerException, ArrayIndexOutOfBoundsException. | não | implementar |
| `0x56` / 86 | `sastore` | stores | — (0 bytes) | arrayref, índice:int, valor:int → | arrayref[índice] ← valor (array de short). Trunca o int para 16 bits (short). Exceções: NullPointerException, ArrayIndexOutOfBoundsException. | não | implementar |
| `0x57` / 87 | `pop` | pilha | — (0 bytes) | v(cat1) → | Descarta o valor do topo (deve ser cat. 1). | não | **NÃO implementar (amarelo)** |
| `0x58` / 88 | `pop2` | pilha | — (0 bytes) | forma 1: v2(cat1), v1(cat1) → ; forma 2: v1(cat2) → | Descarta dois valores de cat. 1 ou um valor de cat. 2 do topo. | não | **NÃO implementar (amarelo)** |
| `0x59` / 89 | `dup` | pilha | — (0 bytes) | v(cat1) → v, v | Duplica o topo (cat. 1). Usado no idioma `new; dup; invokespecial <init>`. | não | **NÃO implementar (amarelo)** |
| `0x5A` / 90 | `dup_x1` | pilha | — (0 bytes) | v2, v1 → v1, v2, v1 (todos cat1) | Duplica o topo e insere a cópia dois valores abaixo. | não | **NÃO implementar (amarelo)** |
| `0x5B` / 91 | `dup_x2` | pilha | — (0 bytes) | forma 1: v3, v2, v1 → v1, v3, v2, v1 (todos cat1); forma 2: v2(cat2), v1(cat1) → v1, v2, v1 | Duplica o topo e insere a cópia três (ou dois, se v2 é cat. 2) valores abaixo. | não | **NÃO implementar (amarelo)** |
| `0x5C` / 92 | `dup2` | pilha | — (0 bytes) | forma 1: v2, v1 → v2, v1, v2, v1 (cat1); forma 2: v1(cat2) → v1, v1 | Duplica os dois valores de cat. 1 do topo, ou o único valor de cat. 2. | não | **NÃO implementar (amarelo)** |
| `0x5D` / 93 | `dup2_x1` | pilha | — (0 bytes) | forma 1: v3, v2, v1 → v2, v1, v3, v2, v1 (cat1); forma 2: v2(cat1), v1(cat2) → v1, v2, v1 | Duplica um ou dois valores do topo e insere a cópia abaixo do valor seguinte. | não | **NÃO implementar (amarelo)** |
| `0x5E` / 94 | `dup2_x2` | pilha | — (0 bytes) | f1: v4, v3, v2, v1 → v2, v1, v4, v3, v2, v1 (todos cat1); f2: v3, v2 (cat1), v1(cat2) → v1, v3, v2, v1; f3: v3(cat2), v2, v1 (cat1) → v2, v1, v3, v2, v1; f4: v2(cat2), v1(cat2) → v1, v2, v1 | Duplica um ou dois valores do topo e insere a cópia dois ou três valores abaixo (4 formas, conforme as categorias). | não | **NÃO implementar (amarelo)** |
| `0x5F` / 95 | `swap` | pilha | — (0 bytes) | v2, v1 → v1, v2 (cat1) | Troca os dois valores do topo (ambos cat. 1; não existe swap para cat. 2). | não | **NÃO implementar (amarelo)** |
| `0x60` / 96 | `iadd` | aritmética | — (0 bytes) | v1:int, v2:int → int | r = v1 + v2 em complemento de 2 (int); overflow dá a volta silenciosamente. | não | implementar |
| `0x61` / 97 | `ladd` | aritmética | — (0 bytes) | v1:long, v2:long → long | r = v1 + v2 em complemento de 2 (long); overflow dá a volta silenciosamente. | não | implementar |
| `0x62` / 98 | `fadd` | aritmética | — (0 bytes) | v1:float, v2:float → float | r = v1 + v2 em IEEE 754 (float), arredondamento ao mais próximo; NaN se algum operando for NaN. | não | implementar |
| `0x63` / 99 | `dadd` | aritmética | — (0 bytes) | v1:double, v2:double → double | r = v1 + v2 em IEEE 754 (double), arredondamento ao mais próximo; NaN se algum operando for NaN. | não | implementar |
| `0x64` / 100 | `isub` | aritmética | — (0 bytes) | v1:int, v2:int → int | r = v1 − v2 (int, v2 é o topo); overflow dá a volta silenciosamente. | não | implementar |
| `0x65` / 101 | `lsub` | aritmética | — (0 bytes) | v1:long, v2:long → long | r = v1 − v2 (long, v2 é o topo); overflow dá a volta silenciosamente. | não | implementar |
| `0x66` / 102 | `fsub` | aritmética | — (0 bytes) | v1:float, v2:float → float | r = v1 − v2 (float, v2 é o topo), IEEE 754. | não | implementar |
| `0x67` / 103 | `dsub` | aritmética | — (0 bytes) | v1:double, v2:double → double | r = v1 − v2 (double, v2 é o topo), IEEE 754. | não | implementar |
| `0x68` / 104 | `imul` | aritmética | — (0 bytes) | v1:int, v2:int → int | r = v1 × v2 (int); mantém os bits baixos do produto (overflow silencioso). | não | implementar |
| `0x69` / 105 | `lmul` | aritmética | — (0 bytes) | v1:long, v2:long → long | r = v1 × v2 (long); mantém os bits baixos do produto (overflow silencioso). | não | implementar |
| `0x6A` / 106 | `fmul` | aritmética | — (0 bytes) | v1:float, v2:float → float | r = v1 × v2 (float), IEEE 754. | não | implementar |
| `0x6B` / 107 | `dmul` | aritmética | — (0 bytes) | v1:double, v2:double → double | r = v1 × v2 (double), IEEE 754. | não | implementar |
| `0x6C` / 108 | `idiv` | aritmética | — (0 bytes) | v1:int, v2:int → int | r = v1 / v2 (int) truncado em direção a zero. v2 == 0 → ArithmeticException. MIN_VALUE / −1 = MIN_VALUE (em C++ isso é UB: tratar à parte). | não | implementar |
| `0x6D` / 109 | `ldiv` | aritmética | — (0 bytes) | v1:long, v2:long → long | r = v1 / v2 (long) truncado em direção a zero. v2 == 0 → ArithmeticException. MIN_VALUE / −1 = MIN_VALUE (em C++ isso é UB: tratar à parte). | não | implementar |
| `0x6E` / 110 | `fdiv` | aritmética | — (0 bytes) | v1:float, v2:float → float | r = v1 / v2 (float), IEEE 754; divisão por zero dá ±Infinity ou NaN (sem exceção). | não | implementar |
| `0x6F` / 111 | `ddiv` | aritmética | — (0 bytes) | v1:double, v2:double → double | r = v1 / v2 (double), IEEE 754; divisão por zero dá ±Infinity ou NaN (sem exceção). | não | implementar |
| `0x70` / 112 | `irem` | aritmética | — (0 bytes) | v1:int, v2:int → int | r = v1 − (v1 / v2) × v2 (int); sinal de v1. v2 == 0 → ArithmeticException. MIN_VALUE % −1 = 0 (UB em C++: tratar à parte). | não | implementar |
| `0x71` / 113 | `lrem` | aritmética | — (0 bytes) | v1:long, v2:long → long | r = v1 − (v1 / v2) × v2 (long); sinal de v1. v2 == 0 → ArithmeticException. MIN_VALUE % −1 = 0 (UB em C++: tratar à parte). | não | implementar |
| `0x72` / 114 | `frem` | aritmética | — (0 bytes) | v1:float, v2:float → float | r = resto truncado como `fmod` do C (float); NÃO é o remainder IEEE. v2 == 0 → NaN. | não | implementar |
| `0x73` / 115 | `drem` | aritmética | — (0 bytes) | v1:double, v2:double → double | r = resto truncado como `fmod` do C (double); NÃO é o remainder IEEE. v2 == 0 → NaN. | não | implementar |
| `0x74` / 116 | `ineg` | aritmética | — (0 bytes) | v:int → int | r = −v (int); para MIN_VALUE o resultado é o próprio MIN_VALUE. | não | implementar |
| `0x75` / 117 | `lneg` | aritmética | — (0 bytes) | v:long → long | r = −v (long); para MIN_VALUE o resultado é o próprio MIN_VALUE. | não | implementar |
| `0x76` / 118 | `fneg` | aritmética | — (0 bytes) | v:float → float | r = −v (float); inverte o bit de sinal (−0.0 ↔ 0.0; NaN continua NaN). | não | implementar |
| `0x77` / 119 | `dneg` | aritmética | — (0 bytes) | v:double → double | r = −v (double); inverte o bit de sinal (−0.0 ↔ 0.0; NaN continua NaN). | não | implementar |
| `0x78` / 120 | `ishl` | aritmética | — (0 bytes) | v1:int, v2:int → int | r = v1 << (v2 & 0x1F). | não | implementar |
| `0x79` / 121 | `lshl` | aritmética | — (0 bytes) | v1:long, v2:int → long | r = v1 << (v2 & 0x3F). O deslocamento é int (cat. 1). | não | implementar |
| `0x7A` / 122 | `ishr` | aritmética | — (0 bytes) | v1:int, v2:int → int | r = v1 >> (v2 & 0x1F), deslocamento aritmético (estende o sinal). | não | implementar |
| `0x7B` / 123 | `lshr` | aritmética | — (0 bytes) | v1:long, v2:int → long | r = v1 >> (v2 & 0x3F), deslocamento aritmético. | não | implementar |
| `0x7C` / 124 | `iushr` | aritmética | — (0 bytes) | v1:int, v2:int → int | r = v1 >>> (v2 & 0x1F), deslocamento lógico (entra zero); em C++ use `uint32_t`. | não | implementar |
| `0x7D` / 125 | `lushr` | aritmética | — (0 bytes) | v1:long, v2:int → long | r = v1 >>> (v2 & 0x3F), deslocamento lógico; em C++ use `uint64_t`. | não | implementar |
| `0x7E` / 126 | `iand` | aritmética | — (0 bytes) | v1:int, v2:int → int | r = v1 & v2 (E bit a bit). | não | implementar |
| `0x7F` / 127 | `land` | aritmética | — (0 bytes) | v1:long, v2:long → long | r = v1 & v2 (E bit a bit). | não | implementar |
| `0x80` / 128 | `ior` | aritmética | — (0 bytes) | v1:int, v2:int → int | r = v1 OU v2 (bit a bit). | não | implementar |
| `0x81` / 129 | `lor` | aritmética | — (0 bytes) | v1:long, v2:long → long | r = v1 OU v2 (bit a bit). | não | implementar |
| `0x82` / 130 | `ixor` | aritmética | — (0 bytes) | v1:int, v2:int → int | r = v1 ^ v2 (OU exclusivo bit a bit). | não | implementar |
| `0x83` / 131 | `lxor` | aritmética | — (0 bytes) | v1:long, v2:long → long | r = v1 ^ v2 (OU exclusivo bit a bit). | não | implementar |
| `0x84` / 132 | `iinc` | aritmética | 2 bytes: `u1 índice de variável local`, `s1 constante com sinal` (com `wide`: `u2` índice, `s2` constante) | sem alteração | local[índice] (int) += constante estendida com sinal. Não usa a pilha. | não | implementar |
| `0x85` / 133 | `i2l` | conversões | — (0 bytes) | v:int → long | Estende o int com sinal para long (exato). | não | implementar |
| `0x86` / 134 | `i2f` | conversões | — (0 bytes) | v:int → float | Converte para float com arredondamento ao mais próximo (pode perder precisão). | não | implementar |
| `0x87` / 135 | `i2d` | conversões | — (0 bytes) | v:int → double | Converte para double (exato). | não | implementar |
| `0x88` / 136 | `l2i` | conversões | — (0 bytes) | v:long → int | Mantém os 32 bits menos significativos (pode trocar sinal/magnitude). | não | implementar |
| `0x89` / 137 | `l2f` | conversões | — (0 bytes) | v:long → float | Converte para float, arredondamento ao mais próximo. | não | implementar |
| `0x8A` / 138 | `l2d` | conversões | — (0 bytes) | v:long → double | Converte para double, arredondamento ao mais próximo. | não | implementar |
| `0x8B` / 139 | `f2i` | conversões | — (0 bytes) | v:float → int | NaN → 0; senão trunca em direção a zero; satura em Integer.MIN_VALUE/MAX_VALUE (em C++ o cast fora da faixa é UB: tratar à parte). | não | implementar |
| `0x8C` / 140 | `f2l` | conversões | — (0 bytes) | v:float → long | NaN → 0; trunca em direção a zero; satura em Long.MIN_VALUE/MAX_VALUE. | não | implementar |
| `0x8D` / 141 | `f2d` | conversões | — (0 bytes) | v:float → double | Converte para double (exato). | não | implementar |
| `0x8E` / 142 | `d2i` | conversões | — (0 bytes) | v:double → int | NaN → 0; trunca em direção a zero; satura em Integer.MIN_VALUE/MAX_VALUE. | não | implementar |
| `0x8F` / 143 | `d2l` | conversões | — (0 bytes) | v:double → long | NaN → 0; trunca em direção a zero; satura em Long.MIN_VALUE/MAX_VALUE. | não | implementar |
| `0x90` / 144 | `d2f` | conversões | — (0 bytes) | v:double → float | Arredonda ao mais próximo; overflow → ±Infinity, underflow → ±0; NaN → NaN. | não | implementar |
| `0x91` / 145 | `i2b` (PDF: "I2b") | conversões | — (0 bytes) | v:int → int | Trunca para byte (8 bits) e estende com sinal de volta para int. | não | implementar |
| `0x92` / 146 | `i2c` | conversões | — (0 bytes) | v:int → int | Trunca para char (16 bits) e estende com zeros para int. | não | implementar |
| `0x93` / 147 | `i2s` | conversões | — (0 bytes) | v:int → int | Trunca para short (16 bits) e estende com sinal para int. | não | implementar |
| `0x94` / 148 | `lcmp` | comparações | — (0 bytes) | v1:long, v2:long → int | Empilha 1 se v1 > v2, 0 se v1 == v2, −1 se v1 < v2. | não | implementar |
| `0x95` / 149 | `fcmpl` | comparações | — (0 bytes) | v1:float, v2:float → int | Como lcmp, mas para float; se algum operando é NaN empilha −1. | não | implementar |
| `0x96` / 150 | `fcmpg` | comparações | — (0 bytes) | v1:float, v2:float → int | Como lcmp, mas para float; se algum operando é NaN empilha 1. | não | implementar |
| `0x97` / 151 | `dcmpl` | comparações | — (0 bytes) | v1:double, v2:double → int | Como lcmp, mas para double; NaN → −1. | não | implementar |
| `0x98` / 152 | `dcmpg` | comparações | — (0 bytes) | v1:double, v2:double → int | Como lcmp, mas para double; NaN → 1. | não | implementar |
| `0x99` / 153 | `ifeq` | comparações | 2 bytes: `s2 offset de desvio` (relativo ao endereço do próprio opcode) | v:int → | Desempilha v; se v == 0, pc ← pc + offset; senão pc ← pc + 3. | não | implementar |
| `0x9A` / 154 | `ifne` | comparações | 2 bytes: `s2 offset de desvio` (relativo ao endereço do próprio opcode) | v:int → | Desempilha v; se v != 0, pc ← pc + offset; senão pc ← pc + 3. | não | implementar |
| `0x9B` / 155 | `iflt` | comparações | 2 bytes: `s2 offset de desvio` (relativo ao endereço do próprio opcode) | v:int → | Desempilha v; se v < 0, pc ← pc + offset; senão pc ← pc + 3. | não | implementar |
| `0x9C` / 156 | `ifge` | comparações | 2 bytes: `s2 offset de desvio` (relativo ao endereço do próprio opcode) | v:int → | Desempilha v; se v >= 0, pc ← pc + offset; senão pc ← pc + 3. | não | implementar |
| `0x9D` / 157 | `ifgt` | comparações | 2 bytes: `s2 offset de desvio` (relativo ao endereço do próprio opcode) | v:int → | Desempilha v; se v > 0, pc ← pc + offset; senão pc ← pc + 3. | não | implementar |
| `0x9E` / 158 | `ifle` | comparações | 2 bytes: `s2 offset de desvio` (relativo ao endereço do próprio opcode) | v:int → | Desempilha v; se v <= 0, pc ← pc + offset; senão pc ← pc + 3. | não | implementar |
| `0x9F` / 159 | `if_icmpeq` | comparações | 2 bytes: `s2 offset de desvio` (relativo ao endereço do próprio opcode) | v1:int, v2:int → | Desempilha v1, v2; se v1 == v2, pc ← pc + offset; senão pc ← pc + 3. | não | implementar |
| `0xA0` / 160 | `if_icmpne` | comparações | 2 bytes: `s2 offset de desvio` (relativo ao endereço do próprio opcode) | v1:int, v2:int → | Desempilha v1, v2; se v1 != v2, pc ← pc + offset; senão pc ← pc + 3. | não | implementar |
| `0xA1` / 161 | `if_icmplt` | comparações | 2 bytes: `s2 offset de desvio` (relativo ao endereço do próprio opcode) | v1:int, v2:int → | Desempilha v1, v2; se v1 < v2, pc ← pc + offset; senão pc ← pc + 3. | não | implementar |
| `0xA2` / 162 | `if_icmpge` | comparações | 2 bytes: `s2 offset de desvio` (relativo ao endereço do próprio opcode) | v1:int, v2:int → | Desempilha v1, v2; se v1 >= v2, pc ← pc + offset; senão pc ← pc + 3. | não | implementar |
| `0xA3` / 163 | `if_icmpgt` | comparações | 2 bytes: `s2 offset de desvio` (relativo ao endereço do próprio opcode) | v1:int, v2:int → | Desempilha v1, v2; se v1 > v2, pc ← pc + offset; senão pc ← pc + 3. | não | implementar |
| `0xA4` / 164 | `if_icmple` | comparações | 2 bytes: `s2 offset de desvio` (relativo ao endereço do próprio opcode) | v1:int, v2:int → | Desempilha v1, v2; se v1 <= v2, pc ← pc + offset; senão pc ← pc + 3. | não | implementar |
| `0xA5` / 165 | `if_acmpeq` (PDF: "if_acmp eg") | comparações | 2 bytes: `s2 offset de desvio` (relativo ao endereço do próprio opcode) | v1:ref, v2:ref → | Desvia se as duas referências são iguais (mesmo objeto ou ambas null). | não | implementar |
| `0xA6` / 166 | `if_acmpne` | comparações | 2 bytes: `s2 offset de desvio` (relativo ao endereço do próprio opcode) | v1:ref, v2:ref → | Desvia se as duas referências são diferentes. | não | implementar |
| `0xA7` / 167 | `goto` | controle | 2 bytes: `s2 offset de desvio` (relativo ao endereço do próprio opcode) | sem alteração | pc ← pc + offset (incondicional). | não | implementar |
| `0xA8` / 168 | `jsr` | controle | 2 bytes: `s2 offset de desvio` (relativo ao endereço do próprio opcode) | → returnAddress | Empilha o endereço da instrução seguinte (pc + 3) e faz pc ← pc + offset. Gerado pelo javac até a versão 1.4 em blocos `finally`; proibido em classfile ≥ 51. | não | implementar |
| `0xA9` / 169 | `ret` | controle | 1 byte: `u1 índice de variável local` (com `wide`: `u2`) | sem alteração | pc ← local[índice], que deve conter um returnAddress (gravado por `astore` após `jsr`). | não | implementar |
| `0xAA` / 170 | `tableswitch` | controle | variável: 0–3 bytes de padding; `s4 default`, `s4 low`, `s4 high`; (high − low + 1) × `s4 offset` | índice:int → | Se índice < low ou > high: pc ← pc + default; senão pc ← pc + offsets[índice − low]. | não | implementar |
| `0xAB` / 171 | `lookupswitch` | controle | variável: 0–3 bytes de padding; `s4 default`, `s4 npairs`; npairs × (`s4 match`, `s4 offset`), ordenados por match | chave:int → | Procura a chave entre os `match` (pode ser busca binária); achou: pc ← pc + offset do par; senão pc ← pc + default. | não | implementar |
| `0xAC` / 172 | `ireturn` | controle | — (0 bytes) | v:int → [vazia] | Retorna int (também para boolean, byte, char e short): desempilha o valor, descarta o frame atual e empilha o valor na pilha de operandos do chamador; pc volta ao chamador. | não | implementar |
| `0xAD` / 173 | `lreturn` | controle | — (0 bytes) | v:long → [vazia] | Retorna long: desempilha o valor, descarta o frame atual e empilha o valor na pilha de operandos do chamador; pc volta ao chamador. | não | implementar |
| `0xAE` / 174 | `freturn` | controle | — (0 bytes) | v:float → [vazia] | Retorna float: desempilha o valor, descarta o frame atual e empilha o valor na pilha de operandos do chamador; pc volta ao chamador. | não | implementar |
| `0xAF` / 175 | `dreturn` | controle | — (0 bytes) | v:double → [vazia] | Retorna double: desempilha o valor, descarta o frame atual e empilha o valor na pilha de operandos do chamador; pc volta ao chamador. | não | implementar |
| `0xB0` / 176 | `areturn` | controle | — (0 bytes) | v:ref → [vazia] | Retorna ref: desempilha o valor, descarta o frame atual e empilha o valor na pilha de operandos do chamador; pc volta ao chamador. | não | implementar |
| `0xB1` / 177 | `return` (PDF: "Return") | controle | — (0 bytes) | → [vazia] | Retorno de método void: descarta o frame e volta ao chamador. | não | implementar |
| `0xB2` / 178 | `getstatic` | referências/objetos | 2 bytes: `u2 índice no constant pool` → CONSTANT_Fieldref | → valor (cat. 1 ou 2, conforme o descritor) | Resolve o campo, inicializa a classe (executa `<clinit>`) se ainda não foi, e empilha o valor do campo estático. | sim: CONSTANT_Fieldref (→ Class + NameAndType) | implementar |
| `0xB3` / 179 | `putstatic` | referências/objetos | 2 bytes: `u2 índice no constant pool` → CONSTANT_Fieldref | valor → | Resolve o campo, inicializa a classe se preciso e grava o valor no campo estático. | sim: CONSTANT_Fieldref | implementar |
| `0xB4` / 180 | `getfield` | referências/objetos | 2 bytes: `u2 índice no constant pool` → CONSTANT_Fieldref | objectref → valor | Empilha o valor do campo de instância do objeto. objectref nulo → NullPointerException. | sim: CONSTANT_Fieldref | implementar |
| `0xB5` / 181 | `putfield` | referências/objetos | 2 bytes: `u2 índice no constant pool` → CONSTANT_Fieldref | objectref, valor → | Grava o valor no campo de instância do objeto. objectref nulo → NullPointerException. | sim: CONSTANT_Fieldref | implementar |
| `0xB6` / 182 | `invokevirtual` | referências/objetos | 2 bytes: `u2 índice no constant pool` → CONSTANT_Methodref | objectref, [arg1, arg2, ...] → [retorno, se não for void] | Despacho virtual: procura o método (nome + descritor) a partir da classe real do objeto, subindo pelas superclasses (sobrescrita/polimorfismo). Cria um frame novo com objectref em local[0] e os args a partir de local[1]. objectref nulo → NullPointerException. | sim: CONSTANT_Methodref | implementar |
| `0xB7` / 183 | `invokespecial` | referências/objetos | 2 bytes: `u2 índice no constant pool` → CONSTANT_Methodref (ou CONSTANT_InterfaceMethodref em classfile ≥ 52) | objectref, [args...] → [retorno] | Chamada sem despacho virtual: construtores `<init>`, métodos `private` e `super.m()`; com ACC_SUPER, `super.m()` procura a partir da superclasse direta. | sim: CONSTANT_Methodref, CONSTANT_InterfaceMethodref | implementar |
| `0xB8` / 184 | `invokestatic` | referências/objetos | 2 bytes: `u2 índice no constant pool` → CONSTANT_Methodref (ou CONSTANT_InterfaceMethodref em classfile ≥ 52) | [args...] → [retorno] | Chama método estático; inicializa a classe se preciso. Args vão para local[0..] (long/double ocupam 2 slots). | sim: CONSTANT_Methodref, CONSTANT_InterfaceMethodref | implementar |
| `0xB9` / 185 | `invokeinterface` | referências/objetos | 4 bytes: `u2 índice no constant pool` → CONSTANT_InterfaceMethodref, `u1 count` (slots de argumentos incluindo objectref; long/double contam 2), `u1 0` | objectref, [args...] → [retorno] | Despacho por interface: procura o método na classe real do objeto (e superclasses). objectref nulo → NullPointerException. | sim: CONSTANT_InterfaceMethodref | implementar |
| `0xBA` / 186 | `invokedynamic` | referências/objetos | 4 bytes: `u2 índice no constant pool` → CONSTANT_InvokeDynamic, `u1 0`, `u1 0` | [args...] → [retorno] | Java 7+ (classfile ≥ 51): chama o bootstrap method (atributo BootstrapMethods) para obter um CallSite e invoca o seu alvo. No Java 8 aparece com lambdas e method references. | sim: CONSTANT_InvokeDynamic (→ BootstrapMethods + NameAndType) | fora do PDF (célula laranja vazia) |
| `0xBB` / 187 | `new` | referências/objetos | 2 bytes: `u2 índice no constant pool` → CONSTANT_Class | → objectref (não inicializado) | Inicializa a classe se preciso, aloca o objeto com campos nos valores default e empilha a referência. Normalmente seguido de `dup` + `invokespecial <init>`. | sim: CONSTANT_Class | implementar |
| `0xBC` / 188 | `newarray` | referências/objetos | 1 byte: `u1 atype` (4=T_BOOLEAN, 5=T_CHAR, 6=T_FLOAT, 7=T_DOUBLE, 8=T_BYTE, 9=T_SHORT, 10=T_INT, 11=T_LONG) | count:int → arrayref | Cria array de tipo primitivo com `count` elementos zerados. count < 0 → NegativeArraySizeException. | não | implementar |
| `0xBD` / 189 | `anewarray` | referências/objetos | 2 bytes: `u2 índice no constant pool` → CONSTANT_Class (classe, interface ou tipo array) | count:int → arrayref | Cria array de referências com `count` elementos `null`. count < 0 → NegativeArraySizeException. | sim: CONSTANT_Class | implementar |
| `0xBE` / 190 | `arraylength` | referências/objetos | — (0 bytes) | arrayref → int | Empilha o tamanho do array. arrayref nulo → NullPointerException. | não | implementar |
| `0xBF` / 191 | `athrow` | referências/objetos | — (0 bytes) | objectref(Throwable) → objectref | Lança a exceção: procura na exception_table do método atual um handler cujo intervalo [start_pc, end_pc) contenha o pc e cujo catch_type case (0 = qualquer, usado por finally). Achou: limpa a pilha, empilha objectref e pc ← handler_pc. Senão desempilha o frame e repete no chamador. objectref nulo → NullPointerException. | não | **NÃO implementar (amarelo)** |
| `0xC0` / 192 | `checkcast` | referências/objetos | 2 bytes: `u2 índice no constant pool` → CONSTANT_Class | objectref → objectref | Verifica se o objeto é do tipo indicado (null sempre passa); se não for → ClassCastException. A pilha não muda. | sim: CONSTANT_Class | **NÃO implementar (amarelo)** |
| `0xC1` / 193 | `instanceof` | referências/objetos | 2 bytes: `u2 índice no constant pool` → CONSTANT_Class | objectref → int | Empilha 1 se objectref não é null e é instância do tipo (classe, superclasse, interface ou array compatível); senão 0. | sim: CONSTANT_Class | **NÃO implementar (amarelo)** |
| `0xC2` / 194 | `monitorenter` | referências/objetos | — (0 bytes) | objectref → | Adquire o monitor do objeto (`synchronized`). objectref nulo → NullPointerException. Numa JVM de uma thread só basta desempilhar. | não | **NÃO implementar (amarelo)** |
| `0xC3` / 195 | `monitorexit` | referências/objetos | — (0 bytes) | objectref → | Libera o monitor do objeto. Se a thread não é dona → IllegalMonitorStateException. | não | **NÃO implementar (amarelo)** |
| `0xC4` / 196 | `wide` | estendidas | variável: `u1 opcode` + `u2 índice` (3 bytes) para i/l/f/d/a load, i/l/f/d/a store e ret; ou `0x84` + `u2 índice` + `s2 constante` (5 bytes) para iinc | igual à instrução modificada | Modifica a instrução seguinte para usar índice de variável local de 16 bits (e constante s2 no iinc). | não | implementar |
| `0xC5` / 197 | `multianewarray` | estendidas | 3 bytes: `u2 índice no constant pool` → CONSTANT_Class (tipo array, ex. `[[I`), `u1 dimensões` (≥ 1) | count1, ..., countN → arrayref | Cria array multidimensional com N = dimensões contagens (count1 é a dimensão mais externa). Algum count < 0 → NegativeArraySizeException. | sim: CONSTANT_Class | implementar |
| `0xC6` / 198 | `ifnull` | estendidas | 2 bytes: `s2 offset de desvio` (relativo ao endereço do próprio opcode) | v:ref → | Desvia (pc ← pc + offset) se v é null. | não | implementar |
| `0xC7` / 199 | `ifnonnull` | estendidas | 2 bytes: `s2 offset de desvio` (relativo ao endereço do próprio opcode) | v:ref → | Desvia (pc ← pc + offset) se v não é null. | não | implementar |
| `0xC8` / 200 | `goto_w` | estendidas | 4 bytes: `s4 offset de desvio` (relativo ao endereço do próprio opcode) | sem alteração | pc ← pc + offset de 32 bits. | não | implementar |
| `0xC9` / 201 | `jsr_w` | estendidas | 4 bytes: `s4 offset de desvio` (relativo ao endereço do próprio opcode) | → returnAddress | Empilha pc + 5 e faz pc ← pc + offset de 32 bits. Proibido em classfile ≥ 51. | não | implementar |
| `0xCA` / 202 | `breakpoint` | reservadas | — (não definido) | — | Reservado para depuradores implementarem breakpoints. Não pode aparecer num .class válido. | não | **NÃO implementar (vermelho)** |
| `0xCB`–`0xFD` / 203–253 | — (não usados) | reservadas (inválidos) | — | — | Opcodes não atribuídos pela JVMS. Não aparecem em `.class` válido; o leitor deve reportar opcode inválido. | não | laranja (não usado) |
| `0xFE` / 254 | `impdep1` | reservadas | — (não definido) | — | Reservado para uso dependente de implementação ("backdoor"). Não pode aparecer num .class válido. | não | **NÃO implementar (vermelho)** |
| `0xFF` / 255 | `impdep2` | reservadas | — (não definido) | — | Reservado para uso dependente de implementação. Não pode aparecer num .class válido. | não | **NÃO implementar (vermelho)** |

## 4. Notas para o disassembler (leitor-exibidor)

### 4.1 Regras gerais

- O `code[]` vem do atributo `Code` do método (`code_length` é `u4`, mas na prática é < 65536). Percorra com `pc = 0` e, a cada instrução, avance o tamanho dela. Se o tamanho for calculado errado, todo o resto do método sai desalinhado.
- Todos os operandos multibyte são **big-endian**. Monte `s2` como `(int16_t)((b1 << 8) | b2)` e `s4` como `(int32_t)((b1<<24)|(b2<<16)|(b3<<8)|b4)`, fazendo as contas com `uint32_t` antes do cast para evitar UB.
- **Desvios** (`if*`, `if_icmp*`, `if_acmp*`, `ifnull`, `ifnonnull`, `goto`, `jsr`, `goto_w`, `jsr_w`, `tableswitch`, `lookupswitch`): o alvo é `pc_do_opcode + offset`. Exiba o alvo absoluto e o offset relativo, como o jclasslib: `9 ifeq 20 (+11)`.
- **Constant pool**: para operandos que são índices no pool, exiba `#índice` e o valor resolvido, como o jclasslib: `invokevirtual #4 <java/io/PrintStream.println : (Ljava/lang/String;)V>`, `ldc #3 <Olá>`, `new #2 <Carta>`. Lembre que entradas `CONSTANT_Long`/`CONSTANT_Double` ocupam **dois** índices no pool (o seguinte é inutilizável).
- Tags do constant pool citadas na tabela: 1 Utf8, 3 Integer, 4 Float, 5 Long, 6 Double, 7 Class, 8 String, 9 Fieldref, 10 Methodref, 11 InterfaceMethodref, 12 NameAndType, 15 MethodHandle, 16 MethodType, 18 InvokeDynamic (as três últimas só a partir do classfile 51).
- Opcode `0xCB`–`0xFD` (ou `0xCA`/`0xFE`/`0xFF`) num `.class`: reportar "opcode inválido/reservado" com o `pc` e parar a decodificação desse método, porque não dá para saber o tamanho.

### 4.2 Casos especiais de decodificação

| Instrução | Layout depois do opcode | Tamanho total | Observações |
|---|---|---|---|
| `bipush` (0x10) | `s1` | 2 | Valor com sinal: `0xFF` = −1. |
| `sipush` (0x11) | `s2` | 3 | Valor com sinal de 16 bits. |
| `ldc` (0x12) | `u1` índice CP | 2 | Índice de **1 byte**. |
| `ldc_w` (0x13), `ldc2_w` (0x14) | `u2` índice CP | 3 | `ldc2_w` só para Long/Double. |
| loads/stores com índice (0x15–0x19, 0x36–0x3A), `ret` (0xA9) | `u1` índice local | 2 | Com prefixo `wide`, o índice vira `u2`. |
| `iinc` (0x84) | `u1` índice local, `s1` const | 3 | Exibir como jclasslib: `iinc 1 by -1`. |
| desvios de 16 bits (0x99–0xA8, 0xC6, 0xC7) | `s2` offset | 3 | Alvo = pc + offset. |
| `goto_w` (0xC8), `jsr_w` (0xC9) | `s4` offset | 5 | Alvo = pc + offset. |
| `tableswitch` (0xAA) | pad 0–3 bytes; `s4 default`; `s4 low`; `s4 high`; (high−low+1) × `s4 offset` | 1 + pad + 12 + 4·(high−low+1) | pad = `(4 - (pc + 1) % 4) % 4` = `3 - (pc % 4)`: `default` começa num endereço múltiplo de 4 **relativo ao início do `code[]`** (não ao arquivo). Todos os offsets são relativos ao pc do opcode. |
| `lookupswitch` (0xAB) | pad 0–3 bytes; `s4 default`; `s4 npairs` (≥ 0); npairs × (`s4 match`, `s4 offset`) | 1 + pad + 8 + 8·npairs | Mesmo padding do `tableswitch`. Os pares vêm ordenados por `match` crescente. |
| `wide` (0xC4) | `u1 opcode2`; se `opcode2 == iinc (0x84)`: `u2` índice + `s2` const; senão `u2` índice | 6 (iinc: 5 bytes de operando) ou 4 (3 bytes de operando) | `opcode2` válido: `iload`, `fload`, `aload`, `lload`, `dload`, `istore`, `fstore`, `astore`, `lstore`, `dstore`, `ret`, `iinc`. Exibir junto: `wide iinc 300 by 1000`. O javac gera `wide iinc` para `i += 200` (constante fora de −128..127). |
| `invokeinterface` (0xB9) | `u2` índice CP (InterfaceMethodref); `u1 count`; `u1` 0 | 5 | `count` = número de slots dos argumentos + 1 (objectref); long/double contam 2. O 4º byte é sempre 0. |
| `invokedynamic` (0xBA) | `u2` índice CP (InvokeDynamic); `u1` 0; `u1` 0 | 5 | Os dois últimos bytes são sempre 0. |
| `multianewarray` (0xC5) | `u2` índice CP (Class); `u1` dimensões | 4 | Exibir: `multianewarray #5 <[[I> dim 2`. |
| `newarray` (0xBC) | `u1 atype` | 2 | Ver tabela de `atype` abaixo. Exibir: `newarray 10 (int)`. |
| `anewarray` (0xBD), `new` (0xBB), `checkcast` (0xC0), `instanceof` (0xC1) | `u2` índice CP (Class) | 3 | |
| `getstatic`/`putstatic`/`getfield`/`putfield` (0xB2–0xB5) | `u2` índice CP (Fieldref) | 3 | |
| `invokevirtual`/`invokespecial`/`invokestatic` (0xB6–0xB8) | `u2` índice CP (Methodref/InterfaceMethodref) | 3 | |

Códigos de `atype` do `newarray` (JVMS Tabela 6.5.newarray-A):

| atype | Constante | Tipo Java | Tamanho do elemento |
|---|---|---|---|
| 4 | `T_BOOLEAN` | `boolean` | 1 byte (lido/gravado com `baload`/`bastore`) |
| 5 | `T_CHAR` | `char` | 2 bytes |
| 6 | `T_FLOAT` | `float` | 4 bytes |
| 7 | `T_DOUBLE` | `double` | 8 bytes |
| 8 | `T_BYTE` | `byte` | 1 byte |
| 9 | `T_SHORT` | `short` | 2 bytes |
| 10 | `T_INT` | `int` | 4 bytes |
| 11 | `T_LONG` | `long` | 8 bytes |

Exemplo de padding: `tableswitch` em `pc = 5` → `(5 + 1) % 4 = 2` → pad = 2 bytes (posições 6 e 7) → `default` em 8. Em `pc = 3` → pad = 0 → `default` em 4.

### 4.3 Formatos de operandos (para a tabela em C++)

| Formato | Layout dos operandos | Bytes de operando | Opcodes |
|---|---|---|---|
| `NONE` | nenhum | 0 | todos os demais (147 opcodes) |
| `S1` | `s1` constante | 1 | `0x10` bipush |
| `S2` | `s2` constante | 2 | `0x11` sipush |
| `U1_CP` | `u1` índice no constant pool | 1 | `0x12` ldc |
| `U2_CP` | `u2` índice no constant pool | 2 | `0x13` ldc_w, `0x14` ldc2_w, `0xB2` getstatic, `0xB3` putstatic, `0xB4` getfield, `0xB5` putfield, `0xB6` invokevirtual, `0xB7` invokespecial, `0xB8` invokestatic, `0xBB` new, `0xBD` anewarray, `0xC0` checkcast, `0xC1` instanceof |
| `U1_LOCAL` | `u1` índice de variável local (u2 com `wide`) | 1 | `0x15` iload, `0x16` lload, `0x17` fload, `0x18` dload, `0x19` aload, `0x36` istore, `0x37` lstore, `0x38` fstore, `0x39` dstore, `0x3A` astore, `0xA9` ret |
| `IINC` | `u1` índice local + `s1` constante | 2 | `0x84` iinc |
| `BRANCH2` | `s2` offset de desvio | 2 | `0x99` ifeq, `0x9A` ifne, `0x9B` iflt, `0x9C` ifge, `0x9D` ifgt, `0x9E` ifle, `0x9F` if_icmpeq, `0xA0` if_icmpne, `0xA1` if_icmplt, `0xA2` if_icmpge, `0xA3` if_icmpgt, `0xA4` if_icmple, `0xA5` if_acmpeq, `0xA6` if_acmpne, `0xA7` goto, `0xA8` jsr, `0xC6` ifnull, `0xC7` ifnonnull |
| `BRANCH4` | `s4` offset de desvio | 4 | `0xC8` goto_w, `0xC9` jsr_w |
| `TABLESWITCH` | pad + default/low/high + offsets (`s4`) | variável | `0xAA` tableswitch |
| `LOOKUPSWITCH` | pad + default/npairs + pares (`s4`) | variável | `0xAB` lookupswitch |
| `WIDE` | opcode modificado + `u2` índice [+ `s2` const] | 3 ou 5 | `0xC4` wide |
| `INVOKEINTERFACE` | `u2` CP + `u1` count + `u1` 0 | 4 | `0xB9` invokeinterface |
| `INVOKEDYNAMIC` | `u2` CP + `u1` 0 + `u1` 0 | 4 | `0xBA` invokedynamic |
| `NEWARRAY` | `u1` atype | 1 | `0xBC` newarray |
| `MULTIANEWARRAY` | `u2` CP + `u1` dimensões | 3 | `0xC5` multianewarray |
| `RESERVED` | não definido (`breakpoint`, `impdep1`, `impdep2`) | 0 | `0xCA` breakpoint, `0xFE` impdep1, `0xFF` impdep2 |
| `INVALID` | opcode não atribuído (`0xCB`–`0xFD`) | — | `0xCB`–`0xFD` |

Tabela pronta para C++11, indexada pelo opcode (`operandBytes = -1` quer dizer tamanho variável, calculado à parte):

```cpp
#include <cstdint>
#include <stdexcept>

enum class OperandFormat : uint8_t {
    NONE, S1, S2, U1_CP, U2_CP, U1_LOCAL, IINC, BRANCH2, BRANCH4,
    TABLESWITCH, LOOKUPSWITCH, WIDE, INVOKEINTERFACE, INVOKEDYNAMIC,
    NEWARRAY, MULTIANEWARRAY, RESERVED, INVALID
};

struct OpcodeInfo {
    const char*   mnemonic;
    OperandFormat format;
    int8_t        operandBytes;  // -1 = variavel (tableswitch, lookupswitch, wide)
};

static const OpcodeInfo OPCODE_TABLE[256] = {
    /* 0x00 */ {"nop", OperandFormat::NONE, 0},
    /* 0x01 */ {"aconst_null", OperandFormat::NONE, 0},
    /* 0x02 */ {"iconst_m1", OperandFormat::NONE, 0},
    /* 0x03 */ {"iconst_0", OperandFormat::NONE, 0},
    /* 0x04 */ {"iconst_1", OperandFormat::NONE, 0},
    /* 0x05 */ {"iconst_2", OperandFormat::NONE, 0},
    /* 0x06 */ {"iconst_3", OperandFormat::NONE, 0},
    /* 0x07 */ {"iconst_4", OperandFormat::NONE, 0},
    /* 0x08 */ {"iconst_5", OperandFormat::NONE, 0},
    /* 0x09 */ {"lconst_0", OperandFormat::NONE, 0},
    /* 0x0A */ {"lconst_1", OperandFormat::NONE, 0},
    /* 0x0B */ {"fconst_0", OperandFormat::NONE, 0},
    /* 0x0C */ {"fconst_1", OperandFormat::NONE, 0},
    /* 0x0D */ {"fconst_2", OperandFormat::NONE, 0},
    /* 0x0E */ {"dconst_0", OperandFormat::NONE, 0},
    /* 0x0F */ {"dconst_1", OperandFormat::NONE, 0},
    /* 0x10 */ {"bipush", OperandFormat::S1, 1},
    /* 0x11 */ {"sipush", OperandFormat::S2, 2},
    /* 0x12 */ {"ldc", OperandFormat::U1_CP, 1},
    /* 0x13 */ {"ldc_w", OperandFormat::U2_CP, 2},
    /* 0x14 */ {"ldc2_w", OperandFormat::U2_CP, 2},
    /* 0x15 */ {"iload", OperandFormat::U1_LOCAL, 1},
    /* 0x16 */ {"lload", OperandFormat::U1_LOCAL, 1},
    /* 0x17 */ {"fload", OperandFormat::U1_LOCAL, 1},
    /* 0x18 */ {"dload", OperandFormat::U1_LOCAL, 1},
    /* 0x19 */ {"aload", OperandFormat::U1_LOCAL, 1},
    /* 0x1A */ {"iload_0", OperandFormat::NONE, 0},
    /* 0x1B */ {"iload_1", OperandFormat::NONE, 0},
    /* 0x1C */ {"iload_2", OperandFormat::NONE, 0},
    /* 0x1D */ {"iload_3", OperandFormat::NONE, 0},
    /* 0x1E */ {"lload_0", OperandFormat::NONE, 0},
    /* 0x1F */ {"lload_1", OperandFormat::NONE, 0},
    /* 0x20 */ {"lload_2", OperandFormat::NONE, 0},
    /* 0x21 */ {"lload_3", OperandFormat::NONE, 0},
    /* 0x22 */ {"fload_0", OperandFormat::NONE, 0},
    /* 0x23 */ {"fload_1", OperandFormat::NONE, 0},
    /* 0x24 */ {"fload_2", OperandFormat::NONE, 0},
    /* 0x25 */ {"fload_3", OperandFormat::NONE, 0},
    /* 0x26 */ {"dload_0", OperandFormat::NONE, 0},
    /* 0x27 */ {"dload_1", OperandFormat::NONE, 0},
    /* 0x28 */ {"dload_2", OperandFormat::NONE, 0},
    /* 0x29 */ {"dload_3", OperandFormat::NONE, 0},
    /* 0x2A */ {"aload_0", OperandFormat::NONE, 0},
    /* 0x2B */ {"aload_1", OperandFormat::NONE, 0},
    /* 0x2C */ {"aload_2", OperandFormat::NONE, 0},
    /* 0x2D */ {"aload_3", OperandFormat::NONE, 0},
    /* 0x2E */ {"iaload", OperandFormat::NONE, 0},
    /* 0x2F */ {"laload", OperandFormat::NONE, 0},
    /* 0x30 */ {"faload", OperandFormat::NONE, 0},
    /* 0x31 */ {"daload", OperandFormat::NONE, 0},
    /* 0x32 */ {"aaload", OperandFormat::NONE, 0},
    /* 0x33 */ {"baload", OperandFormat::NONE, 0},
    /* 0x34 */ {"caload", OperandFormat::NONE, 0},
    /* 0x35 */ {"saload", OperandFormat::NONE, 0},
    /* 0x36 */ {"istore", OperandFormat::U1_LOCAL, 1},
    /* 0x37 */ {"lstore", OperandFormat::U1_LOCAL, 1},
    /* 0x38 */ {"fstore", OperandFormat::U1_LOCAL, 1},
    /* 0x39 */ {"dstore", OperandFormat::U1_LOCAL, 1},
    /* 0x3A */ {"astore", OperandFormat::U1_LOCAL, 1},
    /* 0x3B */ {"istore_0", OperandFormat::NONE, 0},
    /* 0x3C */ {"istore_1", OperandFormat::NONE, 0},
    /* 0x3D */ {"istore_2", OperandFormat::NONE, 0},
    /* 0x3E */ {"istore_3", OperandFormat::NONE, 0},
    /* 0x3F */ {"lstore_0", OperandFormat::NONE, 0},
    /* 0x40 */ {"lstore_1", OperandFormat::NONE, 0},
    /* 0x41 */ {"lstore_2", OperandFormat::NONE, 0},
    /* 0x42 */ {"lstore_3", OperandFormat::NONE, 0},
    /* 0x43 */ {"fstore_0", OperandFormat::NONE, 0},
    /* 0x44 */ {"fstore_1", OperandFormat::NONE, 0},
    /* 0x45 */ {"fstore_2", OperandFormat::NONE, 0},
    /* 0x46 */ {"fstore_3", OperandFormat::NONE, 0},
    /* 0x47 */ {"dstore_0", OperandFormat::NONE, 0},
    /* 0x48 */ {"dstore_1", OperandFormat::NONE, 0},
    /* 0x49 */ {"dstore_2", OperandFormat::NONE, 0},
    /* 0x4A */ {"dstore_3", OperandFormat::NONE, 0},
    /* 0x4B */ {"astore_0", OperandFormat::NONE, 0},
    /* 0x4C */ {"astore_1", OperandFormat::NONE, 0},
    /* 0x4D */ {"astore_2", OperandFormat::NONE, 0},
    /* 0x4E */ {"astore_3", OperandFormat::NONE, 0},
    /* 0x4F */ {"iastore", OperandFormat::NONE, 0},
    /* 0x50 */ {"lastore", OperandFormat::NONE, 0},
    /* 0x51 */ {"fastore", OperandFormat::NONE, 0},
    /* 0x52 */ {"dastore", OperandFormat::NONE, 0},
    /* 0x53 */ {"aastore", OperandFormat::NONE, 0},
    /* 0x54 */ {"bastore", OperandFormat::NONE, 0},
    /* 0x55 */ {"castore", OperandFormat::NONE, 0},
    /* 0x56 */ {"sastore", OperandFormat::NONE, 0},
    /* 0x57 */ {"pop", OperandFormat::NONE, 0},
    /* 0x58 */ {"pop2", OperandFormat::NONE, 0},
    /* 0x59 */ {"dup", OperandFormat::NONE, 0},
    /* 0x5A */ {"dup_x1", OperandFormat::NONE, 0},
    /* 0x5B */ {"dup_x2", OperandFormat::NONE, 0},
    /* 0x5C */ {"dup2", OperandFormat::NONE, 0},
    /* 0x5D */ {"dup2_x1", OperandFormat::NONE, 0},
    /* 0x5E */ {"dup2_x2", OperandFormat::NONE, 0},
    /* 0x5F */ {"swap", OperandFormat::NONE, 0},
    /* 0x60 */ {"iadd", OperandFormat::NONE, 0},
    /* 0x61 */ {"ladd", OperandFormat::NONE, 0},
    /* 0x62 */ {"fadd", OperandFormat::NONE, 0},
    /* 0x63 */ {"dadd", OperandFormat::NONE, 0},
    /* 0x64 */ {"isub", OperandFormat::NONE, 0},
    /* 0x65 */ {"lsub", OperandFormat::NONE, 0},
    /* 0x66 */ {"fsub", OperandFormat::NONE, 0},
    /* 0x67 */ {"dsub", OperandFormat::NONE, 0},
    /* 0x68 */ {"imul", OperandFormat::NONE, 0},
    /* 0x69 */ {"lmul", OperandFormat::NONE, 0},
    /* 0x6A */ {"fmul", OperandFormat::NONE, 0},
    /* 0x6B */ {"dmul", OperandFormat::NONE, 0},
    /* 0x6C */ {"idiv", OperandFormat::NONE, 0},
    /* 0x6D */ {"ldiv", OperandFormat::NONE, 0},
    /* 0x6E */ {"fdiv", OperandFormat::NONE, 0},
    /* 0x6F */ {"ddiv", OperandFormat::NONE, 0},
    /* 0x70 */ {"irem", OperandFormat::NONE, 0},
    /* 0x71 */ {"lrem", OperandFormat::NONE, 0},
    /* 0x72 */ {"frem", OperandFormat::NONE, 0},
    /* 0x73 */ {"drem", OperandFormat::NONE, 0},
    /* 0x74 */ {"ineg", OperandFormat::NONE, 0},
    /* 0x75 */ {"lneg", OperandFormat::NONE, 0},
    /* 0x76 */ {"fneg", OperandFormat::NONE, 0},
    /* 0x77 */ {"dneg", OperandFormat::NONE, 0},
    /* 0x78 */ {"ishl", OperandFormat::NONE, 0},
    /* 0x79 */ {"lshl", OperandFormat::NONE, 0},
    /* 0x7A */ {"ishr", OperandFormat::NONE, 0},
    /* 0x7B */ {"lshr", OperandFormat::NONE, 0},
    /* 0x7C */ {"iushr", OperandFormat::NONE, 0},
    /* 0x7D */ {"lushr", OperandFormat::NONE, 0},
    /* 0x7E */ {"iand", OperandFormat::NONE, 0},
    /* 0x7F */ {"land", OperandFormat::NONE, 0},
    /* 0x80 */ {"ior", OperandFormat::NONE, 0},
    /* 0x81 */ {"lor", OperandFormat::NONE, 0},
    /* 0x82 */ {"ixor", OperandFormat::NONE, 0},
    /* 0x83 */ {"lxor", OperandFormat::NONE, 0},
    /* 0x84 */ {"iinc", OperandFormat::IINC, 2},
    /* 0x85 */ {"i2l", OperandFormat::NONE, 0},
    /* 0x86 */ {"i2f", OperandFormat::NONE, 0},
    /* 0x87 */ {"i2d", OperandFormat::NONE, 0},
    /* 0x88 */ {"l2i", OperandFormat::NONE, 0},
    /* 0x89 */ {"l2f", OperandFormat::NONE, 0},
    /* 0x8A */ {"l2d", OperandFormat::NONE, 0},
    /* 0x8B */ {"f2i", OperandFormat::NONE, 0},
    /* 0x8C */ {"f2l", OperandFormat::NONE, 0},
    /* 0x8D */ {"f2d", OperandFormat::NONE, 0},
    /* 0x8E */ {"d2i", OperandFormat::NONE, 0},
    /* 0x8F */ {"d2l", OperandFormat::NONE, 0},
    /* 0x90 */ {"d2f", OperandFormat::NONE, 0},
    /* 0x91 */ {"i2b", OperandFormat::NONE, 0},
    /* 0x92 */ {"i2c", OperandFormat::NONE, 0},
    /* 0x93 */ {"i2s", OperandFormat::NONE, 0},
    /* 0x94 */ {"lcmp", OperandFormat::NONE, 0},
    /* 0x95 */ {"fcmpl", OperandFormat::NONE, 0},
    /* 0x96 */ {"fcmpg", OperandFormat::NONE, 0},
    /* 0x97 */ {"dcmpl", OperandFormat::NONE, 0},
    /* 0x98 */ {"dcmpg", OperandFormat::NONE, 0},
    /* 0x99 */ {"ifeq", OperandFormat::BRANCH2, 2},
    /* 0x9A */ {"ifne", OperandFormat::BRANCH2, 2},
    /* 0x9B */ {"iflt", OperandFormat::BRANCH2, 2},
    /* 0x9C */ {"ifge", OperandFormat::BRANCH2, 2},
    /* 0x9D */ {"ifgt", OperandFormat::BRANCH2, 2},
    /* 0x9E */ {"ifle", OperandFormat::BRANCH2, 2},
    /* 0x9F */ {"if_icmpeq", OperandFormat::BRANCH2, 2},
    /* 0xA0 */ {"if_icmpne", OperandFormat::BRANCH2, 2},
    /* 0xA1 */ {"if_icmplt", OperandFormat::BRANCH2, 2},
    /* 0xA2 */ {"if_icmpge", OperandFormat::BRANCH2, 2},
    /* 0xA3 */ {"if_icmpgt", OperandFormat::BRANCH2, 2},
    /* 0xA4 */ {"if_icmple", OperandFormat::BRANCH2, 2},
    /* 0xA5 */ {"if_acmpeq", OperandFormat::BRANCH2, 2},
    /* 0xA6 */ {"if_acmpne", OperandFormat::BRANCH2, 2},
    /* 0xA7 */ {"goto", OperandFormat::BRANCH2, 2},
    /* 0xA8 */ {"jsr", OperandFormat::BRANCH2, 2},
    /* 0xA9 */ {"ret", OperandFormat::U1_LOCAL, 1},
    /* 0xAA */ {"tableswitch", OperandFormat::TABLESWITCH, -1},
    /* 0xAB */ {"lookupswitch", OperandFormat::LOOKUPSWITCH, -1},
    /* 0xAC */ {"ireturn", OperandFormat::NONE, 0},
    /* 0xAD */ {"lreturn", OperandFormat::NONE, 0},
    /* 0xAE */ {"freturn", OperandFormat::NONE, 0},
    /* 0xAF */ {"dreturn", OperandFormat::NONE, 0},
    /* 0xB0 */ {"areturn", OperandFormat::NONE, 0},
    /* 0xB1 */ {"return", OperandFormat::NONE, 0},
    /* 0xB2 */ {"getstatic", OperandFormat::U2_CP, 2},
    /* 0xB3 */ {"putstatic", OperandFormat::U2_CP, 2},
    /* 0xB4 */ {"getfield", OperandFormat::U2_CP, 2},
    /* 0xB5 */ {"putfield", OperandFormat::U2_CP, 2},
    /* 0xB6 */ {"invokevirtual", OperandFormat::U2_CP, 2},
    /* 0xB7 */ {"invokespecial", OperandFormat::U2_CP, 2},
    /* 0xB8 */ {"invokestatic", OperandFormat::U2_CP, 2},
    /* 0xB9 */ {"invokeinterface", OperandFormat::INVOKEINTERFACE, 4},
    /* 0xBA */ {"invokedynamic", OperandFormat::INVOKEDYNAMIC, 4},
    /* 0xBB */ {"new", OperandFormat::U2_CP, 2},
    /* 0xBC */ {"newarray", OperandFormat::NEWARRAY, 1},
    /* 0xBD */ {"anewarray", OperandFormat::U2_CP, 2},
    /* 0xBE */ {"arraylength", OperandFormat::NONE, 0},
    /* 0xBF */ {"athrow", OperandFormat::NONE, 0},
    /* 0xC0 */ {"checkcast", OperandFormat::U2_CP, 2},
    /* 0xC1 */ {"instanceof", OperandFormat::U2_CP, 2},
    /* 0xC2 */ {"monitorenter", OperandFormat::NONE, 0},
    /* 0xC3 */ {"monitorexit", OperandFormat::NONE, 0},
    /* 0xC4 */ {"wide", OperandFormat::WIDE, -1},
    /* 0xC5 */ {"multianewarray", OperandFormat::MULTIANEWARRAY, 3},
    /* 0xC6 */ {"ifnull", OperandFormat::BRANCH2, 2},
    /* 0xC7 */ {"ifnonnull", OperandFormat::BRANCH2, 2},
    /* 0xC8 */ {"goto_w", OperandFormat::BRANCH4, 4},
    /* 0xC9 */ {"jsr_w", OperandFormat::BRANCH4, 4},
    /* 0xCA */ {"breakpoint", OperandFormat::RESERVED, 0},
    /* 0xCB */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xCC */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xCD */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xCE */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xCF */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD0 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD1 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD2 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD3 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD4 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD5 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD6 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD7 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD8 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD9 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xDA */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xDB */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xDC */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xDD */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xDE */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xDF */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE0 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE1 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE2 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE3 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE4 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE5 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE6 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE7 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE8 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE9 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xEA */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xEB */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xEC */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xED */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xEE */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xEF */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF0 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF1 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF2 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF3 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF4 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF5 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF6 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF7 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF8 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF9 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xFA */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xFB */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xFC */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xFD */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xFE */ {"impdep1", OperandFormat::RESERVED, 0},
    /* 0xFF */ {"impdep2", OperandFormat::RESERVED, 0},
};
```

Tamanho de uma instrução em `pc`:

```cpp
static int32_t readS4(const uint8_t* p) {
    return (int32_t)(((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3]);
}

// Nao confere limites: verifique antes que pc + tamanho <= code_length.
uint32_t instrLength(const uint8_t* code, uint32_t pc) {
    const OpcodeInfo& info = OPCODE_TABLE[code[pc]];
    switch (info.format) {
    case OperandFormat::TABLESWITCH: {
        uint32_t pad = (4 - (pc + 1) % 4) % 4, b = pc + 1 + pad;
        int32_t low = readS4(code + b + 4), high = readS4(code + b + 8);
        return 1 + pad + 12 + 4 * (uint32_t)(high - low + 1);
    }
    case OperandFormat::LOOKUPSWITCH: {
        uint32_t pad = (4 - (pc + 1) % 4) % 4, b = pc + 1 + pad;
        int32_t npairs = readS4(code + b + 4);
        return 1 + pad + 8 + 8 * (uint32_t)npairs;
    }
    case OperandFormat::WIDE:
        return code[pc + 1] == 0x84 ? 6 : 4;   // wide iinc : wide <load/store/ret>
    case OperandFormat::INVALID:
    case OperandFormat::RESERVED:
        throw std::runtime_error("opcode invalido/reservado");
    default:
        return 1 + info.operandBytes;
    }
}
```

Esta tabela de formatos foi validada decodificando todos os atributos `Code` dos `.class` de exemplo (`exemplos_leitor_bytecode/`, versões 46, 50 e 52, com `tableswitch`, `lookupswitch`, `invokeinterface` e `multianewarray`). Em todos os métodos a soma dos tamanhos fechou exatamente em `code_length`. (`cafebabe.class` não é um `.class`: começa com `MZ`, e o leitor deve rejeitá-lo pelo magic.)

## 5. Notas para o interpretador (fase futura)

### 5.1 Instruções a implementar, agrupadas por funcionalidade

A coluna "Instruções" lista os opcodes com status "implementar". As amarelas aparecem entre colchetes onde o assunto depende delas, e as duas últimas linhas listam o que fica de fora.

| Grupo | Instruções | Observações |
|---|---|---|
| Constantes | `nop`, `aconst_null`, `iconst_m1`, `iconst_0`, `iconst_1`, `iconst_2`, `iconst_3`, `iconst_4`, `iconst_5`, `lconst_0`, `lconst_1`, `fconst_0`, `fconst_1`, `fconst_2`, `dconst_0`, `dconst_1`, `bipush`, `sipush`, `ldc`, `ldc_w`, `ldc2_w` | `ldc`/`ldc_w` com CONSTANT_String produzem referências a strings (ver Strings). |
| Variáveis locais | `iload`, `lload`, `fload`, `dload`, `aload`, `iload_0`, `iload_1`, `iload_2`, `iload_3`, `lload_0`, `lload_1`, `lload_2`, `lload_3`, `fload_0`, `fload_1`, `fload_2`, `fload_3`, `dload_0`, `dload_1`, `dload_2`, `dload_3`, `aload_0`, `aload_1`, `aload_2`, `aload_3`, `istore`, `lstore`, `fstore`, `dstore`, `astore`, `istore_0`, `istore_1`, `istore_2`, `istore_3`, `lstore_0`, `lstore_1`, `lstore_2`, `lstore_3`, `fstore_0`, `fstore_1`, `fstore_2`, `fstore_3`, `dstore_0`, `dstore_1`, `dstore_2`, `dstore_3`, `astore_0`, `astore_1`, `astore_2`, `astore_3`, `iinc`, `wide` | `wide` só muda o tamanho do índice (u2) e da constante do `iinc` (s2). |
| Aritmética int | `iadd`, `isub`, `imul`, `idiv`, `irem`, `ineg`, `ishl`, `ishr`, `iushr`, `iand`, `ior`, `ixor`, `iinc` | Overflow em complemento de 2: calcule em `uint32_t` e converta para `int32_t`. `idiv`/`irem` por zero → ArithmeticException. |
| Aritmética long (cat. 2) | `ladd`, `lsub`, `lmul`, `ldiv`, `lrem`, `lneg`, `lshl`, `lshr`, `lushr`, `land`, `lor`, `lxor` | Calcule em `uint64_t`. Nos shifts o deslocamento é um **int** (cat. 1) e usa só 6 bits (`& 0x3F`). |
| Aritmética float | `fadd`, `fsub`, `fmul`, `fdiv`, `frem`, `fneg` | `frem` = `std::fmod`. Divisão por zero não lança exceção. |
| Aritmética double (cat. 2) | `dadd`, `dsub`, `dmul`, `ddiv`, `drem`, `dneg` | `drem` = `std::fmod`. |
| Conversões | `i2l`, `i2f`, `i2d`, `l2i`, `l2f`, `l2d`, `f2i`, `f2l`, `f2d`, `d2i`, `d2l`, `d2f`, `i2b`, `i2c`, `i2s` | `f2i`/`d2i`/`f2l`/`d2l`: tratar NaN → 0 e saturação antes do cast. `i2b`/`i2s` com sinal, `i2c` sem sinal. |
| Comparações e desvios | `lcmp`, `fcmpl`, `fcmpg`, `dcmpl`, `dcmpg`, `ifeq`, `ifne`, `iflt`, `ifge`, `ifgt`, `ifle`, `if_icmpeq`, `if_icmpne`, `if_icmplt`, `if_icmpge`, `if_icmpgt`, `if_icmple`, `if_acmpeq`, `if_acmpne`, `goto`, `ifnull`, `ifnonnull`, `goto_w` | `fcmpl`/`dcmpl` dão −1 com NaN; `fcmpg`/`dcmpg` dão 1. O javac escolhe uma ou outra para que comparações com NaN deem falso. |
| Switch | `tableswitch`, `lookupswitch` | Offsets relativos ao pc do opcode. |
| Sub-rotinas (bytecode antigo) | `jsr`, `ret`, `jsr_w` | Só aparecem em `.class` de javac ≤ 1.4 (blocos `finally`). Proibidas em classfile ≥ 51. Representar returnAddress como um valor de cat. 1. |
| Arrays (todas) | `newarray`, `anewarray`, `multianewarray`, `arraylength`, `iaload`, `laload`, `faload`, `daload`, `aaload`, `baload`, `caload`, `saload`, `iastore`, `lastore`, `fastore`, `dastore`, `aastore`, `bastore`, `castore`, `sastore` | Checar null (NullPointerException), índice (ArrayIndexOutOfBoundsException) e tamanho negativo (NegativeArraySizeException). `baload`/`bastore` servem para byte[] e boolean[]. `multianewarray` cria recursivamente, da dimensão mais externa para a mais interna. |
| Strings | `ldc`, `ldc_w` + simulação de métodos | Como só `Object.class` pode ser usada da API, `String`, `StringBuilder` (Java 5+) e `StringBuffer` (javac ≤ 1.4, ou seja, bytecode Java 2) precisam ser simulados no interpretador: `<init>`, `append(...)`, `toString()`, `length()`, `charAt()`, `equals()`, `String.valueOf` etc. |
| Métodos estáticos | `invokestatic`, `ireturn`, `lreturn`, `freturn`, `dreturn`, `areturn`, `return` | Inicializar a classe (`<clinit>`) antes da primeira chamada estática. |
| Métodos dinâmicos (instância), herança, polimorfismo, reescrita | `invokevirtual`, `invokespecial`, `invokeinterface` | `invokevirtual`/`invokeinterface`: procurar nome+descritor a partir da classe **real** do objeto, subindo pelas superclasses. `invokespecial`: construtores, métodos `private` e `super.m()`, sem despacho virtual. `java/lang/Object.<init>` é chamado por todo construtor; tratar como no-op ou carregar `Object.class`. |
| Atributos de classe (estáticos) | `getstatic`, `putstatic` | `getstatic java/lang/System.out` é caso especial (ver 5.3). |
| Atributos de instância | `getfield`, `putfield` | Campos herdados ficam no mesmo objeto; resolver o campo pela hierarquia. |
| Objetos | `new` [ + `dup` amarelo ] | Padrão do javac: `new C` / `dup` / args / `invokespecial C.<init>`. |
| Exceções | [ `athrow` amarelo ] + exceções lançadas pela própria JVM | Mesmo sem `athrow`, o tratamento de exceções exige percorrer a `exception_table` do atributo `Code` quando a JVM gera ArithmeticException, NullPointerException, ArrayIndexOutOfBoundsException, NegativeArraySizeException etc.: handler com `start_pc ≤ pc < end_pc` e `catch_type` compatível (0 = qualquer, usado por `finally`). Se não achar, desempilhar o frame e repetir no chamador. |
| NÃO implementar segundo o PDF | `pop`, `pop2`, `dup`, `dup_x1`, `dup_x2`, `dup2`, `dup2_x1`, `dup2_x2`, `swap`, `athrow`, `checkcast`, `instanceof`, `monitorenter`, `monitorexit` (amarelo); `breakpoint`, `impdep1`, `impdep2` (vermelho) | Ver o alerta da seção 1.4. |
| Fora do PDF | `invokedynamic` | Só decodificar no leitor-exibidor. Aparece em código Java 8 com lambdas/method references. |

### 5.2 Categorias computacionais 1 e 2 (long/double ocupam 2 slots)

| Categoria | Tipos | Slots em variáveis locais | Unidades na pilha (`max_stack`) |
|---|---|---|---|
| 1 | `int` (e boolean, byte, char, short, que viram int na pilha), `float`, `reference`, `returnAddress` | 1 | 1 |
| 2 | `long`, `double` | 2 (índices n e n+1; acessa-se sempre por n) | 2 |

- **Variáveis locais**: `lload 2` lê `local[2]` e `local[3]`; o índice 3 não pode ser usado à parte. `max_locals` já conta os 2 slots.
- **Passagem de argumentos**: em métodos de instância, `local[0] = this` e os argumentos começam em `local[1]`; em estáticos, começam em `local[0]`. Ao ler o descritor (ex.: `(IJD[Ljava/lang/String;)V`), `J` e `D` contam 2 slots e os demais contam 1. O mesmo cálculo dá o `count` do `invokeinterface`.
- **Pilha de operandos**: há duas representações possíveis:
  1. **Pilha de slots de 32 bits** (long/double divididos em parte alta e baixa). Acompanha diretamente `max_stack`/`max_locals`, e `pop2`/`dup2` operam em 2 slots sem consultar tipos. É a escolha mais simples.
  2. **Pilha de valores tipados de 64 bits** (um elemento por valor). Nesse caso `pop2`, `dup2`, `dup_x2`, `dup2_x1` e `dup2_x2` precisam olhar a categoria do topo para escolher a "forma" (seção 3.3).
- **Retorno**: `lreturn`/`dreturn` empilham um valor cat. 2 no frame do chamador. `getstatic`/`getfield` de campo `J`/`D` empilham cat. 2.
- **Constant pool**: `CONSTANT_Long`/`CONSTANT_Double` também ocupam 2 índices no pool.

### 5.3 Simulação de `System.out.println` / `print`

A API Java não pode ser usada (só `Object.class`), então a impressão é simulada. O javac gera:

```
getstatic     #2  <java/lang/System.out : Ljava/io/PrintStream;>
<empilha o argumento>              // iload, ldc, dload, aload, ...
invokevirtual #3  <java/io/PrintStream.println : (I)V>
```

- `getstatic` com classe `java/lang/System` e campo `out` (ou `err`): **não** carregar `System.class`. Empilhar uma referência sentinela que represente o PrintStream.
- `invokevirtual` com classe `java/io/PrintStream` e nome `println`/`print`: desempilhar os argumentos conforme o descritor (cat. 2 ocupa 2 slots), depois desempilhar a referência sentinela e imprimir na saída padrão (no `println`, com `\n`):

| Descritor | Como imprimir |
|---|---|
| `()V` | só a quebra de linha |
| `(I)V` | int com sinal (byte e short também usam `(I)V`) |
| `(J)V` | long com sinal (`%lld`/`PRId64`) |
| `(F)V`, `(D)V` | formato do Java (`Float.toString`/`Double.toString`): `1.0`, não `1`; notação `1.0E10` se \|x\| ≥ 10^7 ou < 10^−3; `NaN`, `Infinity`, `-Infinity`. Use a menor quantidade de dígitos que reproduz o valor (tente `%.{n}g` com n crescente até o valor voltar idêntico). |
| `(C)V` | o caractere (UTF-16 → UTF-8) |
| `(Z)V` | `true`/`false` (na pilha é int 0/1) |
| `(Ljava/lang/String;)V` | o conteúdo da string simulada (`null` se a referência for nula) |
| `(Ljava/lang/Object;)V` | `toString()` do objeto: para string simulada, o texto; para os demais, `NomeDaClasse@hash` |
| `([C)V` | os caracteres do array de char |

- **Concatenação de strings** (`"x = " + x`), no javac 5–8: `new java/lang/StringBuilder`, `dup`, `invokespecial StringBuilder.<init>()V`, uma sequência de `invokevirtual append(...)Ljava/lang/StringBuilder;` (cada uma retorna `this`) e `invokevirtual toString()Ljava/lang/String;`. No javac ≤ 1.4 (bytecode Java 2) a classe é `java/lang/StringBuffer`. Simular as duas. Repare que o padrão usa `dup` (amarelo).

### 5.4 Armadilhas de C++11 (comportamento indefinido)

- Overflow de inteiro com sinal é UB em C++: faça `iadd`/`isub`/`imul`/`ineg` (e as versões long) em `uint32_t`/`uint64_t` e converta o resultado.
- `INT32_MIN / -1` e `INT32_MIN % -1` derrubam o processo em x86 (SIGFPE no Linux, exceção de divisão no Windows): trate à parte (resultados `INT32_MIN` e `0`). O mesmo vale para long.
- Shift com quantidade ≥ largura do tipo é UB: aplique sempre `& 0x1F` (int) ou `& 0x3F` (long). `>>` em negativo é definido pela implementação no C++11 (o GCC faz shift aritmético). Para `iushr`/`lushr`, use tipos sem sinal.
- Cast de float/double fora da faixa para inteiro é UB: implemente a saturação e NaN → 0 explicitamente (`f2i`, `f2l`, `d2i`, `d2l`).
- Reinterpretar os bits de float/double (vindos do constant pool ou da pilha de slots de 32 bits): use `std::memcpy`, não cast de ponteiro (strict aliasing).
- Strings no constant pool são "modified UTF-8" (o `\0` vira `C0 80`, e caracteres fora do BMP viram pares surrogate de 3 bytes cada). Converter com cuidado para exibir.
