default rel

%include "for_macros.asm"

extern printf                ; printf vem da biblioteca C (libc)
global main                  ; main e chamada pelo codigo de inicio do C

section .rodata
    fmt_simple db "simples: %ld", 10, 0
    fmt_step   db "passo 2: %ld", 10, 0
    fmt_nested db "aninhado: i=%ld j=%ld", 10, 0

section .text
main:
    ; Os contadores ficam em r12 e r13 porque a ABI System V obriga o
    ; printf a devolver esses registradores intactos (callee-saved). Se
    ; usassemos rcx ou rsi, o printf poderia apagar o contador.
    ; Em troca, a main tambem precisa devolver r12/r13 como recebeu:
    ; por isso eles vao para a pilha aqui e voltam no final.
    push r12
    push r13
    ; Alinhamento: a ABI exige RSP multiplo de 16 em cada call.
    ; Ao entrar na main, RSP % 16 == 8 (o call empilhou o endereco de
    ; retorno). Depois de 2 push (16 bytes) continua 8; tirar mais 8
    ; deixa RSP % 16 == 0.
    sub rsp, 8

    ; Equivalente a for (long i = 0; i < 5; i++)
    FOR r12, 0, 5, 1
        lea rdi, [fmt_simple]   ; 1o argumento: o texto de formato
        mov rsi, r12            ; 2o argumento: o valor de i
        xor eax, eax            ; printf e variadica: AL = 0 registradores
                                ; vetoriais (xmm) usados como argumento
        call printf wrt ..plt   ; chama via PLT (necessario em PIE)
    ENDFOR

    ; Equivalente a for (long i = 1; i < 8; i += 2)
    FOR r12, 1, 8, 2
        lea rdi, [fmt_step]
        mov rsi, r12
        xor eax, eax
        call printf wrt ..plt
    ENDFOR

    ; Equivalente a:
    ;   for (long i = 0; i < 3; i++)
    ;       for (long j = 0; j < 2; j++)
    ; Dois contextos FOR ficam abertos ao mesmo tempo: o ENDFOR de dentro
    ; volta para o teste de j e, quando j chega a 2, termina antes de o
    ; laco de fora avancar i.
    FOR r12, 0, 3, 1
        FOR r13, 0, 2, 1
            lea rdi, [fmt_nested]
            mov rsi, r12
            mov rdx, r13
            xor eax, eax
            call printf wrt ..plt
        ENDFOR
    ENDFOR

    xor eax, eax            ; return 0;
    add rsp, 8              ; desfaz o alinhamento e os push
    pop r13
    pop r12
    ret

; Avisa o ligador que este codigo nao precisa de pilha executavel
section .note.GNU-stack noalloc noexec nowrite progbits
