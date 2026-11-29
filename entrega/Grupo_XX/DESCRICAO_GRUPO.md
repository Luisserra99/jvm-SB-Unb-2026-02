---
title: "Grupo XX — Programas em Assembly (NASM)"
lang: pt-BR
---

# Grupo XX — Programas em Assembly (NASM)

## Integrantes

| Nome | Matrícula |
|---|---|
| Henrique Marques Romeiro França | 242039130 |
| Luis Eduardo Curi Serra | 251033574 |
| Michele Nakagomi Lebarbenchon | 232029078 |
| Moisés Gabriel Almeida da Silva | 222014080 |

## Programas entregues

| Exercício | Pasta | Conteúdo |
|---|---|---|
| 1 — Macros NASM que simulam o `for` do C | `Exercicio1_For_Macros/` | `for_macros.asm`, `main.asm`, `README.md` |
| 2 — Soma e subtração em BCD compactado | `Exercicio2_BCD/` | `bcd.asm`, `bcd.h`, `main.c`, `README.md` |

Instruções de compilação e execução estão no `README.md` de cada pasta.

## Organização do trabalho

O grupo foi dividido em duas duplas, e cada dupla ficou responsável por um exercício. Cada exercício foi **executado (implementado), revisado, testado e avaliado** pela dupla responsável.

| Exercício | Dupla responsável | Etapas realizadas pela dupla |
|---|---|---|
| 1 — Macros `FOR`/`ENDFOR` | Luis Eduardo Curi Serra e Michele Nakagomi Lebarbenchon | execução, revisão, testes e avaliação |
| 2 — BCD (soma e subtração) | Henrique Marques Romeiro França e Moisés Gabriel Almeida da Silva | execução, revisão, testes e avaliação |

## Competências atribuídas a cada integrante

### Luis Eduardo Curi Serra — Exercício 1

- **Execução:** implementação das macros `FOR` e `ENDFOR` com o pré-processador do NASM, usando `%macro`, `%push`/`%pop` e rótulos de contexto (`%$`).
- **Revisão:** conferência da expansão gerada por `nasm -E` e das validações de limite e passo (`%ifnum`, `%error`).
- **Testes:** execução da demonstração com laço simples, passo 2 e laços aninhados, comparando com a saída esperada.
- **Avaliação:** verificação de que os laços rodam em tempo de execução (e não por `%rep`) e análise das limitações (condição `<` com sinal, passo positivo).

### Michele Nakagomi Lebarbenchon — Exercício 1

- **Execução:** programa de demonstração `main.asm`, com chamadas a `printf` seguindo a System V ABI (alinhamento da pilha, registradores *callee-saved* `r12`/`r13`, `call ... wrt ..plt` em executáveis PIE).
- **Revisão:** revisão cruzada do `for_macros.asm` e da documentação do exercício.
- **Testes:** montagem, ligação com o GCC e execução do programa, conferindo os valores impressos em cada laço.
- **Avaliação:** avaliação da clareza do código e dos comentários, e da correção do uso de `cmp`/`jge`/`add`/`jmp`.

### Henrique Marques Romeiro França — Exercício 2

- **Execução:** implementação das rotinas `bcd_add` e `bcd_sub` em NASM, com correção decimal, propagação de "vai um" e empréstimo.
- **Revisão:** revisão da convenção de chamada (argumentos em `RDI`/`RSI`/`RDX`/`RCX`, retorno em `EAX`) e do balanceamento de `push`/`pop` em todas as saídas.
- **Testes:** casos de `--test`, como `999 + 1`, resultado negativo, zeros à esquerda e maior valor de 16 algarismos.
- **Avaliação:** avaliação dos tratamentos de overflow e de nibble inválido, e das limitações da representação.

### Moisés Gabriel Almeida da Silva — Exercício 2

- **Execução:** programa em C (`main.c`, `bcd.h`) que converte decimal para BCD compactado e vice-versa e chama as rotinas em Assembly.
- **Revisão:** revisão cruzada do `bcd.asm`, com atenção ao uso de `R12` (*callee-saved*) e à rotina interna `bcd_valid`.
- **Testes:** execução do modo interativo e do modo `--test`, incluindo entradas inválidas e com mais de 16 dígitos.
- **Avaliação:** avaliação da interface C/Assembly e da documentação de uso do exercício.

## Como gerar o PDF deste arquivo

```sh
pandoc DESCRICAO_GRUPO.md -o Grupo_XX.pdf
```
