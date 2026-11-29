# Exercício 2 — Soma e subtração em BCD compactado (NASM + C)

Rotinas `bcd_add` e `bcd_sub` escritas em Assembly NASM (x86-64, System V ABI), chamadas por um programa em C que lê os números e imprime o resultado.

## Arquivos

| Arquivo | Conteúdo |
|---|---|
| `bcd.asm` | rotinas em Assembly: `bcd_add`, `bcd_sub` (e a interna `bcd_valid`) |
| `bcd.h` | protótipos e códigos de retorno (necessário para compilar o `main.c`) |
| `main.c` | programa em C que chama o Assembly (necessário para executar) |

## Requisitos

Linux x86-64 (ou WSL2), NASM e GCC: `sudo apt install nasm gcc`

## Como rodar

```sh
cd Exercicio2_BCD
nasm -f elf64 bcd.asm -o bcd.o
gcc -Wall -Wextra -std=c11 main.c bcd.o -o bcd
./bcd --test     # testes automáticos
./bcd            # modo interativo
```

Exemplo do modo interativo:

```text
Primeiro número (até 16 dígitos): 13
Segundo número (até 16 dígitos): 25
Soma: 38
Subtração: -12
```

## Resumo

- BCD compactado: um algarismo decimal por nibble, até 16 algarismos em 64 bits.
- Soma com correção decimal (subtrai 10 e propaga o "vai um"); retorna `BCD_OVERFLOW` se passar de 16 algarismos.
- Subtração: devolve a magnitude `|a - b|` e indica o sinal em `negative`.
- Retorno em `EAX`: 0 = OK, 1 = BCD inválido, 2 = overflow.
