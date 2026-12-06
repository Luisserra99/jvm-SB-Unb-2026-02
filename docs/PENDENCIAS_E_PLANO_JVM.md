# O que falta na JVM e como implementar

Este documento explica as pendências identificadas no código da branch `jvm-moises`, no commit `cc9e0d1`, e propõe uma ordem de trabalho. É um plano, não uma afirmação de que as mudanças já foram feitas. A lista de bytecodes ausentes é a declarada pelo projeto e foi confrontada com os pontos de registro e despacho do interpretador; não é uma auditoria de conformidade de cada instrução já implementada.

> **Atualização:** o diagnóstico abaixo registra o estado anterior às alterações desta branch.
> A comparação de quebras de linha foi corrigida, e foram implementados `athrow`, as seis
> operações de pilha, `checkcast` e `instanceof`, com testes adicionados. A compatibilidade de
> atribuição a arrays também foi revista. Permanecem as limitações de `invokedynamic`,
> sincronização e demais itens de escopo amplo descritos mais adiante. Consulte o README e os
> resultados atuais da bateria para o estado mais recente.
>
> Revisão posterior: corrigidos `System.arraycopy` de referências e falhas de `<clinit>`
> para a JVM de uma thread. Os três novos testes Java passaram no Linux com GCC 14.2.
> A causa encadeada de `ExceptionInInitializerError`, inicialização de superinterfaces com
> métodos default e sincronização entre threads não foram implementadas nesta revisão.
> A versão corrigida ainda precisa ser testada no Windows.

## 1. Qual é o objetivo?

O enunciado em `orientacoes_avaliacao_jvm.txt` pede uma JVM para pequenos programas com bytecode Java 2 a 8, leitor-exibidor, categorias 1 e 2, arrays, strings, métodos, objetos, herança, polimorfismo e tratamento de exceções. Também exige execução no Windows e limita o uso da API Java. Por isso, **completa para a disciplina** deve ser entendida conforme o enunciado e os critérios do professor, e não necessariamente como uma implementação integral da JVM e da biblioteca padrão Java 8.

O projeto já tem leitor-exibidor, uma estrutura de interpretador e 190 opcodes declarados como implementados. Ele simula partes da API e já trata algumas exceções geradas pela própria máquina. Isso não comprova que toda a semântica existente esteja correta para qualquer programa: precisamos de mais testes.

## 2. Tratamento completo de exceções: `athrow` (prioridade alta)

**O que é.** Uma exceção é um objeto que representa um problema e pode ser entregue a um bloco `catch`. A instrução `athrow` pega uma referência da pilha e lança esse objeto. Ela aparece em `throw`, em relançamentos e em alguns caminhos de `finally` gerados pelo compilador.

**O que existe e o que falta.** `Interpretador::lancarExcecao` cria exceções internas, por exemplo para divisão por zero, e o interpretador procura um tratador na tabela de exceções. Mas não há instrução `athrow`: mesmo uma exceção criada pelo próprio programa para num opcode não implementado. O programa `entrega/demo_video/ForaDoEscopo.class` demonstra isso. Os testes atuais exercitam exceções internas, mas não cobrem todos os caminhos de lançamento e relançamento.

**Como implementar.** Criar a classe da instrução e registrá-la na tabela, seguindo o padrão de `src/instr_objetos.cpp`. Acrescentar ao interpretador uma operação para marcar como pendente **a referência existente**, preservando o mesmo objeto e sua mensagem; aproveitar a busca de tratador já existente. Se a referência for `null`, lançar `NullPointerException`. Revisar o PC usado na busca, a limpeza da pilha do frame, o desempilhamento e a propagação por chamadas, inclusive quando houver métodos nativos simulados ou inicialização de classe.

**Como verificar.** Comparar com uma JVM de referência: `throw` capturado e não capturado, relançamento, `throw null`, exceção de classe criada pelo usuário, propagação por vários métodos e `finally` executado em saída normal e excepcional. Verificar saída, código de retorno e identidade do objeto capturado; mensagens e rastros podem variar entre versões de Java.

## 3. Operações de pilha ausentes (prioridade alta)

**O que são.** Cada método em execução tem uma pilha de operandos. Instruções podem tirar, duplicar ou reorganizar seus valores. Valores de categoria 1, como `int` e referências, ocupam um slot; `long` e `double`, de categoria 2, ocupam dois. A combinação das categorias determina quais formas de cada instrução são válidas.

| Instrução | Função resumida |
|---|---|
| `pop2` | Remove um valor de categoria 2 ou dois de categoria 1. |
| `dup_x1` e `dup_x2` | Duplicam o valor do topo e inserem a cópia abaixo de outros valores, conforme a forma permitida. |
| `dup2_x1` e `dup2_x2` | Duplicam um valor de categoria 2 ou dois de categoria 1 e inserem as cópias mais abaixo. |
| `swap` | Troca os dois valores de categoria 1 no topo. |

**Como implementar.** Acrescentar classes e registros em `include/instr_constantes.hpp` e `src/instr_constantes.cpp`, junto de `pop`, `dup` e `dup2`. Usar `Frame` e `Value` para ler categorias e reorganizar os valores; respeitar os limites de `max_stack` e rejeitar combinações inválidas de maneira consistente com o projeto. As formas exatas devem ser conferidas na especificação de cada opcode antes da implementação.

**Como verificar.** Testar cada forma válida com valores distintos para confirmar a ordem, incluindo `long` e `double`, e cada forma inválida relevante. Complementar os testes de `Frame` e executar classes de teste contra uma JVM de referência. Como o compilador Java pode não produzir todas as formas, alguns testes podem exigir bytecode gerado especialmente.

## 4. Teste e conversão de tipos: `instanceof` e `checkcast` (prioridade alta)

**O que são.** `instanceof` verifica se um objeto é compatível com um tipo e produz 0 ou 1; com `null`, produz 0. `checkcast` verifica uma conversão de referência: mantém a referência se for compatível, aceita `null` e lança `ClassCastException` se não for.

**Como implementar.** Criar as duas instruções na família de objetos, resolver o tipo indicado no constant pool e reutilizar a infraestrutura de hierarquia em `AreaMetodos` sempre que ela for suficiente. Antes de compartilhar uma função de compatibilidade, conferir e completar suas regras para classes, interfaces e arrays: arrays de referências podem ser covariantes, arrays de primitivos seguem regras próprias e arrays também têm relações especiais com `Object`, `Cloneable` e `Serializable`. Tratar falhas de resolução de tipo de acordo com a arquitetura existente.

**Como verificar.** Comparar com Java casos de classe e subclasse, interfaces, tipos incompatíveis, `null`, arrays de objetos, arrays de primitivos e arrays multidimensionais. Verificar tanto os valores de `instanceof` quanto a referência preservada ou a exceção de `checkcast`.

## 5. `invokedynamic` (escopo a decidir)

**O que é.** Diferentemente de uma chamada convencional, essa instrução usa informações do constant pool e um método de bootstrap para estabelecer uma chamada. Em Java 8 ela é usada, por exemplo, por lambdas e referências a métodos. O exibidor já desmonta a instrução, mas o interpretador não a executa.

**Como implementar.** Primeiro definir com o grupo e o professor se lambdas estão no escopo, pois o projeto não carrega a biblioteca Java completa. Investigar os atributos `BootstrapMethods`, descritores, `MethodHandle` e `MethodType` já lidos e projetar resolução e cache por ponto de chamada. Uma implementação geral exige suporte significativo a ligação dinâmica e aos mecanismos associados; um subconjunto específico para lambdas exigiria definir e documentar suas limitações. A implementação não deve presumir que toda chamada dinâmica seja uma lambda.

**Como verificar.** Compilar com alvo Java 8 e comparar lambdas sem captura, com captura, referências a métodos e chamadas repetidas; acrescentar casos de bootstrap inválido. Se a disciplina não exigir esse recurso, manter a limitação explícita e demonstrar a mensagem de erro.

## 6. Monitores e threads (escopo a decidir)

**O que são.** `monitorenter` e `monitorexit` entram e saem de um monitor associado a um objeto; blocos `synchronized` normalmente os utilizam. Métodos sincronizados também requerem tratamento próprio. Threads permitem execução concorrente e exigem coordenação do estado da JVM.

**Como implementar.** Se houver exigência de concorrência, projetar threads, pilhas por thread, posse e contagem de reentrância dos monitores, liberação em caminhos excepcionais e comportamento de espera; depois implementar as instruções e métodos sincronizados. Isso exige um projeto maior do que acrescentar dois opcodes. Se o escopo for estritamente de uma thread, investigar com o professor se uma solução limitada é aceita e documentar claramente sua semântica; não apresentar operações vazias como sincronização completa.

**Como verificar.** Incluir aquisição reentrante, `null`, liberação indevida, exceções dentro de `synchronized`, métodos sincronizados e, se houver threads, contenção entre elas.

## 7. Instruções reservadas

`breakpoint`, `impdep1` e `impdep2` são reservadas para uso específico da implementação ou ferramentas, e não correspondem a uma pendência comum de execução de programas Java compilados normalmente. O projeto as lista como não implementadas. A proposta é continuar identificando-as e rejeitando seu uso indevido de forma clara, sem contá-las automaticamente como prioridade equivalente a `athrow`.

## 8. Outras limitações de uma JVM mais ampla

- **Biblioteca Java:** `src/nativos.cpp` simula apenas métodos selecionados. Programas que dependem de outros métodos ou classes podem falhar. Identificar as APIs necessárias aos programas exigidos e implementar e testar apenas o que estiver de acordo com a restrição do professor.
- **Literais de classe:** `ldc` de `CONSTANT_Class`, como em `MinhaClasse.class`, é explicitamente recusado em `src/interpretador.cpp`. Suportá-lo requer uma representação adequada de `java.lang.Class` e resolução de tipos; avaliar se o enunciado permite e exige esse recurso.
- **Coleta de lixo:** objetos são guardados em arquivo e a área tem limite configurado; não há coleta de objetos inacessíveis. Se necessária, estudar identificação de raízes em frames, estáticos e referências internas e uma estratégia de marcação e reaproveitamento compatível com offsets. Isso requer cuidado com referências e cache e não deve ser presumido como exigência da disciplina sem confirmação.
- **Verificação de bytecode:** o leitor verifica algumas estruturas, mas não implementa o verificador completo da JVM. Uma implementação ampla precisaria conferir fluxo de controle, tipos, pilha e locais, entre outros requisitos. Para a entrega, definir se serão aceitos apenas arquivos válidos e manter erros claros para entradas inválidas.
- **Exibição de atributos:** anotações e `AnnotationDefault` são exibidos como atributos desconhecidos em hexadecimal. Se o professor exigir sua apresentação estruturada, acrescentar leitura, modelo, exibição e comparação com `javap`; verificar antes o nível de detalhe exigido.

Essas limitações estão documentadas no README. A presença de uma implementação não garante que ela esteja correta em todos os casos, então testes podem revelar outros problemas.

## 9. Testes e funcionamento no Windows

**O problema observado.** Nesta cópia, a compilação com GCC no Windows terminou sem avisos. O script `tests/rodar_interpretador.sh` reportou 18 falhas de 26: ele remove `CR` da saída obtida, mas os arquivos de referência estavam com `CRLF`. Comparando 19 saídas após normalizar ambos os lados, as 19 coincidiram; os seis testes de erro e o teste unitário de frames passaram no script. Essa comparação normalizada não substitui uma bateria completa de conformidade.

**Como corrigir.** Normalizar as quebras de linha dos dois lados da comparação em arquivos temporários, tanto para os exemplos quanto para os programas extras, preservando os arquivos originais. Conferir também se as regras Git de fim de linha evitam divergências em novas cópias. Rodar a bateria completa no Windows e, quando disponível, no Linux; conferir códigos de saída e stderr conforme o propósito de cada teste. Testar leitor, comparação com `javap`, interpretador e frames, em vez de depender apenas do número 26/26.

**Cobertura nova.** Para cada funcionalidade implementada, adicionar casos positivos, negativos e de borda e comparar com uma JVM de referência. Manter separados os casos de saída normal, erro esperado e bytecode inválido. Não interpretar uma bateria aprovada como prova de suporte a todos os programas possíveis.

## 10. Documentação e entrega

O site gerado em `docs/site/html/index.html` não estava presente nesta cópia; `docs/site/` é um artefato gerado e ignorado pelo Git. Antes de empacotar, instalar as ferramentas necessárias e executar `make docs`; abrir o site e conferir os diagramas e as páginas de funções. O script de empacotamento exige esse site.

O grupo ainda precisa preencher e conferir as atividades e avaliações individuais, gravar o vídeo, decidir como fornecer a wiki e inspecionar os zips. Após implementar qualquer pendência, atualizar README, lista de bytecodes, roteiro e formulários para que descrevam o estado real. As instruções detalhadas estão em `entrega/INSTRUCOES_ENTREGA.md`.

## 11. Ordem sugerida

1. Corrigir a comparação de linhas e estabelecer uma bateria confiável no Windows.
2. Implementar e testar `athrow`, preservando a propagação de exceções existente.
3. Implementar e testar as seis operações de pilha ausentes.
4. Implementar e testar `instanceof` e `checkcast` com classes, interfaces e arrays.
5. Avaliar, com base no enunciado e nos programas esperados, `invokedynamic`, sincronização e demais limitações; registrar o escopo decidido.
6. Rodar novamente as baterias, revisar as limitações, gerar a documentação e preparar a entrega.

Cada etapa deve ser considerada concluída depois de passar em seus testes próprios e nos testes de regressão aplicáveis. Este plano descreve a abordagem pretendida; detalhes podem mudar após a análise mais profunda de cada implementação.
