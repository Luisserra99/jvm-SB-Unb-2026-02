# Registro de revisão

- As duas pastas correspondem às duas categorias exigidas no enunciado: pré-processador e montador NASM.
- As macros `FOR`/`ENDFOR` foram ajustadas para guardar registrador e passo no contexto local da macro. Agora `ENDFOR` não recebe argumentos, evitando que o passo informado no fechamento seja diferente do passo da abertura.
- O pré-processador rejeita passos não positivos e limite/passo fora do intervalo de imediato de 32 bits com sinal, compatível com as instruções `cmp` e `add` usadas.
- A demonstração mantém laços simples, incremento de 2 e laços aninhados.
- A documentação da atividade BCD foi complementada para esclarecer o valor de saída `negative` da subtração.

A revisão estática confirmou a presença das duas rotinas exportadas pelo NASM, das chamadas C para soma/subtração e do modo `--test`. O arquivo C foi compilado com `-Wall -Wextra -Wpedantic -std=c11` sem avisos. 
## Revisão com NASM 2.15.03 (montagem e execução)

- **Corrigido (`For_C/main.asm`):** o programa não ligava com o `gcc` padrão (PIE). O erro era *"relocation R_X86_64_PC32 against symbol printf ... can not be used when making a PIE object"*. As chamadas passaram a ser `call printf wrt ..plt`. A saída agora é idêntica à documentada.
- `For_C`: as validações das macros foram testadas (passo 0, passo negativo e limite fora de 32 bits geram `%error`; limite em registrador é aceito). Também foram conferidos o laço aninhado e o alinhamento da pilha.
- `Aritimetica`: `./bcd --test` passa. Além disso, 3 milhões de pares aleatórios de soma e subtração foram comparados com a aritmética de 64 bits do C, sem nenhuma diferença (inclui overflow, `a == b` e `a < b`).
- Os comentários do `bcd.asm` foram traduzidos e ampliados (o código de máquina gerado continua idêntico). `print_bcd` deixou de duplicar `bcd_to_text`. Os READMEs ganharam explicação linha a linha, escolha das instruções, bytes gerados e exemplos acompanhados passo a passo.
