# Prototipo inicial: Frame e FrameStack

Este prototipo implementa uma primeira parte isolada da pilha de frames da JVM.
Ele foi feito para ser discutido com o grupo antes da integracao, pois a VM ainda
precisa definir a interface comum para valores, metadados de metodos e chamadas.

## Arquivos

- `include/value.hpp`: valor tipado; `long` e `double` ocupam dois slots.
- `include/frame.hpp`: interfaces de `Frame` e `FrameStack`.
- `src/frame.cpp`: implementacao das estruturas.
- `tests/test_frame.cpp`: testes simples de limites, locais, operandos, PC e LIFO.

## Compilar e testar (GCC / C++11)

Na raiz deste diretorio:

```bash
g++ -std=c++11 -Wall -Wextra -Wpedantic -Iinclude \
    src/frame.cpp tests/test_frame.cpp -o test_frame
./test_frame
```

Saida esperada:

```text
OK: testes de Frame e FrameStack passaram
```

## Limites atuais

- Ainda nao esta integrado ao `main.cpp` nem ao ciclo de interpretacao.
- Ainda nao associa o frame a um `MethodInfo`/`CodeAttribute`.
- Nao implementa despacho de opcodes, chamadas de metodos, retorno ou excecoes.
- O `Value` e o gerenciamento de slots sao uma base inicial; a convencao final
  deve ser alinhada com a implementacao do interpretador do grupo.

## Sugestao de integracao

Adicionar `include/value.hpp`, `include/frame.hpp` e `src/frame.cpp` ao projeto.
O Makefile atual usa `wildcard src/*.cpp` e `wildcard include/*.hpp`, portanto
reconhece automaticamente os novos arquivos na compilacao normal. Os testes
continuam sendo compilados separadamente.
