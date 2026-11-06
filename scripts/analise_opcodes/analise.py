# -*- coding: utf-8 -*-
"""Etapa 2: forca bruta da selecao de 80%, listas A/B/C, bibliotecas (D) e tabela por arquivo (E).
Gera ANALISE_OPCODES.md e analise.json nesta pasta."""
import contextlib
import io
import itertools
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import coleta
from coleta import OPT, AMARELOS, VERMELHOS, elem_class

with contextlib.redirect_stdout(io.StringIO()) as _buf:
    V, INV = coleta.main()
VALIDACAO_TXT = _buf.getvalue()

CATS = ['constantes', 'loads', 'stores', 'pilha', 'aritmética', 'conversões', 'comparações',
        'controle', 'referências/objetos', 'estendidas']
AMA = set(AMARELOS)
VER = set(VERMELHOS)
OBJ = 'java/lang/Object'

# ---------------------------------------------------------------------------
# Dados basicos
# ---------------------------------------------------------------------------
FILES = [v['classe'] for v in V]          # ordem: nome do arquivo, sem diferenciar maiusculas
E = {v['classe']: v for v in V}
OPS = {c: frozenset(E[c]['opcodes']) for c in FILES}
MAINS = [c for c in FILES if E[c]['tem_main']]
NAO_MAINS = [c for c in FILES if not E[c]['tem_main']]

DEPS = {}
for c in FILES:
    v = E[c]
    d = set()
    for k, mn, cls, nm, ds in v['refs']:
        ec = elem_class(cls)
        if ec in E and ec != c:
            d.add(ec)
    for h in [v['super']] + v['interfaces']:
        if h in E and h != c:
            d.add(h)
    DEPS[c] = d


def closure(c):
    seen = {c}
    st = [c]
    while st:
        x = st.pop()
        for y in DEPS[x]:
            if y not in seen:
                seen.add(y); st.append(y)
    return frozenset(seen)


CLO = {c: closure(c) for c in FILES}
CLO_OPS = {c: frozenset().union(*[OPS[x] for x in CLO[c]]) for c in FILES}
USADO_POR = {c: sorted({x for x in FILES if c in DEPS[x]}, key=FILES.index) for c in FILES}


def fmt_member(cls, nm, ds, kind):
    if kind == 'campo':
        return '%s.%s:%s' % (cls, nm, ds)
    return '%s.%s:%s' % (cls, nm, ds)


LIBM, LIBF, LIBC, OBJM, LDCSTR = {}, {}, {}, {}, {}
for c in FILES:
    m, f, k, o = set(), set(), set(), set()
    for kind, mn, cls, nm, ds in E[c]['refs']:
        ec = elem_class(cls)
        if kind == 'string_literal':
            continue
        if ec is not None and ec in E:
            continue
        if kind == 'metodo':
            (o if cls == OBJ else m).add(fmt_member(cls, nm, ds, kind))
        elif kind == 'campo':
            f.add(fmt_member(cls, nm, ds, kind))
        elif kind == 'classe':
            k.add('%s %s' % (mn, cls))
        else:
            k.add('%s %s' % (mn, cls))
    LIBM[c], LIBF[c], LIBC[c], OBJM[c] = m, f, k, o
    LDCSTR[c] = E[c]['ldc_strings']


def union(sets):
    r = set()
    for s in sets:
        r |= s
    return r


def ops_of(files):
    return frozenset(union(OPS[x] for x in files))


def lib_of(files):
    return union(LIBM[x] for x in files), union(LIBF[x] for x in files), union(LIBC[x] for x in files)


N = len(FILES)
META = math.ceil(0.8 * N - 1e-9)
assert N == 19 and META == 16

# ---------------------------------------------------------------------------
# Forca bruta
# ---------------------------------------------------------------------------

def is_closed(S):
    s = set(S)
    return all(DEPS[x] <= s for x in S)


def avalia(covered):
    o = ops_of(covered)
    lm, lf, lc = lib_of(covered)
    return {'arquivos': sorted(covered, key=FILES.index), 'n_arquivos': len(covered), 'ops': o,
            'n_ops': len(o), 'lib_metodos': lm, 'n_lib_metodos': len(lm), 'n_lib_campos': len(lf),
            'n_lib_classes': len(lc)}


def chave(r):
    return (r['n_ops'], r['n_lib_metodos'], r['n_lib_campos'], r['n_lib_classes'], -r['n_arquivos'],
            [FILES.index(x) for x in r['arquivos']])


# R0: arquivo isolado, ignorando dependencias (so para referencia)
R0 = []
for k in range(META, N + 1):
    for S in itertools.combinations(FILES, k):
        R0.append(avalia(S))
n_comb_R0 = len(R0)

# R1: conjunto fechado por dependencias; classes sem main contam sozinhas (com o proprio fecho)
R1 = []
n_fechados = 0
for k in range(META, N + 1):
    for S in itertools.combinations(FILES, k):
        if is_closed(S):
            n_fechados += 1
            R1.append(avalia(S))

# R2: so programas (main + fecho); classes sem main so contam via a main que as usa
R2 = []
n_comb_R2 = 0
for k in range(0, len(MAINS) + 1):
    for P in itertools.combinations(MAINS, k):
        n_comb_R2 += 1
        cov = union(CLO[m] for m in P)
        if len(cov) >= META:
            r = avalia(cov)
            r['mains'] = sorted(P, key=FILES.index)
            R2.append(r)


def resumo(lista):
    lista = sorted(lista, key=chave)
    mn = lista[0]['n_ops']
    emp = [r for r in lista if r['n_ops'] == mn]
    # opcoes distintas de uniao minima
    unioes = []
    for r in emp:
        if r['ops'] not in unioes:
            unioes.append(r['ops'])
    return lista, mn, emp, unioes


R0s, R0min, R0emp, R0un = resumo(R0)
R1s, R1min, R1emp, R1un = resumo(R1)
R2s, R2min, R2emp, R2un = resumo(R2)

BEST = R1emp[0]
A = BEST['ops']
ESCOLHIDOS = BEST['arquivos']
FORA = [c for c in FILES if c not in ESCOLHIDOS]
B = ops_of(FILES)
DEF = set(range(0x00, 0xCA))                 # 0x00..0xC9 (202 instrucoes da JVMS SE 8)
assert len(DEF) == 202 and not (DEF & VER)
ALVO = DEF - AMA                             # 188 = 187 creme/branco + invokedynamic
assert len(ALVO) == 188
C = ALVO - B
assert len(B - AMA) + len(C) == 188

USERS = {o: sorted([c for c in FILES if o in OPS[c]], key=FILES.index) for o in range(256)}


def opname(o):
    return '`0x%02X %s`' % (o, OPT[o]['mnem'])


def lista_por_cat(ops, marcar_amarelo=True):
    linhas = []
    for cat in CATS:
        os_ = sorted(o for o in ops if OPT[o]['cat'] == cat)
        if not os_:
            linhas.append('- **%s** (0): —' % cat)
            continue
        itens = []
        for o in os_:
            s = opname(o)
            if marcar_amarelo and o in AMA:
                s += ' **[AMARELO]**'
            itens.append(s)
        linhas.append('- **%s** (%d): %s' % (cat, len(os_), ', '.join(itens)))
    return '\n'.join(linhas)


def tabela_cat(ops):
    h = '| Categoria | Qtde | Opcodes |\n|---|---|---|\n'
    rows = []
    for cat in CATS:
        os_ = sorted(o for o in ops if OPT[o]['cat'] == cat)
        rows.append('| %s | %d | %s |' % (cat, len(os_), ', '.join(opname(o) for o in os_) if os_ else '—'))
    return h + '\n'.join(rows) + '\n| **total** | **%d** | |' % len(ops)


PRIM = {'B': 'byte', 'C': 'char', 'D': 'double', 'F': 'float', 'I': 'int', 'J': 'long', 'S': 'short', 'Z': 'boolean', 'V': 'void'}


def _jtypes(d):
    out, i = [], 0
    while i < len(d):
        dims = 0
        while d[i] == '[':
            dims += 1; i += 1
        if d[i] == 'L':
            j = d.index(';', i); t = d[i + 1:j].split('/')[-1]; i = j + 1
        else:
            t = PRIM[d[i]]; i += 1
        out.append(t + '[]' * dims)
    return out


def pretty(member):
    # 'java/io/PrintStream.println:(I)V' -> 'PrintStream.println(int)'
    cls_nm, desc = member.split(':', 1)
    cls, nm = cls_nm.rsplit('.', 1)
    if desc.startswith('('):
        params = desc[1:desc.index(')')]
        return '%s.%s(%s)' % (cls.split('/')[-1], nm, ', '.join(_jtypes(params)))
    return '%s.%s' % (cls.split('/')[-1], nm)


def fnames(lst):
    return ', '.join('`%s`' % x for x in lst) if lst else '—'


# ---------------------------------------------------------------------------
# Markdown
# ---------------------------------------------------------------------------
md = []
w = md.append

tot_instr = sum(E[c]['n_instrucoes'] for c in FILES)
tot_met = sum(E[c]['n_metodos_total'] for c in FILES)
tot_met_code = sum(E[c]['n_metodos_com_code'] for c in FILES)
assert tot_instr == 1616 and tot_met == 52

w('# Análise de opcodes dos exemplos `exemplos_leitor_bytecode/`')
w('')
w('> **Decisão do grupo:** a etapa 1 do interpretador usa a lista da **regra R2** (seção 2.4): %d opcodes, que executam 11 programas com `main` e cobrem 16 dos 19 `.class` válidos. A R1 chega a %d, mas conta `Carta` e `Jogador` sem que nenhum `main` escolhido as execute. A etapa 2 completa a lista B (seção 3) e a etapa 3 a lista C (seção 4).' % (R2min, R1min))
w('')
w('Para regenerar este relatório: `python -X utf8 scripts/analise_opcodes/analise.py` a partir da raiz do repositório.')
w('')
w('Objetivo: descobrir quais instruções a JVM do grupo precisa implementar para rodar 80% e 100% dos `.class` de exemplo, o que falta para cobrir a JVM Java 8 inteira e quais métodos da API Java precisam ser simulados (só `java/lang/Object` pode vir da API).')
w('')
w('## 0. Método e validação')
w('')
w('- **Parser próprio** (`classfile.py`, só biblioteca padrão do Python): lê magic, versão, constant pool com as tags 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 15, 16 e 18 (Long/Double ocupam 2 slots), `access_flags`, `this`/`super`, interfaces, fields, methods e atributos; decodifica o atributo `Code` (`max_stack`, `max_locals`, `code[]`, `exception_table`, subatributos). Exige que o arquivo seja consumido até o último byte e que cada `Code` tenha o tamanho declarado.')
w('- **Desmontador**: percorre `code[]` de cada método. Nomes e tamanhos de operandos de `0x00`–`0xC9` vêm da tabela da seção 3.3 de `INSTRUCOES_JVM.md`, lida pelo script e conferida com a seção 2 (vermelhos e amarelos). Casos variáveis: `tableswitch` (padding de 0–3 bytes até o próximo múltiplo de 4 **contado do início do `code[]`**, depois `default`, `low`, `high` e `high-low+1` offsets de 4 bytes), `lookupswitch` (padding, `default`, `npairs` e `npairs` pares de 8 bytes) e `wide` (4 bytes, ou 6 com `iinc`). Opcodes reservados (`0xCA`, `0xFE`, `0xFF`) ou inválidos (`0xCB`–`0xFD`) abortam a leitura, e o percurso tem de terminar exatamente em `code_length`.')
w('- **Base de cálculo**: 20 arquivos lidos. `cafebabe.class` tem magic `0x4D5A9000` (`MZ`, um executável PE32 do Windows), não é `.class` e foi **excluído**. Restam **19 `.class` válidos**.')
w('- **Validação**: %d instruções em %d métodos (%d com `Code` + o método abstrato `Somar.somar(II)I`, que não tem `Code`), o que bate com o valor conhecido (1616 instruções em 52 métodos). Também conferi, método a método, a sequência (pc, mnemônico) com as saídas do javap em `tests/reference/javap/*.txt`: os %d métodos com `Code` dos 19 arquivos são idênticos, sem nenhuma divergência.' % (tot_instr, tot_met, tot_met_code, tot_met_code))
_maj = {}
for c in FILES:
    _maj.setdefault(E[c]['major'], []).append(c)
_nao_usados = [0xC4, 0xA8, 0xA9, 0xC8, 0xC9, 0xBA, 0xBF, 0xC0, 0xC1, 0xC2, 0xC3]
assert not (set(_nao_usados) & B)
assert not any(E[c]['usa_excecoes'] for c in FILES)
w('- **Exceções**: nenhum dos 19 arquivos tem `exception_table` não vazia. Nenhum usa `wide`, `jsr`/`ret`, `goto_w`/`jsr_w`, `invokedynamic`, `athrow`, `checkcast`, `instanceof` ou `monitorenter`/`monitorexit`. Versões: ' + '; '.join('major %d (%d: %s)' % (k, len(_maj[k]), fnames(_maj[k])) for k in sorted(_maj)) + '.')
w('')

# --- 1. dependencias e regra
w('## 1. Programas executáveis e regra de contagem')
w('')
w('**Classes com `main`** (`public static void main(String[])`), %d no total: %s.' % (len(MAINS), fnames(MAINS)))
w('')
w('**Classes sem `main`** (%d): %s.' % (len(NAO_MAINS), fnames(NAO_MAINS)))
w('')
w('Dependências entre classes de exemplo (referências por instrução `new`/`anewarray`/`invoke*`/`get*`/`put*` e por `super`/`interfaces`; em todos os casos coincidem com as entradas `CONSTANT_Class` do pool):')
w('')
w('| Classe | Depende diretamente de | Fecho transitivo (programa) | Usada por | Opcodes próprios | Opcodes do fecho |')
w('|---|---|---|---|---|---|')
for c in FILES:
    w('| `%s` | %s | %s | %s | %d | %d |' % (c, fnames(sorted(DEPS[c], key=FILES.index)),
                                         fnames(sorted(CLO[c], key=FILES.index)),
                                         fnames(USADO_POR[c]), len(OPS[c]), len(CLO_OPS[c])))
w('')
w('Notas: `soma_certo` e `soma_errado` dependem de `Somar` porque implementam essa interface. `Somar` não tem `Code` (interface com constante e método abstrato), então contribui com 0 opcodes. `pi` de `Somar` foi embutido pelo compilador como `ldc2_w` em `interface_test`.')
w('')
w('**Programa executável** = classe com `main` + classes de exemplo que ela referencia transitivamente. Para rodá-lo é preciso implementar a união dos opcodes de todo o fecho.')
w('')
w('Regras de contagem avaliadas:')
w('')
w('- **R1 (fecho, com contagem isolada das classes sem `main`)**: um arquivo conta como coberto quando os opcodes do seu fecho estão todos implementados. Uma classe com `main` exige o fecho inteiro (Belote exige Carta e Jogador). Uma classe sem `main` conta quando a classe que a usa é coberta **e também conta sozinha** quando o próprio fecho está implementado (Carta sozinha; Jogador com Carta; soma_certo com Somar). Na força bruta, as seleções válidas são os subconjuntos **fechados** por dependência com pelo menos 16 arquivos.')
w('- **R2, só programas**: só os programas (`main` + fecho) contam; uma classe sem `main` só é coberta se alguma `main` coberta a usa. Força bruta sobre os %d subconjuntos das %d classes com `main`.' % (2 ** len(MAINS), len(MAINS)))
w('- **R0, arquivo isolado sem dependências** (só como referência): cada arquivo conta pelos próprios opcodes, mesmo que não possa ser executado sozinho.')
w('')

# --- 2. A
w('## 2. A) Seleção de 80% com união mínima de opcodes')
w('')
w('**Conta**: 80%% de 19 = 0,8 × 19 = 15,2 → ⌈15,2⌉ = **16 arquivos** (no mínimo). Força bruta: todas as C(19,16) + C(19,17) + C(19,18) + C(19,19) = 969 + 171 + 19 + 1 = **%d** combinações; %d delas são fechadas por dependência (válidas na R1). Na R2, %d combinações de `main`s, das quais %d cobrem 16 ou mais arquivos.' % (n_comb_R0, n_fechados, n_comb_R2, len(R2)))
w('')
w('Critério: menor número de opcodes distintos na união; desempate pelo menor número de métodos de biblioteca a simular (sem contar `java/lang/Object`); depois menos campos e classes de biblioteca; depois mais arquivos cobertos.')
w('')
w('### 2.1 Resultado (regra R1)')
w('')
w('- **Mínimo: %d opcodes distintos**, com %d arquivos.' % (BEST['n_ops'], BEST['n_arquivos']))
w('- **Arquivos escolhidos (%d)**: %s.' % (len(ESCOLHIDOS), fnames(ESCOLHIDOS)))
w('- **Arquivos deixados de fora (%d)**: %s.' % (len(FORA), fnames(FORA)))
w('- Métodos de biblioteca a simular nessa seleção: %d (+ %d campo(s) e %d referência(s) a classes da API; detalhes na seção 5).' % (BEST['n_lib_metodos'], BEST['n_lib_campos'], BEST['n_lib_classes']))
w('')
# empates
w('**Empates com %d opcodes** (todas as seleções válidas na R1 que atingem o mínimo):' % R1min)
w('')
w('| # | Arquivos | Fora | Opcodes | Métodos de biblioteca | Campos | Classes API |')
w('|---|---|---|---|---|---|---|')
for i, r in enumerate(R1emp, 1):
    fora = [c for c in FILES if c not in r['arquivos']]
    w('| %d%s | %d | %s | %d | %d | %d | %d |' % (i, ' (escolhida)' if r is BEST else '', r['n_arquivos'], fnames(fora),
                                              r['n_ops'], r['n_lib_metodos'], r['n_lib_campos'], r['n_lib_classes']))
w('')
if len(R1emp) == 1:
    w('**Não há empate**: só uma seleção válida atinge %d opcodes, então o desempate por métodos de biblioteca não precisou ser aplicado. Nenhuma seleção com 17 ou mais arquivos atinge o mínimo (não existe arquivo "de graça", cujo fecho já esteja contido na lista A).' % R1min)
elif len(R1un) == 1:
    w('Todas as seleções empatadas têm **a mesma lista de opcodes**; elas só diferem nos arquivos "de graça" (arquivos cujo fecho já está contido na lista A). O desempate por métodos de biblioteca escolhe a linha 1.')
else:
    w('Há %d listas de opcodes diferentes entre os empates.' % len(R1un))
w('')
gratis = [c for c in FILES if c not in ESCOLHIDOS and CLO_OPS[c] <= A]
if gratis:
    w('Arquivos fora da seleção que rodariam **sem nenhum opcode a mais** (só exigiriam simular mais métodos de biblioteca): %s.' % fnames(gratis))
    for c in gratis:
        w('- `%s`: métodos de biblioteca extras: %s.' % (c, fnames(sorted(LIBM[c] - BEST['lib_metodos']))))
    w('')
# proximas melhores
w('Próximas seleções (para comparação), as menores uniões acima do mínimo:')
w('')
w('| Opcodes | Arquivos | Fora | Métodos de biblioteca |')
w('|---|---|---|---|')
vistos = set()
cnt = 0
for r in R1s:
    if r['n_ops'] == R1min:
        continue
    key = (r['n_ops'], tuple(sorted(set(FILES) - set(r['arquivos']))))
    if r['n_arquivos'] != META:
        continue
    if key in vistos:
        continue
    vistos.add(key)
    fora = [c for c in FILES if c not in r['arquivos']]
    w('| %d | %d | %s | %d |' % (r['n_ops'], r['n_arquivos'], fnames(fora), r['n_lib_metodos']))
    cnt += 1
    if cnt >= 6:
        break
w('')

w('### 2.2 Lista A: %d opcodes, por categoria' % len(A))
w('')
w(lista_por_cat(A))
w('')
w('Contagem por categoria: ' + ', '.join('%s %d' % (cat, sum(1 for o in A if OPT[o]['cat'] == cat)) for cat in CATS) + '. **Total: %d.**' % len(A))
w('')
ama_A = sorted(A & AMA)
w('**Amarelos necessários na lista A** (marcados "não implementar" no PDF, mas usados pelos exemplos escolhidos): %s. Sem eles, %d opcodes são creme/branco.' % (
    ', '.join('%s (usado em %s)' % (opname(o), fnames([c for c in USERS[o] if c in ESCOLHIDOS])) for o in ama_A) if ama_A else 'nenhum', len(A - AMA)))
w('')

w('### 2.3 Por que os arquivos de fora encarecem')
w('')
w('"Traria a mais" = opcodes do fecho do arquivo que não estão na lista A. "Exclusivos" = opcodes que nenhum outro dos 19 arquivos usa.')
w('')
w('| Arquivo de fora | Opcodes próprios | Traria a mais (fecho − A) | Exclusivos dele (nenhum outro arquivo usa) | Compartilhados só com outros arquivos de fora |')
w('|---|---|---|---|---|')
for c in FORA:
    inc = sorted(CLO_OPS[c] - A)
    excl = sorted(o for o in OPS[c] if USERS[o] == [c])
    shared = sorted(o for o in inc if o not in excl)
    w('| `%s` | %d | %d: %s | %d: %s | %s |' % (
        c, len(OPS[c]), len(inc), ', '.join(opname(o) + (' [AMARELO]' if o in AMA else '') for o in inc) or '—',
        len(excl), ', '.join(opname(o) for o in excl) or '—',
        '; '.join('%s (%s)' % (opname(o), ', '.join(x for x in USERS[o])) for o in shared) or '—'))
w('')
inc_tot = B - A
w('Juntos, os %d arquivos de fora trazem %d opcodes a mais (é a diferença B − A, seção 3). Os três compartilham as formas com índice explícito `iload`/`aload`/`istore`/`astore` (variáveis locais de índice ≥ 4, que não têm forma curta `_0`..`_3`). `vetor2` e `vetor_8` acrescentam os acessos a arrays de int/byte/char/short (e `vetor2` também long/double), `fconst_2` e `dup2`; `Belote` acrescenta `pop`, `putstatic`, `istore_0` e `if_icmple`.' % (len(FORA), len(inc_tot)))
w('')

# comparacao de regras
w('### 2.4 Comparação entre as regras')
w('')
w('| Regra | Mínimo de opcodes | Seleção vencedora (arquivos fora) | Arquivos cobertos | Métodos de biblioteca | Nº de seleções empatadas | Listas de opcodes distintas no empate |')
w('|---|---|---|---|---|---|---|')
for nome, best, mn, emp, un in [('R1', R1emp[0], R1min, R1emp, R1un), ('R2 (só programas, ADOTADA)', R2emp[0], R2min, R2emp, R2un), ('R0 (isolado, sem dependências)', R0emp[0], R0min, R0emp, R0un)]:
    fora = [c for c in FILES if c not in best['arquivos']]
    w('| %s | %d | %s | %d | %d | %d | %d |' % (nome, mn, fnames(fora), best['n_arquivos'], best['n_lib_metodos'], len(emp), len(un)))
w('')
R2best = R2emp[0]
same12 = (R2best['ops'] == A)
if same12:
    w('As regras R1 e R2 dão **a mesma lista A**.')
else:
    w('As regras R1 e R2 **diferem**. Na R2 a melhor escolha é rodar os programas %s, que cobrem %d arquivos com %d opcodes.' % (
        fnames(R2best['mains']), R2best['n_arquivos'], R2best['n_ops']))
    w('')
    w('- Opcodes na R2 que não estão na A (R1): %s.' % (', '.join(opname(o) for o in sorted(R2best['ops'] - A)) or '—'))
    w('- Opcodes na A (R1) que não estão na R2: %s.' % (', '.join(opname(o) for o in sorted(A - R2best['ops'])) or '—'))
    w('')
    w('Lista completa da R2 (%d opcodes):' % R2best['n_ops'])
    w('')
    w(lista_por_cat(R2best['ops']))
    w('')
    lm2 = R2best['lib_metodos']
    _novos = sorted(lm2 - BEST['lib_metodos'])
    w('Métodos de biblioteca na R2 (%d): %s. Em relação à A (R1), a R2 dispensa %s%s.' % (
        len(lm2), ', '.join('`%s`' % x for x in sorted(lm2)),
        ', '.join('`%s`' % x for x in sorted(BEST['lib_metodos'] - lm2)) or 'nenhum método',
        (' e passa a exigir ' + ', '.join('`%s`' % x for x in _novos)) if _novos else ' e não exige nenhum método novo'))
    w('')
    w('Leitura prática: a A (R1) conta `Carta` e `Jogador` como cobertas sem que nenhum programa da seleção execute o código delas (só `Belote` as usa, e `Belote` está fora). A R2 custa %d opcode a mais, mas tudo o que ela cobre roda de fato, e ela dispensa a simulação de `StringBuffer`. Se o professor contar só o que é executado a partir de um `main`, a lista da R2 é a escolha segura.' % (R2min - R1min))
    w('')
    w('Empates da R2 com %d opcodes:' % R2min)
    w('')
    w('| # | Programas (main) escolhidos | Arquivos cobertos | Fora | Métodos de biblioteca |')
    w('|---|---|---|---|---|')
    for i, r in enumerate(R2emp, 1):
        fora = [c for c in FILES if c not in r['arquivos']]
        w('| %d | %s | %d | %s | %d |' % (i, fnames(r['mains']), r['n_arquivos'], fnames(fora), r['n_lib_metodos']))
    w('')
META_P = math.ceil(0.8 * len(MAINS) - 1e-9)
RP = []
for k in range(META_P, len(MAINS) + 1):
    for P in itertools.combinations(MAINS, k):
        cov = union(CLO[m] for m in P)
        r = avalia(cov); r['mains'] = sorted(P, key=FILES.index)
        RP.append(r)
RP.sort(key=chave)
RPmin = RP[0]['n_ops']
RPemp = [r for r in RP if r['n_ops'] == RPmin]
w(('Observação: a solução da R2 executa %d dos %d programas com `main` (%.1f%%). Se a meta de 80%% fosse contada sobre os programas, e não sobre os arquivos, seriam ⌈0,8 × %d⌉ = ⌈%.1f⌉ = %d programas; o mínimo nesse caso é **%d opcodes** (%s), deixando de fora %s. Essa variante não foi pedida e fica só como alerta.' % (
    len(R2best['mains']), len(MAINS), 100.0 * len(R2best['mains']) / len(MAINS), len(MAINS), 0.8 * len(MAINS), META_P, RPmin,
    'solução única' if len(RPemp) == 1 else '%d empates' % len(RPemp),
    ' ou '.join(fnames([m for m in MAINS if m not in r['mains']]) for r in RPemp))).replace('78.6%', '78,6%').replace('11.2', '11,2'))
w('')
if R0emp[0]['ops'] == A:
    w('A R0 (sem dependências) chega à mesma lista A.')
else:
    w('A R0 (sem dependências) chega a %d opcodes, mas a seleção não é executável: %s.' % (R0min, ', '.join(
        '`%s` exige %s' % (c, fnames(sorted(DEPS[c] - set(R0emp[0]['arquivos']), key=FILES.index))) for c in R0emp[0]['arquivos'] if DEPS[c] - set(R0emp[0]['arquivos']))))
w('')

# --- 3. B
w('## 3. B) Lista 100%%: união dos 19 arquivos válidos (%d opcodes)' % len(B))
w('')
w(lista_por_cat(B))
w('')
w('Contagem por categoria: ' + ', '.join('%s %d' % (cat, sum(1 for o in B if OPT[o]['cat'] == cat)) for cat in CATS) + '. **Total: %d** (%d creme/branco + %d amarelos: %s).' % (
    len(B), len(B - AMA), len(B & AMA), ', '.join(opname(o) for o in sorted(B & AMA))))
w('')
w('**Incremento B − A (%d opcodes)**, com os arquivos que usam cada um:' % len(inc_tot))
w('')
w('| Opcode | Categoria | Amarelo? | Usado em |')
w('|---|---|---|---|')
for o in sorted(inc_tot):
    w('| %s | %s | %s | %s |' % (opname(o), OPT[o]['cat'], 'sim' if o in AMA else 'não', fnames(USERS[o])))
w('')

# --- 4. C
w('## 4. C) Restante para a JVM Java 8 completa (%d opcodes)' % len(C))
w('')
w('Universo: as 202 instruções da JVMS SE 8 (`0x00`–`0xC9`, incluindo `0xBA invokedynamic`), menos os 14 amarelos (`0x57`–`0x5F`, `0xBF`–`0xC3`); os 3 vermelhos (`0xCA`, `0xFE`, `0xFF`) já ficam fora da faixa. Isso dá 202 − 14 = **188** (187 creme/branco + `invokedynamic`). C = esse universo menos a lista B.')
w('')
w(lista_por_cat(C, marcar_amarelo=False))
w('')
w(tabela_cat(C))
w('')
w('**Conferência**: |B sem amarelos| + |C| = %d + %d = **%d** = 188 (187 creme/branco + `invokedynamic`): confere.' % (len(B - AMA), len(C), len(B - AMA) + len(C)))
w('')
w('Os %d amarelos que os exemplos usam (%s) ficam fora dessa conta. Somados, a implementação completa para rodar todos os exemplos e cobrir o Java 8 é %d + %d = %d opcodes (188 + %d amarelos).' % (
    len(B & AMA), ', '.join(opname(o) for o in sorted(B & AMA)), len(B), len(C), len(B) + len(C), len(B & AMA)))
w('')

# --- 5. D
LM_A, LF_A, LC_A = lib_of(ESCOLHIDOS)
LM_T, LF_T, LC_T = lib_of(FILES)
w('## 5. D) Métodos e campos da API Java a simular')
w('')
w('Só `java/lang/Object` pode vir da API. `invokespecial java/lang/Object.<init>:()V` aparece em todos os construtores (permitido, não precisa simular). Também conto as constantes `String` carregadas por `ldc` (exigem uma representação de `java/lang/String`).')
w('')
w('### 5.1 Por arquivo')
w('')
w('| Arquivo | Na seleção A? | Métodos a simular | Campos | Classes da API (instrução) | `ldc` de String |')
w('|---|---|---|---|---|---|')
for c in FILES:
    w('| `%s` | %s | %s | %s | %s | %d |' % (c, 'sim' if c in ESCOLHIDOS else '**não**',
                                        '<br>'.join('`%s`' % x for x in sorted(LIBM[c])) or '—',
                                        '<br>'.join('`%s`' % x for x in sorted(LIBF[c])) or '—',
                                        '<br>'.join('`%s`' % x for x in sorted(LIBC[c])) or '—',
                                        LDCSTR[c]))
w('')


def bloco_lib(titulo, lm, lf, lc, conj):
    w('### %s' % titulo)
    w('')
    w('**Métodos (%d)**:' % len(lm))
    w('')
    for x in sorted(lm):
        quem = [c for c in conj if x in LIBM[c]]
        w('- `%s`: %s' % (x, fnames(quem)))
    w('')
    w('**Campos (%d)**:' % len(lf))
    w('')
    for x in sorted(lf):
        quem = [c for c in conj if x in LIBF[c]]
        w('- `%s`: %s' % (x, fnames(quem)))
    w('')
    w('**Classes da API citadas por instrução (%d)**:' % len(lc))
    w('')
    for x in sorted(lc):
        quem = [c for c in conj if x in LIBC[c]]
        w('- `%s`: %s' % (x, fnames(quem)))
    w('')
    s = [c for c in conj if LDCSTR[c]]
    w('**Constantes String via `ldc`**: %d ocorrências em %s.' % (sum(LDCSTR[c] for c in conj), fnames(s)))
    w('')


bloco_lib('5.2 Total da seleção A (%d arquivos)' % len(ESCOLHIDOS), LM_A, LF_A, LC_A, ESCOLHIDOS)
bloco_lib('5.3 Total dos 19 arquivos', LM_T, LF_T, LC_T, FILES)
w('**Diferença total − A**: métodos %s; campos %s; classes %s.' % (
    ', '.join('`%s`' % x for x in sorted(LM_T - LM_A)) or '—',
    ', '.join('`%s`' % x for x in sorted(LF_T - LF_A)) or '—',
    ', '.join('`%s`' % x for x in sorted(LC_T - LC_A)) or '—'))
w('')
w('Não há `java/util/Scanner`, `StringBuilder`, `Math` nem entrada de dados nos exemplos. A concatenação de String só aparece em `method_test` (major 46), que usa `StringBuffer`; código Java 8 novo que concatene strings vai gerar `java/lang/StringBuilder`.')
w('')

# --- 6. E
w('## 6. E) Tabela por arquivo')
w('')
w('| Arquivo | main? | major | Métodos (com Code) | Instruções | Opcodes distintos | Amarelos usados | Classes de exemplo referenciadas (diretas) | Métodos de biblioteca a simular | Exceções? | Na seleção A? |')
w('|---|---|---|---|---|---|---|---|---|---|---|')
for c in FILES:
    v = E[c]
    am = sorted(OPS[c] & AMA)
    w('| `%s` | %s | %d | %d (%d) | %d | %d | %s | %s | %d: %s | %s | %s |' % (
        v['arquivo'], 'sim' if v['tem_main'] else 'não', v['major'], v['n_metodos_total'], v['n_metodos_com_code'],
        v['n_instrucoes'], len(OPS[c]), ', '.join(opname(o) for o in am) or '—',
        fnames(sorted(DEPS[c], key=FILES.index)), len(LIBM[c]),
        ', '.join('`%s`' % pretty(x) for x in sorted(LIBM[c])) or '—',
        'sim' if v['usa_excecoes'] else 'não', 'sim' if c in ESCOLHIDOS else '**não**'))
w('| `cafebabe.class` | — | — | — | — | — | — | — | — | — | excluído (magic `0x4D5A9000`) |')
w('| **Total (19 válidos)** | %d | | %d (%d) | **%d** | %d (união) | %d | | %d (união) | 0 | %d |' % (
    len(MAINS), tot_met, tot_met_code, tot_instr, len(B), len(B & AMA), len(LM_T), len(ESCOLHIDOS)))
w('')

# frequencia por opcode
w('### 6.1 Opcodes × arquivos (lista B)')
w('')
w('| Opcode | Categoria | Nº de arquivos | Ocorrências | Arquivos | Na A? |')
w('|---|---|---|---|---|---|')
for o in sorted(B):
    occ = sum(E[c]['opcode_freq'].get(o, 0) for c in FILES)
    w('| %s%s | %s | %d | %d | %s | %s |' % (opname(o), ' [AMARELO]' if o in AMA else '', OPT[o]['cat'], len(USERS[o]), occ,
                                         fnames(USERS[o]), 'sim' if o in A else '**não**'))
w('')
w('## 7. Arquivos gerados')
w('')
w('- `scripts/analise_opcodes/ANALISE_OPCODES.md` (este relatório)')
w('- `scripts/analise_opcodes/analise.json` (dados)')
w('- `scripts/analise_opcodes/classfile.py` (parser e desmontador)')
w('- `scripts/analise_opcodes/coleta.py` (coleta por arquivo e validação contra o javap)')
w('- `scripts/analise_opcodes/analise.py` (força bruta e geração do relatório)')
w('')

with open(os.path.join(HERE, 'ANALISE_OPCODES.md'), 'w', encoding='utf-8') as f:
    f.write('\n'.join(md))

# ---------------------------------------------------------------------------
# JSON
# ---------------------------------------------------------------------------

def opj(o):
    return {'hex': '0x%02X' % o, 'mnemonico': OPT[o]['mnem'], 'categoria': OPT[o]['cat'],
            'amarelo': o in AMA, 'status_pdf': OPT[o]['status']}


def r_json(r):
    d = {'arquivos': r['arquivos'], 'fora': [c for c in FILES if c not in r['arquivos']],
         'n_arquivos': r['n_arquivos'], 'n_opcodes': r['n_ops'],
         'n_lib_metodos': r['n_lib_metodos'], 'n_lib_campos': r['n_lib_campos'], 'n_lib_classes': r['n_lib_classes']}
    if 'mains' in r:
        d['mains'] = r['mains']
    return d


J = {
    'base': {'arquivos_lidos': 20, 'validos': len(FILES),
             'invalidos': [{'arquivo': a, 'motivo': m} for a, m in INV],
             'meta_80': {'conta': '0,8 * 19 = 15,2 -> ceil = 16', 'n': META},
             'total_instrucoes': tot_instr, 'total_metodos': tot_met, 'metodos_com_code': tot_met_code,
             'validacao_javap': 'todos os %d metodos com Code identicos (pc, mnemonico)' % tot_met_code},
    'regras': {
        'R1_adotada': 'subconjunto fechado por dependencias; classes sem main contam sozinhas (com o proprio fecho) ou via quem as usa',
        'R2_so_programas': 'so programas (main + fecho); classes sem main so via main coberta',
        'R0_isolado': 'opcodes proprios, ignorando dependencias (referencia)'},
    'combinacoes': {'R0': n_comb_R0, 'R1_fechadas': n_fechados, 'R2_subconjuntos_mains': n_comb_R2, 'R2_validas': len(R2)},
    'A': {'regra': 'R1', 'escolha': r_json(BEST), 'opcodes': [opj(o) for o in sorted(A)],
          'amarelos': [opj(o) for o in sorted(A & AMA)],
          'empates': [r_json(r) for r in R1emp],
          'arquivos_gratis_fora': gratis,
          'fora_detalhe': {c: {'traria_a_mais': [opj(o) for o in sorted(CLO_OPS[c] - A)],
                               'exclusivos': [opj(o) for o in sorted(OPS[c]) if USERS[o] == [c]]} for c in FORA}},
    'A_R2': {'escolha': r_json(R2best), 'opcodes': [opj(o) for o in sorted(R2best['ops'])],
             'empates': [r_json(r) for r in R2emp]},
    'A_R0': {'escolha': r_json(R0emp[0]), 'opcodes': [opj(o) for o in sorted(R0emp[0]['ops'])],
             'empates': [r_json(r) for r in R0emp]},
    'variante_80_programas': {'meta': META_P, 'min_opcodes': RPmin,
                              'empates': [r_json(r) for r in RPemp],
                              'opcodes': [opj(o) for o in sorted(RPemp[0]['ops'])]},
    'B': {'opcodes': [opj(o) for o in sorted(B)], 'n': len(B), 'n_sem_amarelos': len(B - AMA),
          'incremento_sobre_A': [dict(opj(o), usado_em=USERS[o]) for o in sorted(B - A)]},
    'C': {'opcodes': [opj(o) for o in sorted(C)], 'n': len(C),
          'conferencia': {'B_sem_amarelos': len(B - AMA), 'C': len(C), 'soma': len(B - AMA) + len(C), 'esperado': 188}},
    'D': {'por_arquivo': {c: {'metodos': sorted(LIBM[c]), 'campos': sorted(LIBF[c]), 'classes': sorted(LIBC[c]),
                              'object_permitido': sorted(OBJM[c]), 'ldc_strings': LDCSTR[c]} for c in FILES},
          'total_A': {'metodos': sorted(LM_A), 'campos': sorted(LF_A), 'classes': sorted(LC_A)},
          'total_19': {'metodos': sorted(LM_T), 'campos': sorted(LF_T), 'classes': sorted(LC_T)}},
    'E': [{'arquivo': E[c]['arquivo'], 'classe': c, 'tem_main': E[c]['tem_main'], 'major': E[c]['major'],
           'minor': E[c]['minor'], 'metodos': E[c]['n_metodos_total'], 'metodos_com_code': E[c]['n_metodos_com_code'],
           'instrucoes': E[c]['n_instrucoes'], 'opcodes_distintos': len(OPS[c]),
           'opcodes': [opj(o) for o in sorted(OPS[c])],
           'frequencia': {'0x%02X %s' % (o, OPT[o]['mnem']): n for o, n in sorted(E[c]['opcode_freq'].items())},
           'amarelos': [opj(o) for o in sorted(OPS[c] & AMA)],
           'deps_diretas': sorted(DEPS[c], key=FILES.index), 'fecho': sorted(CLO[c], key=FILES.index),
           'opcodes_fecho': len(CLO_OPS[c]), 'usado_por': USADO_POR[c],
           'usa_excecoes': E[c]['usa_excecoes'], 'metodos_bib': sorted(LIBM[c]), 'na_selecao_A': c in ESCOLHIDOS,
           'metodos_detalhe': [{'nome': m['nome'], 'desc': m['desc'], 'tem_code': m['code'], 'instrucoes': m['instrucoes']}
                               for m in E[c]['metodos']]}
          for c in FILES],
}
with open(os.path.join(HERE, 'analise.json'), 'w', encoding='utf-8') as f:
    json.dump(J, f, ensure_ascii=False, indent=1)

print(VALIDACAO_TXT)
print('R1 min', R1min, 'empates', len(R1emp), 'unioes', len(R1un), 'best fora', [c for c in FILES if c not in BEST['arquivos']])
print('R2 min', R2min, 'empates', len(R2emp), 'unioes', len(R2un), 'best fora', [c for c in FILES if c not in R2best['arquivos']])
print('R0 min', R0min, 'empates', len(R0emp), 'unioes', len(R0un), 'best fora', [c for c in FILES if c not in R0emp[0]['arquivos']])
print('VARIANTE P', META_P, RPmin, [[m for m in MAINS if m not in r['mains']] for r in RPemp], [r['n_lib_metodos'] for r in RPemp])
print('|A|', len(A), '|B|', len(B), '|C|', len(C), 'B-AMA', len(B - AMA))
