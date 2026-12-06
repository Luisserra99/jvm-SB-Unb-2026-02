# Entrega final da JVM: o que falta e como montar

Apresentações: **07 a 13/12/2026**. É **uma entrega por grupo**, no Aprender3, com o
**número do grupo no nome do arquivo**.

## O que precisa ser entregue

| # | Item | Onde está | Situação |
|---|---|---|---|
| 1 | Códigos-fonte (C++11, GCC) | `include/`, `src/`, `Makefile` | pronto |
| 2 | Link da wiki do projeto, com o diagrama de comunicação entre os módulos | site Doxygen (`make docs`), seção 3 abaixo | gerado; **falta publicar o link** |
| 3 | Descrição das atividades de cada membro | `entrega/ATIVIDADES_MEMBROS.md` | **cada membro revisa ou preenche a sua parte** |
| 4 | Avaliação individual: notas que cada membro dá aos demais | `entrega/AVALIACAO_INDIVIDUAL.md` | **cada membro preenche** |
| 5 | Vídeo de no máximo 5 minutos: como compilar, rodar o leitor e o interpretador, instruções não implementadas | roteiro em `entrega/ROTEIRO_VIDEO.md` | **falta gravar** |

A nota de participação de cada membro é a média das notas que **os outros** membros dão a ele.
A nota que cada um daria a si mesmo não entra.

O plano de ensino também pede, na documentação:
- **versão do GCC**: está no README, seção "Compilador e opções de compilação";
- **bytecodes não implementados**: estão no README, seção "Opcodes".

Os dois aparecem também em `ATIVIDADES_MEMBROS.md`, para ficarem junto da descrição das atividades.

## Formato: dois arquivos

```
GrupoNN_JVM_codigo.zip             código, testes, exemplos, README e o site Doxygen (cópia offline da wiki)
GrupoNN_JVM_video_avaliacoes.zip   vídeo, atividades de cada membro e avaliações individuais
```

Os dois são gerados pelo script, trocando `NN` pelo número do grupo:

```sh
make docs                                            # regenera o site
sh scripts/empacotar_entrega.sh NN caminho/do/video.mp4
# resultado em entrega/saida/
```

O script:
- avisa se ainda há campos `PREENCHER` nos formulários;
- deixa de fora os binários (`bin/`, `build/`, `*.exe`), o corpus do fuzzer, a JVM de outro
  grupo (`exemplo_JVM_Projeto_SB/`, que é só referência e **não pode ir na entrega**) e os
  enunciados do professor.

Se o vídeo ficar grande demais para o Aprender3, envie-o por link (Google Drive ou YouTube
não listado) e coloque o link num arquivo `LINK_VIDEO.txt` dentro de `entrega/avaliacoes/`.
O script copia essa pasta para o segundo zip.

## Passo a passo

### 1. Conferir que tudo compila e passa (qualquer membro, no Linux ou no Git Bash)

```sh
make clean && make           # precisa compilar sem nenhum warning
make teste                   # leitor: 20 exemplos com o código de saída esperado
make teste-javap             # leitor comparado com o javap
make teste-interpretador     # interpretador: exemplos, programas extras e testes unitários
```

### 2. Testar num Windows de verdade (obrigatório antes de enviar)

O professor vai rodar no Windows 10/11. A versão anterior passou com GCC 16.2 no Windows
(29/29). Após as correções, a bateria ampliada passou em Linux com GCC 14.2 (32/32).
Antes de enviar, repitam os testes da versão final na máquina
usada para gravar, com o MinGW-w64 (WinLibs ou MSYS2):

```bat
mingw32-make
bin\jvm.exe -i exemplos_leitor_bytecode\FibonacciRec.class
bin\jvm.exe -i -cp exemplos_leitor_bytecode Belote
```

Num terminal Git Bash, a bateria completa:

```sh
JVM=bin/jvm.exe sh tests/rodar_interpretador.sh
```

Se algo falhar, anote a saída e a versão do GCC (`g++ --version`) e avise antes de gravar o vídeo.

### 3. Publicar a wiki (site Doxygen) e obter o link

O site gerado por `make docs` fica em `docs/site/html/index.html`. A página inicial já tem
tudo o que o plano de ensino pede:
- o **diagrama de comunicação entre os módulos** (leitor-exibidor e interpretador);
- o diagrama de comunicação entre as funções principais;
- o ciclo de execução do interpretador;
- as principais estruturas de dados.

Nesta cópia do projeto, o Doxygen e o Graphviz foram instalados de forma portátil em
`.local-tools/`, e o site foi gerado em `docs/site/html/`. As duas pastas são ignoradas pelo
Git, portanto outra pessoa que clonar o repositório precisará instalar as ferramentas e
gerar o site novamente. Para regenerá-lo nesta máquina pelo PowerShell, na raiz do projeto:

```powershell
$env:PATH = (Join-Path (Get-Location) '.local-tools\graphviz\Graphviz-16.1.2-win64\bin') + ';' + $env:PATH
.\.local-tools\doxygen\doxygen.exe Doxyfile
```

O aviso sobre `DOT_MULTI_TARGETS` indica uma opção obsoleta nesta versão do Doxygen; a
geração testada foi concluída e os diagramas da página inicial foram criados.

Cada função tem uma página com nome, objetivo, parâmetros de entrada e saída, descrição do
algoritmo e os grafos e links de quem ela chama e de quem a chama.

Opção recomendada: **GitHub Pages** numa branch separada, sem misturar o site com o código:

```sh
make docs
git worktree add ../jvm-gh-pages --orphan gh-pages
cp -R docs/site/html/. ../jvm-gh-pages/
touch ../jvm-gh-pages/.nojekyll         # sem isso o GitHub ignora arquivos que começam com _
cd ../jvm-gh-pages && git add -A && git commit -m "Site Doxygen da JVM" && git push origin gh-pages
```

Depois, no GitHub: **Settings → Pages → Branch `gh-pages` / root**. O link fica
`https://<usuario>.github.io/jvm-SB-Unb-2026-02/`.

Antes disso, confiram:
- **Visibilidade:** o GitHub Pages só funciona em repositório privado nos planos pagos. Com
  o plano gratuito, o repositório precisa ser público, e aí o código fica visível para todos.
  Decidam isso em grupo.
- **Sem publicar:** se o grupo preferir não publicar, o site vai dentro do zip de código
  (`docs/site/html/index.html`). Nesse caso, escrevam no texto da entrega que a wiki está ali.

### 4. Atividades de cada membro

Abra `entrega/ATIVIDADES_MEMBROS.md`:
- confira o rascunho da sua parte, se houver, e corrija o que não estiver certo;
- se ainda não houver, preencha a sua parte;
- troque o número do grupo e os nomes/matrículas marcados com `PREENCHER`.

### 5. Avaliações individuais

Cada membro preenche **a sua linha** em `entrega/AVALIACAO_INDIVIDUAL.md`, de 0 a 100, para
cada colega. O professor pede sinceridade.

Se o grupo preferir que as notas não fiquem visíveis aos colegas antes do envio, há outra forma:
- cada membro manda a sua avaliação num arquivo próprio (`avaliacao_<nome>.pdf` ou `.md`);
- todos os arquivos vão para `entrega/avaliacoes/`;
- o script copia essa pasta para o segundo zip.

### 6. Gravar o vídeo

Siga `entrega/ROTEIRO_VIDEO.md`. Ele tem as falas e os comandos, cronometrados para caber em
5 minutos. Gravem de preferência **no Windows**, que é onde o professor vai rodar.

### 7. Empacotar e enviar

```sh
sh scripts/empacotar_entrega.sh NN caminho/do/video.mp4
```

Antes de enviar:
- abram os dois zips e confiram que estão completos;
- confiram que o site abre a partir do zip (`docs/site/html/index.html`).

Depois, **um** membro envia os dois arquivos no Aprender3. No texto do envio, coloquem o link
da wiki (ou a observação de que ela está no zip).

## Checklist final

- [ ] `make` sem warnings; `make teste`, `make teste-javap` e `make teste-interpretador` passando
- [ ] Testado num Windows 10/11 de verdade (leitor e interpretador)
- [ ] `make docs` rodado depois da última mudança no código
- [ ] Link da wiki publicado e testado numa aba anônima (ou site no zip)
- [ ] `ATIVIDADES_MEMBROS.md` revisado por todos, sem `PREENCHER`
- [ ] `AVALIACAO_INDIVIDUAL.md` (ou `entrega/avaliacoes/`) com as notas de todos
- [ ] Vídeo com até 5:00, mostrando compilação, leitor, interpretador e instruções não implementadas
- [ ] Dois zips com `GrupoNN` no nome, enviados uma única vez pelo grupo
