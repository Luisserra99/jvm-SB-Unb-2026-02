# Roteiro do vídeo: JVM em C++11 (máximo 5:00)

O vídeo precisa mostrar quatro coisas, conforme o enunciado:
- como **compilar** os fontes;
- como **rodar o leitor-exibidor**;
- como **rodar o interpretador**, com as flags e o diretório dos `.class`;
- **quais instruções não foram implementadas**.

O roteiro soma **4:45**, deixando folga. As falas têm cerca de 650 palavras; num ritmo calmo
cabem no tempo.

## Preparação (antes de gravar)

- Gravar **no Windows**, que é onde o professor vai rodar, num PowerShell na raiz do projeto.
  Usem uma fonte grande, de 16 pt ou mais.
- Fazer um `mingw32-make clean` antes, para a compilação aparecer do zero. A compilação leva uns
  25 s: **acelerem ou cortem** essa parte na edição.
- Deixar o site Doxygen (`docs/site/html/index.html`) aberto no navegador, numa aba.
- O `.class` da demonstração de instrução não implementada já está compilado em
  `entrega/demo_video/ForaDoEscopo.class`. O fonte está ao lado.
- Gravador: OBS Studio ou a gravação de tela do Windows (Win + Alt + R na Xbox Game Bar).
- Ensaiem uma vez com cronômetro. Se passar de 5:00, encurtem a parte 3 (leitor), não a
  parte 5 (instruções não implementadas), que é pedida explicitamente.

---

## 1. Abertura (0:00 – 0:15)

**Tela:** README.md aberto, ou a página inicial do site Doxygen.

**Fala:**
> Olá, somos o grupo PREENCHER (número) de Software Básico. Este vídeo mostra como compilar e
> rodar a nossa máquina virtual Java, escrita em C++11 com o GCC. Ela tem dois modos: o
> leitor-exibidor de arquivos ponto class e o interpretador. No fim, mostramos as instruções que
> não foram implementadas.

---

## 2. Compilar (0:15 – 1:05)

**Tela e comandos:**

```powershell
g++ --version
mingw32-make clean
mingw32-make
```

Enquanto compila, mostrar a linha do `g++` que aparece no terminal (`-std=c++11 -Wall -Wextra
...`). Depois:

```powershell
dir bin
```

**Fala:**
> Usamos o GCC 16.2, do MinGW-w64, no Windows 11. No Linux, testamos com o GCC 15.2. O padrão é
> C++11, com a flag menos std igual a c++11, e o código compila sem nenhum warning com menos Wall,
> menos Wextra, menos Wpedantic, menos Wshadow e menos Wconversion.
>
> Para compilar, basta rodar mingw32-make na raiz do projeto. Ele gera o bin barra jvm ponto exe,
> ligado com menos static, então o executável não depende de DLLs do MinGW. Quem não tiver o make
> pode compilar com um único comando g++, que está no README: menos std igual a c++11, menos
> I include, todos os arquivos de src e menos static. No Linux é só rodar make.

---

## 3. Leitor-exibidor (1:05 – 2:05)

**Tela e comandos:**

```powershell
bin\jvm.exe -h
bin\jvm.exe -e exemplos_leitor_bytecode\tableswitch.class
```

Rolar devagar e parar em três pontos:
1. **INFORMACOES GERAIS**: magic, versão 46 / Java 1.2;
2. **CONSTANT POOL**: `class_index : #8 <java/lang/Object>`;
3. **bytecode** do método `chooseNear`: `tableswitch 0 to 2` com os destinos.

Depois:

```powershell
bin\jvm.exe -cp exemplos_leitor_bytecode Belote -o belote.txt
notepad belote.txt
bin\jvm.exe exemplos_leitor_bytecode\cafebabe.class
```

**Fala:**
> O menos h mostra todas as opções. O modo leitor-exibidor é o menos e, e também é o padrão.
> Ele lê o ponto class e mostra todas as estruturas, no estilo do jclasslib: informações gerais,
> constant pool, interfaces, campos, métodos e atributos. Todo índice do constant pool aparece
> junto com o valor que ele representa, como aqui: cerquilha oito, java lang Object. O bytecode
> aparece com os mnemônicos, e os operandos que apontam para o pool já vêm resolvidos.
>
> Com menos cp passamos o diretório dos arquivos ponto class, e aí basta dar o nome da classe.
> O menos o grava a saída num arquivo. E um arquivo que não é ponto class, como este cafebabe,
> que na verdade é um executável do Windows, é recusado com uma mensagem clara e código de
> saída 1.

---

## 4. Interpretador (2:05 – 3:35)

**Tela e comandos:**

```powershell
bin\jvm.exe -i exemplos_leitor_bytecode\FibonacciRec.class
bin\jvm.exe -i -cp exemplos_leitor_bytecode Belote
```

Para o `Belote`, mostrar só o começo da saída; se for longa, pressionar Ctrl+C ou rolar.

```powershell
bin\jvm.exe -i -cp tests\java\classes Heranca
bin\jvm.exe -i -cp tests\java\classes Excecoes
echo $LASTEXITCODE
```

```powershell
bin\jvm.exe -i --estatisticas --manter-arquivos --dir-memoria . exemplos_leitor_bytecode\fatorial.class
dir jvm_*.bin
del jvm_*.bin
```

**Fala:**
> O interpretador é o modo menos i. Aqui, o Fibonacci recursivo. O menos cp também funciona:
> com o Belote, a JVM carrega as classes Carta e Jogador do mesmo diretório. Argumentos depois do
> nome da classe são passados para o main.
>
> A JVM trata herança, polimorfismo e reescrita de métodos, interfaces, arrays, strings e
> StringBuilder, campos estáticos e de instância. Também trata exceções: divisão por zero, null e
> índice fora do array viram exceções Java de verdade, capturadas pelos blocos try e catch. Se
> uma exceção não é capturada, a mensagem sai igual à da JVM real, com código de saída 1. O print
> e o println são simulados, porque da API Java só usamos o Object.
>
> Um ponto do projeto: a JVM não usa heap em memória. A pilha de frames, os objetos, os arrays e
> os campos estáticos ficam em arquivos binários no disco, endereçados por offset. Com menos menos
> estatisticas vemos o uso de memória, e com menos menos manter-arquivos os arquivos ficam no
> diretório para inspeção: aqui estão o de frames e o de objetos. Cada opcode é uma classe C++
> própria, chamada por uma tabela de 256 posições, sem switch.

---

## 5. Instruções não implementadas (3:35 – 4:20)

**Tela:** README, seção "Opcodes", ou `entrega/ATIVIDADES_MEMBROS.md`, seção "Bytecodes não
implementados". Depois:

```powershell
bin\jvm.exe -i entrega\demo_video\ForaDoEscopo.class
```

Saída esperada:

```
antes do throw
jvm: erro de execucao: opcode 0xBF (athrow) nao implementado por esta JVM
jvm:   em ForaDoEscopo.main([Ljava/lang/String;)V, pc 17
```

**Fala:**
> Implementamos 190 instruções: as 187 marcadas em branco e creme na tabela da disciplina, mais
> pop, dup e dup2, que os exemplos usam. Não implementamos as amarelas: pop2, dup_x1, dup_x2,
> dup2_x1, dup2_x2, swap, athrow, checkcast, instanceof, monitorenter e monitorexit. Também não
> implementamos o invokedynamic e as reservadas breakpoint, impdep1 e impdep2.
>
> Se o programa usa uma delas, como este, que faz um throw, a JVM para e diz qual opcode
> faltou, o método e o pc. O leitor-exibidor, por outro lado, desmonta todos os 256 opcodes.

---

## 6. Documentação e encerramento (4:20 – 4:45)

**Tela:** site Doxygen no navegador:
1. página inicial, com o diagrama de comunicação entre os módulos;
2. arquitetura do interpretador;
3. a página de uma função, por exemplo `Interpretador::executarLaco`, com o grafo de chamadas.

**Fala:**
> A documentação foi gerada com o Doxygen, com make docs. Ela tem o diagrama de comunicação entre
> os módulos, as estruturas de dados e, para cada função, objetivo, parâmetros, algoritmo e os
> links de quem chama e de quem é chamado. Os testes comparam a saída da nossa JVM com a da JVM
> real em todos os exemplos, e o resultado é idêntico. Obrigado!

---

## Cola rápida: todos os comandos, na ordem

```powershell
g++ --version
mingw32-make clean
mingw32-make
dir bin
bin\jvm.exe -h
bin\jvm.exe -e exemplos_leitor_bytecode\tableswitch.class
bin\jvm.exe -cp exemplos_leitor_bytecode Belote -o belote.txt
notepad belote.txt
bin\jvm.exe exemplos_leitor_bytecode\cafebabe.class
bin\jvm.exe -i exemplos_leitor_bytecode\FibonacciRec.class
bin\jvm.exe -i -cp exemplos_leitor_bytecode Belote
bin\jvm.exe -i -cp tests\java\classes Heranca
bin\jvm.exe -i -cp tests\java\classes Excecoes
echo $LASTEXITCODE
bin\jvm.exe -i --estatisticas --manter-arquivos --dir-memoria . exemplos_leitor_bytecode\fatorial.class
dir jvm_*.bin
del jvm_*.bin
bin\jvm.exe -i entrega\demo_video\ForaDoEscopo.class
```
