# JVM em C++11: atividades de cada membro

**Disciplina:** Software Básico (UnB), 2026/2  
**Grupo:** 7  
**Repositório:** https://github.com/Luisserra99/jvm-SB-Unb-2026-02  
**Documentação técnica (Doxygen):** https://luisserra99.github.io/jvm-SB-Unb-2026-02/ 
**Versão do código validada:** branch `main`, commit `6ca5927`.

## Membros

| Nome | Matrícula |
|---|---|
| Henrique Marques Romeiro França | 242039130 |
| Luis Eduardo Curi Serra | 251033574 |
| Michele Nakagomi Lebarbenchon | 232029078 |
| Moisés Gabriel Almeida da Silva | 222014080 |

## Compiladores e ambientes

- **Linux:** GCC 15.2.0 (Ubuntu), utilizado durante o desenvolvimento.
- **Windows 11:** GCC 16.2.0, MinGW-w64 do pacote WinLibs (`x86_64-ucrt-posix-seh`), utilizado em testes anteriores.
- **Windows — validação final:** GCC 8.1.0 (MinGW-w64, i686) e GNU Make 4.2.1.
- **Compilação cruzada:** MinGW-w64 GCC 13 (posix), utilizado anteriormente para gerar o executável Windows.
- **Opções de compilação:** `g++ -std=c++11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -O2 -Iinclude` (com `-static` na etapa de ligação no Windows).

A versão final foi recompilada no Windows sem erros ou avisos de compilação.

## Bytecodes não implementados

A JVM implementa **199 instruções**, conforme a cobertura documentada no projeto. Permanecem fora do escopo do interpretador:

- `invokedynamic` (0xBA);
- `monitorenter` (0xC2) e `monitorexit` (0xC3);
- instruções reservadas: `breakpoint` (0xCA), `impdep1` (0xFE) e `impdep2` (0xFF).

O leitor-exibidor possui uma tabela de 256 opcodes, incluindo os que não são suportados pelo interpretador. Ao encontrar uma instrução não implementada, o interpretador informa o opcode, o mnemônico e o local da ocorrência, encerrando a execução com código de saída 1. O comportamento foi demonstrado com `monitorenter`.

## Atividades

### Luis Eduardo Curi Serra

- Estruturação do repositório, configuração das ferramentas de desenvolvimento e elaboração do `Makefile` para Linux e Windows.
- Implementação do leitor-exibidor (`-e`), incluindo leitura de arquivos `.class`, constant pool, atributos, StackMapTable, desmontagem de bytecode e exibição das estruturas.
- Análise estática e dinâmica do código com cppcheck, ASan/UBSan, libFuzzer e gcov.
- Desenvolvimento dos testes de regressão do leitor-exibidor e comparação com `javap -v`.
- Elaboração do projeto lógico do interpretador e análise dos opcodes utilizados nos programas de exemplo.
- Desenvolvimento do núcleo do interpretador (`-i`), integração do protótipo de frames, organização da memória em arquivos, área de métodos, objetos, arrays e campos estáticos.
- Implementação da tabela de instruções e dos mecanismos de execução de bytecode, exceções, inicialização de classes e simulação da API Java.
- Desenvolvimento da infraestrutura de testes do interpretador, compilação para Windows e estruturação da documentação Doxygen e dos diagramas de comunicação.

### Henrique Marques Romeiro França

- Desenvolvimento do protótipo das estruturas `Frame`, `FrameStack` e `Value` (`contribuicao_frame_jvm/`).
- Implementação das variáveis locais, pilha de operandos e contador de programa (PC).
- Tratamento dos valores `long` e `double` em dois slots, invalidação de slots e controle de `max_stack`.
- Desenvolvimento dos testes isolados do protótipo de frames, posteriormente adaptados à versão integrada (`tests/unit/test_frame.cpp`).
- Revisão do código e dos slides das entregas intermediárias.
- Gravação e edição de vídeos das entregas intermediárias.
- Contribuição para o preenchimento das atividades e avaliações individuais.

### Michele Nakagomi Lebarbenchon

- Elaboração e organização dos slides das entregas intermediárias e apoio à apresentação do projeto.
- Testes de compilação e execução do leitor-exibidor e do interpretador no Windows.
- Investigação e aplicação de correções, com auxílio de IA, no tratamento de exceções durante a inicialização estática de classes e na compatibilidade de referências em `System.arraycopy`.
- Inclusão e validação de testes de regressão para inicializadores estáticos, arrays de referências e tratamento de exceções.
- Ampliação da bateria de testes do interpretador de 29 para 32 verificações, incluindo validação das funcionalidades anteriores.
- Integração das contribuições das branches `jvm-luis` e `jvm-moises`, resolução de conflitos e atualização das avaliações individuais.
- Criação do Pull Request de integração e consolidação da versão final na branch `main`.
- Recompilação e validação final da JVM no Windows com GCC 8.1.0 e C++11, incluindo leitor-exibidor, interpretador, testes unitários e tratamento de instruções não implementadas.
- Gravação do vídeo final.

### Moisés Gabriel Almeida da Silva

- Implementação de instruções adicionais do interpretador, incluindo operações de manipulação da pilha de operandos (`pop2`, `swap` e variantes de `dup`).
- Implementação da instrução `athrow` para lançamento explícito de exceções.
- Implementação das instruções `checkcast` e `instanceof` e dos mecanismos de verificação de compatibilidade entre tipos de referência.
- Aprimoramento das verificações de tipos de objetos e arrays, incluindo a instrução `aastore`.
- Complementação do tratamento da hierarquia de classes e exceções e integração das novas instruções à tabela de execução.
- Desenvolvimento de testes unitários das operações de pilha e dos tipos de referência, além do programa de regressão `AthrowTeste.java`.
- Atualização da bateria de testes, do `Makefile`, do README, da documentação Doxygen e das orientações de entrega.

## Validação final

A versão consolidada na branch `main` foi compilada e testada no Windows em 6 de dezembro de 2026.

| Verificação | Resultado |
|---|---|
| Compilação com GCC e C++11 | Aprovada, sem erros ou avisos |
| Códigos de saída do leitor-exibidor | 20/20 |
| Comparação estrutural com javap | 19/19 |
| Interpretador e testes unitários | 32/32 |
| Correções de inicialização estática e System.arraycopy | Aprovadas nos casos testados |
| Diagnóstico de opcode não implementado (monitorenter) | Comportamento esperado |

Os testes abrangem os programas de exemplo da disciplina, operações aritméticas, chamadas de métodos, herança, polimorfismo, arrays, strings, exceções, tipos de referência e estruturas internas de execução. Não foram detectadas regressões na bateria de testes após a integração das contribuições.
