#!/bin/sh
# Monta os dois arquivos da entrega final da JVM (veja entrega/INSTRUCOES_ENTREGA.md).
#
# Uso (a partir da raiz do repositório):
#   sh scripts/empacotar_entrega.sh <numero_do_grupo> [caminho/do/video.mp4]
#
# Gera em entrega/saida/:
#   GrupoNN_JVM_codigo.zip             fontes, Makefile, Doxyfile, README, testes, exemplos e o
#                                      site Doxygen já gerado (docs/site/html)
#   GrupoNN_JVM_video_avaliacoes.zip   vídeo, atividades de cada membro e avaliações individuais
#
# Ficam de fora: binários (bin/, build/, *.exe), corpus do fuzzer, a JVM de outro grupo
# (exemplo_JVM_Projeto_SB/) e os enunciados do professor.
set -eu

if [ $# -lt 1 ]; then
    echo "uso: sh scripts/empacotar_entrega.sh <numero_do_grupo> [video.mp4]" >&2
    exit 2
fi
GRUPO=$(printf '%02d' "$1")
VIDEO=${2:-}
RAIZ=$(cd "$(dirname "$0")/.." && pwd)
SAIDA="$RAIZ/entrega/saida"
PASTA="Grupo${GRUPO}_JVM"
TMP="$SAIDA/tmp"

cd "$RAIZ"
command -v zip >/dev/null 2>&1 || { echo "erro: o comando zip nao foi encontrado" >&2; exit 1; }

# O site precisa estar gerado e atualizado.
if [ ! -f docs/site/html/index.html ]; then
    echo "erro: rode 'make docs' antes (docs/site/html/index.html nao existe)" >&2
    exit 1
fi

# Avisos de campos ainda não preenchidos.
for f in entrega/ATIVIDADES_MEMBROS.md entrega/AVALIACAO_INDIVIDUAL.md; do
    if grep -q "PREENCHER" "$f"; then
        echo "aviso: $f ainda tem campos PREENCHER" >&2
    fi
done
if [ -z "$VIDEO" ]; then
    echo "aviso: nenhum video informado; o segundo zip sai sem o video" >&2
elif [ ! -f "$VIDEO" ]; then
    echo "erro: video '$VIDEO' nao encontrado" >&2
    exit 1
fi

rm -rf "$TMP"
mkdir -p "$TMP/$PASTA" "$TMP/${PASTA}_video_avaliacoes"

# 1) Código, documentação e site.
cp -R include src Makefile Doxyfile README.md INSTRUCOES_JVM.md CATALOGO_EXEMPLOS_BYTECODE.md \
      exemplos_leitor_bytecode tests scripts reports contribuicao_frame_jvm "$TMP/$PASTA/"
mkdir -p "$TMP/$PASTA/fuzz" "$TMP/$PASTA/docs/site" "$TMP/$PASTA/entrega"
cp -R fuzz/fuzz_classfile.cpp fuzz/classfile.dict fuzz/corpus_seed "$TMP/$PASTA/fuzz/"
cp docs/mainpage.md docs/PENDENCIAS_E_PLANO_JVM.md "$TMP/$PASTA/docs/"
cp -R docs/site/html "$TMP/$PASTA/docs/site/"
cp entrega/ATIVIDADES_MEMBROS.md "$TMP/$PASTA/entrega/"
cp -R entrega/demo_video "$TMP/$PASTA/entrega/"
# Limpeza: binários, caches e arquivos auxiliares do Doxygen.
find "$TMP/$PASTA" \( -name '*.o' -o -name '*.exe' -o -name '__pycache__' -o -name '*.pyc' \
      -o -name '*.md5' -o -name 'jvm_frames_*.bin' -o -name 'jvm_objetos_*.bin' \) \
      -exec rm -rf {} + 2>/dev/null || true
rm -rf "$TMP/$PASTA/reports/build"

# 2) Vídeo e avaliações.
cp entrega/ATIVIDADES_MEMBROS.md entrega/AVALIACAO_INDIVIDUAL.md "$TMP/${PASTA}_video_avaliacoes/"
if [ -d entrega/avaliacoes ]; then
    cp -R entrega/avaliacoes "$TMP/${PASTA}_video_avaliacoes/"
fi
if [ -n "$VIDEO" ]; then
    cp "$VIDEO" "$TMP/${PASTA}_video_avaliacoes/Grupo${GRUPO}_JVM_video.${VIDEO##*.}"
fi

rm -f "$SAIDA/${PASTA}_codigo.zip" "$SAIDA/${PASTA}_video_avaliacoes.zip"
(cd "$TMP" && zip -qr -9 "$SAIDA/${PASTA}_codigo.zip" "$PASTA")
(cd "$TMP" && zip -qr "$SAIDA/${PASTA}_video_avaliacoes.zip" "${PASTA}_video_avaliacoes")
rm -rf "$TMP"

echo "gerados em entrega/saida/:"
ls -l "$SAIDA" | sed -n '2,$p'
