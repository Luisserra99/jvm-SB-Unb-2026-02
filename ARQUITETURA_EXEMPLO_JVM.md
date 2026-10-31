# Arquitetura do projeto de referência `exemplo_JVM_Projeto_SB`

> Documento de referência sobre o projeto de JVM de outro grupo (amigo do usuário), disciplina
> Software Básico (UnB). **Serve só como referência de arquitetura: não copiamos código.**
> Objetivo: ninguém precisar reler o repositório. Para cada ponto há o que aproveitar e o que evitar.
>
> - Repositório analisado: `exemplo_JVM_Projeto_SB/` (git próprio, não versionado pelo nosso).
> - Data da análise: 2026-10-31. Último commit analisado: `9058cec` (15/12/2025).
> - Ambiente de teste: Linux x86-64, g++ 15.2 (Ubuntu), clang++ 21, cppcheck 2.19, JDK 21 (`javap`/`javac`/`java`
>   em `~/.local/opt/jvm-sb-tools`). Os fontes foram **copiados** para um diretório temporário e recompilados lá.
>   Os binários que vêm no repositório não foram executados.
> - Referências `arquivo:linha` apontam para os fontes do repositório do amigo.

---

## 0. Resumo executivo (TL;DR)

- **O que é:** um único executável `jvm` (C++11) com dois modos: `-display`, um exibidor simples, e `-run`, o
  interpretador. Há ainda um `leitor.cpp` independente (outro executável), que é o leitor-exibidor "de verdade"
  e é mais completo que o `-display`.
- **Arquitetura:** `classfile` (parser que gera o modelo em memória) → `disassembler` (exibição) e
  `interpreter` (execução). O `interpreter` é um `switch` gigante dentro de `run_frame()`, que chama a si mesmo
  recursivamente a cada invocação de método Java.
- **Funciona:** inteiros, desvios, `tableswitch`/`lookupswitch`, arrays de 1 dimensão, objetos com campos,
  métodos estáticos da própria classe, métodos virtuais/interface definidos na própria classe do objeto,
  `StringBuffer.append/toString` e `println/print` simulados. Em 5 de 14 programas de teste com `main`, a saída é
  idêntica à da JVM real, e um sexto (Belote) fica idêntico depois de filtrar 4 linhas de debug.
- **Falhas graves:** não há tratamento de exceções (sem `athrow`, a exception table é ignorada); faltam 62 opcodes
  (`irem`, `i2l`, `lcmp`, shifts e operações lógicas, `fstore*`, `checkcast`, `instanceof`, `wide`...); métodos
  herdados não são encontrados; float/double saem com formato de `printf` ("2.000000" em vez de "2.0"); `char` sai
  como número; `<clinit>` só roda para a classe principal; há um **hack específico para um teste**
  (`astore 5` copia o valor para o local 2), que corrompe outros programas (vetor2 aborta, vetor_8 imprime `-nan`).
- **Robustez:** o parser trata bem arquivos truncados ou que não são `.class` (lança exceção). O disassembler do
  `-display` lê **fora do vetor** quando o bytecode está truncado. O interpretador tem null-deref (segfault) com
  `String`/`StringBuilder`, vaza todos os `Frame` alocados com `new`, usa recursão nativa (estoura a pilha C++ por
  volta de 5 000 a 6 000 níveis no Linux e, estimando, ~650 no Windows) e retorna código 0 mesmo quando falha.
- **Ideias aproveitáveis:** a separação parser/exibidor/interpretador, os leitores `read_uN` que lançam exceção, os
  helpers `get_utf8`/`get_class_name` com validação de índice e tag, o formato de comentário estilo javap
  (`Classe."nome":desc`), os helpers `push/pop_jlong/jdouble` com `memcpy` e a contagem de slots pelo descritor.

---

## 1. Visão geral

### 1.1 O que o projeto faz

Implementa (parcialmente) uma JVM para `.class` de Java 2 a 8:

1. **Leitor:** abre o `.class` em modo binário, valida o magic `0xCAFEBABE` e monta um `ClassFile` em memória
   (constant pool, fields, methods com o atributo `Code`; os demais atributos são **pulados**).
2. **Exibidor** (`-display`): imprime as informações da classe, o constant pool, os fields e os methods com o
   bytecode desmontado.
3. **Interpretador** (`-run`): procura `main([Ljava/lang/String;)V`, executa o `<clinit>` da classe principal (se
   houver) e depois o `main`. Simula `System.out.println/print` e `StringBuffer`.
4. **`leitor.cpp`** (binário separado `leitor`): leitor-exibidor em **passagem única**. Lê do arquivo e imprime ao
   mesmo tempo, sem modelo em memória. Mostra mais coisas que o `-display` (nomes e tamanhos de atributos,
   exception_table_length, atributos da classe) e desmonta 152 opcodes, contra 57 do `-display`.

### 1.2 Conteúdo do repositório

| Arquivo | Linhas | Papel |
|---|---|---|
| `classfile.h` / `classfile.cpp` | 124 + 287 | Estruturas do `.class` e parser (`ler_class_file`) |
| `disassembler.h` / `disassembler.cpp` | 50 + 323 | Exibição usada por `jvm -display` |
| `interpreter.h` / `interpreter.cpp` | 92 + 2073 | Runtime: frames, heap, `run_frame` (switch de opcodes), `executar_jvm` |
| `jvm.cpp` | 98 | `main`: trata a CLI, lê o arquivo e despacha para exibir ou executar |
| `leitor.cpp` | 721 | Leitor-exibidor standalone (duplica parser e exibição) |
| `Makefile` | 18 | Compila só o `jvm` |
| `test_compiler.c` | 2 | "Hello" em C; parece teste do toolchain no Windows (`test_compiler.exe` é PE32 i386) |
| `out.txt` | 3131 | Log de **uma versão antiga**: trace `OP: xx PC: n` do Belote, que terminou em erro (ver 3.8) |
| `*.class` (19) | — | Os mesmos exemplos de `exemplos_leitor_bytecode/` (`cafebabe.class` é um **executável PE do Windows renomeado**, ou seja, teste de "não é .class") |
| `jvm`, `leitor`, `jvm.exe`, `*.o`, `test_compiler.exe` | — | Binários **versionados no git**. `jvm.exe` (MinGW-w64 UCRT, WinLibs GCC 15.2) foi gerado de uma versão **antiga** do código (contém strings `[Loader]`/`[EXCEPTION]` que não existem mais no fonte) |

Não há `.gitignore`, testes automatizados nem documentação (Doxygen).

### 1.3 Histórico (git)

| Data | Commit | Autor | Conteúdo |
|---|---|---|---|
| 06/12/2025 | `c23d217` | weldoj | Primeira versão: classfile, disassembler, interpreter (586 linhas), jvm, Makefile, testes `.java` |
| 08/12/2025 | `6224530`, `8a4eaa0` | Gustavo de Melo | Exception table lida e `handle_exception()` simplificado, `anewarray`, carga de classes, `jvm.exe` |
| 08/12/2025 | `8317d12` | ogmoises | Adiciona `leitor.cpp`, o binário `leitor` e os 19 `.class` de teste |
| 15/12/2025 | `0b27a40` | weldoj | **Reescrita** do interpreter (+2928/−1089). O tratamento de exceções é **removido**. Entra o `out.txt` |
| 15/12/2025 | `0c0be10` | weldoj | "tudo rodando": retira emojis e prints de debug da saída |

Lição do histórico: o tratamento de exceções existia (de forma aproximada) e se perdeu na reescrita. Faltaram
testes de regressão que teriam acusado isso.

### 1.4 Como compilar

`Makefile`: `CXX = g++`, `CXXFLAGS = -std=c++11 -Wall -Wextra`, `TARGET = jvm`,
`SRCS = jvm.cpp classfile.cpp disassembler.cpp interpreter.cpp`. Alvos `all` e `clean` (o `clean` usa `rm -f`, que
não existe no `cmd.exe` do Windows). Não há flags de otimização ou de debug e não há alvo para o `leitor`:

```sh
make                                          # gera ./jvm (no MinGW: mingw32-make, gera jvm.exe)
g++ -std=c++11 -Wall -Wextra -o leitor leitor.cpp
```

**Resultado da recompilação (g++ 15.2, `-std=c++11 -Wall -Wextra`):**
- `jvm.cpp`, `classfile.cpp`, `disassembler.cpp`, `interpreter.cpp`: **0 warnings**. Continuam sem warnings com
  `-pedantic`, com `-O2` e com clang++ 21.
- `leitor.cpp`: 3 warnings. `-Wsign-compare` em `leitor.cpp:212` (`int i < pool.size()`) e `-Wunused-variable`
  `default_offset` em `:552` e `:568`.
- Com `-Wshadow -Wconversion`: 5 warnings em `disassembler.cpp:73-80` (`size_t` → `uint16_t`). `-Wsign-conversion`
  gera 23 avisos em `interpreter.cpp`.
- **O fato de compilar limpo não quer dizer que o código está correto:** os defeitos graves (seção 8) não geram
  nenhum warning.

### 1.5 CLI e modos de execução

```
jvm <flag> <arquivo.class>        flag: -display | -run   (exige exatamente 2 argumentos)
leitor <arquivo.class>
```

- As classes auxiliares são carregadas como `<NomeDaClasse>.class` **relativo ao diretório corrente**
  (`interpreter.cpp:51`). Não há opção de classpath. Rodando `jvm -run classes/Belote.class` de outro diretório,
  `Jogador.class` não é encontrado e o programa termina em **segfault**.
- Códigos de saída: 1 para uso errado, flag desconhecida ou erro de leitura. **No `-run`, retorna 0 mesmo quando a
  execução falha**, porque `executar_jvm` captura a exceção, imprime `Excecao na JVM: ...` no stderr e retorna
  normalmente (`interpreter.cpp:2068-2072`). `main` sem `main()` também retorna 0.

### 1.6 Padrão de saída (trechos reais)

**`leitor fatorial.class`** (trecho; o leitor usa `#idx // valor`):

```
Lendo arquivo: fatorial.class
Magic: 0xcafebabe
Versao: 46.0

Constant pool:
   #1 = Methodref           #6.#17 	// Method java/lang/Object."<init>":()V
   #2 = Fieldref            #18.#19 	// Field java/lang/System."out":Ljava/io/PrintStream;
   #3 = Methodref           #5.#20 	// Method fatorial."fat":(I)I
...
Method #2:
	Nome: #13 		// fat
	Descritor: #14 	// (I)I
	flags: 0x9
	attributes_count: 1
		Atributo: Code (Length: 47)
			max_stack: 3
			max_locals: 1
			code_length: 15
			Bytecode:
				0   : iload_0
				1   : ifne 6
				4   : iconst_1
				5   : ireturn
...
			exception_table_length: 0
			code_attributes_count: 1
				Atributo #10 (LineNumberTable), Comprimento: 14. Pulando...
```

**`jvm -display fatorial.class`** (o mesmo método; note a **dessincronização** depois do opcode desconhecido
`ifne`: os operandos `00 05` viram `nop` e `iconst_2`):

```
--- Constant Pool ---
   #1 = Methodref           #6.#17	// java/lang/Object."<init>":()V
...
		Bytecode:
				0   : iload_0
				1   : Opcode desconhecido: 0x9a
				2   : nop
				3   : iconst_2
				4   : iconst_1
				5   : Opcode desconhecido: 0xac
```

**`jvm -run lookupswitch.class`** (a saída do programa fica entre um cabeçalho e um rodapé fixos):

```
==================================================
Processando arquivo lookupswitch.class
==================================================
Leitura do arquivo .class concluída com sucesso.
200
-1
0
1
200

==================================================
Execucao Concluida.
==================================================
```

Também aparecem no **stdout**, misturadas à saída do programa: `DEBUG: putstatic <Classe.campo> val=N` (sempre),
`[INFO] Classe carregada dinamicamente: X`, `--- Executing <clinit> ---` e `DEBUG: aaload fail...`.

---

## 2. Diagramas

### 2.1 Fluxo de execução

```mermaid
flowchart TD
    A["main (jvm.cpp:29)<br/>valida argc == 3"] --> B["ler_class_file (classfile.cpp:231)<br/>ifstream binário"]
    B --> B1[magic CAFEBABE?]
    B1 -- não --> X["throw runtime_error<br/>ERRO FATAL, rc=1"]
    B1 -- sim --> B2["ler_constant_pool<br/>(long/double: i++)"]
    B2 --> B3["access_flags, this, super, interfaces"]
    B3 --> B4["ler_fields (atributos pulados)"]
    B4 --> B5["ler_methods → ler_atributos_do_metodo<br/>→ ler_atributo_code (code + exception table)"]
    B5 --> B6["atributos da classe pulados"]
    B6 --> C{flag}
    C -- "-display" --> D["exibir_class_info → exibir_constant_pool<br/>→ exibir_fields → exibir_methods"]
    D --> D1["desmontar_bytecode (switch com 57 opcodes)"]
    C -- "-run" --> E["executar_jvm (interpreter.cpp:1972)"]
    E --> E1["heap[0] = null, loaded_classes[nome] = cópia"]
    E1 --> E2["procura main e clinit (só da classe principal)"]
    E2 --> E3["run_frame(clinit), depois run_frame(main)"]
    E3 --> F["loop: fetch_u1 → switch(opcode)"]
    F -- "invoke*" --> G["cria Frame (new ou na pilha C++)<br/>jvm_stack.push_back<br/>run_frame(novo) recursivo"]
    G --> F
    F -- "*return" --> H["empilha o retorno no frame jvm_stack[size-2]<br/>return de run_frame"]
    F -- "erro / opcode faltando" --> I["throw runtime_error<br/>capturado em executar_jvm, rc=0"]
```

### 2.2 Sequência de uma chamada `invokevirtual`

```mermaid
sequenceDiagram
    participant RF as run_frame (chamador)
    participant CP as ConstantPool
    participant MA as loaded_classes
    participant RF2 as run_frame (chamado)
    RF->>CP: resolver_indice_cp_completo(idx)
    alt string contém "print"/"println"
        RF->>RF: hack imprime conforme (I)V, (D)V etc. e faz pop do this
    else contém "java/lang/StringBuffer"
        RF->>RF: append/toString simulados no HeapObject
    else método de usuário
        RF->>RF: espia objectref em stack[size-args-1]
        RF->>MA: get_or_load_class(heap[ref].class_name)
        RF->>RF: find_method (só na classe exata, sem subir para a superclasse)
        RF->>RF2: new Frame (nunca liberado), locals[0]=this e args
        RF2-->>RF: ireturn empilha em jvm_stack[size-2]
    end
```

### 2.3 Dependências entre arquivos

```mermaid
graph LR
    jvm["jvm.cpp"]
    cfh["classfile.h"]
    cfc["classfile.cpp"]
    dsh["disassembler.h"]
    dsc["disassembler.cpp"]
    inh["interpreter.h"]
    inc["interpreter.cpp"]
    lei["leitor.cpp (standalone)"]
    jvm --> cfh
    jvm --> dsh
    jvm --> inh
    dsh --> cfh
    inh --> cfh
    cfc --> cfh
    dsc --> dsh
    inc --> inh
    inc --> dsh
    lei -. "cópia divergente de<br/>classfile + disassembler" .-> cfc
```

- `interpreter.cpp` depende do **disassembler** só para usar `resolver_indice_cp_completo()` no hack do
  `println` (acoplamento ruim: a lógica de execução depende de uma string feita para exibição).
- `interpreter.cpp` chama `ler_class_file()` (carga dinâmica) e `get_utf8`/`get_class_name` de `classfile.cpp`.
- `leitor.cpp` não inclui nenhum header do projeto: redefine tudo. Por isso não dá para linkar os dois juntos
  (haveria símbolos duplicados).

---

## 3. Arquivo por arquivo

### 3.1 `classfile.h` / `classfile.cpp`: modelo e parser

**Propósito:** definir as estruturas do `.class` e ler o arquivo para elas.

**Constantes:** tags do CP `CONSTANT_Utf8=1`, `Integer=3`, `Float=4`, `Long=5`, `Double=6`, `Class=7`, `String=8`,
`Fieldref=9`, `Methodref=10`, `InterfaceMethodref=11`, `NameAndType=12`. **Faltam** `MethodHandle=15`,
`MethodType=16` e `InvokeDynamic=18`, de modo que qualquer classe com lambda ou com concatenação de strings
compilada por javac ≥ 9 é rejeitada com "Tag do Constant Pool desconhecida: 18".

**Structs** (`classfile.h:35-100`):

| Struct | Campos principais | Observações |
|---|---|---|
| `ConstantInfo` | `tag`, `index1`, `index2`, `utf8_string`, `bytes4`, `high_bytes`, `low_bytes` | Uma struct "achatada" para todas as tags: cada tag usa só alguns campos. Tem construtor que zera tudo |
| `ConstantPool` | `std::vector<ConstantInfo>` | 1-based; o índice 0 fica vazio (tag 0) |
| `CodeAttribute` | `max_stack`, `max_locals`, `code_length`, `vector<uint8_t> code`, `exception_table_length`, `vector<ExceptionTableEntry>` | `ExceptionTableEntry{start_pc,end_pc,handler_pc,catch_type}` aninhada. Os atributos do Code (LineNumberTable etc.) são pulados |
| `MethodInfo` | `access_flags`, `name_index`, `descriptor_index`, `attributes_count`, `CodeAttribute code_attribute` | Guarda **só** o Code. Exceptions, Signature, Deprecated etc. são descartados |
| `FieldInfo` | `access_flags`, `name_index`, `descriptor_index`, `attributes_count` | `ConstantValue` é descartado |
| `ClassFile` | `magic`, `minor/major_version`, `constant_pool`, `access_flags`, `this_class_idx`, `super_class_idx`, `vector<uint16_t> interfaces`, `fields`, `methods`, `attributes_count` | Atributos da classe (SourceFile, InnerClasses...) são descartados |

**Funções:**

| Assinatura | O que faz |
|---|---|
| `uint32_t swap_uint32(uint32_t)` / `uint16_t swap_uint16(uint16_t)` (`:17`, `:21`) | Inverte bytes **incondicionalmente** (pressupõe host little-endian) |
| `uint32_t read_u4(std::ifstream&)` / `read_u2` / `read_u1` (`:29-46`) | `file.read` direto para um inteiro, depois swap. Se `!good()`, faz `throw runtime_error("Erro ao ler uN.")` |
| `std::string get_utf8(const ConstantPool&, uint16_t)` (`:52`) | Valida índice ≠ 0, `< size` e tag Utf8. Se inválido, retorna o placeholder `"[Indice Utf8 invalido]"` |
| `std::string get_class_name(const ConstantPool&, uint16_t)` (`:61`) | Valida a tag Class e resolve o nome via `get_utf8` |
| `std::string resolver_indice_cp(const ConstantPool&, uint16_t)` (`:69`) | Versão resumida (sem Long/Double/Float). **Não é usada** por ninguém |
| `void ler_constant_pool(ifstream&, uint16_t count, ConstantPool&)` (`:96`) | `pool.resize(count)` e loop `i=1..count-1` por tag. Long/Double fazem `i++` (2 slots). Tag desconhecida gera throw |
| `void pular_lista_atributos(ifstream&, uint16_t)` (`:138`) | Para cada atributo, lê nome e tamanho e faz `seekg(len)` |
| `void ler_atributo_code(ifstream&, MethodInfo&)` (`:148`) | Lê max_stack/max_locals/code_length, faz `code.resize(code_length)` + read, lê a exception table e pula os subatributos. **Não confere `attribute_length`** |
| `void ler_atributos_do_metodo(ifstream&, MethodInfo&, const ConstantPool&)` (`:177`) | Escolhe pelo nome do atributo: `"Code"` é lido, o resto é pulado com `seekg` |
| `void ler_methods(...)` / `void ler_fields(...)` (`:196`, `:211`) | Leem as tabelas. Nos fields, os atributos são pulados |
| `void ler_class_file(const std::string&, ClassFile&)` (`:231`) | Ponto de entrada: abre com `std::ios::binary`, confere o magic, lê as seções em ordem e repropaga as exceções |

**Comunica com:** `jvm.cpp` (leitura inicial) e `interpreter.cpp` (`get_or_load_class` chama `ler_class_file`;
resolução de nomes por todo o interpretador). `disassembler.cpp` usa `get_utf8`/`get_class_name`.

### 3.2 `disassembler.h` / `disassembler.cpp`: exibidor do `jvm -display`

**Propósito:** imprimir o `ClassFile` já carregado em memória.

| Assinatura | O que faz |
|---|---|
| `std::string resolver_indice_cp_completo(const ConstantPool&, uint16_t)` (`:16`) | Descrição estilo javap: Fieldref/Methodref/InterfaceMethodref viram `Classe."nome":desc`, Class vira `Class X`, String vira `String "..."`, e também NameAndType, Int, Float (`std::to_string`, 6 casas fixas), Long e Double. Não valida a tag do NameAndType apontado |
| `void exibir_constant_pool(const ConstantPool&)` (`:60`) | Uma linha por slot, `#i = Tipo  valor // resolução`. Para Long/Double faz `i++` e **não mostra** o slot fantasma |
| `void exibir_class_info(const ClassFile&)` (`:88`) | Magic, versão, flags em hex, this/super (super=0 vira `(java/lang/Object)`), interfaces |
| `void exibir_fields(const ClassFile&)` (`:108`) | Nome, descritor, flags em hex e attributes_count (sem conteúdo) |
| `void exibir_methods(const ClassFile&)` (`:120`) | Nome, descritor, flags; se `code_length>0`, mostra max_stack/max_locals/code_length e desmonta. **Não mostra** a exception table nem os atributos |
| `void desmontar_bytecode(const vector<uint8_t>&, const ConstantPool&)` (`:147`) | `switch` com 57 opcodes. Lambdas `get_u1/get_u2/get_s2/get_s4` fazem `code[pc++]` **sem checar limites** |

**Comunica com:** `jvm.cpp` (modo `-display`) e `interpreter.cpp` (usa `resolver_indice_cp_completo`).

### 3.3 `interpreter.h` / `interpreter.cpp`: runtime

**Tipos** (`interpreter.h:25-55`):

| Tipo | Definição |
|---|---|
| `jword` | `uint32_t`: slot de 32 bits (pilha, locals, campos, elementos de array) |
| `jref` | `jword`: **índice** no vetor `heap` (0 = null) |
| `HeapObject` | `int type`, `size_t size` (nº de elementos ou campos), `vector<jword> data`, `uint16_t class_index`, `std::string class_name`, `map<string,jword> fields` |
| `Frame` | `vector<jword> local_variables`, `vector<jword> operand_stack`, `uint32_t pc`, `const vector<uint8_t>* code`, `const ConstantPool* class_constant_pool`, `const ClassFile* current_class`. Construtor: `Frame(const MethodInfo&, const ConstantPool&, const ClassFile&)` |

**Globais** (`interpreter.cpp:38-42`): `vector<Frame*> jvm_stack`, `vector<HeapObject> heap`,
`map<string,ClassFile> loaded_classes` (área de métodos), `map<string,jword> static_storage` e
`static_storage_high` (campos estáticos, chave `"Classe.campo"`). Macros `T_BOOLEAN..T_LONG` (4..11) aparecem
duplicadas no `.h` e no `.cpp`.

**Funções:**

| Assinatura | O que faz |
|---|---|
| `ClassFile* get_or_load_class(const std::string&)` (`:45`) | Busca em `loaded_classes`; se não achar, lê `nome + ".class"` do diretório corrente. Em caso de falha, imprime `[ERRO]` e retorna `nullptr` (que os chamadores nem sempre verificam) |
| `Frame::Frame(...)` (`:67`) | `local_variables.resize(max_locals,0)` e `operand_stack.reserve(max_stack)` |
| `jref allocate_heap_object(int type, size_t size, uint16_t class_index, std::string class_name="")` (`:81`) | Cria `heap[0]` (null) se necessário. Para `T_LONG`/`T_DOUBLE`, aloca `size*2` words. Faz `push_back` e retorna o índice |
| `int count_args_slots(const std::string& desc)` (`:108`) | Conta os slots dos argumentos pelo descritor (J/D valem 2; L...; e [ valem 1) |
| `jword pop_jword(Frame&)` / `void push_jword(Frame&, jword)` (`:138`, `:147`) | O pop lança exceção se a pilha estiver vazia; o push não tem limite (ignora max_stack) |
| `push_jlong/pop_jlong/push_jdouble/pop_jdouble` (`:151-191`) | 64 bits = 2 words: **low empilhado primeiro, high no topo**. A conversão double↔bits usa `memcpy` |
| `const MethodInfo* find_method(const ClassFile&, name, desc)` (`:158`) | Busca linear **só na classe dada** |
| `fetch_u1/fetch_u2/fetch_s2(Frame&)` (`:195-213`) | Leem o bytecode avançando `pc`. O `fetch_u1` checa limites e lança exceção |
| `void run_frame(Frame&)` (`:219-1969`) | Loop `while(true)` com `switch(opcode)` de 140 opcodes. Invocações chamam `run_frame` recursivamente. Retorna em `*return` |
| `void executar_jvm(ClassFile&)` (`:1972`) | Inicializa o heap, registra a classe, acha `main`, roda `<clinit>` (só desta classe), roda `main` e **engole** as exceções |

**Comunica com:** `classfile` (carga e resolução), `disassembler` (string do Methodref) e `jvm.cpp` (`executar_jvm`).

### 3.4 `jvm.cpp`: ponto de entrada

`int main(int argc, char* argv[])` (`:29`): exige `argc == 3`, imprime o cabeçalho, chama `ler_class_file` e
depois despacha: `-display` executa as 4 funções `exibir_*`; `-run` executa `executar_jvm`. Um `try/catch` global
imprime `ERRO FATAL` e retorna 1. Há um protótipo redundante de `executar_jvm` (`:19`) com o comentário
"LINHA CRÍTICA", resquício de um erro de link.

### 3.5 `leitor.cpp`: leitor-exibidor standalone

Arquivo autocontido. Redefine `swap_uint*`, `read_u4/u2/u1`, `read_s4` (`:15-53`), as tags, `ConstantInfo`,
`ConstantPool` e `get_utf8` (**sem checar a tag**, `:135`), além de `get_class_name` e `resolver_indice_cp`
(versão completa, com o prefixo `Field`/`Method`/`InterfaceMethod`, `:152`) e `exibir_constant_pool` (`:210`). Depois
vêm `ler_class_info` (`:245`), `pular_lista_atributos(file,count,pool,indent)` (que imprime o nome e o tamanho de
cada atributo pulado, `:267`), `ler_fields` (`:284`), `desmontar_bytecode(ifstream&, code_length, pool)` (`:317`,
que desmonta **lendo direto do arquivo** e conta `bytes_lidos`), `ler_atributo_code` (`:584`, que pula a
exception table com `seekg(len*8)` sem conferir), `ler_atributos_do_metodo` (`:609`), `ler_methods` (`:629`) e `main`
(`:656`). A ordem de saída é: cabeçalho → CP → info da classe → fields → methods → atributos da classe.

### 3.6 Por que existem `leitor.cpp` **e** `disassembler.cpp`? (Sim, é duplicação)

- O `disassembler.cpp` existe desde o primeiro commit (weldoj, 06/12) como o modo `-display` do executável
  integrado, e trabalha sobre o `ClassFile` em memória.
- O `leitor.cpp` foi adicionado depois (ogmoises, 08/12, junto com os `.class` de teste e o binário `leitor`). Pelo
  jeito é a entrega 1 (leitor-exibidor) feita em paralelo, em estilo **streaming**, que lê e imprime numa única
  passada. Não está no Makefile.
- As duas cópias **divergiram**:

| Aspecto | `leitor.cpp` | `disassembler.cpp` (`-display`) |
|---|---|---|
| Opcodes desmontados | 152 de 202 | 57 de 202 |
| Mnemônicos errados | **15** (ver 5.5) | 0 |
| Opcodes desconhecidos nos 19 exemplos | 1 (`laload`, no vetor2) | centenas (Belote: 176) |
| tableswitch/lookupswitch | pula a tabela corretamente, mas só imprime o mnemônico | não suporta (dessincroniza) |
| Desvios `iflt..if_acmpne` | impressos como "branch" | só `if_icmpXX` e `goto` |
| Atributos | nomes e tamanhos de todos ("Pulando...") | não mostra |
| Exception table | só o comprimento | não mostra |
| Robustez | lê via `read_uN` (lança exceção no EOF) | `code[pc++]` sem checar (lê fora do vetor) |

**Lição:** um único parser e um único módulo de exibição, com uma tabela de opcodes compartilhada.

### 3.7 `Makefile` e `test_compiler.c`

Já descritos em 1.2 e 1.4. Os binários e os `.o` estão versionados, e o `jvm.exe` ficou **desatualizado** em relação
ao fonte. Quem testar o `.exe` está testando outro programa.

### 3.8 `out.txt`

Log de uma versão anterior do interpretador, com trace por instrução (`OP: bb PC: 0`), `DEBUG: anewarray...`,
`DEBUG: getfield nome on ref 23 val=0` e `null` impresso 56 vezes no lugar dos nomes. Termina com
`DEBUG: aastore fail (ref=0, index=0) size=124300680581120` e
`Excecao na JVM: ArrayIndexOutOfBoundsException ou NullPointerException em array store`. O `size` absurdo vem do
`null_obj.size` **não inicializado** (achado do cppcheck, 8.11). Mostra que eles depuravam com prints de trace e
que o Belote era o "teste-chefe". O hack de `astore 5` (6.12) nasceu daí.

---

## 4. Estruturas de dados centrais

### 4.1 ClassFile em memória

O parser lê tudo e guarda só o necessário para executar. Para o nosso exibidor estilo jclasslib, **isso não
basta**: precisamos guardar todos os atributos (pelo menos o nome, o tamanho e os bytes crus, e versões tipadas
dos atributos conhecidos).

### 4.2 Constant pool

- `std::vector<ConstantInfo>` de tamanho `constant_pool_count`. **1-based:** o slot 0 fica com tag 0 e o loop vai
  de 1 a `count-1`.
- Long/Double: `high_bytes`/`low_bytes` ficam no slot `i` e o loop faz `i++`, deixando `i+1` com tag 0 (slot
  "fantasma"). Na exibição, o mesmo `i++` esconde o slot; o jclasslib mostra algo como "(large numeric continued)".
- Os valores são montados na hora do uso: `((int64_t)high << 32) | low`, e para double há `memcpy` dos bits.
- Utf8: os bytes crus vão para um `std::string`, **sem decodificar o UTF-8 modificado** (ver 8.6).
- Validação: `get_utf8` e `get_class_name` conferem índice e tag. Já `resolver_indice_cp_completo` e o interpretador
  pegam `pool[c.index2]` como NameAndType sem checar a tag. O interpretador usa `operator[]` (sem verificação) em
  getstatic/putstatic/getfield/putfield/invokevirtual e `.at()` em ldc/invokestatic.

### 4.3 field_info / method_info / attribute_info

Não há struct `attribute_info` genérica: os atributos são lidos (nome + tamanho) e pulados com `seekg`, exceto o
`Code` dos métodos. `attributes_count` é guardado, mas o conteúdo se perde.

### 4.4 Atributo Code e exception table

`CodeAttribute` guarda o bytecode (`vector<uint8_t>`) e a exception table completa. **O interpretador atual nunca
consulta a exception table.** O `code_length` é usado para `resize` antes da leitura, então um valor gigante num
arquivo corrompido provoca uma alocação enorme antes de a leitura falhar.

### 4.5 Runtime do interpretador

| Conceito | Representação | Comentário |
|---|---|---|
| Pilha da JVM | `vector<Frame*> jvm_stack` global | Mistura ponteiros para frames na pilha C++ (invokestatic, invokeinterface, main, clinit) e frames com `new` (invokespecial, invokevirtual), estes **nunca liberados** |
| Execução de frames | **recursão C++**: cada invoke chama `run_frame(novo)` | A profundidade Java fica presa à pilha nativa (8.9) |
| Pilha de operandos | `vector<jword>` por frame | Sem limite (max_stack só serve de `reserve`). `dup` usa `back()` sem checar se está vazia |
| Variáveis locais | `vector<jword>(max_locals)` | Acesso por `.at()` (seguro). Long/double: low em `n`, high em `n+1` |
| Categoria 2 na pilha | 2 words: low embaixo, high no topo | Convenção consistente entre load/store/return/campos |
| Heap | `vector<HeapObject>`, referência = índice, `heap[0]` = null | Sem GC. O código usa índices em vez de ponteiros, o que evita a invalidação no `push_back` (boa decisão) |
| Objetos | `HeapObject{type=100, class_name}` + `map<string,jword> fields` por **nome simples** | Campos de 64 bits usam a chave `nome + "_high"`. Um campo da subclasse com o mesmo nome de um da superclasse **colide** |
| Arrays primitivos | `type = atype` (4..11), `size` = nº de elementos, 1 word por elemento (2 para long/double) | `bastore`/`castore` não truncam; o load faz a extensão de sinal/zero (ok) |
| Arrays de referência | `type = 12` | `anewarray` e **todas** as dimensões de `multianewarray` |
| Strings | `ldc` cria `HeapObject{type=3}` com **1 word por byte** do Utf8; `StringBuffer.toString` cria `type=0` | `class_name` vazio: qualquer método chamado numa String dá segfault (8.1) |
| StringBuffer | `type=200`, `data` = caracteres acumulados | Detectado por `class_name.find("StringBuffer")` no `new` |
| Área de métodos | `map<string, ClassFile> loaded_classes` | Carga preguiçosa (no invoke). `new` **não carrega** a classe |
| Campos estáticos | `map<"Classe.campo", jword>` + `_high` | Sem herança de estáticos e sem `ConstantValue`. `<clinit>` só da classe principal |
| `System.out` | `getstatic java/lang/System.out` empilha a constante `1` | O valor 1 é também o índice de um objeto real do heap (colisão inofensiva só porque o hack não usa a ref) |

Códigos de `HeapObject::type` (todos números mágicos): −1 null, 0 String vinda de `toString`, 3 String de `ldc`,
4..11 arrays primitivos (`T_*`), 12 array de referências, 100 objeto, 200 StringBuffer.

---

## 5. Decodificação e exibição de opcodes

### 5.1 Estratégia

Não existe tabela de mnemônicos. Tanto o `leitor.cpp` quanto o `disassembler.cpp` têm um `switch(opcode)` com um
`std::cout << "mnemonico"` por `case`, e os operandos são lidos dentro de cada `case`. Alguns casos agrupam
opcodes e escolhem o nome com `if/else` (por exemplo, todos os que têm índice u2 no CP no `leitor.cpp:465-504`).
Os operandos têm o mesmo formato em vários lugares, mas a lógica está espalhada. **Um opcode desconhecido não
consome seus operandos**, e daí em diante toda a desmontagem fica dessincronizada (exemplo real em 1.6).

### 5.2 Resolução do CP na exibição

- Operandos que apontam para o CP (`ldc`, `ldc_w`, `ldc2_w`, get/put field/static, invoke*, `new`, `anewarray`,
  `checkcast`, `instanceof`, `multianewarray`) aparecem como `mnemonico #idx \t// <resolução>`, com a resolução no
  formato javap `Classe."nome":descritor`, `String "..."`, `Double 98.240000d`.
- Bug do `disassembler.cpp:247-251`: `astore N` imprime `resolver_indice_cp_completo(pool, N)`, tratando o índice
  da variável local como índice do CP.
- Os números do CP aparecem com `std::to_string` (6 casas fixas: `Float 3.000000f`) ou com o `operator<<` padrão
  (6 dígitos significativos: `3f`, `98.24d`), dependendo do caminho do código. O jclasslib mostra `3.0`.

### 5.3 Desvios

Os dois imprimem o **alvo absoluto** (`offset_da_instrução + s2`), como o javap. Bom padrão. `goto_w` usa s4.
No `disassembler.cpp:168-174`, `get_s4` monta `get_u1()<<24 | get_u1()<<16 | ...`, mas a **ordem de avaliação dos
operandos de `|` não é especificada** em C++, então os bytes podem sair embaralhados dependendo do compilador.

### 5.4 tableswitch / lookupswitch / wide

- `leitor.cpp:545-574`: calcula o padding `(4 - pos%4)%4` relativo ao início do code (correto), lê default/low/high
  ou npairs e **pula** os offsets com `seekg`. Imprime só `tableswitch` ou `lookupswitch`, sem os pares
  chave→alvo que o jclasslib mostra.
- `disassembler.cpp`: não suporta (o resultado é "Opcode desconhecido" e a dessincronização).
- `wide` (0xc4): **nenhum** dos três módulos suporta.
- Interpretador (`interpreter.cpp:1311-1400`): implementação correta. O alinhamento é feito por `while (pc % 4)`, os
  offsets são relativos ao endereço do opcode e há verificação de `low > high` e `npairs < 0`.

### 5.5 Mnemônicos errados no `leitor.cpp` (verificados contra a especificação e o javap)

| Opcode | Impresso | Correto |
|---|---|---|
| 0x24, 0x25 | fload_0, fload_1 | fload_2, fload_3 |
| 0x26..0x29 | dload_2, dload_3, dload_0, dload_1 | dload_0..dload_3 |
| 0x30, 0x31 | laload, faload | faload, daload |
| 0x50, 0x51 | fastore, lastore | lastore, fastore |
| 0x65 | lshl | lsub |
| 0x97, 0x98 | dcmpg, dcmpl | dcmpl, dcmpg |
| 0xae, 0xaf | dreturn, freturn | freturn, dreturn |

No interpretador, o `case 0x5d` está comentado como `dup_x2` e implementa a semântica de `dup_x2`, mas o opcode
0x5d é **`dup2_x1`** (o `dup_x2` é 0x5b). Comparando instrução por instrução com o `javap -c` nos 19 exemplos, o
`leitor` erra entre 0 e 18 instruções por arquivo, e o `-display` erra de 1 a 264.

**Lição:** gerar e testar a tabela de opcodes automaticamente (diff com o `javap -c`). Erros de digitação nessa
tabela são certos se ela for escrita à mão.

---

## 6. Interpretador

### 6.1 Dispatch

`run_frame` (`:219`): `offset = pc`, `opcode = fetch_u1`, e um `switch` com 140 `case`s. Os desvios usam
`pc += s2 - 3` ou `pc = offset + s2`. No `default`, imprime `ERRO: Opcode nao implementado: 0x..` no stderr e
lança `runtime_error`. Há código de trace comentado em praticamente todo `case`.

### 6.2 Invocação de métodos

| Instrução | Como resolve | Frame | Limitações |
|---|---|---|---|
| `invokestatic` (`:1604`) | Nome+desc via CP. Busca **só em `frame.current_class`** | Na pilha C++ | Chamar um estático de **outra classe** gera "apenas chamadas na mesma classe sao suportadas". Não roda o `<clinit>` do alvo |
| `invokespecial` (`:1487`) | `StringBuffer.<init>` e `Object.<init>` só fazem pop do `this`. Para as demais, `get_or_load_class(classe do CP)` + `find_method` | `new Frame` (vaza) | Para `java/*` desconhecida, faz pop dos args. Não sobe na hierarquia (um `super.m()` herdado de mais acima falha) |
| `invokevirtual` (`:1672`) | 1º hack de print, 2º StringBuffer, 3º `heap[objref].class_name` → `get_or_load_class` → `find_method` | `new Frame` (vaza) | Busca só na **classe exata do objeto**: método herdado e não sobrescrito dá "Method not found". `nullptr` da carga não é testado (segfault) |
| `invokeinterface` (`:1832`) | Igual ao virtual, usando o operando `count` para fazer pop | Na pilha C++ | Mesmas limitações (sem métodos herdados, sem default methods) |
| `invokedynamic` | — | — | Não suportado (e o parser já rejeita a tag 18) |

Argumentos: pop de `count_args_slots(desc)` words, invertidos e copiados para `locals[0..]` (estático) ou
`locals[1..]` com `locals[0] = this`. Retorno (`:1926`): `*return` faz pop de 1 ou 2 words e dá push direto na
pilha do frame `jvm_stack[size-2]`. Depois o chamador faz `jvm_stack.pop_back()`. Se o método não tiver Code
(nativo/abstrato), `max_locals=0` e `local_variables[0] = ...` **escreve fora do vetor**.

### 6.3 Herança e polimorfismo

- Funciona: sobrescrita quando o método está **na classe concreta** do objeto (despacho pelo `class_name` do
  objeto). O `interface_test` (duas implementações de uma interface) funciona.
- Não funciona: herdar métodos sem sobrescrevê-los, herdar campos estáticos, superclasse com `<clinit>`,
  `checkcast`/`instanceof` e `super.metodo()` de um ancestral indireto.

### 6.4 Simulação de `System.out.println/print` (`:1680-1737`)

- Gatilho: `resolver_indice_cp_completo(idx).find("println") || .find("print")`. Ou seja, **qualquer**
  invokevirtual cujo nome resolvido contenha "print" (inclusive um método `printX()` do usuário ou uma classe
  chamada `Printer`) é sequestrado. A classe `java/io/PrintStream` não é conferida.
- Sobrecarga escolhida por substring do descritor: `(I)V` usa `cout << int32`; `(F)V` usa
  `std::fixed << setprecision(6)`; `(J)V` usa int64; `(D)V` usa `std::fixed << setprecision(15)`; `(C)V` faz
  `cout << uint16_t`, o que **imprime o número** (65 em vez de A); `(Ljava/lang/String;)V` imprime os words como
  `char`, ou `null`. Qualquer outra sobrecarga (`()V`, `(Z)V`, `(Ljava/lang/Object;)V`, `([C)V`) faz um único pop e
  imprime só a quebra de linha. No caso de `(Z)V`, o boolean não aparece e a referência de `System.out` **fica
  sobrando na pilha**.
- `std::fixed`/`setprecision` são **persistentes** no `cout` (afetam as impressões seguintes).

### 6.5 StringBuffer

`new` de uma classe com "StringBuffer" no nome cria um `type=200`. `append` é tratado como `append(String)` em
qualquer sobrecarga: anexa os words do argumento, ou "null". `toString` copia para um novo objeto `type=0`.
`StringBuilder` (usado pelo javac 5 a 8 na concatenação com `+`) **não é simulado** e termina em segfault.

### 6.6 Exceções

- **Não há suporte a exceções Java.** Não existe `athrow` (0xbf). Divisão por zero, NPE, AIOOBE e
  NegativeArraySize viram `std::runtime_error` em C++, que atravessa todos os `run_frame` e é capturado em
  `executar_jvm`. Resultado: o programa termina, com stack unwinding que vaza frames e deixa o `jvm_stack`
  inconsistente.
- A exception table é lida pelo parser mas ignorada. Nos commits `6224530`/`8a4eaa0` existia um
  `handle_exception(frame,msg,classe)` que procurava `start_pc <= pc-1 < end_pc`, **ignorava o `catch_type`**
  (qualquer handler servia), limpava a pilha, empilhava um objeto dummy e não fazia unwind para o chamador. Isso foi
  removido na reescrita de 15/12.

### 6.7 long / double

- Implementado: `lconst_*`, `ldc2_w`, `lload_n`, `lstore`/`lstore_n`, `ladd`, `lsub`, `dconst_1`, `dload_n`,
  `dstore`/`dstore_n`, `dadd`/`dsub`/`dmul`/`ddiv`/`drem` (`fmod`)/`dneg`, `dcmpl`/`dcmpg` (NaN tratado
  corretamente), `i2d`, `d2i`, `d2l`, `d2f`, `laload`/`daload`/`lastore`/`dastore`, além de campos e retornos de
  64 bits.
- Faltando: `dconst_0`, `lload`, `dload` (forma com índice), `lmul`, `ldiv`, `lrem`, `lneg`, shifts e operações
  lógicas de long, `lcmp`, `i2l`, `l2i`, `l2f`, `l2d`, `f2*`. Na prática, `long` mal funciona (não dá nem para
  comparar).
- `d2i`/`d2l` usam cast C++ direto, o que é **UB** para NaN ou valor fora da faixa (o Java satura e manda NaN para 0).

### 6.8 Arrays

- `newarray` (todos os `atype`), `anewarray`, `arraylength`, os loads e stores de todos os tipos, com checagem de
  null e de índice que lança exceção C++ ("ArrayIndexOutOfBoundsException ou NullPointerException").
- **Não há checagem de tipo:** um `daload` num array de bytes calcula `data[index*2+1]` além do fim (o que aconteceu
  no vetor2).
- `multianewarray`: um lambda recursivo (`std::function`) cria as dimensões, com contagens desempilhadas na ordem
  certa. Porém, todas as dimensões viram `type=12` com 1 word por elemento. Em `new long[2][3]`, o `lastore` da
  última dimensão escreve **fora do vetor** (sonda P9: abort).

### 6.9 Strings

Constantes: `ldc` aloca uma **nova** String a cada execução (sem intern). Cada byte do UTF-8 modificado vira um
`jword`: `length()`/`charAt()` dariam valores errados para não-ASCII, e nem estão implementados (chamar qualquer
método em String dá segfault, sonda P12). A impressão funciona por repassar os bytes para o terminal.

### 6.10 Campos estáticos e `<clinit>`

`getstatic`/`putstatic` usam o mapa global pela chave `"ClasseDoFieldref.nome"`. `<clinit>` **só da classe
principal** (e imprime `--- Executing <clinit> ---` no stdout). Em outras classes os estáticos começam em 0 (sonda
P11: imprime 0 onde o Java imprime 42). `ConstantValue` é ignorado. Todo `putstatic` imprime `DEBUG: putstatic ...`.

### 6.11 Aritmética int

`iadd/isub/imul` operam em `int32_t`. **O overflow com sinal é UB em C++**: funciona por acaso com o GCC sem
otimização. `idiv` testa divisão por zero, mas não `INT_MIN / -1`, que gera **SIGFPE** no x86 (sonda P13,
rc=136; o UBSan confirma). Faltam `irem`, `ineg`, `ishl/ishr/iushr`, `iand/ior/ixor`, `i2b/i2c/i2s`, `if_acmpeq/ne`.

### 6.12 Hacks específicos de teste (o pior padrão do projeto)

`interpreter.cpp:452-466` (`astore` com índice): **se o índice for 5, copia a referência também para o local 2**
("Hack for Belote.class corrupted/weird bytecode?"). Efeitos medidos:
- vetor2 **aborta** (`astore 5` de um byte[] sobrescreve o double[] do local 2 e o `daload` sai do vetor);
- vetor_8 imprime `-nan 0.000000 0.000000` no lugar de `2.0 3.0 -5.0` (float[] trocado por byte[]);
- removendo o hack numa cópia de teste, o Belote continua com a **mesma saída**, ou seja, o hack nem era mais
  necessário. vetor2 e vetor_8 passam a dar os valores certos.

Outros "atalhos": detectar StringBuffer por substring do nome, `print` por substring e `System.out` = 1.

---

## 7. Implementado vs. faltando

### 7.1 Opcodes ausentes (extraído dos `case` de cada módulo; universo 0x00..0xc9 = 202)

- **Interpretador: 140/202.** Faltam: `dconst_0 ldc_w lload fload dload fstore fstore_0..3 dup_x1 dup_x2 dup2_x2
  fsub lmul fmul ldiv fdiv irem lrem frem ineg lneg fneg ishl lshl ishr lshr iushr lushr iand land ior lor ixor lxor
  i2l l2i l2f l2d f2i f2l f2d i2b i2c i2s lcmp fcmpl fcmpg if_acmpeq if_acmpne jsr ret invokedynamic athrow
  checkcast instanceof monitorenter monitorexit wide goto_w jsr_w`. O `dup2_x1` (0x5d) existe, mas com a
  semântica errada.
- **`disassembler.cpp`: 57/202.** Faltam quase todas as aritméticas, conversões, `if<cond>`, returns tipados,
  get/putfield, putstatic, `new`, arrays, switches etc.
- **`leitor.cpp`: 152/202** (mais 15 com nome errado). Faltam: `fload_0 fload_1 laload fstore_0..3 dup2_x1
  dup2_x2 swap fadd fsub lmul fmul ldiv fdiv lrem frem ineg lneg fneg` shifts e operações lógicas, `l2f l2d f2i f2l
  f2d i2b i2c i2s fcmpl fcmpg jsr ret invokedynamic monitorenter monitorexit wide jsr_w`.

### 7.2 Exemplos de `exemplos_leitor_bytecode` (`-run` comparado com o `java` do JDK 21)

| Classe | Resultado do `-run` |
|---|---|
| fatorial, lookupswitch, tableswitch, multi | **Idêntico** ao Java |
| FibonacciRec | Idêntico (o rodapé fixo cola na última linha, que não tem `\n`) |
| Belote (+ Carta, Jogador) | Idêntico **após remover** 2 linhas `DEBUG: putstatic` e 2 `[INFO]` do stdout (599 linhas) |
| method_test | Só o double difere: `65.700000000000003` em vez de `65.7` (StringBuffer e long ok) |
| interface_test | `3.141500000000000` em vez de `3.1415` |
| double_aritmetica | Valores certos, formato errado: `233.110000000000014` em vez de `233.11`, `0.728405130866761` em vez de `0.7284051308667605` |
| double_logico | `2.000000000000000` em vez de `2.0` |
| double_cast | `100.599998` em vez de `100.6` (float) |
| fibonacci | `0.000000` em vez de `0.0` (float) |
| vetor_8 | float[] corrompido pelo hack (`-nan`); char[] sai `97 48 41` em vez de `a 0 )` |
| vetor2 | **Aborta** (leitura fora do vetor, causada pelo hack) |
| Carta, Jogador, soma_certo, soma_errado, Somar | Sem `main`: "Metodo main nao encontrado" (rc 0). Esperado, são auxiliares ou interface |
| cafebabe | PE do Windows: rejeitado pelo magic, rc 1 (correto) |

No `-display`, todos os arquivos válidos são lidos, mas há "Opcode desconhecido" em quase todos os métodos. O
`leitor` lê e exibe todos; os erros vêm dos 15 mnemônicos trocados e do `laload` ausente.

### 7.3 Sondas extras (programas mínimos compilados com `javac --release 8`)

| Sonda | Java | Amigo |
|---|---|---|
| P1 `x % 3` | `1` | opcode 0x70 (`irem`) não implementado |
| P2 `long * int` | `15` | 0x85 (`i2l`) não implementado |
| P3 `println('A')`, `println(true)` | `A`, `true` | `65` e uma linha vazia |
| P4 método herdado `x.base()` | `2`, `10` | `2`, depois "Method not found: base" |
| P5 `try { 1/0 } catch (ArithmeticException)` | `pegou` | Exceção não tratada, programa termina |
| P6 `"ab" + 3` (StringBuilder) | `ab3` | **segfault** (rc 139). Com o javac 21 padrão: "Tag do Constant Pool desconhecida: 18" |
| P7 `v << 2` | `24` | 0x78 (`ishl`) não implementado |
| P8 `float g = f*2` | `3.0` | 0x44 (`fstore_1`) não implementado |
| P9 `new long[2][3]` | `7` | **abort** (escrita fora do vetor) |
| P10 recursão 50 000 | StackOverflowError | **segfault**. Medido: 5 000 níveis ok, 6 000 já dá segfault (Linux, 8 MB, build sem `-O`) |
| P11 estático com `static {}` em outra classe | `42` | `0` |
| P12 `"abc".length()` | `3` | **segfault** |
| P13 `Integer.MIN_VALUE / -1` | `-2147483648` | **SIGFPE** (rc 136) |
| P14 `y > x` (long) | `false` | 0x94 (`lcmp`) não implementado |

---

## 8. Pontos fracos e riscos a evitar

### 8.1 Segurança de memória e bounds checks

Testes feitos com cópias truncadas e corrompidas (o binário de teste tinha `_GLIBCXX_ASSERTIONS` ativo; ASan e
UBSan foram usados num build separado):

- **Truncado em qualquer ponto do header, CP, fields ou methods:** os dois programas detectam (`read_uN` lança
  exceção) e saem com rc 1. Bom.
- **Não é `.class`** (`cafebabe.class` = PE): rejeitado no magic. Bom.
- **Tag de CP inválida** (por exemplo 15): rejeitada. Bom para segurança, ruim para Java 8 com lambdas.
- **`code_length` maior que o arquivo:** o parser faz `resize` (aloca) e só então falha na leitura. Com um valor
  de até 4 GB, isso é um DoS por alocação. Em `ler_atributo_code`, `attribute_length` nunca é conferido com o que
  foi consumido.
- **Operando truncado no fim do bytecode** (por exemplo `sipush` ou `goto_w` como último byte): o `-display`
  **lê fora do vetor** (`code[pc++]` sem checagem; abort com assertions, UB silencioso no build normal ou no
  Windows). O `leitor` lê bytes da exception table como se fossem operandos e dessincroniza sem travar.
- **Índice de CP fora da faixa no bytecode:** o exibidor mostra `[Erro ao resolver indice]` (ok). O interpretador
  usa `.at()` em alguns pontos (exceção) e `operator[]` em outros (UB).
- **Null deref:** `invokevirtual` não testa o `nullptr` de `get_or_load_class` (`:1804-1806`) e dá segfault com
  StringBuilder, métodos de String e classe fora do diretório corrente.
- **Confusão de tipos no heap:** sem tag de tipo nos loads e stores (`daload` em byte[] sai do vetor). `getfield`
  só checa `ref != 0`, não `ref < heap.size()`.
- **Escrita fora do vetor em `locals[0]`** quando o método não tem Code (`max_locals = 0`).
- `StringBuffer.append` com o próprio buffer como argumento itera um vetor enquanto faz `push_back` nele
  (invalidação de iterador).

### 8.2 Vazamentos

ASan no Belote: **38 364 bytes em 1 083 alocações**, todos de `new Frame` em `interpreter.cpp:1571`
(invokespecial) e `:1817` (invokevirtual), que nunca recebem `delete`. Numa exceção, o unwind também não limpa o
`jvm_stack`. O heap Java cresce sem GC (aceitável no escopo da disciplina, mas vale saber).

### 8.3 Endianness

`read_u4`/`read_u2` fazem `file.read` direto para o inteiro e depois um swap incondicional, o que só funciona em
host little-endian (x86 e ARM-LE, então funciona no Windows). O interpretador e o disassembler montam os valores byte
a byte (`(b1<<8)|b2`), que é a forma portátil. **Nós devemos montar sempre byte a byte.**

### 8.4 Portabilidade para Windows

- Pontos positivos: só usa a biblioteca padrão (sem `unistd.h`, `dirent`, `mmap`), abre em `std::ios::binary`,
  separador `/` nos nomes de classe (funciona no Windows). Chegaram a gerar um `jvm.exe` com MinGW-w64.
- Riscos:
  1. Recursão nativa por chamada Java: o `run_frame` ocupa cerca de 1,6 KB de pilha C++ em `-O0` (464 B em `-O2`;
     medido com `-fstack-usage`). No Linux (8 MB), o limite medido ficou entre 5 000 e 6 000 níveis Java.
     No Windows, a pilha padrão é de 1 MB, o que dá uma estimativa de ~650 níveis. Uma recursão Java comum
     derruba o processo sem mensagem.
  2. Mensagens com acento ("concluída") e strings UTF-8 do programa saem com mojibake no console do Windows
     (cp850/cp1252) se o código não chamar `SetConsoleOutputCP(CP_UTF8)` (guardado por `#ifdef _WIN32`) ou se não
     limitar as mensagens a ASCII. O commit final removeu os emojis, provavelmente por isso.
  3. Formatação de NaN e infinito depende da CRT: glibc imprime `-nan`, a MSVCRT antiga imprime `-nan(ind)` ou
     `1.#QNAN`, e o Java imprime `NaN`. É preciso tratar esses casos à mão.
  4. O `clean` do Makefile usa `rm -f` (precisa de MSYS no Windows). Classpath = diretório corrente.
  5. Caminhos com caracteres não-ASCII em `std::ifstream(std::string)` usam a code page ANSI no Windows.

### 8.5 Conformidade com `-std=c++11` e warnings

Compila limpo em C++11 (ver 1.4). Usa só recursos do C++11 (lambdas, `auto`, `std::function`, `using`, range-for).
Alertas de qualidade: `-Wconversion` em `disassembler.cpp`, `-Wsign-conversion` (23 em `interpreter.cpp`), a
ordem de avaliação não especificada em `get_s4` e o UB por overflow com sinal, nada disso apontado pelos warnings
padrão. **Recomendação:** compilar com `-Wall -Wextra -pedantic -Wshadow -Wconversion` e, nos builds de
desenvolvimento, com `-D_GLIBCXX_ASSERTIONS -fsanitize=address,undefined`. Esses builds acharam em minutos o que o
cppcheck não achou.

### 8.6 UTF-8 modificado

Não há decodificação: os bytes do CP vão crus para `std::string` e daí para a saída. Consequências:
- `\u0000` (codificado como `C0 80`) e caracteres fora do BMP (pares surrogate de 6 bytes) produzem UTF-8
  **inválido** na saída;
- String Java como "1 word por byte" quebra `length()`/`charAt()` para não-ASCII;
- o Belote.class contém `PontuaÃ§Ã£o` (o próprio `.class` já foi compilado com encoding errado). O javap mostra
  o mesmo, então o exibidor deve mostrar fielmente o que está no arquivo.
- **Para nós:** decodificar o UTF-8 modificado para UTF-16 (`std::u16string` ou `vector<uint16_t>`) no runtime de
  String, e reencodar para UTF-8 padrão na exibição e no `println`.

### 8.7 Impressão de float/double

O amigo usa `std::fixed` com 6 ou 15 casas, o que dá saída diferente do Java em quase todos os testes com ponto
flutuante. O Java usa `Float.toString`/`Double.toString`: o menor número de dígitos que reconstrói o valor
exatamente; notação decimal com pelo menos um dígito depois do ponto para `1e-3 <= |x| < 1e7`; fora dessa faixa,
notação científica `1.0E10`; e os casos especiais `NaN`, `Infinity`, `-Infinity`, `-0.0`. Em C++11 (sem
`std::to_chars`), dá para testar `%.{1..9}g` (float) ou `%.{1..17}g` (double) até o `strtof`/`strtod` reconstruir
exatamente o mesmo valor e depois reformatar no padrão Java. Validar contra o `java` real (sondas P8:
`0.30000000000000004`, `1.0E10`, `0.33333334`).

### 8.8 Outros riscos de corretude

- Despacho por **substring** (print e StringBuffer). Sempre comparar `classe + nome + descritor` exatos.
- Saída de debug no **stdout** (DEBUG, INFO, clinit): estraga a comparação com a saída esperada.
- rc 0 em falha. Exceções da JVM misturadas com exceções do C++.
- Comentários de "fluxo de pensamento" no código ("Wait...", "NO.", "Hack!"), código de trace comentado em todo
  `case` e funções mortas (`resolver_indice_cp` de `classfile.cpp`). Isso atrapalha a manutenção e a documentação
  Doxygen exigida pela disciplina.
- Binários e `.o` versionados, `.exe` desatualizado em relação ao fonte.

### 8.9 Recursão nativa e StackOverflowError

Como `run_frame` chama `run_frame`, não dá para simular `StackOverflowError` nem fazer o unwind de exceções de
forma controlada. Sonda P10: segfault. Recomendação na seção 9.

### 8.10 cppcheck (`--enable=warning,performance,portability --std=c++11`)

| Achado | Local | Relevância |
|---|---|---|
| `uninitvar` / `uninitStructMember`: `null_obj.size`, `null_obj.class_index` | `interpreter.cpp:86`, `:1980` | **Real.** Explica o `size=124300680581120` do `out.txt`. `HeapObject` não tem construtor |
| `passedByValue`: `class_name` | `interpreter.cpp:82` | Desempenho (`std::string` por valor) |
| (style) `shadowFunction`: lambda `read_u4` sombreia a função global | `interpreter.cpp:1322`, `:1370` | Confusão de nomes |
| (style) `unreadVariable`: `full_method_name`, `default_offset` | `interpreter.cpp:1497`, `leitor.cpp:552/568` | Código morto |
| (style) `knownConditionTrueFalse` `!file.eof()` | `leitor.cpp:705` | Ramo inalcançável |
| Nenhum achado em portability | — | — |

O cppcheck **não** pegou: a leitura fora do vetor no disassembler, o null deref do `invokevirtual`, os vazamentos de
`Frame`, a ordem de avaliação em `get_s4`, o overflow de `INT_MIN/-1` e os stores fora do vetor de long em arrays
multidimensionais. Isso reforça o uso de sanitizers e de fuzzing (libFuzzer é exigido na nossa especificação).

---

## 9. Ideias aproveitáveis e recomendações para a nossa arquitetura

### 9.1 O que vale reaproveitar (como ideia, não como código)

1. **Três módulos com um modelo comum:** parser → `ClassFile` em memória → exibidor e interpretador, com uma CLI
   de flags num único executável. Se mantivermos um executável separado para a entrega 1, ele deve **reusar** os
   mesmos módulos.
2. **Leitores primitivos que falham alto:** toda leitura confere se há bytes suficientes e lança uma exceção com
   mensagem clara. Junto com a checagem do magic, isso torna o parser robusto contra arquivos truncados ou que não
   são `.class`.
3. **Resolução tolerante para exibição:** `get_utf8`/`get_class_name` validam índice e tag e devolvem um
   placeholder em vez de travar. É ótimo para exibir arquivos corrompidos.
4. **Formato estilo javap/jclasslib:** `#idx = Tipo #a.#b // Classe."nome":desc`; alvo absoluto nos desvios;
   nome e tamanho dos atributos.
5. **Helpers de categoria 2** (`push/pop_jlong/jdouble`) com `memcpy` para converter os bits (sem type punning).
   Convenção fixa da ordem high/low.
6. **`count_args_slots(descritor)`:** generalizar para um parser de descritor que roda uma vez por método e guarda
   o resultado (slots de argumento, tipo de retorno).
7. **Heap por índice com `0 = null`:** referências estáveis mesmo quando o vetor realoca, e é fácil de depurar.
8. **Carga preguiçosa de classes por nome** (`Nome.class`), porém relativa a um classpath ou diretório informado na
   CLI (exigência da disciplina).
9. **tableswitch/lookupswitch do interpretador:** a lógica de padding e de offsets relativos está correta e serve de
   modelo.
10. **`multianewarray` recursivo**, mas com o tipo correto da última dimensão.

### 9.2 O que fazer diferente (proposta)

**Parser / modelo**
- Ler o arquivo inteiro para um `std::vector<uint8_t>` (`std::ios::binary`) e parsear com um `ByteReader` que
  conhece o offset e o tamanho restante, montando u1/u2/u4 **byte a byte**. Validar todo comprimento (`code_length`,
  `attribute_length`, contagens) **antes** de alocar, e conferir que cada atributo consumiu exatamente
  `attribute_length` bytes.
- Constant pool completo (tags 1, 3–12, 15, 16, 18), 1-based, com o slot fantasma marcado explicitamente depois de
  Long/Double. Um `struct` por tag (ou variante com tag), em vez de uma struct achatada.
- Atributos tipados: `ConstantValue`, `Code` (com subatributos), `Exceptions`, `InnerClasses`, `EnclosingMethod`,
  `Synthetic`, `Signature`, `SourceFile`, `LineNumberTable`, `LocalVariableTable`, `Deprecated`,
  `BootstrapMethods`, `StackMapTable` (pode ser em hex). Os desconhecidos ficam como bytes crus. Tudo isso é
  necessário para o exibidor estilo jclasslib (70% da nota da entrega 1).
- Decodificar o UTF-8 modificado com validação. Exibir em UTF-8 padrão, escapando os bytes inválidos.

**Exibidor**
- **Uma tabela de opcodes** (256 entradas: mnemônico + formato do operando: nenhum, índice local u1, s1, s2,
  CP u1, CP u2, desvio s2/s4, iinc, invokeinterface, newarray atype, multianewarray, tableswitch, lookupswitch,
  wide). Ela é usada pelo exibidor (para decodificar) e pelos testes. Um opcode inválido **interrompe** a
  desmontagem daquele método com erro; nada de continuar dessincronizado.
- tableswitch/lookupswitch com a lista `chave: alvo` e `default: alvo`. `wide` com o opcode modificado.
- Flags de acesso decodificadas (`public static final`), descritores traduzidos (`(I)I` → `int (int)`), versão
  mostrada como "Java 1.2 / 46.0".
- **Teste automático contra `javap -c -v`** (comparando mnemônico por offset, como na análise da seção 5.5).

**Interpretador**
- **Laço de execução iterativo** com pilha explícita de frames dona deles (por exemplo `std::vector<Frame>` ou
  `std::unique_ptr<Frame>`), sem recursão C++ por chamada Java. Isso dá profundidade independente da pilha nativa
  (Windows com 1 MB), `StackOverflowError` simulável por limite e unwind de exceções fácil.
- Resolução de métodos com subida pela hierarquia (classe → superclasses → interfaces para default methods).
  `invokespecial` com a semântica de superclasse. `invokestatic` em qualquer classe.
- Inicialização de classe (`<clinit>`, superclasse primeiro) no primeiro uso ativo (`new`,
  `getstatic`/`putstatic`, `invokestatic`), mais `ConstantValue` nos estáticos.
- Objetos com layout de campos por classe (slots calculados com herança), ou um mapa por par (classe declarante,
  nome), para não haver colisão de campos sombreados. Arrays com tipo de elemento e tamanho, e checagem de tipo nos
  loads e stores.
- **Camada de "nativos" simulados** numa tabela `"classe.nome:desc"` → função C++. Deve cobrir `PrintStream.print/
  println` em todas as sobrecargas (Z, C, I, J, F, D, String, Object, char[], sem argumento), `StringBuilder` e
  `StringBuffer` (`<init>`, `append` sobrecarregado, `toString`), `String` (`length`, `charAt`, `equals`,
  `valueOf`...) e `Object.<init>`. A disciplina só permite usar `Object.class` da API Java; o resto precisa ser
  simulado.
- **Exceções de verdade:** objetos Java no heap, com uma hierarquia sintética mínima (Throwable → Exception →
  RuntimeException → ArithmeticException, NPE, AIOOBE, NegativeArraySize, ClassCast). `athrow` e as exceções
  geradas internamente seguem o mesmo caminho: buscar a exception table pelo `pc` da instrução que falhou, testar o
  `catch_type` (subclasse), limpar a pilha de operandos, empilhar a referência e, se não houver handler, desempilhar
  o frame e repetir no chamador. Se não for tratada, imprimir `Exception in thread "main" java.lang.X` e sair com
  rc ≠ 0.
- Aritmética sem UB: operar em `uint32_t`/`uint64_t` e converter (wrap-around igual ao Java). Tratar
  `INT_MIN / -1` e `% -1`, a máscara `& 0x1F` / `& 0x3F` nos shifts, `f2i`/`d2i`/`f2l`/`d2l` com saturação e
  NaN → 0, NaN em `fcmpl`/`fcmpg`, e `frem`/`drem` com `fmod`.
- Formatação de float e double no padrão Java (8.7). `char` impresso como caractere (UTF-16 convertido para UTF-8).
- Stdout só para a saída do programa ou do exibidor. Trace e debug atrás de uma flag (`--trace`) e no stderr.
  Códigos de saída significativos.
- **Nenhum hack específico de teste.** Se um teste parece exigir um hack, o bug está em outro lugar (o próprio
  Belote mostrou isso).

**Engenharia**
- CLI explícita, por exemplo `jvm --exibir Classe.class` e `jvm --executar Classe.class [--cp dir]` (a disciplina
  pede flags e o diretório dos `.class`).
- Makefile portátil (`$(RM)`, ou detectar `OS=Windows_NT`), testado com MinGW-w64/WinLibs em `-std=c++11`. Builds
  de desenvolvimento com sanitizers. `.gitignore` para binários e `.o`.
- Testes de regressão: rodar todos os exemplos e sondas e comparar com o `java` real
  (`~/.local/opt/jvm-sb-tools/jdk21/bin/java`, que roda bytecode 46 a 52). Os casos de teste devem incluir os
  exemplos da pasta e sondas como as da seção 7.3.
- Fuzzing do parser com libFuzzer (alvo que recebe um buffer e chama o parser), usando os exemplos como corpus, mais
  cppcheck no CI. Isso já é exigido pela nossa especificação.
- Documentação Doxygen desde o início (a nota inclui um site com o frame de cada função e um diagrama de
  chamadas).

---

## Apêndice: como reproduzir esta análise

```sh
# copiar SOMENTE os fontes para um diretório temporário (nunca compilar dentro do repo do amigo)
D=$(mktemp -d); cp exemplo_JVM_Projeto_SB/{*.h,*.cpp,Makefile} "$D"; cp exemplos_leitor_bytecode/*.class "$D"
cd "$D" && make && g++ -std=c++11 -Wall -Wextra -o leitor leitor.cpp
timeout 10 ./jvm -run fatorial.class </dev/null; timeout 10 ./jvm -display fatorial.class </dev/null
timeout 10 ./leitor fatorial.class </dev/null
# sanitizers
g++ -std=c++11 -g -fsanitize=address,undefined -o jvm_asan jvm.cpp classfile.cpp disassembler.cpp interpreter.cpp
# análise estática
cppcheck --enable=warning,performance,portability --std=c++11 classfile.cpp disassembler.cpp interpreter.cpp jvm.cpp leitor.cpp
# referência
~/.local/opt/jvm-sb-tools/jdk21/bin/java -cp . fatorial; javap -c -v fatorial.class
```
