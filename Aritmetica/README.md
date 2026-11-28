# Aritmética BCD em NASM chamada por C

Projeto para Linux x86-64. O programa em C lê dois números decimais, converte para BCD compactado e chama duas rotinas NASM: uma soma e uma subtração.

| Arquivo | Conteúdo |
|---|---|
| `bcd.asm` | rotinas `bcd_add` e `bcd_sub` (e a rotina interna `bcd_valid`) |
| `bcd.h` | protótipos das rotinas e os códigos de retorno |
| `main.c` | leitura e conversão da entrada, impressão do resultado e testes (`--test`) |

## Representação BCD

BCD (*Binary Coded Decimal*) guarda cada algarismo decimal separado, em binário. No BCD **compactado**, cada algarismo ocupa um nibble (4 bits):

| Decimal | Binário comum | BCD compactado |
|---|---|---|
| 42 | `0x2A` = `0010 1010` | `0x42` = `0100 0010` (4 e 2) |
| 123 | `0x7B` | `0x123` |

Em um `uint64_t` cabem 16 nibbles, ou seja **16 algarismos**. O nibble mais baixo (bits 0–3) guarda as unidades, o seguinte as dezenas, e assim por diante. Os nibbles de `A` a `F` não são algarismos decimais, e as rotinas recusam números que os contenham.

Um detalhe útil: um número BCD escrito em hexadecimal "se lê" como o número decimal (`0x123` é 123).

## Interface C / Assembly

O Linux x86-64 usa a **System V AMD64 ABI**:

- os 4 primeiros argumentos inteiros ou ponteiros chegam em `RDI`, `RSI`, `RDX` e `RCX`, nessa ordem;
- o `int` de retorno volta em `EAX`;
- a rotina pode alterar `RAX`, `RCX`, `RDX`, `RSI`, `RDI` e `R8`–`R11`, mas precisa devolver `RBX`, `RBP` e `R12`–`R15` com o valor original.

| Chamada em C | Registradores |
|---|---|
| `bcd_add(a, b, &result)` | `RDI = a`, `RSI = b`, `RDX = &result` |
| `bcd_sub(a, b, &result, &negative)` | `RDI = a`, `RSI = b`, `RDX = &result`, `RCX = &negative` |

Como as funções precisam devolver duas informações (o resultado e o status, e na subtração também o sinal), o resultado volta por **ponteiro** e o status volta em `EAX`:

| `EAX` | Constante em `bcd.h` | Significado |
|---|---|---|
| 0 | `BCD_OK` | sucesso |
| 1 | `BCD_INVALID` | algum nibble de A a F; nada é escrito em `result`/`negative` |
| 2 | `BCD_OVERFLOW` | a soma passou de 16 algarismos; `result` recebe só os 16 algarismos de baixo |

Na subtração, `negative` recebe `1` quando `a < b` e `0` nos outros casos de sucesso. O resultado é sempre a magnitude `|a - b|`.

Cuidados com registradores no `bcd.asm`:

- `bcd_valid` usa `RCX` e `RDX`, que guardam os ponteiros de saída. Por isso as rotinas fazem `push` deles antes de validar e `pop` depois.
- Na subtração, o ponteiro `negative` fica em `R12`, porque `RCX` (`CL`) é necessário para os deslocamentos. Como `R12` é callee-saved, o valor original dele é salvo com `push r12` e restaurado antes de cada `ret`.
- Toda saída da função, inclusive a de erro, desfaz os `push` na ordem inversa, para que o `ret` encontre o endereço de retorno certo.

## Algoritmo

### Soma (`bcd_add`)

Igual à conta no papel, da direita para a esquerda, repetida 16 vezes:

1. pega o nibble mais baixo de cada operando (`and eax, 0x0f`);
2. `algarismo = a + b + vai_um` (dá de 0 a 19);
3. se `algarismo >= 10`: subtrai 10 e `vai_um = 1`; senão `vai_um = 0` (**correção decimal**);
4. coloca o algarismo na posição certa do resultado: desloca `4 * índice` bits (`shl rax, cl`) e junta com `or`;
5. desloca os operandos 4 bits para a direita (`shr`), trazendo o próximo algarismo para baixo.

Se sobrar `vai_um = 1` no final, o resultado tem 17 algarismos e a função retorna overflow.

Exemplo: `999 + 1` (`0x999 + 0x001`):

| Índice | alg. a | alg. b | vai-um anterior | soma | ≥ 10? | algarismo | vai-um novo | resultado |
|---|---|---|---|---|---|---|---|---|
| 0 | 9 | 1 | 0 | 10 | sim | 0 | 1 | `0x0` |
| 1 | 9 | 0 | 1 | 10 | sim | 0 | 1 | `0x00` |
| 2 | 9 | 0 | 1 | 10 | sim | 0 | 1 | `0x000` |
| 3 | 0 | 0 | 1 | 1 | não | 1 | 0 | `0x1000` |
| 4–15 | 0 | 0 | 0 | 0 | não | 0 | 0 | `0x1000` |

Resultado: `0x1000` = 1000.

Se a soma fosse em binário comum (`0x999 + 0x1 = 0x99A`), o resultado não seria um número BCD válido. É por isso que a correção decimal é necessária.

### Subtração (`bcd_sub`)

1. **Descobre quem é maior**: compara os algarismos do mais significativo para o menos. `ECX` começa em 60 (= 15 × 4, a posição do nibble mais alto) e desce de 4 em 4. No primeiro algarismo diferente já se sabe a resposta. Se `a < b`, troca os dois com `xchg` e marca `*negative = 1`. Assim a conta é sempre "maior − menor".
2. **Subtrai algarismo por algarismo**: `algarismo = a - b - empresta`. Se ficar negativo, soma 10 e `empresta = 1`. Como o maior vem primeiro, nunca sobra empréstimo no final.

Exemplo: `13 - 25`. Na comparação, o algarismo das dezenas de `a` (1) é menor que o de `b` (2), então os operandos são trocados e `negative = 1`. A conta vira `25 - 13`:

| Índice | maior | menor | empresta anterior | diferença | < 0? | algarismo | empresta novo |
|---|---|---|---|---|---|---|---|
| 0 | 5 | 3 | 0 | 2 | não | 2 | 0 |
| 1 | 2 | 1 | 0 | 1 | não | 1 | 0 |

Resultado: `0x12` com `negative = 1`, que o C imprime como `-12`.

## Parte em C (`main.c`)

- `parse_bcd`: a cada caractere `'0'`–`'9'`, desloca o número 4 bits para a esquerda e coloca o novo algarismo embaixo (`"123"` → `0x1` → `0x12` → `0x123`). Recusa texto vazio, com mais de 16 caracteres ou com algo que não seja dígito. Zeros à esquerda são aceitos.
- `bcd_to_text` / `print_bcd`: fazem o caminho contrário, um nibble por caractere, e removem os zeros à esquerda (deixando pelo menos um `0`).
- `self_test` (`./bcd --test`): casos comuns, resultado negativo, vai-um em cadeia (`999 + 1`), zeros à esquerda, o maior valor possível, overflow e nibble inválido.

## Compilar e executar

Testado com **NASM 2.15.03** e GCC 15.2 (Linux x86-64):

```sh
nasm -f elf64 bcd.asm -o bcd.o
gcc -Wall -Wextra -std=c11 main.c bcd.o -o bcd
./bcd --test      # testes automáticos
./bcd             # modo interativo
```

O `-no-pie` não é necessário: o `bcd.asm` não chama nenhuma função externa e não usa endereços absolutos.

Exemplo:

```text
Primeiro número (até 16 dígitos): 13
Segundo número (até 16 dígitos): 25
Soma: 38
Subtração: -12
```

## Limitações

- Só números não negativos de até 16 algarismos na entrada.
- A soma não mostra o 17º algarismo: em caso de overflow, o programa só avisa.
- Uma entrada inválida encerra o programa (código de saída 1); não há nova tentativa.
