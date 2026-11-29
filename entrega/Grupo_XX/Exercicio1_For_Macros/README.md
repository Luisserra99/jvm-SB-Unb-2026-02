# Exercício 1 — Macros NASM que simulam o `for` do C

Macros `FOR` / `ENDFOR` (pré-processador do NASM) e um programa de demonstração com laço simples, passo 2 e laços aninhados.

## Arquivos

| Arquivo | Conteúdo |
|---|---|
| `for_macros.asm` | definição das macros `FOR` e `ENDFOR` |
| `main.asm` | programa de demonstração (usa `printf` da libc) |

## Requisitos

Linux x86-64 (ou WSL2), NASM e GCC: `sudo apt install nasm gcc`

## Como rodar

```sh
cd Exercicio1_For_Macros
nasm -f elf64 main.asm -o main.o
gcc main.o -o demonstracao
./demonstracao
```

(Opcional) ver o código depois do pré-processador: `nasm -E main.asm`

## Saída esperada

```text
simples: 0
simples: 1
simples: 2
simples: 3
simples: 4
passo 2: 1
passo 2: 3
passo 2: 5
passo 2: 7
aninhado: i=0 j=0
aninhado: i=0 j=1
aninhado: i=1 j=0
aninhado: i=1 j=1
aninhado: i=2 j=0
aninhado: i=2 j=1
```

## Uso das macros

```nasm
FOR registrador, início, limite, passo
    ; corpo
ENDFOR
```

Equivale a `for (reg = início; reg < limite; reg += passo)`. O limite é exclusivo e o passo deve ser uma constante positiva.
