%line 1+1 main.asm
[default rel]

%line 5+1 main.asm
[extern printf]
[global main]

[section .rodata]
 fmt_simple db "simples: %ld", 10, 0
 fmt_step db "passo 2: %ld", 10, 0
 fmt_nested db "aninhado: i=%ld j=%ld", 10, 0

[section .text]
main:





 push r12
 push r13




 sub rsp, 8




%line 39+1 main.asm

%line 43+1 main.asm
 mov r12, 0
..@6.for_test:
 cmp r12, 5
 jge ..@6.for_end

%line 30+1 main.asm
 lea rdi, [fmt_simple]
 mov rsi, r12
 xor eax, eax

 call printf wrt ..plt
%line 51+1 main.asm
 add r12, 1
 jmp ..@6.for_test
..@6.for_end:
%line 36+1 main.asm


%line 29+1 main.asm


%line 39+1 main.asm

%line 43+1 main.asm
 mov r12, 1
..@9.for_test:
 cmp r12, 8
 jge ..@9.for_end

%line 39+1 main.asm
 lea rdi, [fmt_step]
 mov rsi, r12
 xor eax, eax
 call printf wrt ..plt
%line 51+1 main.asm
 add r12, 2
 jmp ..@9.for_test
..@9.for_end:
%line 44+1 main.asm







%line 29+1 main.asm


%line 39+1 main.asm

%line 43+1 main.asm
 mov r12, 0
..@12.for_test:
 cmp r12, 3
 jge ..@12.for_end

%line 29+1 main.asm


%line 39+1 main.asm

%line 43+1 main.asm
 mov r13, 0
..@14.for_test:
 cmp r13, 2
 jge ..@14.for_end

%line 53+1 main.asm
 lea rdi, [fmt_nested]
 mov rsi, r12
 mov rdx, r13
 xor eax, eax
 call printf wrt ..plt
%line 51+1 main.asm
 add r13, 1
 jmp ..@14.for_test
..@14.for_end:
%line 51+1 main.asm
 add r12, 1
 jmp ..@12.for_test
..@12.for_end:
%line 60+1 main.asm

 xor eax, eax
 add rsp, 8
 pop r13
 pop r12
 ret


[section .note.GNU-stack noalloc noexec nowrite progbits]
