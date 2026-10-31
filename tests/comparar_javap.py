#!/usr/bin/env python3
"""Confere a saida do nosso leitor-exibidor (bin/jvm -e) com o javap do JDK.

Por que existe
--------------
O formato da nossa saida (estilo jclasslib) nao e o do javap, entao um diff de texto nao serve.
Este script le as duas saidas, extrai os *valores* (indices e conteudo do constant pool, flags,
descritores, bytecode, tabelas de atributos) e compara valor a valor. O javap (JDK 21) e o
gabarito: as saidas dele ficam em tests/reference/javap/<arquivo>.txt, geradas por
tests/reference/gerar_referencias.sh com `javap -v -p -c -l -s -constants`.

Uso (sempre com `python3 -I`, a partir da raiz do repositorio)
----------------------------------------------------------------
    python3 -I tests/comparar_javap.py bin/jvm <arquivo.class> <javap.txt>
    python3 -I tests/comparar_javap.py bin/jvm --todos <dir_classes> <dir_javap>
    opcao -v (antes de bin/jvm): mostra todas as diferencas (o padrao e no maximo 15 por arquivo)

Com --todos, cada <dir_classes>/X.class e comparado com <dir_javap>/X.txt. Arquivos sem .txt
correspondente, ou cujo .txt nao tem "Constant pool:" (o javap falhou, caso de cafebabe.class), sao
ignorados e listados como "ignorado".

O que e comparado (cada diferenca cai numa categoria; as 4 primeiras viram colunas do relatorio)
-----------------------------------------------------------------------------------------------
  pool        indice, tipo e valor de cada entrada; constant_pool_count; a linha
              "(large numeric continued)" no slot seguinte a cada Long/Double; o texto de
              Integer/Long/Float/Double igual ao do javap (Float.toString/Double.toString do Java).
              Unica tolerancia: o javap corta os espacos no fim de cada linha, entao um Utf8 que
              termina em espaco (ex.: "Serie De Fibonacci: ") aparece sem eles no javap; o
              comparador aceita essa diferenca e a conta em "utf8_com_espaco_final".
  instrucoes  por metodo: max_stack, max_locals, sequencia (pc, mnemonico), operandos numericos,
              destinos de desvio (absoluto e coerencia com o relativo "(+n)"), casos de
              tableswitch/lookupswitch, tipo do newarray; ausencia de Code (metodo abstrato/nativo).
  indices     TODA ocorrencia "#n <...>" da nossa saida (pool, instrucoes, atributos) tem de mostrar
              exatamente a constante que o pool do javap tem no indice n (a menos dos espacos
              finais citados acima; a resolucao e feita aqui, a
              partir do pool do javap, e nao copiada da nossa saida); e o indice do pool de cada
              instrucao igual ao do javap.
  atributos   LineNumberTable, LocalVariableTable, LocalVariableTypeTable, exception_table,
              StackMapTable (frame_type, offset_delta, pc absoluto, locals, stack), Exceptions
              (throws), ConstantValue, SourceFile.
  classe      minor/major_version, access_flags, this_class, super_class, contagens; declaracao
              da classe e a secao INTERFACES (nomes, na ordem); nome+flags+descritor de campos e
              metodos; linha "declaracao (Java)" igual a declaracao do javap, descontada a palavra
              "default" que o javap deduz para metodos nao abstratos de interface (nao e flag). Quando o membro tem Signature (genericos) ou e varargs, o javap mostra
              a forma generica/"...", que o exibidor nao reconstitui: conta so como "nao comparada".
              O indice #0 so e aceito nos campos em que a JVMS permite 0 (catch_type,
              super_class, outer_class_info_index, inner_name_index, EnclosingMethod.method_index,
              MethodParameters.name_index), com o texto que o exibidor da ao 0.
Tambem falha se o exibidor sair com codigo != 0 ou escrever algo no stderr.

Saida: uma linha "PASSOU"/"FALHOU" por arquivo com as contagens comparadas e, para --todos, um
resumo. Codigo de saida: 0 se todos passaram, 1 se algum falhou, 2 em erro de uso.
"""
import os
import re
import struct
import subprocess
import sys

CATEGORIAS = ('pool', 'instrucoes', 'indices', 'atributos', 'classe')
MAX_DIFS_PADRAO = 15
REF_KIND = {1: 'REF_getField', 2: 'REF_getStatic', 3: 'REF_putField', 4: 'REF_putStatic',
            5: 'REF_invokeVirtual', 6: 'REF_invokeStatic', 7: 'REF_invokeSpecial',
            8: 'REF_newInvokeSpecial', 9: 'REF_invokeInterface'}
NUM_CP = re.compile(r'#(\d+)')
# Contextos em que o indice 0 e permitido pela JVMS e o texto que o exibidor mostra para ele.
ZERO_PERMITIDO = {
    'catch_type': 'any',
    'super_class': 'nenhuma (so java/lang/Object)',
    'outer_class_info_index': 'nenhuma (classe local, anonima ou de topo)',
    'inner_name_index': 'anonima',
    'method_index': 'nenhum (nao esta dentro de um metodo)',
    'name_index:': 'sem nome',  # MethodParameters
}
# Palavra que o javap deduz (metodo nao abstrato de interface) e que nao e uma flag do .class.
PALAVRAS_SO_JAVAP = ('default ',)
ESCAPES = {'n': '\n', 't': '\t', 'r': '\r', 'b': '\b', 'f': '\f', '\\': '\\', '"': '"', "'": "'"}


# ----------------------------------------------------------------------------- utilitarios

def bits_f32(texto):
    """Bits IEEE 754 de um float escrito em decimal (NaN/Infinity aceitos)."""
    return struct.unpack('<I', struct.pack('<f', float(texto)))[0]


def bits_f64(texto):
    return struct.unpack('<Q', struct.pack('<d', float(texto)))[0]


def desescapar(s):
    r"""Desfaz \n \t \r \b \f \\ \" \' e \uXXXX (formato do javap e do nosso exibidor)."""
    out = []
    i = 0
    while i < len(s):
        c = s[i]
        if c == '\\' and i + 1 < len(s):
            n = s[i + 1]
            if n == 'u' and re.match(r'[0-9a-fA-F]{4}$', s[i + 2:i + 6]):
                out.append(chr(int(s[i + 2:i + 6], 16)))
                i += 6
                continue
            if n in ESCAPES:
                out.append(ESCAPES[n])
                i += 2
                continue
        out.append(c)
        i += 1
    return ''.join(out)


def escapar_como_exibidor(s):
    """Escape que o exibidor usa dentro de <...> (escaparTexto(texto, false) em formatacao.cpp)."""
    tab = {'\n': '\\n', '\t': '\\t', '\r': '\\r', '\b': '\\b', '\f': '\\f', '\\': '\\\\'}
    out = []
    for c in s:
        o = ord(c)
        if c in tab:
            out.append(tab[c])
        elif o < 0x20 or o == 0x7F or 0x80 <= o <= 0x9F:
            out.append('\\u%04X' % o)
        else:
            out.append(c)
    return ''.join(out)


def novo_membro():
    return {'nome': None, 'desc': None, 'decl': None, 'code': None, 'lnt': [], 'lvt': [], 'lvtt': [],
            'smt': [], 'cv': None, 'flags': None, 'stack': None, 'locals': None, 'exc': [],
            'throws': [], 'erro': None, 'signature': False}


# ----------------------------------------------------------------------------- javap

def ler_javap(texto):
    """Extrai do `javap -v` os valores comparados (ver docstring do modulo)."""
    linhas = texto.split('\n')
    r = {'pool': {}, 'pool_texto': {}, 'metodos': [], 'campos': [], 'classe': {}}
    for k, l in enumerate(linhas):
        if l.startswith('{'):
            break
        if l.startswith('  minor version:') and k > 0:
            r['classe']['decl'] = linhas[k - 1].strip()  # "public class X implements Y"
        if l.startswith('Signature: #'):
            r['classe']['signature'] = True
        m = re.match(r'^\s+flags: \((0x[0-9a-fA-F]+)\)', l)
        if m and 'flags' not in r['classe']:
            r['classe']['flags'] = int(m.group(1), 16)
        m = re.match(r'^\s+(minor|major) version: (\d+)', l)
        if m:
            r['classe'][m.group(1)] = int(m.group(2))
        m = re.match(r'^\s+this_class: #(\d+)', l)
        if m:
            r['classe']['this'] = int(m.group(1))
        m = re.match(r'^\s+super_class: #(\d+)', l)
        if m:
            r['classe']['super'] = int(m.group(1))
        m = re.match(r'^\s+interfaces: (\d+), fields: (\d+), methods: (\d+), attributes: (\d+)', l)
        if m:
            r['classe']['contagens'] = tuple(int(x) for x in m.groups())
    for l in linhas:
        m = re.match(r'^SourceFile: "(.*)"$', l)
        if m:
            r['classe']['sourcefile'] = m.group(1)

    # constant pool: "  #12 = Tipo               valor   // comentario" (tipo alinhado em 19 colunas)
    for l in linhas:
        m = re.match(r'^(\s*#(\d+) = )(\S+)', l)
        if not m:
            continue
        idx = int(m.group(2))
        tipo = m.group(3)
        bruto = l[len(m.group(1)) + 19:] if len(l) > len(m.group(1)) + 19 else ''
        if tipo == 'Utf8':
            r['pool'][idx] = ('Utf8', desescapar(bruto))
            continue
        valor = bruto.split('//')[0].strip()
        r['pool_texto'][idx] = valor
        if tipo == 'Integer':
            r['pool'][idx] = ('Integer', int(valor))
        elif tipo == 'Long':
            r['pool'][idx] = ('Long', int(valor.rstrip('l')))
        elif tipo == 'Float':
            r['pool'][idx] = ('Float', bits_f32(valor.rstrip('f')))
        elif tipo == 'Double':
            r['pool'][idx] = ('Double', bits_f64(valor.rstrip('d')))
        elif tipo in ('Class', 'String', 'MethodType'):
            r['pool'][idx] = (tipo, int(valor.lstrip('#')))
        elif tipo in ('Fieldref', 'Methodref', 'InterfaceMethodref'):
            a, b = valor.split('.')
            r['pool'][idx] = (tipo, int(a.lstrip('#')), int(b.lstrip('#')))
        elif tipo in ('NameAndType', 'MethodHandle', 'InvokeDynamic'):
            a, b = valor.split(':')
            r['pool'][idx] = (tipo, int(a.lstrip('#')), int(b.lstrip('#')))
        else:
            r['pool'][idx] = (tipo, valor)

    # membros (fields e methods), depois da linha "{"
    i = 0
    while i < len(linhas) and not linhas[i].startswith('{'):
        i += 1
    membro = None
    secao = None
    casos = None
    while i < len(linhas):
        l = linhas[i]
        m = re.match(r'^    descriptor: (.*)$', l)
        if m:
            membro = novo_membro()
            membro['desc'] = m.group(1)
            membro['decl'] = linhas[i - 1].strip()
            (r['metodos'] if membro['desc'].startswith('(') else r['campos']).append(membro)
            secao = None
            i += 1
            continue
        if membro is None:
            i += 1
            continue
        m = re.match(r'^    flags: \((0x[0-9a-fA-F]+)\)', l)
        if m:
            membro['flags'] = int(m.group(1), 16)
        m = re.match(r'^    ConstantValue: (\w+) (.*)$', l)
        if m:
            membro['cv'] = (m.group(1), m.group(2))
        if re.match(r'^    Code:', l):
            membro['code'] = []
            secao = 'code'
        elif re.match(r'^      LineNumberTable:', l):
            secao = 'lnt'
        elif re.match(r'^      LocalVariableTable:', l):
            secao = 'lvt'
        elif re.match(r'^      LocalVariableTypeTable:', l):
            secao = 'lvtt'
        elif re.match(r'^      StackMapTable:', l):
            secao = 'smt'
        elif re.match(r'^      Exception table:', l):
            secao = 'exc'
        elif re.match(r'^    Exceptions:', l):
            secao = 'throws'
        elif re.match(r'^    Signature: #', l):
            membro['signature'] = True
            secao = None
        elif re.match(r'^    [A-Z]\w*:', l):
            secao = None
        m = re.match(r'^      stack=(\d+), locals=(\d+)', l)
        if m:
            membro['stack'] = int(m.group(1))
            membro['locals'] = int(m.group(2))
        if secao == 'code':
            if casos is not None:
                ms = re.match(r'^\s+(-?\d+|default): (-?\d+)$', l)
                if ms:
                    casos.append((ms.group(1), int(ms.group(2))))
                    i += 1
                    continue
                if l.strip() == '}':
                    casos = None
                    i += 1
                    continue
            mi = re.match(r'^\s+(\d+): ([a-z][a-z0-9_]*)\b(.*)$', l)
            if mi:
                mnem = mi.group(2)
                resto = mi.group(3).split('//')[0].strip()
                ins = {'pc': int(mi.group(1)), 'mnem': mnem, 'cp': None, 'ops': [], 'casos': None}
                mc = NUM_CP.search(resto)
                if mc:
                    ins['cp'] = int(mc.group(1))
                    ins['ops'] = [int(x) for x in re.findall(r'-?\d+', resto[mc.end():])]
                elif mnem in ('tableswitch', 'lookupswitch'):
                    ins['casos'] = []
                    casos = ins['casos']
                elif mnem == 'newarray':
                    ins['ops'] = [resto.strip()]
                else:
                    ins['ops'] = [int(x) for x in re.findall(r'-?\d+', resto)]
                if mnem == 'invokedynamic':
                    ins['ops'] = []  # o javap mostra os 2 bytes zero; o exibidor so avisa se nao forem 0
                membro['code'].append(ins)
        elif secao == 'lnt':
            m = re.match(r'^\s+line (\d+): (\d+)$', l)
            if m:
                membro['lnt'].append((int(m.group(2)), int(m.group(1))))
        elif secao in ('lvt', 'lvtt'):
            m = re.match(r'^\s+(\d+)\s+(\d+)\s+(\d+)\s+(\S+)\s+(\S+)$', l)
            if m:
                membro[secao].append((int(m.group(1)), int(m.group(2)), int(m.group(3)),
                                      m.group(4), m.group(5)))
        elif secao == 'exc':
            m = re.match(r'^\s+(\d+)\s+(\d+)\s+(\d+)\s+(.*)$', l)
            if m:
                tipo = m.group(4).strip()
                if tipo.startswith('Class '):
                    tipo = tipo[6:]
                membro['exc'].append((int(m.group(1)), int(m.group(2)), int(m.group(3)), tipo))
        elif secao == 'throws':
            m = re.match(r'^\s+throws (.*)$', l)
            if m:
                membro['throws'] = [x.strip().replace('.', '/') for x in m.group(1).split(',')]
        elif secao == 'smt':
            m = re.match(r'^\s+frame_type = (\d+)', l)
            if m:
                membro['smt'].append({'ft': int(m.group(1)), 'delta': None, 'locals': None, 'stack': None})
            m = re.match(r'^\s+offset_delta = (\d+)', l)
            if m:
                membro['smt'][-1]['delta'] = int(m.group(1))
            m = re.match(r'^\s+(locals|stack) = \[(.*)\]$', l)
            if m:
                itens = [x.strip() for x in m.group(2).split(',') if x.strip()]
                norm = []
                for x in itens:
                    mm = re.match(r'class "?(.*?)"?$', x)
                    norm.append(('class', mm.group(1)) if mm and x.startswith('class') else (x,))
                membro['smt'][-1][m.group(1)] = norm
        i += 1
    return r


def resolver_javap(pool, idx, textos, prof=0):
    """Texto que o exibidor deve mostrar em "#idx <...>", calculado a partir do pool do javap."""
    if idx not in pool or prof > 4:
        return None
    e = pool[idx]
    t = e[0]

    def sub(k):
        return resolver_javap(pool, k, textos, prof + 1)
    if t == 'Utf8':
        return escapar_como_exibidor(e[1])
    if t == 'Integer':
        return str(e[1])
    if t == 'Long':
        return str(e[1])
    if t == 'Float':
        return textos[idx][:-1]  # "0.33333334f" -> Float.toString do Java
    if t == 'Double':
        return textos[idx][:-1]
    if t in ('Class', 'String', 'MethodType'):
        return sub(e[1])
    if t == 'NameAndType':
        return '%s : %s' % (sub(e[1]), sub(e[2]))
    if t in ('Fieldref', 'Methodref', 'InterfaceMethodref'):
        nt = pool.get(e[2])
        if nt is None:
            return None
        return '%s.%s : %s' % (sub(e[1]), sub(nt[1]), sub(nt[2]))
    if t == 'MethodHandle':
        return '%s %s' % (REF_KIND.get(e[1], '?'), sub(e[2]))
    if t == 'InvokeDynamic':
        return 'bootstrap[%d] %s' % (e[1], sub(e[2]))
    return None


# ----------------------------------------------------------------------------- nossa saida

def ler_nosso(texto):
    """Extrai da saida do bin/jvm -e os mesmos valores que ler_javap()."""
    linhas = texto.split('\n')
    r = {'pool': {}, 'continuacoes': set(), 'metodos': [], 'campos': [], 'classe': {}}
    secao = None
    entrada = None
    membro = None
    bloco = None  # code, lnt, lvt, lvtt, smt, exc, throws
    ultima_ins = None
    frame = None
    lista_verif = None
    for l in linhas:
        if re.match(r'^ (INFORMACOES GERAIS|CONSTANT POOL|INTERFACES|FIELDS|METHODS|ATTRIBUTES)', l):
            secao = l.split()[0]
            membro = None
            bloco = None
            continue
        if secao == 'INFORMACOES':
            m = re.match(r'^  (\w+)(?: \(Java\))?\s+: (.*)$', l)
            if m:
                k, v = m.groups()
                if k == 'access_flags':
                    r['classe']['flags'] = int(v.split()[0], 16)
                elif k in ('minor_version', 'major_version'):
                    r['classe'][k.split('_')[0]] = int(v.split()[0])
                elif k == 'this_class':
                    r['classe']['this'] = int(NUM_CP.search(v).group(1))
                elif k == 'super_class':
                    r['classe']['super'] = int(NUM_CP.search(v).group(1))
                elif k in ('interfaces_count', 'fields_count', 'methods_count', 'attributes_count'):
                    r['classe'].setdefault('cont', {})[k] = int(v)
                elif k == 'constant_pool_count':
                    r['classe']['cp_count'] = int(v)
                elif k == 'declaracao':
                    r['classe']['decl'] = l.split(': ', 1)[1]
        elif secao == 'INTERFACES':
            m = re.match(r'^  \[\d+\] #\d+ <(.*)>$', l)
            if m:
                r['classe'].setdefault('interfaces', []).append(m.group(1))
        elif secao == 'CONSTANT':
            m = re.match(r'^\s+\[\s*(\d+)\] (?:CONSTANT_(\w+)_info|(\(large numeric continued\)))', l)
            if m:
                idx = int(m.group(1))
                if m.group(3):
                    r['continuacoes'].add(idx)
                    entrada = None
                else:
                    entrada = {'tipo': m.group(2), 'campos': {}}
                    r['pool'][idx] = entrada
            else:
                m = re.match(r'^\s+(\w+)\s+: (.*)$', l)
                if m and entrada is not None:
                    entrada['campos'][m.group(1)] = m.group(2)
        elif secao in ('FIELDS', 'METHODS'):
            m = re.match(r'^  \[(\d+)\] (\S+) (\S+)$', l)
            if m:
                membro = novo_membro()
                membro['nome'] = m.group(2)
                membro['desc'] = m.group(3)
                (r['metodos'] if secao == 'METHODS' else r['campos']).append(membro)
                bloco = None
                continue
            if membro is None:
                continue
            m = re.match(r'^        access_flags\s+: (0x[0-9A-F]+)', l)
            if m:
                membro['flags'] = int(m.group(1), 16)
            m = re.match(r'^        declaracao \(Java\) : (.*)$', l)
            if m:
                membro['decl'] = m.group(1)
            m = re.match(r'^\s+constantvalue_index\s+: #(\d+) <(.*)>$', l)
            if m:
                membro['cv'] = (int(m.group(1)), m.group(2))
            m = re.match(r'^\s+max_stack\s+: (\d+)', l)
            if m:
                membro['stack'] = int(m.group(1))
            m = re.match(r'^\s+max_locals\s+: (\d+)', l)
            if m:
                membro['locals'] = int(m.group(1))
            if re.match(r'^\s+bytecode:$', l):
                membro['code'] = []
                bloco = 'code'
                continue
            cabecalho_attr = re.match(r'^\s+\[\d+\] ([A-Z]\w*)$', l)
            if cabecalho_attr:
                lista_verif = None
                nome_attr = cabecalho_attr.group(1)
                bloco = {'LineNumberTable': 'lnt', 'LocalVariableTable': 'lvt',
                         'LocalVariableTypeTable': 'lvtt', 'StackMapTable': 'smt',
                         'Exceptions': 'throws'}.get(nome_attr)
                continue
            if re.match(r'^\s+exception_table_length\s+:', l):
                bloco = 'exc'
            if bloco == 'code':
                mi = re.match(r'^\s+(\d+): ([a-z][a-z0-9_]*)\b(.*)$', l)
                if mi:
                    pc = int(mi.group(1))
                    mnem = mi.group(2)
                    resto = mi.group(3).strip()
                    ins = {'pc': pc, 'mnem': mnem, 'cp': None, 'ops': [], 'casos': None, 'texto': resto,
                           'rel': []}
                    sem_res = re.sub(r'<.*>', '', resto)
                    for alvo, rel in re.findall(r'(-?\d+) \(([+-]\d+)\)', sem_res):
                        ins['rel'].append((int(alvo), int(rel)))
                    if mnem == 'wide':
                        ins['mnem'] = resto.split()[0] + '_w'
                        ins['ops'] = [int(x) for x in re.findall(r'-?\d+', resto)]
                    else:
                        mc = NUM_CP.search(sem_res)
                        if mc:
                            ins['cp'] = int(mc.group(1))
                            ins['ops'] = [int(x) for x in re.findall(r'-?\d+', sem_res[mc.end():])]
                        elif mnem in ('tableswitch', 'lookupswitch'):
                            ins['casos'] = []
                        elif mnem == 'newarray':
                            ins['ops'] = [re.search(r'\((\w+)\)', resto).group(1)]
                        else:
                            sem_rel = re.sub(r'\([+-]\d+\)', '', resto)
                            ins['ops'] = [int(x) for x in re.findall(r'-?\d+', sem_rel)]
                    membro['code'].append(ins)
                    ultima_ins = ins
                else:
                    ms = re.match(r'^\s+(-?\d+|default): (-?\d+) \(([+-]\d+)\)', l)
                    if ms and ultima_ins is not None and ultima_ins['casos'] is not None:
                        ultima_ins['casos'].append((ms.group(1), int(ms.group(2))))
                        ultima_ins['rel'].append((int(ms.group(2)), int(ms.group(3))))
                    if re.search(r'<ERRO', l):
                        membro['erro'] = l.strip()
            elif bloco == 'lnt':
                m = re.match(r'^\s+\[\d+\]\s+(\d+)\s+(\d+)$', l)
                if m:
                    membro['lnt'].append((int(m.group(1)), int(m.group(2))))
            elif bloco in ('lvt', 'lvtt'):
                m = re.match(r'^\s+\[\d+\]\s+(\d+)\s+(\d+)\s+(\d+)\s+#\d+ <(.*?)>\s+#\d+ <(.*)>$', l)
                if m:
                    membro[bloco].append((int(m.group(1)), int(m.group(2)), int(m.group(3)),
                                          m.group(4), m.group(5)))
            elif bloco == 'exc':
                m = re.match(r'^\s+\[\d+\]\s+(\d+)\s+(\d+)\s+(\d+)\s+#\d+ <(.*)>$', l)
                if m:
                    membro['exc'].append((int(m.group(1)), int(m.group(2)), int(m.group(3)), m.group(4)))
            elif bloco == 'throws':
                m = re.match(r'^\s+\[\d+\] #\d+ <(.*)>$', l)
                if m:
                    membro['throws'].append(m.group(1))
            elif bloco == 'smt':
                m = re.match(r'^\s+\[\d+\] \w+ \(frame_type = (\d+)\)$', l)
                if m:
                    frame = {'ft': int(m.group(1)), 'delta': None, 'pc': None, 'locals': None, 'stack': None}
                    membro['smt'].append(frame)
                    lista_verif = None
                    continue
                m = re.match(r'^\s+offset_delta\s+: (\d+) \(pc (\d+)\)', l)
                if m:
                    frame['delta'] = int(m.group(1))
                    frame['pc'] = int(m.group(2))
                m = re.match(r'^\s+(locals|stack) \((\d+)\)', l)
                if m:
                    frame[m.group(1)] = []
                    lista_verif = frame[m.group(1)]
                    continue
                m = re.match(r'^\s+\[\d+\] (.*)$', l)
                if m and lista_verif is not None:
                    v = m.group(1)
                    mm = re.match(r'class #\d+ <(.*)>$', v)
                    lista_verif.append(('class', mm.group(1)) if mm else (v,))
        elif secao == 'ATTRIBUTES':
            m = re.match(r'^\s+sourcefile_index\s+: #\d+ <(.*)>$', l)
            if m:
                r['classe']['sourcefile'] = m.group(1)
    return r


def normalizar_pool_nosso(r):
    """Converte as entradas do nosso pool para as tuplas usadas por ler_javap()."""
    out = {}
    texto_num = {}
    for idx, e in r['pool'].items():
        t = e['tipo']
        c = e['campos']

        def ind(k):
            return int(NUM_CP.search(c[k]).group(1))
        if t == 'Utf8':
            v = c['bytes']
            out[idx] = ('Utf8', desescapar(v[1:-1]) if v.startswith('"') and v.endswith('"') else v)
        elif t == 'Integer':
            out[idx] = ('Integer', int(c['valor']))
        elif t == 'Long':
            out[idx] = ('Long', int(c['valor']))
        elif t == 'Float':
            out[idx] = ('Float', bits_f32(c['valor']))
        elif t == 'Double':
            out[idx] = ('Double', bits_f64(c['valor']))
        elif t == 'Class':
            out[idx] = ('Class', ind('name_index'))
        elif t == 'String':
            out[idx] = ('String', ind('string_index'))
        elif t == 'MethodType':
            out[idx] = ('MethodType', ind('descriptor_index'))
        elif t in ('Fieldref', 'Methodref', 'InterfaceMethodref'):
            out[idx] = (t, ind('class_index'), ind('name_and_type_index'))
        elif t == 'NameAndType':
            out[idx] = (t, ind('name_index'), ind('descriptor_index'))
        elif t == 'MethodHandle':
            out[idx] = (t, int(c['reference_kind'].split()[0]), ind('reference_index'))
        elif t == 'InvokeDynamic':
            out[idx] = (t, int(c['bootstrap_method_attr_index']), ind('name_and_type_index'))
        else:
            out[idx] = (t, None)
        if t in ('Integer', 'Long', 'Float', 'Double'):
            texto_num[idx] = c['valor']
    return out, texto_num


# ----------------------------------------------------------------------------- comparacao

def comparar(jvm, classe, javap_txt):
    """Roda `jvm -e classe` e compara com javap_txt. Devolve (lista de (categoria, msg), contagens)."""
    erros = []
    st = {'pool': 0, 'metodos': 0, 'campos': 0, 'ins': 0, 'cpops': 0, 'refs': 0, 'refs_zero': 0, 'decl_nao_comp': 0,
          'espacos_finais': 0}

    def erro(cat, msg):
        erros.append((cat, msg))
    try:
        saida = subprocess.run([jvm, '-e', classe], stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                               timeout=60)
    except subprocess.TimeoutExpired:
        return [('classe', 'timeout ao rodar o exibidor')], st
    if saida.returncode != 0:
        return [('classe', 'codigo de saida %d: %s' %
                 (saida.returncode, saida.stderr.decode('utf-8', 'replace').strip()))], st
    if saida.stderr:
        erro('classe', 'stderr nao vazio: %r' % saida.stderr[:200])
    texto_nosso = saida.stdout.decode('utf-8')
    nosso = ler_nosso(texto_nosso)
    with open(javap_txt, encoding='utf-8') as f:
        ref = ler_javap(f.read())

    # --- classe
    for k in ('minor', 'major', 'flags', 'this', 'super'):
        if ref['classe'].get(k) != nosso['classe'].get(k):
            erro('classe', '%s: javap=%r nosso=%r' % (k, ref['classe'].get(k), nosso['classe'].get(k)))
    if ref['classe'].get('sourcefile') != nosso['classe'].get('sourcefile'):
        erro('atributos', 'SourceFile: javap=%r nosso=%r' %
             (ref['classe'].get('sourcefile'), nosso['classe'].get('sourcefile')))
    decl_ref = ref['classe'].get('decl', '')
    if ref['classe'].get('signature') or '<' in decl_ref:
        st['decl_nao_comp'] += 1
    else:
        # lista de interfaces da secao INTERFACES x "implements ..." (ou "interface X extends ...")
        chave = ' extends ' if re.search(r'\binterface ', decl_ref) else ' implements '
        ifs_ref = decl_ref.split(chave, 1)[1].split(', ') if chave in decl_ref else []
        ifs_ref = [x.replace('.', '/') for x in ifs_ref]
        if ifs_ref != nosso['classe'].get('interfaces', []):
            erro('classe', 'secao INTERFACES: javap=%r nosso=%r' % (ifs_ref, nosso['classe'].get('interfaces', [])))
        decl_nossa = (nosso['classe'].get('decl') or '').replace(' extends java.lang.Object', '')
        if decl_ref != decl_nossa:
            erro('classe', 'declaracao da classe (inclui interfaces): javap=%r nosso=%r' %
                 (decl_ref, nosso['classe'].get('decl')))
    cont = nosso['classe'].get('cont', {})
    nc = tuple(cont.get(k) for k in ('interfaces_count', 'fields_count', 'methods_count', 'attributes_count'))
    if ref['classe'].get('contagens') != nc:
        erro('classe', 'contagens (interfaces, fields, methods, attributes): javap=%r nosso=%r' %
             (ref['classe'].get('contagens'), nc))

    # --- pool
    pn, texto_num = normalizar_pool_nosso(nosso)
    if set(pn) != set(ref['pool']):
        erro('pool', 'indices do pool diferem: so no javap=%s so no nosso=%s' %
             (sorted(set(ref['pool']) - set(pn)), sorted(set(pn) - set(ref['pool']))))
    for idx in sorted(ref['pool']):
        esperado = ref['pool'][idx]
        if idx not in pn:
            continue
        if esperado[0] == 'Utf8' and pn[idx][0] == 'Utf8' and pn[idx][1] != esperado[1] and \
                pn[idx][1].rstrip(' ') == esperado[1]:
            st['espacos_finais'] += 1  # o javap corta espacos no fim da linha; o .class tem o espaco
        elif pn[idx] != esperado:
            erro('pool', '#%d: javap=%r nosso=%r' % (idx, esperado, pn[idx]))
            continue
        if esperado[0] in ('Integer', 'Long', 'Float', 'Double'):
            txt_javap = ref['pool_texto'][idx]
            if esperado[0] != 'Integer':
                txt_javap = txt_javap[:-1]  # sufixo l/f/d
            if texto_num.get(idx) != txt_javap:
                erro('pool', '#%d %s: texto javap=%r nosso=%r' % (idx, esperado[0], txt_javap, texto_num.get(idx)))
                continue
        if esperado[0] in ('Long', 'Double') and (idx + 1) not in nosso['continuacoes']:
            erro('pool', '#%d: falta "(large numeric continued)" em #%d' % (idx, idx + 1))
            continue
        st['pool'] += 1
    maior = max(ref['pool']) if ref['pool'] else 0
    esperado_count = maior + (2 if ref['pool'].get(maior, ('',))[0] in ('Long', 'Double') else 1)
    if nosso['classe'].get('cp_count') != esperado_count:
        erro('pool', 'constant_pool_count: esperado %d nosso %r' % (esperado_count, nosso['classe'].get('cp_count')))

    # --- indices: toda referencia "#n <...>" da nossa saida
    for nlinha, l in enumerate(texto_nosso.split('\n'), 1):
        for m in re.finditer(r'#(\d+) <', l):
            n = int(m.group(1))
            if n == 0:
                # 0 so e valido em alguns campos (catch_type "any", outer_class_info_index ...)
                ok = any(campo in l[:m.start()] and l[m.end():].startswith(texto + '>')
                         for campo, texto in ZERO_PERMITIDO.items())
                if ok or re.match(r'^\s+\[\d+\]\s+\d+\s+\d+\s+\d+\s+#0 <any>$', l):
                    st['refs_zero'] += 1
                else:
                    erro('indices', 'linha %d: #0 fora de um campo que aceita 0: %s' % (nlinha, l.strip()))
                continue
            esp = resolver_javap(ref['pool'], n, ref['pool_texto'])
            if esp is None:
                erro('indices', 'linha %d: #%d nao existe no pool do javap: %s' % (nlinha, n, l.strip()))
            elif not re.match(r'#%d <%s *>' % (n, re.escape(esp)), l[m.start():]):
                erro('indices', 'linha %d: esperado "#%d <%s>", nosso: %s' % (nlinha, n, esp, l.strip()))
            else:
                st['refs'] += 1

    # --- campos e metodos
    def comparar_decl(a, b, oque):
        decl = re.sub(r' = .*;$|;$', '', a['decl'] or '')
        for p in PALAVRAS_SO_JAVAP:
            decl = decl.replace(p, '')
        if a['signature'] or '<' in decl or '...' in decl:
            st['decl_nao_comp'] += 1  # javap usou a Signature generica ou varargs
            return
        nossa = b['decl'] or ''
        if b['throws']:
            nossa += ' throws ' + ', '.join(x.replace('/', '.') for x in b['throws'])
        if b['decl'] is None or decl != nossa:
            erro('classe', '%s: declaracao javap=%r nosso=%r' % (oque, decl, b['decl']))

    if len(ref['campos']) != len(nosso['campos']):
        erro('classe', 'numero de campos: javap=%d nosso=%d' % (len(ref['campos']), len(nosso['campos'])))
    for a, b in zip(ref['campos'], nosso['campos']):
        st['campos'] += 1
        nome = '%s %s' % (b['nome'], b['desc'])
        if a['desc'] != b['desc'] or a['flags'] != b['flags']:
            erro('classe', 'campo %s: javap=%s/%r nosso=%s/%r' % (nome, a['desc'], a['flags'], b['desc'], b['flags']))
        comparar_decl(a, b, 'campo ' + nome)
        if a['cv'] is not None:
            tipo, val = a['cv']
            if b['cv'] is None:
                erro('atributos', 'campo %s: falta ConstantValue' % nome)
                continue
            nv = b['cv'][1]
            if tipo == 'double':
                ok = bits_f64(val.rstrip('d')) == bits_f64(nv) and val[:-1] == nv
            elif tipo == 'float':
                ok = bits_f32(val.rstrip('f')) == bits_f32(nv) and val[:-1] == nv
            elif tipo == 'long':
                ok = int(val.rstrip('l')) == int(nv)
            elif tipo == 'int':
                ok = int(val) == int(nv)
            else:  # String: javap mostra entre aspas e escapado
                ok = desescapar(val[1:-1] if val.startswith('"') else val) == desescapar(nv)
            if not ok:
                erro('atributos', 'ConstantValue de %s: javap=%r nosso=%r' % (nome, a['cv'], b['cv']))
        elif b['cv'] is not None:
            erro('atributos', 'campo %s: ConstantValue so no nosso' % nome)

    if len(ref['metodos']) != len(nosso['metodos']):
        erro('classe', 'numero de metodos: javap=%d nosso=%d' % (len(ref['metodos']), len(nosso['metodos'])))
    for a, b in zip(ref['metodos'], nosso['metodos']):
        nome = b['nome'] + b['desc']
        st['metodos'] += 1
        if a['desc'] != b['desc']:
            erro('classe', 'metodo %s: descritor javap=%s' % (nome, a['desc']))
        if a['flags'] != b['flags']:
            erro('classe', 'metodo %s: flags javap=%r nosso=%r' % (nome, a['flags'], b['flags']))
        if b['nome'] != '<clinit>':
            comparar_decl(a, b, 'metodo ' + nome)
        if a['throws'] != b['throws']:
            erro('atributos', 'metodo %s: Exceptions javap=%r nosso=%r' % (nome, a['throws'], b['throws']))
        if (a['code'] is None) != (b['code'] is None):
            erro('instrucoes', 'metodo %s: presenca de Code difere (javap: %s)' %
                 (nome, 'sem Code' if a['code'] is None else 'com Code'))
            continue
        if b['erro']:
            erro('instrucoes', 'metodo %s: %s' % (nome, b['erro']))
        if a['code'] is None:
            continue
        if (a['stack'], a['locals']) != (b['stack'], b['locals']):
            erro('instrucoes', 'metodo %s: max_stack/max_locals javap=%r nosso=%r' %
                 (nome, (a['stack'], a['locals']), (b['stack'], b['locals'])))
        sa = [(x['pc'], x['mnem']) for x in a['code']]
        sb = [(x['pc'], x['mnem']) for x in b['code']]
        if sa != sb:
            for k, (x, y) in enumerate(zip(sa, sb)):
                if x != y:
                    erro('instrucoes', 'metodo %s: instrucao %d javap=%r nosso=%r' % (nome, k, x, y))
                    break
            if len(sa) != len(sb):
                erro('instrucoes', 'metodo %s: %d instrucoes no javap, %d no nosso' % (nome, len(sa), len(sb)))
            continue
        for x, y in zip(a['code'], b['code']):
            st['ins'] += 1
            if x['cp'] != y['cp']:
                erro('indices', 'metodo %s pc %d %s: indice do pool javap=%r nosso=%r' %
                     (nome, x['pc'], x['mnem'], x['cp'], y['cp']))
            elif x['cp'] is not None:
                st['cpops'] += 1
            if x['ops'] != y['ops']:
                erro('instrucoes', 'metodo %s pc %d %s: operandos javap=%r nosso=%r (%s)' %
                     (nome, x['pc'], x['mnem'], x['ops'], y['ops'], y['texto']))
            if x['casos'] != y['casos']:
                erro('instrucoes', 'metodo %s pc %d %s: casos javap=%r nosso=%r' %
                     (nome, x['pc'], x['mnem'], x['casos'], y['casos']))
            for alvo, rel in y['rel']:
                if alvo != x['pc'] + rel:
                    erro('instrucoes', 'metodo %s pc %d %s: destino %d incoerente com o relativo %+d' %
                         (nome, x['pc'], x['mnem'], alvo, rel))
        for k, rotulo in (('lnt', 'LineNumberTable'), ('lvt', 'LocalVariableTable'),
                          ('lvtt', 'LocalVariableTypeTable'), ('exc', 'exception_table')):
            if a[k] != b[k]:
                erro('atributos', 'metodo %s: %s javap=%r nosso=%r' % (nome, rotulo, a[k], b[k]))
        if [f['ft'] for f in a['smt']] != [f['ft'] for f in b['smt']]:
            erro('atributos', 'metodo %s: StackMapTable frame_types javap=%r nosso=%r' %
                 (nome, [f['ft'] for f in a['smt']], [f['ft'] for f in b['smt']]))
            continue
        pc = -1
        for fa, fb in zip(a['smt'], b['smt']):
            ft = fa['ft']
            delta = fa['delta'] if fa['delta'] is not None else (ft if ft < 64 else ft - 64)
            pc = delta if pc < 0 else pc + delta + 1
            if (fb['delta'], fb['pc']) != (delta, pc):
                erro('atributos', 'metodo %s: frame %d offset_delta/pc esperado %r nosso %r' %
                     (nome, ft, (delta, pc), (fb['delta'], fb['pc'])))
            for k in ('locals', 'stack'):
                if fa[k] is not None and fa[k] != fb[k]:
                    erro('atributos', 'metodo %s: frame %d %s javap=%r nosso=%r' % (nome, ft, k, fa[k], fb[k]))
    return erros, st


def resumo_categorias(erros):
    cats = set(c for c, _ in erros)
    return ' '.join('%s=%s' % (c, 'FALHOU' if c in cats else 'ok') for c in CATEGORIAS)


def imprimir(nome, erros, st, max_difs):
    contagens = ('pool=%d campos=%d metodos=%d instrucoes=%d operandos_cp=%d refs=%d' %
                 (st['pool'], st['campos'], st['metodos'], st['ins'], st['cpops'], st['refs']))
    if st['refs_zero']:
        contagens += ' refs_zero=%d' % st['refs_zero']
    if st['espacos_finais']:
        contagens += ' utf8_com_espaco_final=%d' % st['espacos_finais']
    if st['decl_nao_comp']:
        contagens += ' declaracoes_nao_comparadas=%d' % st['decl_nao_comp']
    print('%-6s %s  %s  [%s]' % ('PASSOU' if not erros else 'FALHOU', nome, contagens, resumo_categorias(erros)))
    for cat, msg in (erros if max_difs is None else erros[:max_difs]):
        print('         (%s) %s' % (cat, msg))
    if max_difs is not None and len(erros) > max_difs:
        print('         ... mais %d diferencas (use -v)' % (len(erros) - max_difs))


def main(argv):
    max_difs = MAX_DIFS_PADRAO
    if argv and argv[0] == '-v':
        max_difs = None
        argv = argv[1:]
    if len(argv) == 4 and argv[1] == '--todos':
        jvm, dir_c, dir_j = argv[0], argv[2], argv[3]
        total = passou = 0
        soma = {}
        for nome in sorted(os.listdir(dir_c)):
            if not nome.endswith('.class'):
                continue
            jtxt = os.path.join(dir_j, nome[:-6] + '.txt')
            if not os.path.exists(jtxt):
                print('ignorado %s (sem %s)' % (nome, jtxt))
                continue
            with open(jtxt, encoding='utf-8', errors='replace') as f:
                if 'Constant pool:' not in f.read():
                    print('ignorado %s (o javap nao conseguiu ler o arquivo)' % nome)
                    continue
            total += 1
            erros, st = comparar(jvm, os.path.join(dir_c, nome), jtxt)
            for k, v in st.items():
                soma[k] = soma.get(k, 0) + v
            imprimir(nome, erros, st, max_difs)
            passou += 0 if erros else 1
        print('\n%d/%d arquivos identicos ao javap. Totais: pool=%d campos=%d metodos=%d instrucoes=%d '
              'operandos_cp=%d refs=%d' % (passou, total, soma.get('pool', 0), soma.get('campos', 0),
                                            soma.get('metodos', 0), soma.get('ins', 0), soma.get('cpops', 0),
                                            soma.get('refs', 0)))
        return 0 if total > 0 and passou == total else 1
    if len(argv) == 3:
        erros, st = comparar(argv[0], argv[1], argv[2])
        imprimir(os.path.basename(argv[1]), erros, st, max_difs)
        return 0 if not erros else 1
    sys.stderr.write(__doc__.split('Uso')[1].split('Com --todos')[0])
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
