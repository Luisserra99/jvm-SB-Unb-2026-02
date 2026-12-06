#!/bin/sh
# Testes de regressao do interpretador (shell POSIX).
#
# Uso, a partir de qualquer diretorio:   sh tests/rodar_interpretador.sh   (ou: make teste-interpretador)
# Variaveis opcionais:
#   JVM=bin/jvm        executavel testado (ex.: JVM=bin/jvm_asan, ou "wine bin/jvm.exe")
#   MAKE=make          comando make (so usado se JVM nao for informado)
#   OPCOES_JVM=...     opcoes extras para o -i (ex.: OPCOES_JVM=--sem-cache)
#
# Passos:
#   1. compila bin/jvm (make all), se JVM nao foi informado;
#   2. roda os 14 exemplos com main de exemplos_leitor_bytecode/ e compara a saida, BYTE A BYTE,
#      com a da JVM real (tests/reference/run/<nome>.stdout); exige codigo 0 e stderr vazio;
#   3. confere que as classes sem main e o cafebabe.class terminam com codigo 1;
#   4. roda os programas extras de tests/java/ e compara stdout e codigo de saida com
#      tests/java/esperado/;
#   5. compila e roda os testes unitarios de Frame/FrameStack (tests/unit/test_frame.cpp).

RAIZ=$(cd "$(dirname "$0")/.." && pwd) || exit 1
cd "$RAIZ" || exit 1
MAKE=${MAKE:-make}
TMP=${TMPDIR:-/tmp}/rodar_interpretador.$$
falhas=0
total=0
trap 'rm -rf "$TMP"' EXIT INT TERM
mkdir -p "$TMP" || exit 1

if [ -z "$JVM" ]; then
    "$MAKE" all > /dev/null || { echo "FALHOU: compilacao"; exit 1; }
    JVM=bin/jvm
fi

resultado() { # $1 = ok/falha, $2 = descricao
    total=$((total + 1))
    if [ "$1" = ok ]; then echo "  ok     $2"; else echo "  FALHOU $2"; falhas=$((falhas + 1)); fi
}

echo "== exemplos do professor (comparados com a JVM real)"
for ref in tests/reference/run/*.stdout; do
    nome=$(basename "$ref" .stdout)
    $JVM -i $OPCOES_JVM "exemplos_leitor_bytecode/$nome.class" > "$TMP/out" 2> "$TMP/err"
    rc=$?
    tr -d '\r' < "$TMP/out" > "$TMP/out2"
    if [ $rc -eq 0 ] && cmp -s "$TMP/out2" "$ref" && [ ! -s "$TMP/err" ]; then
        resultado ok "$nome ($(wc -c < "$ref" | tr -d ' ') bytes identicos)"
    else
        resultado falha "$nome (codigo $rc)"; diff "$ref" "$TMP/out2" | head -5; head -3 "$TMP/err"
    fi
done

echo "== classes sem main e arquivo invalido (codigo 1, como o java)"
for nome in Carta Jogador Somar soma_certo soma_errado cafebabe; do
    $JVM -i "exemplos_leitor_bytecode/$nome.class" > /dev/null 2>&1
    rc=$?
    if [ $rc -eq 1 ]; then resultado ok "$nome (codigo 1)"; else resultado falha "$nome (codigo $rc)"; fi
done

echo "== programas extras (tests/java)"
for esperado in tests/java/esperado/*.stdout; do
    nome=$(basename "$esperado" .stdout)
    codigo=$(cat "tests/java/esperado/$nome.codigo")
    $JVM -i $OPCOES_JVM -cp tests/java/classes "$nome" > "$TMP/out" 2> "$TMP/err"
    rc=$?
    tr -d '\r' < "$TMP/out" > "$TMP/out2"
    if [ $rc -eq "$codigo" ] && cmp -s "$TMP/out2" "$esperado" && ! grep -q "erro de execucao" "$TMP/err"; then
        resultado ok "$nome (codigo $rc)"
    else
        resultado falha "$nome (codigo $rc, esperado $codigo)"; diff "$esperado" "$TMP/out2" | head -5; head -3 "$TMP/err"
    fi
done

echo "== testes unitarios de Frame/FrameStack"
if ${CXX:-g++} -std=c++11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -O1 -Iinclude tests/unit/test_frame.cpp \
        src/frame.cpp src/value.cpp src/memoria_arquivo.cpp src/tipos.cpp -o "$TMP/test_frame" &&
   (cd "$TMP" && ./test_frame); then
    resultado ok "test_frame"
else
    resultado falha "test_frame"
fi

echo
if [ $falhas -eq 0 ]; then
    echo "RESULTADO: PASSOU ($total de $total)"
    exit 0
fi
echo "RESULTADO: FALHOU ($falhas de $total)"
exit 1
