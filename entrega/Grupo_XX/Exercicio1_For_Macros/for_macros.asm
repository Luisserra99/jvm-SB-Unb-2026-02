; =====================================================================
; for_macros.asm - Macros FOR / ENDFOR que simulam o "for" do C
; (NASM, x86-64)
;
; Uso:
;       FOR registrador, inicio, limite, passo
;           ; corpo
;       ENDFOR
;
; Equivale, em C, a:
;       for (reg = inicio; reg < limite; reg += passo) { corpo }
;
; O laco acontece em TEMPO DE EXECUCAO (com cmp/jge/jmp). O
; pre-processador apenas escreve essas instrucoes uma vez; ele nao
; repete o corpo (isso seria o %rep).
;
; Por que %push/%pop: FOR e ENDFOR sao duas macros separadas, mas
; precisam usar os MESMOS rotulos (teste e fim). O %push cria um
; contexto novo no topo de uma pilha, e os nomes que comecam com %$
; pertencem a esse contexto. O NASM transforma %$for_test em um nome
; unico (ex.: ..@3.for_test). Como e uma pilha, um FOR dentro de outro
; recebe rotulos proprios, e o ENDFOR sempre fecha o FOR mais recente.
; =====================================================================

%macro FOR 4
    ; --- validacoes feitas pelo pre-processador (nao geram codigo) ---
    ; cmp e add em x86-64 so aceitam imediato de 32 bits com sinal.
    %ifnum %3                 ; so valida se o limite for um numero
        %if %3 > 2147483647 || %3 < -2147483648
            %error "FOR: o limite deve caber em um imediato de 32 bits com sinal"
        %endif
    %endif                    ; registrador ou memoria tambem sao aceitos
    %if %4 <= 0 || %4 > 2147483647
        %error "FOR: o passo deve ser positivo e caber em um imediato de 32 bits com sinal"
    %endif

    %push for_loop            ; abre o contexto deste laco
    %define %$for_reg %1      ; guarda o contador e o passo no contexto,
    %assign %$for_step %4     ; para o ENDFOR saber o que incrementar
    mov %1, %2                ; inicializacao: reg = inicio
%$for_test:
    cmp %1, %3                ; condicao: compara reg com limite
    jge %$for_end             ; reg >= limite (com sinal): sai do laco
    ; aqui comeca o corpo escrito pelo programador
%endmacro

%macro ENDFOR 0
    add %$for_reg, %$for_step ; incremento: reg += passo
    jmp %$for_test            ; volta para testar a condicao
%$for_end:                    ; destino do jge quando o laco termina
    %pop                      ; fecha o contexto deste laco
%endmacro
