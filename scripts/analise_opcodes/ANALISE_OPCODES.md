# Análise de opcodes dos exemplos `exemplos_leitor_bytecode/`

> **Decisão do grupo:** a etapa 1 do interpretador usa a lista da **regra R2** (seção 2.4): 88 opcodes, que executam 11 programas com `main` e cobrem 16 dos 19 `.class` válidos. A R1 chega a 87, mas conta `Carta` e `Jogador` sem que nenhum `main` escolhido as execute. A etapa 2 completa a lista B (seção 3) e a etapa 3 a lista C (seção 4).

Para regenerar este relatório: `python -X utf8 scripts/analise_opcodes/analise.py` a partir da raiz do repositório.

Objetivo: descobrir quais instruções a JVM do grupo precisa implementar para rodar 80% e 100% dos `.class` de exemplo, o que falta para cobrir a JVM Java 8 inteira e quais métodos da API Java precisam ser simulados (só `java/lang/Object` pode vir da API).

## 0. Método e validação

- **Parser próprio** (`classfile.py`, só biblioteca padrão do Python): lê magic, versão, constant pool com as tags 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 15, 16 e 18 (Long/Double ocupam 2 slots), `access_flags`, `this`/`super`, interfaces, fields, methods e atributos; decodifica o atributo `Code` (`max_stack`, `max_locals`, `code[]`, `exception_table`, subatributos). Exige que o arquivo seja consumido até o último byte e que cada `Code` tenha o tamanho declarado.
- **Desmontador**: percorre `code[]` de cada método. Nomes e tamanhos de operandos de `0x00`–`0xC9` vêm da tabela da seção 3.3 de `INSTRUCOES_JVM.md`, lida pelo script e conferida com a seção 2 (vermelhos e amarelos). Casos variáveis: `tableswitch` (padding de 0–3 bytes até o próximo múltiplo de 4 **contado do início do `code[]`**, depois `default`, `low`, `high` e `high-low+1` offsets de 4 bytes), `lookupswitch` (padding, `default`, `npairs` e `npairs` pares de 8 bytes) e `wide` (4 bytes, ou 6 com `iinc`). Opcodes reservados (`0xCA`, `0xFE`, `0xFF`) ou inválidos (`0xCB`–`0xFD`) abortam a leitura, e o percurso tem de terminar exatamente em `code_length`.
- **Base de cálculo**: 20 arquivos lidos. `cafebabe.class` tem magic `0x4D5A9000` (`MZ`, um executável PE32 do Windows), não é `.class` e foi **excluído**. Restam **19 `.class` válidos**.
- **Validação**: 1616 instruções em 52 métodos (51 com `Code` + o método abstrato `Somar.somar(II)I`, que não tem `Code`), o que bate com o valor conhecido (1616 instruções em 52 métodos). Também conferi, método a método, a sequência (pc, mnemônico) com as saídas do javap em `tests/reference/javap/*.txt`: os 51 métodos com `Code` dos 19 arquivos são idênticos, sem nenhuma divergência.
- **Exceções**: nenhum dos 19 arquivos tem `exception_table` não vazia. Nenhum usa `wide`, `jsr`/`ret`, `goto_w`/`jsr_w`, `invokedynamic`, `athrow`, `checkcast`, `instanceof` ou `monitorenter`/`monitorexit`. Versões: major 46 (13: `Belote`, `Carta`, `double_aritmetica`, `double_cast`, `double_logico`, `fatorial`, `fibonacci`, `FibonacciRec`, `Jogador`, `lookupswitch`, `method_test`, `multi`, `tableswitch`); major 50 (1: `vetor2`); major 52 (5: `interface_test`, `soma_certo`, `soma_errado`, `Somar`, `vetor_8`).

## 1. Programas executáveis e regra de contagem

**Classes com `main`** (`public static void main(String[])`), 14 no total: `Belote`, `double_aritmetica`, `double_cast`, `double_logico`, `fatorial`, `fibonacci`, `FibonacciRec`, `interface_test`, `lookupswitch`, `method_test`, `multi`, `tableswitch`, `vetor2`, `vetor_8`.

**Classes sem `main`** (5): `Carta`, `Jogador`, `soma_certo`, `soma_errado`, `Somar`.

Dependências entre classes de exemplo (referências por instrução `new`/`anewarray`/`invoke*`/`get*`/`put*` e por `super`/`interfaces`; em todos os casos coincidem com as entradas `CONSTANT_Class` do pool):

| Classe | Depende diretamente de | Fecho transitivo (programa) | Usada por | Opcodes próprios | Opcodes do fecho |
|---|---|---|---|---|---|
| `Belote` | `Carta`, `Jogador` | `Belote`, `Carta`, `Jogador` | — | 50 | 54 |
| `Carta` | — | `Carta` | `Belote`, `Jogador` | 21 | 21 |
| `double_aritmetica` | — | `double_aritmetica` | — | 16 | 16 |
| `double_cast` | — | `double_cast` | — | 11 | 11 |
| `double_logico` | — | `double_logico` | — | 17 | 17 |
| `fatorial` | — | `fatorial` | — | 13 | 13 |
| `fibonacci` | — | `fibonacci` | — | 27 | 27 |
| `FibonacciRec` | — | `FibonacciRec` | — | 22 | 22 |
| `interface_test` | `soma_certo`, `soma_errado`, `Somar` | `interface_test`, `soma_certo`, `soma_errado`, `Somar` | — | 16 | 21 |
| `Jogador` | `Carta` | `Carta`, `Jogador` | `Belote` | 36 | 40 |
| `lookupswitch` | — | `lookupswitch` | — | 15 | 15 |
| `method_test` | — | `method_test` | — | 26 | 26 |
| `multi` | — | `multi` | — | 15 | 15 |
| `soma_certo` | `Somar` | `soma_certo`, `Somar` | `interface_test` | 7 | 7 |
| `soma_errado` | `Somar` | `soma_errado`, `Somar` | `interface_test` | 7 | 7 |
| `Somar` | — | `Somar` | `interface_test`, `soma_certo`, `soma_errado` | 0 | 0 |
| `tableswitch` | — | `tableswitch` | — | 15 | 15 |
| `vetor2` | — | `vetor2` | — | 46 | 46 |
| `vetor_8` | — | `vetor_8` | — | 43 | 43 |

Notas: `soma_certo` e `soma_errado` dependem de `Somar` porque implementam essa interface. `Somar` não tem `Code` (interface com constante e método abstrato), então contribui com 0 opcodes. `pi` de `Somar` foi embutido pelo compilador como `ldc2_w` em `interface_test`.

**Programa executável** = classe com `main` + classes de exemplo que ela referencia transitivamente. Para rodá-lo é preciso implementar a união dos opcodes de todo o fecho.

Regras de contagem avaliadas:

- **R1 (fecho, com contagem isolada das classes sem `main`)**: um arquivo conta como coberto quando os opcodes do seu fecho estão todos implementados. Uma classe com `main` exige o fecho inteiro (Belote exige Carta e Jogador). Uma classe sem `main` conta quando a classe que a usa é coberta **e também conta sozinha** quando o próprio fecho está implementado (Carta sozinha; Jogador com Carta; soma_certo com Somar). Na força bruta, as seleções válidas são os subconjuntos **fechados** por dependência com pelo menos 16 arquivos.
- **R2, só programas**: só os programas (`main` + fecho) contam; uma classe sem `main` só é coberta se alguma `main` coberta a usa. Força bruta sobre os 16384 subconjuntos das 14 classes com `main`.
- **R0, arquivo isolado sem dependências** (só como referência): cada arquivo conta pelos próprios opcodes, mesmo que não possa ser executado sozinho.

## 2. A) Seleção de 80% com união mínima de opcodes

**Conta**: 80% de 19 = 0,8 × 19 = 15,2 → ⌈15,2⌉ = **16 arquivos** (no mínimo). Força bruta: todas as C(19,16) + C(19,17) + C(19,18) + C(19,19) = 969 + 171 + 19 + 1 = **1160** combinações; 514 delas são fechadas por dependência (válidas na R1). Na R2, 16384 combinações de `main`s, das quais 300 cobrem 16 ou mais arquivos.

Critério: menor número de opcodes distintos na união; desempate pelo menor número de métodos de biblioteca a simular (sem contar `java/lang/Object`); depois menos campos e classes de biblioteca; depois mais arquivos cobertos.

### 2.1 Resultado (regra R1)

- **Mínimo: 87 opcodes distintos**, com 16 arquivos.
- **Arquivos escolhidos (16)**: `Carta`, `double_aritmetica`, `double_cast`, `double_logico`, `fatorial`, `fibonacci`, `FibonacciRec`, `interface_test`, `Jogador`, `lookupswitch`, `method_test`, `multi`, `soma_certo`, `soma_errado`, `Somar`, `tableswitch`.
- **Arquivos deixados de fora (3)**: `Belote`, `vetor2`, `vetor_8`.
- Métodos de biblioteca a simular nessa seleção: 11 (+ 1 campo(s) e 3 referência(s) a classes da API; detalhes na seção 5).

**Empates com 87 opcodes** (todas as seleções válidas na R1 que atingem o mínimo):

| # | Arquivos | Fora | Opcodes | Métodos de biblioteca | Campos | Classes API |
|---|---|---|---|---|---|---|
| 1 (escolhida) | 16 | `Belote`, `vetor2`, `vetor_8` | 87 | 11 | 1 | 3 |

**Não há empate**: só uma seleção válida atinge 87 opcodes, então o desempate por métodos de biblioteca não precisou ser aplicado. Nenhuma seleção com 17 ou mais arquivos atinge o mínimo (não existe arquivo "de graça", cujo fecho já esteja contido na lista A).

Próximas seleções (para comparação), as menores uniões acima do mínimo:

| Opcodes | Arquivos | Fora | Métodos de biblioteca |
|---|---|---|---|
| 88 | 16 | `method_test`, `vetor2`, `vetor_8` | 8 |
| 89 | 16 | `double_aritmetica`, `double_logico`, `method_test` | 10 |
| 89 | 16 | `double_logico`, `vetor2`, `vetor_8` | 11 |
| 90 | 16 | `double_aritmetica`, `vetor2`, `vetor_8` | 11 |
| 91 | 16 | `fibonacci`, `vetor2`, `vetor_8` | 11 |
| 92 | 16 | `double_logico`, `method_test`, `vetor2` | 10 |

### 2.2 Lista A: 87 opcodes, por categoria

- **constantes** (13): `0x01 aconst_null`, `0x02 iconst_m1`, `0x03 iconst_0`, `0x04 iconst_1`, `0x05 iconst_2`, `0x06 iconst_3`, `0x07 iconst_4`, `0x08 iconst_5`, `0x0F dconst_1`, `0x10 bipush`, `0x11 sipush`, `0x12 ldc`, `0x14 ldc2_w`
- **loads** (16): `0x1A iload_0`, `0x1B iload_1`, `0x1C iload_2`, `0x1D iload_3`, `0x1E lload_0`, `0x20 lload_2`, `0x26 dload_0`, `0x27 dload_1`, `0x28 dload_2`, `0x29 dload_3`, `0x2A aload_0`, `0x2B aload_1`, `0x2C aload_2`, `0x2D aload_3`, `0x30 faload`, `0x32 aaload`
- **stores** (10): `0x3C istore_1`, `0x3D istore_2`, `0x3E istore_3`, `0x48 dstore_1`, `0x4A dstore_3`, `0x4C astore_1`, `0x4D astore_2`, `0x4E astore_3`, `0x51 fastore`, `0x53 aastore`
- **pilha** (1): `0x59 dup` **[AMARELO]**
- **aritmética** (11): `0x60 iadd`, `0x63 dadd`, `0x64 isub`, `0x65 lsub`, `0x67 dsub`, `0x68 imul`, `0x6B dmul`, `0x6F ddiv`, `0x73 drem`, `0x77 dneg`, `0x84 iinc`
- **conversões** (4): `0x86 i2f`, `0x8E d2i`, `0x8F d2l`, `0x90 d2f`
- **comparações** (10): `0x97 dcmpl`, `0x98 dcmpg`, `0x99 ifeq`, `0x9A ifne`, `0x9C ifge`, `0x9E ifle`, `0x9F if_icmpeq`, `0xA0 if_icmpne`, `0xA2 if_icmpge`, `0xA3 if_icmpgt`
- **controle** (8): `0xA7 goto`, `0xAA tableswitch`, `0xAB lookupswitch`, `0xAC ireturn`, `0xAD lreturn`, `0xAF dreturn`, `0xB0 areturn`, `0xB1 return`
- **referências/objetos** (11): `0xB2 getstatic`, `0xB4 getfield`, `0xB5 putfield`, `0xB6 invokevirtual`, `0xB7 invokespecial`, `0xB8 invokestatic`, `0xB9 invokeinterface`, `0xBB new`, `0xBC newarray`, `0xBD anewarray`, `0xBE arraylength`
- **estendidas** (3): `0xC5 multianewarray`, `0xC6 ifnull`, `0xC7 ifnonnull`

Contagem por categoria: constantes 13, loads 16, stores 10, pilha 1, aritmética 11, conversões 4, comparações 10, controle 8, referências/objetos 11, estendidas 3. **Total: 87.**

**Amarelos necessários na lista A** (marcados "não implementar" no PDF, mas usados pelos exemplos escolhidos): `0x59 dup` (usado em `Carta`, `interface_test`, `Jogador`, `method_test`). Sem eles, 86 opcodes são creme/branco.

### 2.3 Por que os arquivos de fora encarecem

"Traria a mais" = opcodes do fecho do arquivo que não estão na lista A. "Exclusivos" = opcodes que nenhum outro dos 19 arquivos usa.

| Arquivo de fora | Opcodes próprios | Traria a mais (fecho − A) | Exclusivos dele (nenhum outro arquivo usa) | Compartilhados só com outros arquivos de fora |
|---|---|---|---|---|
| `Belote` | 50 | 8: `0x15 iload`, `0x19 aload`, `0x36 istore`, `0x3A astore`, `0x3B istore_0`, `0x57 pop` [AMARELO], `0xA4 if_icmple`, `0xB3 putstatic` | 4: `0x3B istore_0`, `0x57 pop`, `0xA4 if_icmple`, `0xB3 putstatic` | `0x15 iload` (Belote, vetor2, vetor_8); `0x19 aload` (Belote, vetor2, vetor_8); `0x36 istore` (Belote, vetor2, vetor_8); `0x3A astore` (Belote, vetor2, vetor_8) |
| `vetor2` | 46 | 19: `0x0D fconst_2`, `0x15 iload`, `0x19 aload`, `0x2E iaload`, `0x2F laload`, `0x31 daload`, `0x33 baload`, `0x34 caload`, `0x35 saload`, `0x36 istore`, `0x3A astore`, `0x4F iastore`, `0x50 lastore`, `0x52 dastore`, `0x54 bastore`, `0x55 castore`, `0x56 sastore`, `0x5C dup2` [AMARELO], `0xA1 if_icmplt` | 5: `0x2F laload`, `0x31 daload`, `0x50 lastore`, `0x52 dastore`, `0xA1 if_icmplt` | `0x0D fconst_2` (vetor2, vetor_8); `0x15 iload` (Belote, vetor2, vetor_8); `0x19 aload` (Belote, vetor2, vetor_8); `0x2E iaload` (vetor2, vetor_8); `0x33 baload` (vetor2, vetor_8); `0x34 caload` (vetor2, vetor_8); `0x35 saload` (vetor2, vetor_8); `0x36 istore` (Belote, vetor2, vetor_8); `0x3A astore` (Belote, vetor2, vetor_8); `0x4F iastore` (vetor2, vetor_8); `0x54 bastore` (vetor2, vetor_8); `0x55 castore` (vetor2, vetor_8); `0x56 sastore` (vetor2, vetor_8); `0x5C dup2` (vetor2, vetor_8) |
| `vetor_8` | 43 | 14: `0x0D fconst_2`, `0x15 iload`, `0x19 aload`, `0x2E iaload`, `0x33 baload`, `0x34 caload`, `0x35 saload`, `0x36 istore`, `0x3A astore`, `0x4F iastore`, `0x54 bastore`, `0x55 castore`, `0x56 sastore`, `0x5C dup2` [AMARELO] | 0: — | `0x0D fconst_2` (vetor2, vetor_8); `0x15 iload` (Belote, vetor2, vetor_8); `0x19 aload` (Belote, vetor2, vetor_8); `0x2E iaload` (vetor2, vetor_8); `0x33 baload` (vetor2, vetor_8); `0x34 caload` (vetor2, vetor_8); `0x35 saload` (vetor2, vetor_8); `0x36 istore` (Belote, vetor2, vetor_8); `0x3A astore` (Belote, vetor2, vetor_8); `0x4F iastore` (vetor2, vetor_8); `0x54 bastore` (vetor2, vetor_8); `0x55 castore` (vetor2, vetor_8); `0x56 sastore` (vetor2, vetor_8); `0x5C dup2` (vetor2, vetor_8) |

Juntos, os 3 arquivos de fora trazem 23 opcodes a mais (é a diferença B − A, seção 3). Os três compartilham as formas com índice explícito `iload`/`aload`/`istore`/`astore` (variáveis locais de índice ≥ 4, que não têm forma curta `_0`..`_3`). `vetor2` e `vetor_8` acrescentam os acessos a arrays de int/byte/char/short (e `vetor2` também long/double), `fconst_2` e `dup2`; `Belote` acrescenta `pop`, `putstatic`, `istore_0` e `if_icmple`.

### 2.4 Comparação entre as regras

| Regra | Mínimo de opcodes | Seleção vencedora (arquivos fora) | Arquivos cobertos | Métodos de biblioteca | Nº de seleções empatadas | Listas de opcodes distintas no empate |
|---|---|---|---|---|---|---|
| R1 | 87 | `Belote`, `vetor2`, `vetor_8` | 16 | 11 | 1 | 1 |
| R2 (só programas, ADOTADA) | 88 | `method_test`, `vetor2`, `vetor_8` | 16 | 8 | 1 | 1 |
| R0 (isolado, sem dependências) | 87 | `Belote`, `vetor2`, `vetor_8` | 16 | 11 | 1 | 1 |

As regras R1 e R2 **diferem**. Na R2 a melhor escolha é rodar os programas `Belote`, `double_aritmetica`, `double_cast`, `double_logico`, `fatorial`, `fibonacci`, `FibonacciRec`, `interface_test`, `lookupswitch`, `multi`, `tableswitch`, que cobrem 16 arquivos com 88 opcodes.

- Opcodes na R2 que não estão na A (R1): `0x15 iload`, `0x19 aload`, `0x36 istore`, `0x3A astore`, `0x3B istore_0`, `0x57 pop`, `0xA4 if_icmple`, `0xB3 putstatic`.
- Opcodes na A (R1) que não estão na R2: `0x1E lload_0`, `0x20 lload_2`, `0x26 dload_0`, `0x28 dload_2`, `0x65 lsub`, `0xAD lreturn`, `0xAF dreturn`.

Lista completa da R2 (88 opcodes):

- **constantes** (13): `0x01 aconst_null`, `0x02 iconst_m1`, `0x03 iconst_0`, `0x04 iconst_1`, `0x05 iconst_2`, `0x06 iconst_3`, `0x07 iconst_4`, `0x08 iconst_5`, `0x0F dconst_1`, `0x10 bipush`, `0x11 sipush`, `0x12 ldc`, `0x14 ldc2_w`
- **loads** (14): `0x15 iload`, `0x19 aload`, `0x1A iload_0`, `0x1B iload_1`, `0x1C iload_2`, `0x1D iload_3`, `0x27 dload_1`, `0x29 dload_3`, `0x2A aload_0`, `0x2B aload_1`, `0x2C aload_2`, `0x2D aload_3`, `0x30 faload`, `0x32 aaload`
- **stores** (13): `0x36 istore`, `0x3A astore`, `0x3B istore_0`, `0x3C istore_1`, `0x3D istore_2`, `0x3E istore_3`, `0x48 dstore_1`, `0x4A dstore_3`, `0x4C astore_1`, `0x4D astore_2`, `0x4E astore_3`, `0x51 fastore`, `0x53 aastore`
- **pilha** (2): `0x57 pop` **[AMARELO]**, `0x59 dup` **[AMARELO]**
- **aritmética** (10): `0x60 iadd`, `0x63 dadd`, `0x64 isub`, `0x67 dsub`, `0x68 imul`, `0x6B dmul`, `0x6F ddiv`, `0x73 drem`, `0x77 dneg`, `0x84 iinc`
- **conversões** (4): `0x86 i2f`, `0x8E d2i`, `0x8F d2l`, `0x90 d2f`
- **comparações** (11): `0x97 dcmpl`, `0x98 dcmpg`, `0x99 ifeq`, `0x9A ifne`, `0x9C ifge`, `0x9E ifle`, `0x9F if_icmpeq`, `0xA0 if_icmpne`, `0xA2 if_icmpge`, `0xA3 if_icmpgt`, `0xA4 if_icmple`
- **controle** (6): `0xA7 goto`, `0xAA tableswitch`, `0xAB lookupswitch`, `0xAC ireturn`, `0xB0 areturn`, `0xB1 return`
- **referências/objetos** (12): `0xB2 getstatic`, `0xB3 putstatic`, `0xB4 getfield`, `0xB5 putfield`, `0xB6 invokevirtual`, `0xB7 invokespecial`, `0xB8 invokestatic`, `0xB9 invokeinterface`, `0xBB new`, `0xBC newarray`, `0xBD anewarray`, `0xBE arraylength`
- **estendidas** (3): `0xC5 multianewarray`, `0xC6 ifnull`, `0xC7 ifnonnull`

Métodos de biblioteca na R2 (8): `java/io/PrintStream.print:(I)V`, `java/io/PrintStream.print:(Ljava/lang/String;)V`, `java/io/PrintStream.println:(D)V`, `java/io/PrintStream.println:(F)V`, `java/io/PrintStream.println:(I)V`, `java/io/PrintStream.println:(J)V`, `java/io/PrintStream.println:(Ljava/lang/String;)V`, `java/lang/String.<init>:()V`. Em relação à A (R1), a R2 dispensa `java/lang/StringBuffer.<init>:()V`, `java/lang/StringBuffer.append:(Ljava/lang/String;)Ljava/lang/StringBuffer;`, `java/lang/StringBuffer.toString:()Ljava/lang/String;` e não exige nenhum método novo.

Leitura prática: a A (R1) conta `Carta` e `Jogador` como cobertas sem que nenhum programa da seleção execute o código delas (só `Belote` as usa, e `Belote` está fora). A R2 custa 1 opcode a mais, mas tudo o que ela cobre roda de fato, e ela dispensa a simulação de `StringBuffer`. Se o professor contar só o que é executado a partir de um `main`, a lista da R2 é a escolha segura.

Empates da R2 com 88 opcodes:

| # | Programas (main) escolhidos | Arquivos cobertos | Fora | Métodos de biblioteca |
|---|---|---|---|---|
| 1 | `Belote`, `double_aritmetica`, `double_cast`, `double_logico`, `fatorial`, `fibonacci`, `FibonacciRec`, `interface_test`, `lookupswitch`, `multi`, `tableswitch` | 16 | `method_test`, `vetor2`, `vetor_8` | 8 |

Observação: a solução da R2 executa 11 dos 14 programas com `main` (78,6%). Se a meta de 80% fosse contada sobre os programas, e não sobre os arquivos, seriam ⌈0,8 × 14⌉ = ⌈11,2⌉ = 12 programas; o mínimo nesse caso é **90 opcodes** (solução única), deixando de fora `Belote`, `method_test`. Essa variante não foi pedida e fica só como alerta.

A R0 (sem dependências) chega à mesma lista A.

## 3. B) Lista 100%: união dos 19 arquivos válidos (110 opcodes)

- **constantes** (14): `0x01 aconst_null`, `0x02 iconst_m1`, `0x03 iconst_0`, `0x04 iconst_1`, `0x05 iconst_2`, `0x06 iconst_3`, `0x07 iconst_4`, `0x08 iconst_5`, `0x0D fconst_2`, `0x0F dconst_1`, `0x10 bipush`, `0x11 sipush`, `0x12 ldc`, `0x14 ldc2_w`
- **loads** (24): `0x15 iload`, `0x19 aload`, `0x1A iload_0`, `0x1B iload_1`, `0x1C iload_2`, `0x1D iload_3`, `0x1E lload_0`, `0x20 lload_2`, `0x26 dload_0`, `0x27 dload_1`, `0x28 dload_2`, `0x29 dload_3`, `0x2A aload_0`, `0x2B aload_1`, `0x2C aload_2`, `0x2D aload_3`, `0x2E iaload`, `0x2F laload`, `0x30 faload`, `0x31 daload`, `0x32 aaload`, `0x33 baload`, `0x34 caload`, `0x35 saload`
- **stores** (19): `0x36 istore`, `0x3A astore`, `0x3B istore_0`, `0x3C istore_1`, `0x3D istore_2`, `0x3E istore_3`, `0x48 dstore_1`, `0x4A dstore_3`, `0x4C astore_1`, `0x4D astore_2`, `0x4E astore_3`, `0x4F iastore`, `0x50 lastore`, `0x51 fastore`, `0x52 dastore`, `0x53 aastore`, `0x54 bastore`, `0x55 castore`, `0x56 sastore`
- **pilha** (3): `0x57 pop` **[AMARELO]**, `0x59 dup` **[AMARELO]**, `0x5C dup2` **[AMARELO]**
- **aritmética** (11): `0x60 iadd`, `0x63 dadd`, `0x64 isub`, `0x65 lsub`, `0x67 dsub`, `0x68 imul`, `0x6B dmul`, `0x6F ddiv`, `0x73 drem`, `0x77 dneg`, `0x84 iinc`
- **conversões** (4): `0x86 i2f`, `0x8E d2i`, `0x8F d2l`, `0x90 d2f`
- **comparações** (12): `0x97 dcmpl`, `0x98 dcmpg`, `0x99 ifeq`, `0x9A ifne`, `0x9C ifge`, `0x9E ifle`, `0x9F if_icmpeq`, `0xA0 if_icmpne`, `0xA1 if_icmplt`, `0xA2 if_icmpge`, `0xA3 if_icmpgt`, `0xA4 if_icmple`
- **controle** (8): `0xA7 goto`, `0xAA tableswitch`, `0xAB lookupswitch`, `0xAC ireturn`, `0xAD lreturn`, `0xAF dreturn`, `0xB0 areturn`, `0xB1 return`
- **referências/objetos** (12): `0xB2 getstatic`, `0xB3 putstatic`, `0xB4 getfield`, `0xB5 putfield`, `0xB6 invokevirtual`, `0xB7 invokespecial`, `0xB8 invokestatic`, `0xB9 invokeinterface`, `0xBB new`, `0xBC newarray`, `0xBD anewarray`, `0xBE arraylength`
- **estendidas** (3): `0xC5 multianewarray`, `0xC6 ifnull`, `0xC7 ifnonnull`

Contagem por categoria: constantes 14, loads 24, stores 19, pilha 3, aritmética 11, conversões 4, comparações 12, controle 8, referências/objetos 12, estendidas 3. **Total: 110** (107 creme/branco + 3 amarelos: `0x57 pop`, `0x59 dup`, `0x5C dup2`).

**Incremento B − A (23 opcodes)**, com os arquivos que usam cada um:

| Opcode | Categoria | Amarelo? | Usado em |
|---|---|---|---|
| `0x0D fconst_2` | constantes | não | `vetor2`, `vetor_8` |
| `0x15 iload` | loads | não | `Belote`, `vetor2`, `vetor_8` |
| `0x19 aload` | loads | não | `Belote`, `vetor2`, `vetor_8` |
| `0x2E iaload` | loads | não | `vetor2`, `vetor_8` |
| `0x2F laload` | loads | não | `vetor2` |
| `0x31 daload` | loads | não | `vetor2` |
| `0x33 baload` | loads | não | `vetor2`, `vetor_8` |
| `0x34 caload` | loads | não | `vetor2`, `vetor_8` |
| `0x35 saload` | loads | não | `vetor2`, `vetor_8` |
| `0x36 istore` | stores | não | `Belote`, `vetor2`, `vetor_8` |
| `0x3A astore` | stores | não | `Belote`, `vetor2`, `vetor_8` |
| `0x3B istore_0` | stores | não | `Belote` |
| `0x4F iastore` | stores | não | `vetor2`, `vetor_8` |
| `0x50 lastore` | stores | não | `vetor2` |
| `0x52 dastore` | stores | não | `vetor2` |
| `0x54 bastore` | stores | não | `vetor2`, `vetor_8` |
| `0x55 castore` | stores | não | `vetor2`, `vetor_8` |
| `0x56 sastore` | stores | não | `vetor2`, `vetor_8` |
| `0x57 pop` | pilha | sim | `Belote` |
| `0x5C dup2` | pilha | sim | `vetor2`, `vetor_8` |
| `0xA1 if_icmplt` | comparações | não | `vetor2` |
| `0xA4 if_icmple` | comparações | não | `Belote` |
| `0xB3 putstatic` | referências/objetos | não | `Belote` |

## 4. C) Restante para a JVM Java 8 completa (81 opcodes)

Universo: as 202 instruções da JVMS SE 8 (`0x00`–`0xC9`, incluindo `0xBA invokedynamic`), menos os 14 amarelos (`0x57`–`0x5F`, `0xBF`–`0xC3`); os 3 vermelhos (`0xCA`, `0xFE`, `0xFF`) já ficam fora da faixa. Isso dá 202 − 14 = **188** (187 creme/branco + `invokedynamic`). C = esse universo menos a lista B.

- **constantes** (7): `0x00 nop`, `0x09 lconst_0`, `0x0A lconst_1`, `0x0B fconst_0`, `0x0C fconst_1`, `0x0E dconst_0`, `0x13 ldc_w`
- **loads** (9): `0x16 lload`, `0x17 fload`, `0x18 dload`, `0x1F lload_1`, `0x21 lload_3`, `0x22 fload_0`, `0x23 fload_1`, `0x24 fload_2`, `0x25 fload_3`
- **stores** (14): `0x37 lstore`, `0x38 fstore`, `0x39 dstore`, `0x3F lstore_0`, `0x40 lstore_1`, `0x41 lstore_2`, `0x42 lstore_3`, `0x43 fstore_0`, `0x44 fstore_1`, `0x45 fstore_2`, `0x46 fstore_3`, `0x47 dstore_0`, `0x49 dstore_2`, `0x4B astore_0`
- **pilha** (0): —
- **aritmética** (26): `0x61 ladd`, `0x62 fadd`, `0x66 fsub`, `0x69 lmul`, `0x6A fmul`, `0x6C idiv`, `0x6D ldiv`, `0x6E fdiv`, `0x70 irem`, `0x71 lrem`, `0x72 frem`, `0x74 ineg`, `0x75 lneg`, `0x76 fneg`, `0x78 ishl`, `0x79 lshl`, `0x7A ishr`, `0x7B lshr`, `0x7C iushr`, `0x7D lushr`, `0x7E iand`, `0x7F land`, `0x80 ior`, `0x81 lor`, `0x82 ixor`, `0x83 lxor`
- **conversões** (11): `0x85 i2l`, `0x87 i2d`, `0x88 l2i`, `0x89 l2f`, `0x8A l2d`, `0x8B f2i`, `0x8C f2l`, `0x8D f2d`, `0x91 i2b`, `0x92 i2c`, `0x93 i2s`
- **comparações** (7): `0x94 lcmp`, `0x95 fcmpl`, `0x96 fcmpg`, `0x9B iflt`, `0x9D ifgt`, `0xA5 if_acmpeq`, `0xA6 if_acmpne`
- **controle** (3): `0xA8 jsr`, `0xA9 ret`, `0xAE freturn`
- **referências/objetos** (1): `0xBA invokedynamic`
- **estendidas** (3): `0xC4 wide`, `0xC8 goto_w`, `0xC9 jsr_w`

| Categoria | Qtde | Opcodes |
|---|---|---|
| constantes | 7 | `0x00 nop`, `0x09 lconst_0`, `0x0A lconst_1`, `0x0B fconst_0`, `0x0C fconst_1`, `0x0E dconst_0`, `0x13 ldc_w` |
| loads | 9 | `0x16 lload`, `0x17 fload`, `0x18 dload`, `0x1F lload_1`, `0x21 lload_3`, `0x22 fload_0`, `0x23 fload_1`, `0x24 fload_2`, `0x25 fload_3` |
| stores | 14 | `0x37 lstore`, `0x38 fstore`, `0x39 dstore`, `0x3F lstore_0`, `0x40 lstore_1`, `0x41 lstore_2`, `0x42 lstore_3`, `0x43 fstore_0`, `0x44 fstore_1`, `0x45 fstore_2`, `0x46 fstore_3`, `0x47 dstore_0`, `0x49 dstore_2`, `0x4B astore_0` |
| pilha | 0 | — |
| aritmética | 26 | `0x61 ladd`, `0x62 fadd`, `0x66 fsub`, `0x69 lmul`, `0x6A fmul`, `0x6C idiv`, `0x6D ldiv`, `0x6E fdiv`, `0x70 irem`, `0x71 lrem`, `0x72 frem`, `0x74 ineg`, `0x75 lneg`, `0x76 fneg`, `0x78 ishl`, `0x79 lshl`, `0x7A ishr`, `0x7B lshr`, `0x7C iushr`, `0x7D lushr`, `0x7E iand`, `0x7F land`, `0x80 ior`, `0x81 lor`, `0x82 ixor`, `0x83 lxor` |
| conversões | 11 | `0x85 i2l`, `0x87 i2d`, `0x88 l2i`, `0x89 l2f`, `0x8A l2d`, `0x8B f2i`, `0x8C f2l`, `0x8D f2d`, `0x91 i2b`, `0x92 i2c`, `0x93 i2s` |
| comparações | 7 | `0x94 lcmp`, `0x95 fcmpl`, `0x96 fcmpg`, `0x9B iflt`, `0x9D ifgt`, `0xA5 if_acmpeq`, `0xA6 if_acmpne` |
| controle | 3 | `0xA8 jsr`, `0xA9 ret`, `0xAE freturn` |
| referências/objetos | 1 | `0xBA invokedynamic` |
| estendidas | 3 | `0xC4 wide`, `0xC8 goto_w`, `0xC9 jsr_w` |
| **total** | **81** | |

**Conferência**: |B sem amarelos| + |C| = 107 + 81 = **188** = 188 (187 creme/branco + `invokedynamic`): confere.

Os 3 amarelos que os exemplos usam (`0x57 pop`, `0x59 dup`, `0x5C dup2`) ficam fora dessa conta. Somados, a implementação completa para rodar todos os exemplos e cobrir o Java 8 é 110 + 81 = 191 opcodes (188 + 3 amarelos).

## 5. D) Métodos e campos da API Java a simular

Só `java/lang/Object` pode vir da API. `invokespecial java/lang/Object.<init>:()V` aparece em todos os construtores (permitido, não precisa simular). Também conto as constantes `String` carregadas por `ldc` (exigem uma representação de `java/lang/String`).

### 5.1 Por arquivo

| Arquivo | Na seleção A? | Métodos a simular | Campos | Classes da API (instrução) | `ldc` de String |
|---|---|---|---|---|---|
| `Belote` | **não** | `java/io/PrintStream.println:(I)V`<br>`java/io/PrintStream.println:(Ljava/lang/String;)V` | `java/lang/System.out:Ljava/io/PrintStream;` | `anewarray java/lang/String` | 38 |
| `Carta` | sim | `java/io/PrintStream.println:(I)V`<br>`java/io/PrintStream.println:(Ljava/lang/String;)V`<br>`java/lang/String.<init>:()V` | `java/lang/System.out:Ljava/io/PrintStream;` | `new java/lang/String` | 10 |
| `double_aritmetica` | sim | `java/io/PrintStream.println:(D)V` | `java/lang/System.out:Ljava/io/PrintStream;` | — | 0 |
| `double_cast` | sim | `java/io/PrintStream.println:(F)V`<br>`java/io/PrintStream.println:(I)V`<br>`java/io/PrintStream.println:(J)V` | `java/lang/System.out:Ljava/io/PrintStream;` | — | 0 |
| `double_logico` | sim | `java/io/PrintStream.println:(D)V`<br>`java/io/PrintStream.println:(I)V` | `java/lang/System.out:Ljava/io/PrintStream;` | — | 0 |
| `fatorial` | sim | `java/io/PrintStream.println:(I)V` | `java/lang/System.out:Ljava/io/PrintStream;` | — | 0 |
| `fibonacci` | sim | `java/io/PrintStream.println:(F)V` | `java/lang/System.out:Ljava/io/PrintStream;` | — | 0 |
| `FibonacciRec` | sim | `java/io/PrintStream.print:(I)V`<br>`java/io/PrintStream.print:(Ljava/lang/String;)V` | `java/lang/System.out:Ljava/io/PrintStream;` | — | 2 |
| `interface_test` | sim | `java/io/PrintStream.println:(D)V`<br>`java/io/PrintStream.println:(I)V` | `java/lang/System.out:Ljava/io/PrintStream;` | — | 0 |
| `Jogador` | sim | — | — | — | 3 |
| `lookupswitch` | sim | `java/io/PrintStream.println:(I)V`<br>`java/io/PrintStream.println:(Ljava/lang/String;)V` | `java/lang/System.out:Ljava/io/PrintStream;` | — | 1 |
| `method_test` | sim | `java/io/PrintStream.println:(D)V`<br>`java/io/PrintStream.println:(I)V`<br>`java/io/PrintStream.println:(J)V`<br>`java/io/PrintStream.println:(Ljava/lang/String;)V`<br>`java/lang/StringBuffer.<init>:()V`<br>`java/lang/StringBuffer.append:(Ljava/lang/String;)Ljava/lang/StringBuffer;`<br>`java/lang/StringBuffer.toString:()Ljava/lang/String;` | `java/lang/System.out:Ljava/io/PrintStream;` | `new java/lang/StringBuffer` | 2 |
| `multi` | sim | `java/io/PrintStream.println:(Ljava/lang/String;)V` | `java/lang/System.out:Ljava/io/PrintStream;` | `multianewarray [[Ljava/lang/String;` | 3 |
| `soma_certo` | sim | — | — | — | 0 |
| `soma_errado` | sim | — | — | — | 0 |
| `Somar` | sim | — | — | — | 0 |
| `tableswitch` | sim | `java/io/PrintStream.println:(I)V`<br>`java/io/PrintStream.println:(Ljava/lang/String;)V` | `java/lang/System.out:Ljava/io/PrintStream;` | — | 1 |
| `vetor2` | **não** | `java/io/PrintStream.println:()V`<br>`java/io/PrintStream.println:(C)V`<br>`java/io/PrintStream.println:(D)V`<br>`java/io/PrintStream.println:(F)V`<br>`java/io/PrintStream.println:(I)V`<br>`java/io/PrintStream.println:(J)V` | `java/lang/System.out:Ljava/io/PrintStream;` | — | 0 |
| `vetor_8` | **não** | `java/io/PrintStream.println:()V`<br>`java/io/PrintStream.println:(C)V`<br>`java/io/PrintStream.println:(F)V`<br>`java/io/PrintStream.println:(I)V` | `java/lang/System.out:Ljava/io/PrintStream;` | — | 0 |

### 5.2 Total da seleção A (16 arquivos)

**Métodos (11)**:

- `java/io/PrintStream.print:(I)V`: `FibonacciRec`
- `java/io/PrintStream.print:(Ljava/lang/String;)V`: `FibonacciRec`
- `java/io/PrintStream.println:(D)V`: `double_aritmetica`, `double_logico`, `interface_test`, `method_test`
- `java/io/PrintStream.println:(F)V`: `double_cast`, `fibonacci`
- `java/io/PrintStream.println:(I)V`: `Carta`, `double_cast`, `double_logico`, `fatorial`, `interface_test`, `lookupswitch`, `method_test`, `tableswitch`
- `java/io/PrintStream.println:(J)V`: `double_cast`, `method_test`
- `java/io/PrintStream.println:(Ljava/lang/String;)V`: `Carta`, `lookupswitch`, `method_test`, `multi`, `tableswitch`
- `java/lang/String.<init>:()V`: `Carta`
- `java/lang/StringBuffer.<init>:()V`: `method_test`
- `java/lang/StringBuffer.append:(Ljava/lang/String;)Ljava/lang/StringBuffer;`: `method_test`
- `java/lang/StringBuffer.toString:()Ljava/lang/String;`: `method_test`

**Campos (1)**:

- `java/lang/System.out:Ljava/io/PrintStream;`: `Carta`, `double_aritmetica`, `double_cast`, `double_logico`, `fatorial`, `fibonacci`, `FibonacciRec`, `interface_test`, `lookupswitch`, `method_test`, `multi`, `tableswitch`

**Classes da API citadas por instrução (3)**:

- `multianewarray [[Ljava/lang/String;`: `multi`
- `new java/lang/String`: `Carta`
- `new java/lang/StringBuffer`: `method_test`

**Constantes String via `ldc`**: 22 ocorrências em `Carta`, `FibonacciRec`, `Jogador`, `lookupswitch`, `method_test`, `multi`, `tableswitch`.

### 5.3 Total dos 19 arquivos

**Métodos (13)**:

- `java/io/PrintStream.print:(I)V`: `FibonacciRec`
- `java/io/PrintStream.print:(Ljava/lang/String;)V`: `FibonacciRec`
- `java/io/PrintStream.println:()V`: `vetor2`, `vetor_8`
- `java/io/PrintStream.println:(C)V`: `vetor2`, `vetor_8`
- `java/io/PrintStream.println:(D)V`: `double_aritmetica`, `double_logico`, `interface_test`, `method_test`, `vetor2`
- `java/io/PrintStream.println:(F)V`: `double_cast`, `fibonacci`, `vetor2`, `vetor_8`
- `java/io/PrintStream.println:(I)V`: `Belote`, `Carta`, `double_cast`, `double_logico`, `fatorial`, `interface_test`, `lookupswitch`, `method_test`, `tableswitch`, `vetor2`, `vetor_8`
- `java/io/PrintStream.println:(J)V`: `double_cast`, `method_test`, `vetor2`
- `java/io/PrintStream.println:(Ljava/lang/String;)V`: `Belote`, `Carta`, `lookupswitch`, `method_test`, `multi`, `tableswitch`
- `java/lang/String.<init>:()V`: `Carta`
- `java/lang/StringBuffer.<init>:()V`: `method_test`
- `java/lang/StringBuffer.append:(Ljava/lang/String;)Ljava/lang/StringBuffer;`: `method_test`
- `java/lang/StringBuffer.toString:()Ljava/lang/String;`: `method_test`

**Campos (1)**:

- `java/lang/System.out:Ljava/io/PrintStream;`: `Belote`, `Carta`, `double_aritmetica`, `double_cast`, `double_logico`, `fatorial`, `fibonacci`, `FibonacciRec`, `interface_test`, `lookupswitch`, `method_test`, `multi`, `tableswitch`, `vetor2`, `vetor_8`

**Classes da API citadas por instrução (4)**:

- `anewarray java/lang/String`: `Belote`
- `multianewarray [[Ljava/lang/String;`: `multi`
- `new java/lang/String`: `Carta`
- `new java/lang/StringBuffer`: `method_test`

**Constantes String via `ldc`**: 60 ocorrências em `Belote`, `Carta`, `FibonacciRec`, `Jogador`, `lookupswitch`, `method_test`, `multi`, `tableswitch`.

**Diferença total − A**: métodos `java/io/PrintStream.println:()V`, `java/io/PrintStream.println:(C)V`; campos —; classes `anewarray java/lang/String`.

Não há `java/util/Scanner`, `StringBuilder`, `Math` nem entrada de dados nos exemplos. A concatenação de String só aparece em `method_test` (major 46), que usa `StringBuffer`; código Java 8 novo que concatene strings vai gerar `java/lang/StringBuilder`.

## 6. E) Tabela por arquivo

| Arquivo | main? | major | Métodos (com Code) | Instruções | Opcodes distintos | Amarelos usados | Classes de exemplo referenciadas (diretas) | Métodos de biblioteca a simular | Exceções? | Na seleção A? |
|---|---|---|---|---|---|---|---|---|---|---|
| `Belote.class` | sim | 46 | 5 (5) | 487 | 50 | `0x57 pop`, `0x59 dup` | `Carta`, `Jogador` | 2: `PrintStream.println(int)`, `PrintStream.println(String)` | não | **não** |
| `Carta.class` | não | 46 | 2 (2) | 72 | 21 | `0x59 dup` | — | 3: `PrintStream.println(int)`, `PrintStream.println(String)`, `String.<init>()` | não | sim |
| `double_aritmetica.class` | sim | 46 | 2 (2) | 37 | 16 | — | — | 1: `PrintStream.println(double)` | não | sim |
| `double_cast.class` | sim | 46 | 2 (2) | 18 | 11 | — | — | 3: `PrintStream.println(float)`, `PrintStream.println(int)`, `PrintStream.println(long)` | não | sim |
| `double_logico.class` | sim | 46 | 2 (2) | 29 | 17 | — | — | 2: `PrintStream.println(double)`, `PrintStream.println(int)` | não | sim |
| `fatorial.class` | sim | 46 | 3 (3) | 19 | 13 | — | — | 1: `PrintStream.println(int)` | não | sim |
| `fibonacci.class` | sim | 46 | 3 (3) | 55 | 27 | — | — | 1: `PrintStream.println(float)` | não | sim |
| `FibonacciRec.class` | sim | 46 | 3 (3) | 38 | 22 | — | — | 2: `PrintStream.print(int)`, `PrintStream.print(String)` | não | sim |
| `interface_test.class` | sim | 52 | 2 (2) | 31 | 16 | `0x59 dup` | `soma_certo`, `soma_errado`, `Somar` | 2: `PrintStream.println(double)`, `PrintStream.println(int)` | não | sim |
| `Jogador.class` | não | 46 | 5 (5) | 152 | 36 | `0x59 dup` | `Carta` | 0: — | não | sim |
| `lookupswitch.class` | sim | 46 | 3 (3) | 37 | 15 | — | — | 2: `PrintStream.println(int)`, `PrintStream.println(String)` | não | sim |
| `method_test.class` | sim | 46 | 6 (6) | 45 | 26 | `0x59 dup` | — | 7: `PrintStream.println(double)`, `PrintStream.println(int)`, `PrintStream.println(long)`, `PrintStream.println(String)`, `StringBuffer.<init>()`, `StringBuffer.append(String)`, `StringBuffer.toString()` | não | sim |
| `multi.class` | sim | 46 | 2 (2) | 47 | 15 | — | — | 1: `PrintStream.println(String)` | não | sim |
| `soma_certo.class` | não | 52 | 2 (2) | 7 | 7 | — | `Somar` | 0: — | não | sim |
| `soma_errado.class` | não | 52 | 2 (2) | 7 | 7 | — | `Somar` | 0: — | não | sim |
| `Somar.class` | não | 52 | 1 (0) | 0 | 0 | — | — | 0: — | não | sim |
| `tableswitch.class` | sim | 46 | 3 (3) | 37 | 15 | — | — | 2: `PrintStream.println(int)`, `PrintStream.println(String)` | não | sim |
| `vetor2.class` | sim | 50 | 2 (2) | 213 | 46 | `0x59 dup`, `0x5C dup2` | — | 6: `PrintStream.println()`, `PrintStream.println(char)`, `PrintStream.println(double)`, `PrintStream.println(float)`, `PrintStream.println(int)`, `PrintStream.println(long)` | não | **não** |
| `vetor_8.class` | sim | 52 | 2 (2) | 285 | 43 | `0x59 dup`, `0x5C dup2` | — | 4: `PrintStream.println()`, `PrintStream.println(char)`, `PrintStream.println(float)`, `PrintStream.println(int)` | não | **não** |
| `cafebabe.class` | — | — | — | — | — | — | — | — | — | excluído (magic `0x4D5A9000`) |
| **Total (19 válidos)** | 14 | | 52 (51) | **1616** | 110 (união) | 3 | | 13 (união) | 0 | 16 |

### 6.1 Opcodes × arquivos (lista B)

| Opcode | Categoria | Nº de arquivos | Ocorrências | Arquivos | Na A? |
|---|---|---|---|---|---|
| `0x01 aconst_null` | constantes | 2 | 4 | `Belote`, `Jogador` | sim |
| `0x02 iconst_m1` | constantes | 2 | 4 | `lookupswitch`, `tableswitch` | sim |
| `0x03 iconst_0` | constantes | 9 | 78 | `Belote`, `double_logico`, `fibonacci`, `Jogador`, `lookupswitch`, `multi`, `tableswitch`, `vetor2`, `vetor_8` | sim |
| `0x04 iconst_1` | constantes | 11 | 47 | `Belote`, `Carta`, `fatorial`, `fibonacci`, `FibonacciRec`, `Jogador`, `lookupswitch`, `multi`, `tableswitch`, `vetor2`, `vetor_8` | sim |
| `0x05 iconst_2` | constantes | 9 | 29 | `Belote`, `Carta`, `fibonacci`, `FibonacciRec`, `interface_test`, `method_test`, `tableswitch`, `vetor2`, `vetor_8` | sim |
| `0x06 iconst_3` | constantes | 6 | 32 | `Belote`, `Carta`, `method_test`, `tableswitch`, `vetor2`, `vetor_8` | sim |
| `0x07 iconst_4` | constantes | 4 | 19 | `Belote`, `Jogador`, `vetor2`, `vetor_8` | sim |
| `0x08 iconst_5` | constantes | 3 | 4 | `Belote`, `multi`, `vetor_8` | sim |
| `0x0D fconst_2` | constantes | 2 | 3 | `vetor2`, `vetor_8` | **não** |
| `0x0F dconst_1` | constantes | 1 | 1 | `double_logico` | sim |
| `0x10 bipush` | constantes | 9 | 53 | `Belote`, `fatorial`, `fibonacci`, `FibonacciRec`, `Jogador`, `lookupswitch`, `multi`, `vetor2`, `vetor_8` | sim |
| `0x11 sipush` | constantes | 3 | 4 | `lookupswitch`, `vetor2`, `vetor_8` | sim |
| `0x12 ldc` | constantes | 10 | 70 | `Belote`, `Carta`, `FibonacciRec`, `Jogador`, `lookupswitch`, `method_test`, `multi`, `tableswitch`, `vetor2`, `vetor_8` | sim |
| `0x14 ldc2_w` | constantes | 6 | 16 | `double_aritmetica`, `double_cast`, `double_logico`, `interface_test`, `method_test`, `vetor2` | sim |
| `0x15 iload` | loads | 3 | 46 | `Belote`, `vetor2`, `vetor_8` | **não** |
| `0x19 aload` | loads | 3 | 25 | `Belote`, `vetor2`, `vetor_8` | **não** |
| `0x1A iload_0` | loads | 7 | 22 | `Belote`, `fatorial`, `fibonacci`, `FibonacciRec`, `lookupswitch`, `method_test`, `tableswitch` | sim |
| `0x1B iload_1` | loads | 7 | 11 | `Belote`, `Carta`, `FibonacciRec`, `Jogador`, `method_test`, `soma_certo`, `soma_errado` | sim |
| `0x1C iload_2` | loads | 6 | 28 | `Belote`, `fibonacci`, `FibonacciRec`, `Jogador`, `soma_certo`, `soma_errado` | sim |
| `0x1D iload_3` | loads | 3 | 30 | `Belote`, `Carta`, `Jogador` | sim |
| `0x1E lload_0` | loads | 1 | 1 | `method_test` | sim |
| `0x20 lload_2` | loads | 1 | 1 | `method_test` | sim |
| `0x26 dload_0` | loads | 1 | 1 | `method_test` | sim |
| `0x27 dload_1` | loads | 3 | 13 | `double_aritmetica`, `double_cast`, `double_logico` | sim |
| `0x28 dload_2` | loads | 1 | 1 | `method_test` | sim |
| `0x29 dload_3` | loads | 2 | 9 | `double_aritmetica`, `double_logico` | sim |
| `0x2A aload_0` | loads | 18 | 52 | `Belote`, `Carta`, `double_aritmetica`, `double_cast`, `double_logico`, `fatorial`, `fibonacci`, `FibonacciRec`, `interface_test`, `Jogador`, `lookupswitch`, `method_test`, `multi`, `soma_certo`, `soma_errado`, `tableswitch`, `vetor2`, `vetor_8` | sim |
| `0x2B aload_1` | loads | 9 | 23 | `Belote`, `Carta`, `fibonacci`, `interface_test`, `Jogador`, `method_test`, `multi`, `vetor2`, `vetor_8` | sim |
| `0x2C aload_2` | loads | 6 | 8 | `Belote`, `Carta`, `interface_test`, `Jogador`, `vetor2`, `vetor_8` | sim |
| `0x2D aload_3` | loads | 3 | 5 | `interface_test`, `vetor2`, `vetor_8` | sim |
| `0x2E iaload` | loads | 2 | 5 | `vetor2`, `vetor_8` | **não** |
| `0x2F laload` | loads | 1 | 1 | `vetor2` | **não** |
| `0x30 faload` | loads | 3 | 4 | `fibonacci`, `vetor2`, `vetor_8` | sim |
| `0x31 daload` | loads | 1 | 1 | `vetor2` | **não** |
| `0x32 aaload` | loads | 3 | 51 | `Belote`, `Jogador`, `multi` | sim |
| `0x33 baload` | loads | 2 | 2 | `vetor2`, `vetor_8` | **não** |
| `0x34 caload` | loads | 2 | 2 | `vetor2`, `vetor_8` | **não** |
| `0x35 saload` | loads | 2 | 2 | `vetor2`, `vetor_8` | **não** |
| `0x36 istore` | stores | 3 | 21 | `Belote`, `vetor2`, `vetor_8` | **não** |
| `0x3A astore` | stores | 3 | 9 | `Belote`, `vetor2`, `vetor_8` | **não** |
| `0x3B istore_0` | stores | 1 | 1 | `Belote` | **não** |
| `0x3C istore_1` | stores | 2 | 3 | `Belote`, `FibonacciRec` | sim |
| `0x3D istore_2` | stores | 4 | 8 | `Belote`, `fibonacci`, `FibonacciRec`, `Jogador` | sim |
| `0x3E istore_3` | stores | 2 | 7 | `Belote`, `Jogador` | sim |
| `0x48 dstore_1` | stores | 3 | 3 | `double_aritmetica`, `double_cast`, `double_logico` | sim |
| `0x4A dstore_3` | stores | 2 | 2 | `double_aritmetica`, `double_logico` | sim |
| `0x4C astore_1` | stores | 8 | 14 | `Belote`, `Carta`, `fibonacci`, `interface_test`, `Jogador`, `multi`, `vetor2`, `vetor_8` | sim |
| `0x4D astore_2` | stores | 5 | 8 | `Belote`, `interface_test`, `Jogador`, `vetor2`, `vetor_8` | sim |
| `0x4E astore_3` | stores | 3 | 4 | `interface_test`, `vetor2`, `vetor_8` | sim |
| `0x4F iastore` | stores | 2 | 18 | `vetor2`, `vetor_8` | **não** |
| `0x50 lastore` | stores | 1 | 4 | `vetor2` | **não** |
| `0x51 fastore` | stores | 3 | 10 | `fibonacci`, `vetor2`, `vetor_8` | sim |
| `0x52 dastore` | stores | 1 | 3 | `vetor2` | **não** |
| `0x53 aastore` | stores | 3 | 32 | `Belote`, `Jogador`, `multi` | sim |
| `0x54 bastore` | stores | 2 | 5 | `vetor2`, `vetor_8` | **não** |
| `0x55 castore` | stores | 2 | 6 | `vetor2`, `vetor_8` | **não** |
| `0x56 sastore` | stores | 2 | 6 | `vetor2`, `vetor_8` | **não** |
| `0x57 pop` [AMARELO] | pilha | 1 | 1 | `Belote` | **não** |
| `0x59 dup` [AMARELO] | pilha | 7 | 80 | `Belote`, `Carta`, `interface_test`, `Jogador`, `method_test`, `vetor2`, `vetor_8` | sim |
| `0x5C dup2` [AMARELO] | pilha | 2 | 2 | `vetor2`, `vetor_8` | **não** |
| `0x60 iadd` | aritmética | 8 | 11 | `Belote`, `fibonacci`, `FibonacciRec`, `Jogador`, `method_test`, `soma_certo`, `vetor2`, `vetor_8` | sim |
| `0x63 dadd` | aritmética | 2 | 2 | `double_aritmetica`, `method_test` | sim |
| `0x64 isub` | aritmética | 5 | 8 | `fatorial`, `fibonacci`, `FibonacciRec`, `Jogador`, `soma_errado` | sim |
| `0x65 lsub` | aritmética | 1 | 1 | `method_test` | sim |
| `0x67 dsub` | aritmética | 1 | 1 | `double_aritmetica` | sim |
| `0x68 imul` | aritmética | 2 | 3 | `Belote`, `fatorial` | sim |
| `0x6B dmul` | aritmética | 1 | 1 | `double_aritmetica` | sim |
| `0x6F ddiv` | aritmética | 1 | 1 | `double_aritmetica` | sim |
| `0x73 drem` | aritmética | 1 | 1 | `double_aritmetica` | sim |
| `0x77 dneg` | aritmética | 1 | 1 | `double_aritmetica` | sim |
| `0x84 iinc` | aritmética | 6 | 34 | `Belote`, `fibonacci`, `FibonacciRec`, `Jogador`, `vetor2`, `vetor_8` | sim |
| `0x86 i2f` | conversões | 1 | 1 | `fibonacci` | sim |
| `0x8E d2i` | conversões | 1 | 1 | `double_cast` | sim |
| `0x8F d2l` | conversões | 1 | 1 | `double_cast` | sim |
| `0x90 d2f` | conversões | 1 | 1 | `double_cast` | sim |
| `0x97 dcmpl` | comparações | 1 | 2 | `double_logico` | sim |
| `0x98 dcmpg` | comparações | 1 | 1 | `double_logico` | sim |
| `0x99 ifeq` | comparações | 1 | 1 | `double_logico` | sim |
| `0x9A ifne` | comparações | 3 | 3 | `Belote`, `Carta`, `fatorial` | sim |
| `0x9C ifge` | comparações | 1 | 1 | `double_logico` | sim |
| `0x9E ifle` | comparações | 1 | 1 | `double_logico` | sim |
| `0x9F if_icmpeq` | comparações | 2 | 2 | `Belote`, `fibonacci` | sim |
| `0xA0 if_icmpne` | comparações | 4 | 9 | `Belote`, `Carta`, `fibonacci`, `Jogador` | sim |
| `0xA1 if_icmplt` | comparações | 1 | 8 | `vetor2` | **não** |
| `0xA2 if_icmpge` | comparações | 5 | 27 | `Belote`, `fibonacci`, `FibonacciRec`, `Jogador`, `vetor_8` | sim |
| `0xA3 if_icmpgt` | comparações | 1 | 1 | `FibonacciRec` | sim |
| `0xA4 if_icmple` | comparações | 1 | 1 | `Belote` | **não** |
| `0xA7 goto` | controle | 7 | 39 | `Belote`, `Carta`, `fibonacci`, `FibonacciRec`, `Jogador`, `vetor2`, `vetor_8` | sim |
| `0xAA tableswitch` | controle | 1 | 1 | `tableswitch` | sim |
| `0xAB lookupswitch` | controle | 1 | 1 | `lookupswitch` | sim |
| `0xAC ireturn` | controle | 8 | 18 | `fatorial`, `fibonacci`, `FibonacciRec`, `lookupswitch`, `method_test`, `soma_certo`, `soma_errado`, `tableswitch` | sim |
| `0xAD lreturn` | controle | 1 | 1 | `method_test` | sim |
| `0xAF dreturn` | controle | 1 | 1 | `method_test` | sim |
| `0xB0 areturn` | controle | 3 | 10 | `Belote`, `Jogador`, `method_test` | sim |
| `0xB1 return` | controle | 18 | 37 | `Belote`, `Carta`, `double_aritmetica`, `double_cast`, `double_logico`, `fatorial`, `fibonacci`, `FibonacciRec`, `interface_test`, `Jogador`, `lookupswitch`, `method_test`, `multi`, `soma_certo`, `soma_errado`, `tableswitch`, `vetor2`, `vetor_8` | sim |
| `0xB2 getstatic` | referências/objetos | 15 | 140 | `Belote`, `Carta`, `double_aritmetica`, `double_cast`, `double_logico`, `fatorial`, `fibonacci`, `FibonacciRec`, `interface_test`, `lookupswitch`, `method_test`, `multi`, `tableswitch`, `vetor2`, `vetor_8` | sim |
| `0xB3 putstatic` | referências/objetos | 1 | 2 | `Belote` | **não** |
| `0xB4 getfield` | referências/objetos | 3 | 48 | `Belote`, `Carta`, `Jogador` | sim |
| `0xB5 putfield` | referências/objetos | 2 | 11 | `Carta`, `Jogador` | sim |
| `0xB6 invokevirtual` | referências/objetos | 16 | 124 | `Belote`, `Carta`, `double_aritmetica`, `double_cast`, `double_logico`, `fatorial`, `fibonacci`, `FibonacciRec`, `interface_test`, `Jogador`, `lookupswitch`, `method_test`, `multi`, `tableswitch`, `vetor2`, `vetor_8` | sim |
| `0xB7 invokespecial` | referências/objetos | 18 | 30 | `Belote`, `Carta`, `double_aritmetica`, `double_cast`, `double_logico`, `fatorial`, `fibonacci`, `FibonacciRec`, `interface_test`, `Jogador`, `lookupswitch`, `method_test`, `multi`, `soma_certo`, `soma_errado`, `tableswitch`, `vetor2`, `vetor_8` | sim |
| `0xB8 invokestatic` | referências/objetos | 7 | 26 | `Belote`, `fatorial`, `fibonacci`, `FibonacciRec`, `lookupswitch`, `method_test`, `tableswitch` | sim |
| `0xB9 invokeinterface` | referências/objetos | 1 | 2 | `interface_test` | sim |
| `0xBB new` | referências/objetos | 5 | 12 | `Belote`, `Carta`, `interface_test`, `Jogador`, `method_test` | sim |
| `0xBC newarray` | referências/objetos | 3 | 15 | `fibonacci`, `vetor2`, `vetor_8` | sim |
| `0xBD anewarray` | referências/objetos | 2 | 6 | `Belote`, `Jogador` | sim |
| `0xBE arraylength` | referências/objetos | 2 | 8 | `Jogador`, `vetor_8` | sim |
| `0xC5 multianewarray` | estendidas | 1 | 1 | `multi` | sim |
| `0xC6 ifnull` | estendidas | 2 | 2 | `Belote`, `Jogador` | sim |
| `0xC7 ifnonnull` | estendidas | 1 | 1 | `Jogador` | sim |

## 7. Arquivos gerados

- `scripts/analise_opcodes/ANALISE_OPCODES.md` (este relatório)
- `scripts/analise_opcodes/analise.json` (dados)
- `scripts/analise_opcodes/classfile.py` (parser e desmontador)
- `scripts/analise_opcodes/coleta.py` (coleta por arquivo e validação contra o javap)
- `scripts/analise_opcodes/analise.py` (força bruta e geração do relatório)
