# Relatório de análise estática e dinâmica — leitor-exibidor

Data: 2026-10-31 · Commit analisado: `8f7dece` (branch `leitor-exibidor`)
Ferramentas: g++ 15.2.0 (Ubuntu 15.2.0-16ubuntu1), clang++ 21.1.8, cppcheck 2.19.0, gcov 15.2.0.

## Resumo

| Análise | Ferramenta | Resultado |
|---|---|---|
| Build (release, debug, asan) | g++ `-std=c++11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion` | **0 warnings** — [build/build.log](build/build.log) |
| Análise estática | cppcheck `--enable=all --check-level=exhaustive` | **0 achados** — [cppcheck/](cppcheck/) |
| Sanitizers nos exemplos | g++ ASan + UBSan + `_GLIBCXX_ASSERTIONS` | **0 erros** em 20 arquivos — [sanitizers/](sanitizers/) |
| Fuzzing | libFuzzer + ASan + UBSan (clang) | **0 crashes / 0 OOM / 0 timeouts** em 2,09 M execuções — [fuzzing/](fuzzing/) |
| Replay do corpus no GCC | `bin/jvm_asan` sobre 2489 entradas | **0 erros de sanitizer** |
| Cobertura de linhas (corpus) | gcov | **92,2 %** das linhas de `src/` |

## 1. Análise estática (cppcheck)

Comando (alvo `make cppcheck`, mais `fuzz/`):

```
cppcheck --enable=all --std=c++11 --inline-suppr --suppress=missingIncludeSystem \
         --check-level=exhaustive --suppress=checkersReport -Iinclude src include fuzz
```

- Achados: **nenhum** ([cppcheck/cppcheck.txt](cppcheck/cppcheck.txt) vazio; XML em [cppcheck/cppcheck.xml](cppcheck/cppcheck.xml); HTML em [cppcheck/html/index.html](cppcheck/html/index.html)).
- Checkers ativos e "bailouts": [cppcheck/checkers_report.txt](cppcheck/checkers_report.txt) — sem erros críticos.
- Supressões inline: 4, todas `unusedFunction` em `src/class_file.cpp` (`nomeSuperclasse`, `buscarMetodo`, `buscarCampo`, `obterCode`). São a API reservada ao interpretador. A rodada sem supressões ([cppcheck/cppcheck_sem_supressoes_inline.txt](cppcheck/cppcheck_sem_supressoes_inline.txt)) mostra que só essas 4 mensagens são escondidas.
- Durante a implementação o cppcheck apontou `useStlAlgorithm` (reescrito com `std::find_if`), um `knownConditionTrueFalse` falso positivo (trecho reescrito) e duas funções sem uso (removidas).

## 2. Análise dinâmica

### 2.1 Sanitizers sobre os exemplos

`bin/jvm_asan` (g++ `-fsanitize=address,undefined -fno-sanitize-recover=all -D_GLIBCXX_ASSERTIONS`, `ASAN_OPTIONS=detect_leaks=1`) em todos os arquivos de `exemplos_leitor_bytecode/`: 19 com código 0, `cafebabe.class` (executável PE) com código 1 e `magic invalido: 0x4D5A9000`. Nenhum erro de memória, vazamento ou UB. Log: [sanitizers/asan_ubsan_exemplos.log](sanitizers/asan_ubsan_exemplos.log).

### 2.2 libFuzzer

- Alvo: [fuzz/fuzz_classfile.cpp](../fuzz/fuzz_classfile.cpp) — `parseClassFile()` + `displayClassFile()` num `ostream` nulo; só `ClassFormatError` é esperada.
- Build: `clang++ -std=c++11 -g -O1 -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all` (`make fuzz`). O libFuzzer só existe no clang; o build entregue continua sendo GCC.
- Corpus inicial (37 arquivos; o libFuzzer contou 36 entradas distintas): os 19 `.class` válidos, 17 classes extras compiladas com bytecode Java 8 (`--release 8`) (lambdas/`invokedynamic`, classes internas, exceções, `wide`, `ldc_w`, `goto_w`, switches sintéticos) e os primeiros 4 KB de `cafebabe.class`.
- Dicionário: [fuzz/classfile.dict](../fuzz/classfile.dict) (43 tokens: magic, versões, nomes de atributos, tags do pool, opcodes especiais).
- Comando:

```
./bin/fuzz_classfile fuzz/corpus -dict=fuzz/classfile.dict -fork=6 -max_total_time=900 \
    -max_len=65536 -timeout=10 -rss_limit_mb=2048 -use_value_profile=1 -artifact_prefix=fuzz/artifacts/
```

- Resultado: 919 s com 6 processos, **2 093 796 execuções**, cobertura de arestas `cov: 2685` (estável desde o início), `ft: 23253`. O corpus cresceu de 37 para 2489 entradas. **0 crashes, 0 OOM, 0 timeouts**; `fuzz/artifacts/` vazio. Log completo: [fuzzing/libfuzzer.log](fuzzing/libfuzzer.log).

### 2.3 Replay do corpus com o GCC

As 2489 entradas geradas pelo fuzzer foram executadas com o binário de GCC + ASan/UBSan (outro compilador e outra implementação da biblioteca padrão): 1803 com código 0, 686 com código 1 (erro de formato tratado), **0 erros de sanitizer, 0 outros códigos**. Log: [fuzzing/replay_corpus_gcc_asan.log](fuzzing/replay_corpus_gcc_asan.log).

### 2.4 Cobertura (gcov sobre o corpus final)

[fuzzing/cobertura_gcov.txt](fuzzing/cobertura_gcov.txt) — total de `src/`: **92,2 % de 1874 linhas**. Destaques: `leitor_bytes.cpp` 100 %, `utf8_modificado.cpp` 98,7 %, `atributos.cpp` 97,4 %, `exibidor.cpp` 97,0 %, `desmontador.cpp` 95,8 %. As menores são esperadas: `main.cpp` 42 % (o replay usa só `-e <arquivo>`; `-h`, `-cp`, `-o` e erros de uso não passam pelo fuzzer) e `class_file.cpp` 78 % (a API reservada ao interpretador ainda não é chamada).

## Limitações

- O build no Windows (MinGW-w64) não foi testado neste ambiente; o código usa só a biblioteca padrão (exceto `SetConsoleOutputCP` sob `#ifdef _WIN32`).
- A campanha de fuzzing foi de 15 minutos; a cobertura de arestas estabilizou cedo, mas campanhas mais longas podem achar casos raros.

## Como reproduzir

```
sh scripts/setup_tools_local.sh                 # cppcheck, clang/libFuzzer, javap, doxygen sem sudo
export PATH="$HOME/.local/opt/jvm-sb-tools/bin:$PATH"
make clean all debug asan fuzz                  # build (log: reports/build/build.log)
make cppcheck                                   # analise estatica
make teste                                      # codigos de saida nos exemplos
make fuzz-run FUZZ_TEMPO=900                    # fuzzing (comando completo acima)
```
