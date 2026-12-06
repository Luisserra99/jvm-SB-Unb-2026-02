# JVM em C++11: atividades de cada membro

**Disciplina:** Software Básico (UnB), 2026/2
**Grupo:** PREENCHER (número)
**Repositório:** https://github.com/Luisserra99/jvm-SB-Unb-2026-02
**Wiki (site Doxygen):** PREENCHER (link do GitHub Pages) ou `docs/site/html/index.html` no zip de código

## Membros

| Nome | Matrícula |
|---|---|
| Luis Serra | PREENCHER |
| Henrique França | PREENCHER |
| PREENCHER | PREENCHER |
| PREENCHER | PREENCHER |
| PREENCHER | PREENCHER |

## Compilador

- **Linux:** GCC 15.2.0 (`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`).
- **Windows 11:** GCC 16.2.0, MinGW-w64 do pacote WinLibs
  (`x86_64-ucrt-posix-seh, built by Brecht Sanders, r3`).
- **Compilação cruzada** para gerar o `jvm.exe`: MinGW-w64 GCC 13 (posix).
- **Opções:** `g++ -std=c++11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -O2 -Iinclude`
  (no Windows, também `-static`). Compila sem nenhum warning.

## Bytecodes não implementados

A JVM implementa **190** instruções: as 187 marcadas em branco/creme na tabela da disciplina,
mais `pop`, `dup` e `dup2`. Ficaram de fora:

- **Amarelas:** `pop2` (0x58), `dup_x1` (0x5A), `dup_x2` (0x5B), `dup2_x1` (0x5D),
  `dup2_x2` (0x5E), `swap` (0x5F), `athrow` (0xBF), `checkcast` (0xC0), `instanceof` (0xC1),
  `monitorenter` (0xC2), `monitorexit` (0xC3).
- **`invokedynamic`** (0xBA).
- **Vermelhas / reservadas:** `breakpoint` (0xCA), `impdep1` (0xFE), `impdep2` (0xFF).

O leitor-exibidor desmonta os 256 opcodes, inclusive os de fora do interpretador. Se o
interpretador encontrar um desses, ele para com a mensagem
`opcode 0xNN (mnemonico) nao implementado por esta JVM` e código de saída 1.

## Atividades

> Cada membro deve revisar a própria seção. Os itens de Luis Serra e Henrique França são um
> rascunho montado a partir do histórico do repositório e do protótipo de frames; corrijam o
> que não estiver certo e completem o que faltar.

### Luis Serra (rascunho, confirmar)

- Estrutura do repositório, `Makefile` (Linux e Windows) e configuração das ferramentas sem sudo
  (`scripts/setup_tools_local.sh`).
- Leitor-exibidor (`-e`):
  - leitura completa do `.class`, com constant pool, atributos e StackMapTable;
  - desmontador dos 256 opcodes;
  - exibição no estilo do jclasslib.
- Análise estática e dinâmica: cppcheck, ASan/UBSan, libFuzzer e gcov
  (`reports/RELATORIO_ANALISE.md`).
- Testes de regressão do leitor contra o `javap -v` (`tests/comparar_javap.py`).
- Projeto lógico do interpretador e análise automática dos opcodes usados nos exemplos
  (`scripts/analise_opcodes/`).
- Interpretador (`-i`):
  - integração do protótipo de frames;
  - memória da JVM em arquivos (pilha de frames, objetos, arrays e estáticos);
  - área de métodos;
  - tabela de 190 classes de opcode;
  - exceções, inicialização de classes e API Java simulada.
- Testes do interpretador (`tests/rodar_interpretador.sh`, `tests/java/`), compilação para
  Windows e documentação Doxygen (página principal com os diagramas de comunicação).

### Henrique França (rascunho, confirmar)

- Protótipo de `Frame`, `FrameStack` e `Value` (`contribuicao_frame_jvm/`):
  - variáveis locais e pilha de operandos;
  - PC;
  - long/double ocupando dois slots;
  - invalidação de metade de long/double;
  - `max_stack` contado em slots.
- Testes isolados do protótipo, adaptados depois para a versão em arquivo
  (`tests/unit/test_frame.cpp`).
- PREENCHER: outras atividades (slides do projeto lógico, revisão, testes...).

### PREENCHER (nome)

- PREENCHER

### PREENCHER (nome)

- PREENCHER

### PREENCHER (nome)

- PREENCHER
