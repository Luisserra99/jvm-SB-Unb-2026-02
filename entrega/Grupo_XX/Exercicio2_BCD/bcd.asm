; =====================================================================
; bcd.asm - Soma e subtracao em BCD compactado (Linux x86-64, NASM, ELF64)
;
; Representacao: cada algarismo decimal ocupa 4 bits (um nibble) de um
; inteiro de 64 bits, entao cabem 16 algarismos. O nibble mais baixo
; (bits 0-3) guarda as unidades. Exemplo: 1234 decimal -> 0x1234.
;
; Convencao de chamada (System V AMD64 ABI, usada pelo gcc no Linux):
;   - os 4 primeiros argumentos inteiros/ponteiros chegam nos
;     registradores RDI, RSI, RDX e RCX (nessa ordem);
;   - o valor de retorno (int) volta em EAX;
;   - RAX, RCX, RDX, RSI, RDI e R8-R11 podem ser alterados livremente;
;   - RBX, RBP e R12-R15 precisam voltar com o valor original.
;
; Funcoes exportadas (prototipos em bcd.h):
;   int bcd_add(uint64_t a, uint64_t b, uint64_t *result)
;         RDI = a, RSI = b, RDX = result
;   int bcd_sub(uint64_t a, uint64_t b, uint64_t *result, int *negative)
;         RDI = a, RSI = b, RDX = result, RCX = negative
;
; Valores de retorno (EAX): 0 = OK, 1 = BCD invalido, 2 = overflow (soma)
; =====================================================================

BITS 64
DEFAULT REL
SECTION .text
GLOBAL bcd_add
GLOBAL bcd_sub

; ---------------------------------------------------------------------
; bcd_valid (rotina interna, nao e exportada)
;   Entrada: RAX = numero BCD a verificar
;   Saida:   EAX = 1 se os 16 nibbles estao entre 0 e 9, 0 caso contrario
;   Altera:  RAX, RCX, RDX
; Olha o nibble mais baixo, desloca o numero 4 bits para a direita e
; repete 16 vezes. Qualquer nibble de A a F torna o numero invalido.
; ---------------------------------------------------------------------
bcd_valid:
    mov     ecx, 16                 ; contador: 16 nibbles
.loop:
    mov     rdx, rax
    and     edx, 0x0f               ; edx = nibble atual
    cmp     edx, 9
    ja      .bad                    ; maior que 9 (sem sinal): nao e decimal
    shr     rax, 4                  ; traz o proximo nibble para baixo
    dec     ecx
    jnz     .loop
    mov     eax, 1                  ; todos validos
    ret
.bad:
    xor     eax, eax                ; eax = 0 -> invalido
    ret

; ---------------------------------------------------------------------
; int bcd_add(a = RDI, b = RSI, result = RDX)
;
; Soma como no papel, da direita para a esquerda:
;     algarismo = algarismo_a + algarismo_b + vai_um
;     se algarismo >= 10: algarismo -= 10 e vai_um = 1, senao vai_um = 0
; Se ainda sobrar vai-um depois do 16o algarismo, o resultado nao cabe
; em 16 digitos: retorna 2 (overflow).
;
; Registradores usados no laco:
;   RDI, RSI = operandos (deslocados 4 bits a cada volta)
;   R8  = ponteiro do resultado     R9  = resultado sendo montado
;   R10 = vai-um (0 ou 1)           R11 = indice do algarismo (0..15)
; ---------------------------------------------------------------------
bcd_add:
    ; bcd_valid estraga RDX, que guarda o ponteiro do resultado: por
    ; isso ele e guardado na pilha antes das validacoes.
    push    rdx
    mov     rax, rdi
    call    bcd_valid               ; a e BCD valido?
    test    eax, eax
    jz      .add_invalid
    mov     rax, rsi
    call    bcd_valid               ; b e BCD valido?
    test    eax, eax
    jz      .add_invalid
    pop     r8                      ; r8 = ponteiro do resultado

    xor     r9d, r9d                ; resultado = 0
    xor     r10d, r10d              ; vai-um = 0
    xor     r11d, r11d              ; indice = 0
.add_digit:
    mov     rax, rdi
    and     eax, 0x0f               ; eax = algarismo de a
    mov     rcx, rsi
    and     ecx, 0x0f               ; ecx = algarismo de b
    add     eax, ecx
    add     eax, r10d               ; eax = a + b + vai-um (0 a 19)
    xor     r10d, r10d              ; supoe que nao ha vai-um
    cmp     eax, 10
    jb      .add_store              ; menor que 10: algarismo ja esta certo
    sub     eax, 10                 ; correcao decimal: tira 10 ...
    mov     r10d, 1                 ; ... e vai um para a proxima posicao
.add_store:
    ; coloca o algarismo na posicao certa: desloca 4 * indice bits
    mov     ecx, r11d
    shl     ecx, 2                  ; ecx = indice * 4
    shl     rax, cl                 ; o deslocamento variavel usa CL
    or      r9, rax                 ; junta ao resultado
    shr     rdi, 4                  ; proximo algarismo de a
    shr     rsi, 4                  ; proximo algarismo de b
    inc     r11d
    cmp     r11d, 16
    jb      .add_digit              ; repete para os 16 algarismos
    mov     [r8], r9                ; *result = resultado
    test    r10d, r10d
    jnz     .add_overflow           ; sobrou vai-um: nao coube
    xor     eax, eax                ; retorna 0 (OK)
    ret
.add_overflow:
    mov     eax, 2                  ; retorna 2 (overflow)
    ret
.add_invalid:
    pop     rdx                     ; tira da pilha o que foi empilhado
    mov     eax, 1                  ; retorna 1 (BCD invalido)
    ret

; ---------------------------------------------------------------------
; int bcd_sub(a = RDI, b = RSI, result = RDX, negative = RCX)
;
; 1) Compara a e b do algarismo mais significativo para o menos.
;    Se a < b, troca os dois e marca *negative = 1. Assim a conta e
;    sempre "maior - menor" e o resultado e a magnitude |a - b|.
; 2) Subtrai como no papel, da direita para a esquerda:
;     algarismo = algarismo_a - algarismo_b - empresta
;     se algarismo < 0: algarismo += 10 e empresta = 1, senao empresta = 0
;    Como o maior vem primeiro, nunca sobra empresta-um no final.
; ---------------------------------------------------------------------
bcd_sub:
    ; R12 sera usado para guardar o ponteiro negative. Como R12 e
    ; preservado pela ABI, o valor original dele vai para a pilha.
    push    r12
    push    rdx                     ; bcd_valid estraga RDX e RCX,
    push    rcx                     ; entao guardamos os dois ponteiros
    mov     rax, rdi
    call    bcd_valid
    test    eax, eax
    jz      .sub_invalid
    mov     rax, rsi
    call    bcd_valid
    test    eax, eax
    jz      .sub_invalid
    pop     rcx                     ; rcx = ponteiro negative
    pop     r8                      ; r8  = ponteiro do resultado
    mov     r12, rcx                ; r12 = negative (CL sera usado abaixo)
    mov     dword [rcx], 0          ; *negative = 0 (supoe a >= b)

    ; --- passo 1: descobrir quem e maior ---
    ; ECX comeca em 60 (posicao do nibble mais alto: 15 * 4) e desce de
    ; 4 em 4. No primeiro algarismo diferente ja sabemos a resposta.
    mov     rax, rdi
    mov     rdx, rsi
    mov     ecx, 60
.compare:
    mov     r10, rax
    shr     r10, cl
    and     r10d, 0x0f              ; r10 = algarismo de a nesta posicao
    mov     r11, rdx
    shr     r11, cl
    and     r11d, 0x0f              ; r11 = algarismo de b nesta posicao
    cmp     r10d, r11d
    ja      .sub_ordered            ; a > b: ordem ja esta certa
    jb      .sub_swap               ; a < b: precisa trocar
    sub     ecx, 4                  ; iguais: olha a proxima posicao
    jns     .compare                ; enquanto ecx >= 0
    ; saiu do laco: todos os algarismos iguais (a == b), nao troca
.sub_ordered:
    jmp     .sub_compute
.sub_swap:
    xchg    rdi, rsi                ; agora rdi e o maior
    mov     dword [r12], 1          ; *negative = 1

    ; --- passo 2: subtracao algarismo por algarismo ---
    ; R9 = resultado, R10 = empresta-um, R11 = indice (0..15)
.sub_compute:
    xor     r9d, r9d
    xor     r10d, r10d
    xor     r11d, r11d
.sub_digit:
    mov     eax, edi
    and     eax, 0x0f               ; eax = algarismo do maior
    mov     ecx, esi
    and     ecx, 0x0f               ; ecx = algarismo do menor
    sub     eax, ecx
    sub     eax, r10d               ; eax = a - b - empresta (-10 a 9)
    xor     r10d, r10d              ; supoe que nao precisa emprestar
    test    eax, eax
    jns     .sub_store              ; nao negativo: algarismo ja esta certo
    add     eax, 10                 ; negativo: pega 10 emprestado ...
    mov     r10d, 1                 ; ... da proxima posicao
.sub_store:
    mov     ecx, r11d
    shl     ecx, 2                  ; ecx = indice * 4
    shl     rax, cl                 ; algarismo vai para a sua posicao
    or      r9, rax
    shr     rdi, 4
    shr     rsi, 4
    inc     r11d
    cmp     r11d, 16
    jb      .sub_digit
    mov     [r8], r9                ; *result = |a - b|
    xor     eax, eax                ; retorna 0 (OK)
    pop     r12                     ; restaura o R12 original
    ret
.sub_invalid:
    pop     rcx                     ; desfaz os 3 push, na ordem inversa
    pop     rdx
    mov     eax, 1                  ; retorna 1 (BCD invalido)
    pop     r12
    ret

; Avisa o ligador que este codigo nao precisa de pilha executavel
SECTION .note.GNU-stack noalloc noexec nowrite progbits
