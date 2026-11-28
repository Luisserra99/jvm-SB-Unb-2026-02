# Atividades de NASM

Este diretório contém as duas atividades solicitadas:

1. `For_C/`: macros do pré-processador NASM para simular `for` em C, com laços simples, passo diferente de 1 e laços aninhados.
2. `Aritimetica/`: programa em C que converte entradas decimais para BCD compactado e chama rotinas NASM para soma e subtração.

## Requisitos

- Linux x86-64 (ou WSL2 com distribuição Linux x86-64)
- NASM (testado com 2.15.03)
- GCC

## Atividade 1 — macros `for`

```sh
cd For_C
nasm -E main.asm -o expansao.asm  # visualizar a expansão do pré-processador
nasm -f elf64 main.asm -o main.o
gcc main.o -o demonstracao
./demonstracao
```

## Atividade 2 — aritmética BCD

```sh
cd Aritmetica
nasm -f elf64 bcd.asm -o bcd.o
gcc -Wall -Wextra -std=c11 main.c bcd.o -o bcd
./bcd --test
./bcd
```

A representação usada é BCD compactado de até 16 algarismos (um algarismo por nibble). A rotina de soma retorna `BCD_OVERFLOW` quando há transporte além dos 16 algarismos; a subtração retorna a magnitude e informa o sinal por meio do parâmetro `negative`.

Consulte os `README.md` de cada subdiretório para a explicação detalhada da implementação, da interface C/Assembly e das limitações.
