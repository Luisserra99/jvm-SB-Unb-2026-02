# Saídas de referência dos exemplos `.class`

Saídas obtidas com as ferramentas oficiais do JDK a partir dos 20 arquivos de
`exemplos_leitor_bytecode/`. Servem de gabarito para testar o nosso leitor-exibidor e, mais tarde, o
interpretador. A descrição de cada arquivo está em `../../CATALOGO_EXEMPLOS_BYTECODE.md`.

Os `.class` não foram modificados. Para executá-los, foram copiados para um diretório temporário.

## Conteúdo

| Caminho | O que é |
|---|---|
| `javap/<arquivo>.txt` | Saída completa de `javap -v -p -c -l -s -constants <arquivo>.class` (stdout e stderr juntos). São 20 arquivos. `cafebabe.txt` contém só a mensagem de erro do javap. |
| `run/<arquivo>.txt` | Execução na JVM real, com cabeçalho `#` (comando, JVM, exit code, contagem de bytes) e as seções `=== STDOUT ===`, `=== STDERR ===` e `=== EXIT CODE ===`. Existe para os 20 arquivos: 14 com `main`, 5 sem `main` (a JVM responde "Main method not found") e `cafebabe` (rejeitado pelo magic). |
| `run/<arquivo>.stdout` | O stdout exato, byte a byte, das 14 classes que têm `main`. Use estes arquivos para comparar com `diff`/`cmp`. Atenção: `FibonacciRec.stdout` não termina com `\n`. |
| `gerar_referencias.sh` | Script que regenera `javap/` e `run/`. Foi ele que produziu os arquivos atuais. |

## Versões usadas

- `javap` do JDK 21 (`/home/luis/.local/opt/jvm-sb-tools/bin/javap`, `javap -version` → `21.0.12.1`)
- `java` do PATH, JDK 25:
  `openjdk version "25.0.4.1" 2026-08-18`, `OpenJDK 64-Bit Server VM (build 25.0.4.1+1-1-26.04.4-Ubuntu, mixed mode, sharing)`
- Ambiente: Linux, `LANG=en_US.UTF-8`. A JVM informa `stdout.encoding = UTF-8`, o que importa para a string
  não-ASCII de `Belote` (ver o catálogo).
- `md5sum`, `cmp` e `xxd` (2025-11-26) usados nas comparações

## Comandos exatos

```sh
export PATH=/home/luis/.local/opt/jvm-sb-tools/bin:$PATH
cd exemplos_leitor_bytecode

# javap (para cada arquivo X.class)
javap -v -p -c -l -s -constants X.class > ../tests/reference/javap/X.txt 2>&1

# execução: <dir> contém os 19 .class válidos, cada um com nome de arquivo = this_class
# (nos exemplos o nome do arquivo já é igual ao this_class e nenhum usa pacote)
cd <dir> && timeout 10 java -Xverify:none -cp <dir> X </dev/null
# conferência com o verificador ligado:
cd <dir> && timeout 10 java -cp <dir> X </dev/null

# caso negativo: cafebabe.class sozinho em outro diretório. Ele só é passado ao carregador de classes,
# nunca executado como programa.
timeout 10 java -cp <dir_só_com_cafebabe> cafebabe </dev/null
```

Para refazer tudo: `bash tests/reference/gerar_referencias.sh`, executado na raiz do repositório.

## Observações para quem for comparar

- **`-Xverify:none`**: a JVM 25 aceita a opção, mas escreve no stderr
  `OpenJDK 64-Bit Server VM warning: Options -Xverify:none and -noverify were deprecated in JDK 13 ...`.
  Esse aviso aparece na seção STDERR de todos os `run/*.txt`, exceto `cafebabe.txt`, que foi executado
  sem a opção. Rodando sem `-Xverify:none`, o stdout e o exit code saem idênticos nas 14 classes com
  `main` e o stderr fica vazio. Ou seja, todos os 19 `.class` válidos passam no verificador do HotSpot,
  inclusive `soma_errado.class`.
- **Cabeçalho do javap**: as 3 primeiras linhas de cada `javap/*.txt` mudam conforme o ambiente
  (`Classfile <caminho absoluto>`, `Last modified <data>; size N bytes` e `SHA-256 checksum ...`).
  Ignore-as ao comparar.
- **O formato do javap não é o formato esperado do nosso leitor-exibidor.** A comparação deve ser feita
  pelos valores: índices e conteúdo do pool, flags, descritores, `max_stack`/`max_locals`/`code_length`,
  offsets e operandos das instruções. Lembre também que o javap **não lista** o slot inutilizável que
  vem depois de cada `Long`/`Double` (por exemplo, `Somar.txt` pula de `#6` para `#8`).
- **Classes sem `main`** (`Carta`, `Jogador`, `Somar`, `soma_certo`, `soma_errado`): as saídas que
  dependem delas estão em `Belote.*` e `interface_test.*`.
- **Nenhum exemplo lê entrada**: todos rodam com `</dev/null` e terminam com exit code 0, bem antes do
  timeout de 10 s.
