#!/bin/sh
# Testes de regressao do leitor-exibidor (shell POSIX).
#
# Uso, a partir de qualquer diretorio:   sh tests/rodar_testes.sh      (ou: make teste-javap)
# Variaveis opcionais:
#   PYTHON=python3   interpretador usado para tests/comparar_javap.py
#   ASAN=1           tambem compila bin/jvm_asan (make asan) e roda os 20 exemplos com ele
#   MAKE=make        comando make
#
# Passos:
#   1. compila bin/jvm (make all; com ASAN=1, tambem make asan);
#   2. roda bin/jvm -e em cada arquivo de exemplos_leitor_bytecode/, grava stdout+stderr em
#      tests/saidas/<nome>.txt (as saidas usadas nos slides) e confere o codigo de saida:
#      0 para os 19 .class validos, 1 para cafebabe.class (executavel do Windows, magic invalido);
#      confere tambem que os validos nao escrevem nada no stderr;
#   3. (ASAN=1) repete o passo 2 com bin/jvm_asan e exige stdout identico e stderr vazio;
#   4. roda tests/comparar_javap.py contra tests/reference/javap/ (gabarito do javap -v).
# Termina com um resumo PASSOU/FALHOU e codigo de saida 0 (tudo passou) ou 1 (alguma falha).

RAIZ=$(cd "$(dirname "$0")/.." && pwd) || exit 1
cd "$RAIZ" || exit 1

PYTHON=${PYTHON:-python3}
MAKE=${MAKE:-make}
ASAN=${ASAN:-0}
EXEMPLOS=exemplos_leitor_bytecode
SAIDAS=tests/saidas
JVM=bin/jvm
JVM_ASAN=bin/jvm_asan
TMP=${TMPDIR:-/tmp}/rodar_testes.$$
falhas=0
passos=""

trap 'rm -rf "$TMP"' EXIT INT TERM
mkdir -p "$TMP" "$SAIDAS" || exit 1

registrar() { # $1 = PASSOU/FALHOU, $2 = descricao
    passos="$passos
  $1  $2"
    [ "$1" = PASSOU ] || falhas=$((falhas + 1))
}

esperado_para() { # codigo de saida esperado para o arquivo $1
    case "$1" in
        *cafebabe.class) echo 1 ;;
        *) echo 0 ;;
    esac
}

# --------------------------------------------------------------------------- 1. compilacao
echo "== 1. compilacao ($MAKE all)"
if "$MAKE" all; then
    registrar PASSOU "compilacao de $JVM"
else
    registrar FALHOU "compilacao de $JVM"
    echo "$passos"
    echo
    echo "RESULTADO: FALHOU (nao compilou)"
    exit 1
fi
if [ "$ASAN" = 1 ]; then
    echo "== 1b. compilacao ($MAKE asan)"
    if "$MAKE" asan; then registrar PASSOU "compilacao de $JVM_ASAN"; else registrar FALHOU "compilacao de $JVM_ASAN"; ASAN=0; fi
fi

# --------------------------------------------------------------------------- 2. exemplos
echo
echo "== 2. exemplos com $JVM -e (saidas em $SAIDAS/)"
total=0
ok=0
for f in "$EXEMPLOS"/*.class; do
    [ -f "$f" ] || continue
    n=$(basename "$f" .class)
    total=$((total + 1))
    esperado=$(esperado_para "$f")
    "./$JVM" -e "$f" >"$TMP/$n.out" 2>"$TMP/$n.err"
    rc=$?
    cat "$TMP/$n.out" "$TMP/$n.err" >"$SAIDAS/$n.txt"
    problema=""
    [ "$rc" -eq "$esperado" ] || problema="codigo $rc, esperado $esperado"
    if [ "$esperado" -eq 0 ] && [ -s "$TMP/$n.err" ]; then problema="$problema stderr nao vazio"; fi
    if [ "$esperado" -ne 0 ] && [ -s "$TMP/$n.out" ]; then problema="$problema stdout nao vazio em erro"; fi
    if [ -z "$problema" ]; then
        ok=$((ok + 1))
        echo "  ok     $n.class (codigo $rc)"
    else
        echo "  FALHOU $n.class ($problema)"
    fi
done
if [ "$total" -gt 0 ] && [ "$ok" -eq "$total" ]; then
    registrar PASSOU "codigos de saida dos exemplos ($ok/$total)"
else
    registrar FALHOU "codigos de saida dos exemplos ($ok/$total)"
fi

# --------------------------------------------------------------------------- 3. ASan/UBSan
if [ "$ASAN" = 1 ]; then
    echo
    echo "== 3. exemplos com $JVM_ASAN (AddressSanitizer + UndefinedBehaviorSanitizer)"
    ok_asan=0
    for f in "$EXEMPLOS"/*.class; do
        [ -f "$f" ] || continue
        n=$(basename "$f" .class)
        esperado=$(esperado_para "$f")
        ASAN_OPTIONS=detect_leaks=1 "./$JVM_ASAN" -e "$f" >"$TMP/$n.asan.out" 2>"$TMP/$n.asan.err"
        rc=$?
        if [ "$rc" -eq "$esperado" ] && cmp -s "$TMP/$n.asan.out" "$TMP/$n.out" &&
            cmp -s "$TMP/$n.asan.err" "$TMP/$n.err"; then
            ok_asan=$((ok_asan + 1))
            echo "  ok     $n.class (codigo $rc, saida igual a do $JVM)"
        else
            echo "  FALHOU $n.class (codigo $rc, esperado $esperado; stderr:)"
            head -n 20 "$TMP/$n.asan.err" | sed 's/^/         /'
        fi
    done
    if [ "$ok_asan" -eq "$total" ]; then
        registrar PASSOU "ASan/UBSan nos exemplos ($ok_asan/$total)"
    else
        registrar FALHOU "ASan/UBSan nos exemplos ($ok_asan/$total)"
    fi
fi

# --------------------------------------------------------------------------- 4. javap
echo
echo "== 4. comparacao com o javap (tests/comparar_javap.py)"
if command -v "$PYTHON" >/dev/null 2>&1; then
    # -I: modo isolado; -B: nao grava __pycache__ no repositorio
    if "$PYTHON" -I -B tests/comparar_javap.py "$JVM" --todos "$EXEMPLOS" tests/reference/javap; then
        registrar PASSOU "comparacao com tests/reference/javap/"
    else
        registrar FALHOU "comparacao com tests/reference/javap/"
    fi
else
    echo "  $PYTHON nao encontrado"
    registrar FALHOU "comparacao com o javap ($PYTHON nao encontrado)"
fi

# --------------------------------------------------------------------------- resumo
echo
echo "== RESUMO$passos"
echo
if [ "$falhas" -eq 0 ]; then
    echo "RESULTADO: PASSOU"
    exit 0
fi
echo "RESULTADO: FALHOU ($falhas etapa(s) com falha)"
exit 1
