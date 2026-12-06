#!/bin/sh
# Instala, SEM sudo, as ferramentas usadas no projeto em um prefixo local:
#   cppcheck (analise estatica), clang++ + libFuzzer (analise dinamica),
#   javac/javap (JDK 21, gerar e conferir .class), doxygen + graphviz (site).
# Os pacotes .deb sao baixados com `apt-get download` e extraidos com `dpkg -x`.
# Testado no Ubuntu 26.04. Uso:  sh scripts/setup_tools_local.sh
# Depois:                        export PATH="$HOME/.local/opt/jvm-sb-tools/bin:$PATH"
set -e

T="${JVM_SB_TOOLS:-$HOME/.local/opt/jvm-sb-tools}"
R="$T/root"
mkdir -p "$T/debs" "$R" "$T/bin"
cd "$T/debs"

apt-get download \
    cppcheck libtinyxml2-11 \
    clang-21 libclang-rt-21-dev libclang-common-21-dev \
    openjdk-21-jdk-headless \
    doxygen libspdlog1.15 libfmt10 \
    graphviz libgvc7 libcgraph8 libxdot4 libpathplan4 libcdt6

for f in *.deb; do dpkg -x "$f" "$R"; done

LIB="$R/usr/lib/x86_64-linux-gnu"

# cppcheck procura cfg/ ao lado do executavel
cp "$R/usr/bin/cppcheck" "$LIB/cppcheck/cppcheck-bin"
cat > "$T/bin/cppcheck" <<EOF
#!/bin/sh
LD_LIBRARY_PATH=$LIB\${LD_LIBRARY_PATH:+:\$LD_LIBRARY_PATH} exec $LIB/cppcheck/cppcheck-bin "\$@"
EOF
cat > "$T/bin/cppcheck-htmlreport" <<EOF
#!/bin/sh
exec python3 $R/usr/bin/cppcheck-htmlreport "\$@"
EOF

# clang (libFuzzer vem em libclang-rt-21-dev)
ln -sf "$R/usr/lib/llvm-21/bin/clang++" "$T/bin/clang++"
ln -sf "$R/usr/lib/llvm-21/bin/clang"   "$T/bin/clang"

# JDK: o JRE do sistema + os binarios do JDK extraido
if [ -d /usr/lib/jvm/java-21-openjdk-amd64 ]; then
    rm -rf "$T/jdk21"
    cp -rL /usr/lib/jvm/java-21-openjdk-amd64 "$T/jdk21" 2>/dev/null || true
    cp -r --update=none "$R/usr/lib/jvm/java-21-openjdk-amd64/." "$T/jdk21/"
    ln -sf "$T/jdk21/bin/javac" "$T/bin/javac"
    ln -sf "$T/jdk21/bin/javap" "$T/bin/javap"
fi

# graphviz + doxygen
cat > "$T/bin/dot" <<EOF
#!/bin/sh
export LD_LIBRARY_PATH=$LIB\${LD_LIBRARY_PATH:+:\$LD_LIBRARY_PATH}
export GVBINDIR=$LIB/graphviz
exec $R/usr/bin/dot "\$@"
EOF
cat > "$T/bin/doxygen" <<EOF
#!/bin/sh
export LD_LIBRARY_PATH=$LIB\${LD_LIBRARY_PATH:+:\$LD_LIBRARY_PATH}
export GVBINDIR=$LIB/graphviz
export PATH=$T/bin:\$PATH
exec $R/usr/bin/doxygen "\$@"
EOF
chmod +x "$T/bin/"*
LD_LIBRARY_PATH="$LIB" GVBINDIR="$LIB/graphviz" "$R/usr/bin/dot" -c

echo "Ferramentas instaladas em $T/bin"
