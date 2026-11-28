# Macros NASM para simular `for` em C

Este projeto usa macros do pré-processador NASM para escrever laços parecidos com o `for` do C. O laço roda **em tempo de execução**, com instruções de comparação e salto. O pré-processador só escreve essas instruções uma vez. Ele não repete o corpo do laço (isso seria o `%rep`).

## Ambiente

Linux x86-64 (ou WSL2), ABI System V. Testado com **NASM 2.15.03** e GCC 15.2.

```sh
sudo apt install nasm gcc     # ou compile o NASM 2.15.03 a partir do código-fonte
```

## Arquivos

| Arquivo | Conteúdo |
|---|---|
| `for_macros.asm` | definições de `FOR` e `ENDFOR` |
| `main.asm` | demonstração: laço simples, passo 2 e laços aninhados (imprime com `printf`) |

## Compilar e executar

```sh
nasm -E main.asm -o expansao.asm   # (opcional) ver o código depois do pré-processador
nasm -f elf64 main.asm -o main.o   # pré-processa e monta
gcc main.o -o demonstracao         # liga com a biblioteca C (por causa do printf)
./demonstracao
```

O `gcc` atual gera executáveis **PIE** (que podem ser carregados em qualquer endereço). Por isso o programa faz duas coisas:

- usa `default rel`: os textos (`fmt_simple` etc.) são acessados relativos ao RIP;
- chama `call printf wrt ..plt`: o `printf` está na biblioteca compartilhada, e em PIE a chamada precisa passar pela PLT (tabela de saltos que o carregador preenche). Sem o `wrt ..plt`, o `gcc` padrão falha com *"relocation R_X86_64_PC32 against symbol printf ... can not be used when making a PIE object"*.

Saída esperada (conferida na execução):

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

## Forma de uso

```nasm
FOR registrador, início, limite, passo
    ; corpo
ENDFOR
```

é equivalente a:

```c
for (reg = início; reg < limite; reg += passo) {
    /* corpo */
}
```

- `registrador`: o contador (na demonstração, `r12` e `r13`)
- `início`: valor inicial (número, registrador ou memória)
- `limite`: limite **exclusivo** (número, registrador ou memória, ex.: `FOR r12, 0, rbx, 1`)
- `passo`: número constante **positivo**

## Como as macros funcionam

### O molde do laço

Um `for` em Assembly é sempre o mesmo molde:

```
        inicialização               <- FOR
teste:  se a condição for falsa, salta para fim
        corpo                       <- escrito pelo programador
        incremento                  <- ENDFOR
        salta para teste
fim:
```

O `FOR` escreve a primeira parte do molde e o `ENDFOR` escreve a última.

### Por que `%push` / `%pop`

`FOR` e `ENDFOR` são **duas macros separadas**, mas precisam usar os **mesmos rótulos** (`teste` e `fim`). Os rótulos locais de macro (`%%rotulo`) não resolvem isso, porque cada chamada de macro gera nomes diferentes.

A solução do NASM é a **pilha de contextos**:

1. `%push for_loop` (no `FOR`) cria um contexto novo no topo da pilha.
2. Todo nome que começa com `%$` pertence ao contexto do topo. O NASM transforma `%$for_test` em um nome único, como `..@6.for_test`.
3. `%pop` (no `ENDFOR`) remove o contexto.

Como é uma pilha, os laços aninhados funcionam sozinhos. O `FOR` de dentro empilha outro contexto, e o `ENDFOR` seguinte fecha sempre o mais recente, como os `{}` do C.

### `FOR`, linha por linha

```nasm
%macro FOR 4
    %ifnum %3 ... %error ...      ; (1) validações
    %if %4 <= 0 ... %error ...
    %push for_loop                ; (2) abre o contexto
    %define %$for_reg %1          ; (3) guarda contador e passo
    %assign %$for_step %4
    mov %1, %2                    ; (4) inicialização
%$for_test:                       ; (5) rótulo do teste
    cmp %1, %3                    ; (6) condição
    jge %$for_end
%endmacro
```

1. **Validações** feitas pelo pré-processador (não geram instrução nenhuma). `cmp` e `add` em x86-64 só aceitam imediato de 32 bits com sinal, então um limite numérico fora dessa faixa é recusado. O passo precisa ser positivo, porque a condição é sempre `<`. Com passo zero ou negativo, o laço nunca terminaria.
2. Abre o contexto do laço.
3. O `ENDFOR` não recebe parâmetros. Por isso o contador (`%define`) e o passo (`%assign`, que calcula o valor numérico) ficam guardados em macros **do contexto**. Assim, laços aninhados não misturam os valores.
4. `reg = início`.
5. Ponto para onde o laço volta a cada volta.
6. `CMP` faz `reg - limite` sem guardar o resultado, só atualiza as flags. `JGE` ("maior ou igual", **com sinal**) sai quando `reg >= limite`. Ou seja, o corpo roda enquanto `reg < limite`, como no C com `long`.

### `ENDFOR`, linha por linha

```nasm
%macro ENDFOR 0
    add %$for_reg, %$for_step     ; (1) incremento
    jmp %$for_test                ; (2) volta ao teste
%$for_end:                        ; (3) saída do laço
    %pop                          ; (4) fecha o contexto
%endmacro
```

1. `reg += passo`, com os valores guardados pelo `FOR`.
2. Salto incondicional de volta para a comparação.
3. Rótulo para onde o `JGE` salta quando a condição fica falsa.
4. Remove o contexto. Se havia um laço de fora, os nomes `%$...` voltam a se referir a ele.

### Escolha das instruções

| Instrução | Papel | Por que essa |
|---|---|---|
| `MOV` | inicialização | transferência de dados, aceita número, registrador ou memória |
| `CMP` | condição | compara sem alterar o contador |
| `JGE` | saída | salto condicional **com sinal**: funciona com contadores negativos, como o `long` do C |
| `ADD` | incremento | aceita qualquer passo (1, 2, ...). `INC` só somaria 1 |
| `JMP` | voltar ao teste | salto incondicional |

O `LOOP` não serve aqui, porque ele só usa `RCX`, só conta para baixo e só para em zero.

Bytes gerados para `FOR r12, 0, 5, 1` (listagem com `nasm -f elf64 main.asm -l main.lst`):

| Bytes | Instrução | Observação |
|---|---|---|
| `41 BC 00000000` | `mov r12, 0` | o NASM troca por `mov r12d, 0`, que é menor e também zera os 32 bits de cima. `41` é o prefixo REX que permite usar `r12` |
| `49 83 FC 05` | `cmp r12, 5` | `49` = REX.W (64 bits) + r12; `83 /7` = CMP com imediato de 8 bits |
| `7D 17` | `jge ..@6.for_end` | salto curto de 2 bytes, 0x17 bytes para frente |
| `49 83 C4 01` | `add r12, 1` | `83 /0` = ADD com imediato de 8 bits |
| `EB E3` | `jmp ..@6.for_test` | salto curto, 0xE3 = -29, volta 29 bytes |

## Passo a passo: o que o pré-processador produz

`nasm -E main.asm` mostra o código depois da expansão. Os comentários abaixo foram adicionados para a explicação.

**Laço simples** (`FOR r12, 0, 5, 1` ... `ENDFOR`):

```nasm
 mov r12, 0                 ; FOR: inicialização
..@6.for_test:
 cmp r12, 5                 ; FOR: condição
 jge ..@6.for_end
 lea rdi, [fmt_simple]      ; corpo
 mov rsi, r12
 xor eax, eax
 call printf wrt ..plt
 add r12, 1                 ; ENDFOR: incremento
 jmp ..@6.for_test
..@6.for_end:
```

As diretivas `%push`, `%define`, `%assign`, `%if` e `%pop` **somem**. Elas só existem para o pré-processador.

**Laços aninhados**: cada um recebe um contexto diferente (`..@12` o de fora, `..@14` o de dentro), e o de dentro fecha primeiro:

```nasm
 mov r12, 0
..@12.for_test:
 cmp r12, 3
 jge ..@12.for_end
 mov r13, 0
..@14.for_test:
 cmp r13, 2
 jge ..@14.for_end
 ...                        ; corpo: printf("aninhado: i=%ld j=%ld\n", r12, r13)
 add r13, 1
 jmp ..@14.for_test
..@14.for_end:
 add r12, 1
 jmp ..@12.for_test
..@12.for_end:
```

### Execução do laço simples

| Volta | `r12` | `cmp r12, 5` | `jge` salta? | Ação |
|---|---|---|---|---|
| 1 | 0 | 0 < 5 | não | imprime `simples: 0`, `r12 = 1` |
| 2 | 1 | 1 < 5 | não | imprime `simples: 1`, `r12 = 2` |
| ... | ... | ... | ... | ... |
| 5 | 4 | 4 < 5 | não | imprime `simples: 4`, `r12 = 5` |
| fim | 5 | 5 = 5 | **sim** | vai para `..@6.for_end` |

## Detalhes do `main.asm`

- **Por que `r12` e `r13`?** A ABI System V divide os registradores em dois grupos. Os *caller-saved* (`rax`, `rcx`, `rdx`, `rsi`, `rdi`, `r8`–`r11`) podem ser apagados por qualquer função chamada. Os *callee-saved* (`rbx`, `rbp`, `r12`–`r15`) têm que voltar intactos. Como o corpo chama `printf`, o contador precisa ficar num callee-saved. Em troca, a própria `main` também precisa devolver `r12`/`r13` como recebeu, por isso faz `push` no começo e `pop` no fim.
- **Alinhamento da pilha:** a ABI exige `RSP` múltiplo de 16 em cada `call`. Ao entrar na `main`, `RSP % 16 == 8`, porque o `call` empilhou 8 bytes de endereço de retorno. Os dois `push` somam 16 bytes, então continua 8. O `sub rsp, 8` deixa em 0.
- **Argumentos do `printf`:** `rdi` = formato, `rsi` e `rdx` = valores. `xor eax, eax` põe `AL = 0`, porque em funções variádicas `AL` informa quantos registradores vetoriais (`xmm`) estão sendo usados como argumento (aqui, nenhum).

## Limitações

- A condição é fixa: `<` com sinal e limite exclusivo. Não há `<=`, `>`, `!=` nem comparação sem sinal. Para `i <= 10`, use limite `11`.
- O passo deve ser um número positivo. Não há laço decrescente.
- Se o início já for maior ou igual ao limite, o laço executa zero vezes, como no C.
- O corpo não deve alterar o registrador contador, nem chamar funções que o apaguem (use registradores callee-saved).
- Não há `break`/`continue`. Daria para criar com `jmp %$for_end` e um rótulo antes do `add`.
- `ENDFOR` sem `FOR` gera o erro do NASM *"context stack is empty"*.
