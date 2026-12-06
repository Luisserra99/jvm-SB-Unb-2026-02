#!/usr/bin/env bash
# Regenera tests/reference/javap/ e tests/reference/run/ a partir de exemplos_leitor_bytecode/.
# Uso: bash tests/reference/gerar_referencias.sh
# Variáveis opcionais: JAVAP (padrão: /home/luis/.local/opt/jvm-sb-tools/bin/javap, JDK 21) e JAVA (padrão: java do PATH, JDK 25).
# Não modifica os .class: copia-os para um diretório temporário antes de executar.
set -u

RAIZ=$(cd "$(dirname "$0")/../.." && pwd)
EX="$RAIZ/exemplos_leitor_bytecode"
REF="$RAIZ/tests/reference"
JAVAP=${JAVAP:-/home/luis/.local/opt/jvm-sb-tools/bin/javap}
JAVA=${JAVA:-java}
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
mkdir -p "$REF/javap" "$REF/run" "$TMP/cp" "$TMP/neg" "$TMP/out"

JVMVER=$("$JAVA" -version 2>&1 | sed -n '1p;3p' | tr '\n' ' ' | sed 's/ *$//')

# 1) javap de todos os arquivos (inclusive cafebabe.class, que falha)
for f in "$EX"/*.class; do
    n=$(basename "$f" .class)
    (cd "$EX" && "$JAVAP" -v -p -c -l -s -constants "$n.class") > "$REF/javap/$n.txt" 2>&1
done

# 2) classpath: cada .class válido copiado com nome de arquivo = this_class
#    (nos 19 exemplos válidos o nome do arquivo já é igual ao this_class e nenhum usa pacote)
for f in "$EX"/*.class; do
    n=$(basename "$f" .class)
    [ "$n" = cafebabe ] && continue
    cp "$f" "$TMP/cp/$n.class"
done
cp "$EX/cafebabe.class" "$TMP/neg/cafebabe.class"

MAINS="Belote double_aritmetica double_cast double_logico fatorial fibonacci FibonacciRec interface_test lookupswitch method_test multi tableswitch vetor2 vetor_8"

dep() {
    case "$1" in
        Belote) echo "usa também Carta.class e Jogador.class" ;;
        interface_test) echo "usa também Somar.class, soma_certo.class e soma_errado.class" ;;
        *) echo "nenhuma (só classes da API Java)" ;;
    esac
}

secoes() { # $1 = prefixo dos arquivos de saída
    echo "=== STDOUT ==="
    cat "$1.out"
    if [ -s "$1.out" ] && [ "$(tail -c1 "$1.out" | od -An -tx1 | tr -d ' ')" != "0a" ]; then
        echo
        echo "<<sem \\n final>>"
    fi
    echo "=== STDERR ==="
    cat "$1.err"
    echo "=== EXIT CODE ==="
    cat "$1.rc"
}

# 3) execução das classes com main (com -Xverify:none, como pedido, e sem, para conferência)
for c in $MAINS; do
    o="$TMP/out/$c"
    (cd "$TMP/cp" && timeout 10 "$JAVA" -Xverify:none -cp "$TMP/cp" "$c" </dev/null >"$o.out" 2>"$o.err"; echo $? >"$o.rc")
    (cd "$TMP/cp" && timeout 10 "$JAVA" -cp "$TMP/cp" "$c" </dev/null >"$o.v.out" 2>"$o.v.err"; echo $? >"$o.v.rc")
    if cmp -s "$o.out" "$o.v.out" && cmp -s "$o.rc" "$o.v.rc"; then igual="sim"; else igual="NÃO (ver diferenças!)"; fi
    if [ -s "$o.out" ] && [ "$(tail -c1 "$o.out" | od -An -tx1 | tr -d ' ')" != "0a" ]; then fim="NÃO (a saída termina sem quebra de linha)"; else fim="sim"; fi
    {
        echo "# arquivo: $c.class"
        echo "# classe (this_class): $c"
        echo "# JVM: $JVMVER"
        echo "# comando: cd <dir> && timeout 10 java -Xverify:none -cp <dir> $c </dev/null"
        echo "#   <dir> = diretório com os 19 .class válidos, cada um com nome de arquivo = this_class (nenhum usa pacote)"
        echo "# dependências: $(dep "$c")"
        echo "# exit code: $(cat "$o.rc")"
        echo "# stdout: $(wc -c <"$o.out") bytes, $(wc -l <"$o.out") quebras de linha; termina com \\n? $fim"
        echo "# conferência: sem -Xverify:none (verificador ligado) stdout e exit code idênticos? $igual; stderr nesse caso: $(wc -c <"$o.v.err") bytes"
        echo "# stdout exato (bytes) também em: $c.stdout"
        echo
        secoes "$o"
    } >"$REF/run/$c.txt"
    cp "$o.out" "$REF/run/$c.stdout"
done

# 4) classes sem main: registra a resposta da JVM real ao tentar executá-las diretamente
for par in Carta:Belote Jogador:Belote Somar:interface_test soma_certo:interface_test soma_errado:interface_test; do
    c=${par%%:*}; m=${par##*:}; o="$TMP/out/$c"
    (cd "$TMP/cp" && timeout 10 "$JAVA" -Xverify:none -cp "$TMP/cp" "$c" </dev/null >"$o.out" 2>"$o.err"; echo $? >"$o.rc")
    {
        echo "# arquivo: $c.class"
        echo "# classe (this_class): $c"
        echo "# JVM: $JVMVER"
        echo "# $c NÃO tem método main. Ele é exercitado ao executar $m (ver $m.txt / $m.stdout)."
        echo "# Abaixo: tentativa direta \"timeout 10 java -Xverify:none -cp <dir> $c </dev/null\" (comportamento da JVM real sem main)."
        echo
        secoes "$o"
    } >"$REF/run/$c.txt"
done

# 5) caso negativo: cafebabe.class (executável PE do Windows). NÃO é executado como programa;
#    é só entregue ao carregador de classes da JVM, que deve rejeitá-lo pelo magic.
o="$TMP/out/cafebabe"
(cd "$TMP/neg" && timeout 10 "$JAVA" -cp "$TMP/neg" cafebabe </dev/null >"$o.out" 2>"$o.err"; echo $? >"$o.rc")
{
    echo "# arquivo: cafebabe.class ($(wc -c <"$EX/cafebabe.class") bytes) -- NÃO é um .class: é um executável PE32 do Windows (começa com \"MZ\"; magic lido = 0x4D5A9000)"
    echo "# O arquivo NÃO foi executado como programa. Foi só entregue ao carregador de classes da JVM real,"
    echo "# para registrar a rejeição esperada (caso negativo: magic inválido)."
    echo "# JVM: $JVMVER"
    echo "# comando: timeout 10 java -cp <dir_só_com_cafebabe> cafebabe </dev/null"
    echo "# 1297780736 (decimal) = 0x4D5A9000 = bytes \"MZ\\x90\\x00\""
    echo "# javap também falha (ver ../javap/cafebabe.txt): ele não confere o magic e quebra ao ler o pool de constantes."
    echo
    secoes "$o"
} >"$REF/run/cafebabe.txt"

echo "referências geradas em $REF"
