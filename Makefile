# Makefile da JVM (leitor-exibidor e interpretador de .class) - Software Basico, UnB
#
# Alvos principais:
#   make            (= make all)  bin/jvm      g++ -std=c++11 -O2 com warnings
#   make debug                    bin/jvm_debug  -g -O0
#   make asan                     bin/jvm_asan   AddressSanitizer + UndefinedBehaviorSanitizer (g++)
#   make fuzz                     bin/fuzz_classfile  libFuzzer + ASan + UBSan (exige clang++)
#   make fuzz-run                 roda o fuzzer por FUZZ_TEMPO segundos (padrao 60)
#   make cppcheck                 analise estatica
#   make docs                     site Doxygen em docs/site/html/index.html
#   make teste                    roda bin/jvm em todos os exemplos e confere os codigos de saida (shell POSIX)
#   make teste-javap              tests/rodar_testes.sh: codigos de saida, tests/saidas/*.txt e comparacao
#                                 com o javap (tests/reference/javap/); com ASAN=1 tambem roda bin/jvm_asan
#   make teste-interpretador      tests/rodar_interpretador.sh: roda os programas no interpretador (-i) e
#                                 compara com a JVM real; com ASAN=1 usa bin/jvm_asan
#   make teste-unitario           testes de Frame/FrameStack (tests/unit/test_frame.cpp) com ASan/UBSan
#   make windows                  bin/jvm.exe com MinGW-w64 (compilacao cruzada a partir do Linux)
#   make clean                    apaga bin/, build/ e docs/site/
#
# Compilacao direta, sem make:
#   Linux:                g++ -std=c++11 -O2 -Iinclude src/*.cpp -o jvm
#   Windows (MinGW-w64):  g++ -std=c++11 -O2 -Iinclude -static src/*.cpp -o jvm.exe
# No Windows o -static e importante: ver o comentario de LDFLAGS abaixo.

CXX      = g++
CLANGXX  ?= clang++
MINGWXX  ?= x86_64-w64-mingw32-g++-posix
CPPCHECK ?= cppcheck
DOXYGEN  ?= doxygen

CXXSTD   := -std=c++11
WARNINGS := -Wall -Wextra -Wpedantic -Wshadow -Wconversion
INCLUDES := -Iinclude

CXXFLAGS_RELEASE := $(CXXSTD) $(WARNINGS) -O2
CXXFLAGS_DEBUG   := $(CXXSTD) $(WARNINGS) -g -O0
CXXFLAGS_ASAN    := $(CXXSTD) $(WARNINGS) -g -O1 -fno-omit-frame-pointer \
                    -fsanitize=address,undefined -fno-sanitize-recover=all -D_GLIBCXX_ASSERTIONS
CXXFLAGS_FUZZ    := $(CXXSTD) -g -O1 -fno-omit-frame-pointer \
                    -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all

SRC     := $(wildcard src/*.cpp)
LIB_SRC := $(filter-out src/main.cpp,$(SRC))
HEADERS := $(wildcard include/*.hpp)

FUZZ_TEMPO ?= 60

# ---------------------------------------------------------------------------
# Portabilidade: no Windows o executavel ganha .exe. Se o make usar o cmd.exe
# (mingw32-make sem MSYS no PATH), os comandos de diretorio sao os do cmd.
# ---------------------------------------------------------------------------
EXE :=
LDFLAGS :=
ifeq ($(OS),Windows_NT)
  EXE := .exe
  # No Windows o executavel e linkado de forma estatica (libstdc++, libgcc e winpthread
  # embutidas). Sem isso o jvm.exe depende de DLLs do MinGW (libstdc++-6.dll etc.) e o Windows
  # carrega a primeira que achar no PATH: se for de outro programa (gnuplot, Git, Strawberry
  # Perl...) ou de outra versao do GCC, o programa falha ao iniciar (violacao de acesso
  # 0xC0000005) sem imprimir nada. Estatico, roda em qualquer maquina, sem o MinGW instalado.
  LDFLAGS += -static
  ifeq ($(wildcard $(SHELL)),)
    MKDIR = if not exist "$(subst /,\,$(1))" mkdir "$(subst /,\,$(1))"
    RMDIR = if exist "$(subst /,\,$(1))" rmdir /s /q "$(subst /,\,$(1))"
  endif
endif
MKDIR ?= mkdir -p $(1)
RMDIR ?= rm -rf $(1)

BIN         := bin
JVM         := $(BIN)/jvm$(EXE)
JVM_DEBUG   := $(BIN)/jvm_debug$(EXE)
JVM_ASAN    := $(BIN)/jvm_asan$(EXE)
FUZZER      := $(BIN)/fuzz_classfile$(EXE)

OBJ_RELEASE := $(patsubst src/%.cpp,build/release/%.o,$(SRC))
OBJ_DEBUG   := $(patsubst src/%.cpp,build/debug/%.o,$(SRC))
OBJ_ASAN    := $(patsubst src/%.cpp,build/asan/%.o,$(SRC))

.PHONY: all debug asan fuzz fuzz-run cppcheck docs teste teste-javap teste-interpretador teste-unitario windows clean help

all: $(JVM)

debug: $(JVM_DEBUG)

asan: $(JVM_ASAN)

fuzz: $(FUZZER)

$(JVM): $(OBJ_RELEASE) | $(BIN)
	$(CXX) $(CXXFLAGS_RELEASE) $(OBJ_RELEASE) $(LDFLAGS) -o $@

$(JVM_DEBUG): $(OBJ_DEBUG) | $(BIN)
	$(CXX) $(CXXFLAGS_DEBUG) $(OBJ_DEBUG) $(LDFLAGS) -o $@

$(JVM_ASAN): $(OBJ_ASAN) | $(BIN)
	$(CXX) $(CXXFLAGS_ASAN) $(OBJ_ASAN) -o $@

build/release/%.o: src/%.cpp $(HEADERS) | build/release
	$(CXX) $(CXXFLAGS_RELEASE) $(INCLUDES) -c $< -o $@

build/debug/%.o: src/%.cpp $(HEADERS) | build/debug
	$(CXX) $(CXXFLAGS_DEBUG) $(INCLUDES) -c $< -o $@

build/asan/%.o: src/%.cpp $(HEADERS) | build/asan
	$(CXX) $(CXXFLAGS_ASAN) $(INCLUDES) -c $< -o $@

# O fuzzer usa clang++ (libFuzzer nao existe no GCC). O build oficial continua sendo o do GCC.
$(FUZZER): fuzz/fuzz_classfile.cpp $(LIB_SRC) $(HEADERS) | $(BIN)
	$(CLANGXX) $(CXXFLAGS_FUZZ) $(INCLUDES) fuzz/fuzz_classfile.cpp $(LIB_SRC) -o $@

# Copia os exemplos para fuzz/corpus (o fuzzer grava novas entradas ali) e roda por FUZZ_TEMPO segundos.
fuzz-run: $(FUZZER)
	$(call MKDIR,fuzz/corpus)
	cp exemplos_leitor_bytecode/*.class fuzz/corpus/
	./$(FUZZER) fuzz/corpus -max_total_time=$(FUZZ_TEMPO) -max_len=65536

$(BIN) build/release build/debug build/asan:
	$(call MKDIR,$@)

# --check-level=exhaustive: analisa todos os ramos (sem ele o cppcheck 2.19 limita a analise);
# --error-exitcode=1: qualquer achado faz o alvo falhar; checkersReport e so informativo.
cppcheck:
	$(CPPCHECK) --enable=all --std=c++11 --inline-suppr --suppress=missingIncludeSystem \
	    --check-level=exhaustive --suppress=checkersReport --error-exitcode=1 -Iinclude src include

docs:
	$(DOXYGEN) Doxyfile

# Os 19 exemplos validos devem dar codigo 0 e cafebabe.class (um executavel do Windows) codigo 1.
teste: $(JVM)
	@falhas=0; \
	for f in exemplos_leitor_bytecode/*.class; do \
	    esperado=0; case "$$f" in *cafebabe.class) esperado=1;; esac; \
	    ./$(JVM) -e "$$f" > /dev/null 2>&1; rc=$$?; \
	    if [ $$rc -ne $$esperado ]; then echo "FALHOU: $$f (codigo $$rc, esperado $$esperado)"; falhas=1; \
	    else echo "ok: $$f (codigo $$rc)"; fi; \
	done; exit $$falhas

# Interpretador: exemplos com main e programas extras, comparados com a saida da JVM real.
teste-interpretador: $(JVM)
ifeq ($(ASAN),1)
	$(MAKE) asan
	JVM=$(JVM_ASAN) sh tests/rodar_interpretador.sh
else
	JVM=$(JVM) sh tests/rodar_interpretador.sh
endif

teste-unitario: | $(BIN)
	$(CXX) $(CXXFLAGS_ASAN) $(INCLUDES) tests/unit/test_frame.cpp src/frame.cpp src/value.cpp \
	    src/memoria_arquivo.cpp src/tipos.cpp -o $(BIN)/test_frame$(EXE)
	cd $(BIN) && ./test_frame$(EXE)
	$(CXX) $(CXXFLAGS_ASAN) $(INCLUDES) tests/unit/test_instr_pilha.cpp $(LIB_SRC) -o $(BIN)/test_instr_pilha$(EXE)
	cd $(BIN) && ./test_instr_pilha$(EXE)
	$(CXX) $(CXXFLAGS_ASAN) $(INCLUDES) tests/unit/test_tipos.cpp $(LIB_SRC) -o $(BIN)/test_tipos$(EXE)
	./$(BIN)/test_tipos$(EXE)

# Executavel do Windows a partir do Linux (MinGW-w64); no proprio Windows basta "mingw32-make".
windows: | $(BIN)
	$(MINGWXX) $(CXXFLAGS_RELEASE) $(INCLUDES) -static $(SRC) -o $(BIN)/jvm.exe

# Regressao completa (exige python3): ver tests/rodar_testes.sh e tests/RELATORIO_TESTES.md.
teste-javap:
	ASAN=$(ASAN) sh tests/rodar_testes.sh

clean:
	$(call RMDIR,$(BIN))
	$(call RMDIR,build)
	$(call RMDIR,docs/site)

help:
	@echo "Alvos: all debug asan fuzz fuzz-run cppcheck docs teste teste-javap teste-interpretador teste-unitario windows clean"
