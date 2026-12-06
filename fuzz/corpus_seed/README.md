# Corpus inicial do fuzzer

Este diretório fica vazio no repositório de propósito: os arquivos de entrada
do fuzzer são os próprios exemplos de `exemplos_leitor_bytecode/`.

Para rodar o fuzzer com eles:

```sh
make fuzz                                   # gera bin/fuzz_classfile (exige clang++)
mkdir -p fuzz/corpus
cp exemplos_leitor_bytecode/*.class fuzz/corpus/
./bin/fuzz_classfile fuzz/corpus -max_total_time=60 -max_len=65536
```

Ou simplesmente `make fuzz-run FUZZ_TEMPO=60`.

O libFuzzer grava em `fuzz/corpus/` as entradas novas que aumentam a
cobertura, e na raiz do repositório os arquivos `crash-*`, `leak-*`,
`timeout-*` ou `oom-*` que provocarem falhas. Esses arquivos estão no
`.gitignore`. Para reproduzir uma falha:

```sh
./bin/fuzz_classfile crash-<hash>
./bin/jvm_asan -e crash-<hash>              # mesmo arquivo no exibidor com sanitizers (make asan)
```

`cafebabe.class` (um executável do Windows de ~1 MB) também é uma boa
semente: exercita a rejeição pelo magic. Se quiser que o fuzzer o use inteiro,
aumente `-max_len` para 1100000.
