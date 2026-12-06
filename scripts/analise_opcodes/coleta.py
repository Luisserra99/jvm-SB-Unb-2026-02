# -*- coding: utf-8 -*-
"""Etapa 1: le os 20 .class, desmonta, coleta dados por arquivo e valida contra o javap de referencia."""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from classfile import (load_opcode_table, parse_class, disassemble, member_ref, class_name,
                       u2_operand, utf8, ClassFormatError)

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
EXDIR = os.path.join(REPO, 'exemplos_leitor_bytecode')
JAVAP = os.path.join(REPO, 'tests', 'reference', 'javap')
MD = os.path.join(REPO, 'INSTRUCOES_JVM.md')

OPT, VERMELHOS, AMARELOS = load_opcode_table(MD)

ACC_STATIC = 0x0008
ACC_PUBLIC = 0x0001
ACC_INTERFACE = 0x0200


def elem_class(name):
    """'[[Ljava/lang/String;' -> 'java/lang/String'; '[I' -> None; 'Foo' -> 'Foo'."""
    if name.startswith('['):
        m = re.match(r'^\[+L(.+);$', name)
        return m.group(1) if m else None
    return name


def collect(path):
    data = open(path, 'rb').read()
    cf = parse_class(data)
    cp = cf['cp']
    res = {
        'arquivo': os.path.basename(path),
        'classe': cf['this_name'],
        'super': cf['super_name'],
        'interfaces': cf['interface_names'],
        'major': cf['major'], 'minor': cf['minor'],
        'interface': bool(cf['access'] & ACC_INTERFACE),
        'n_fields': len(cf['fields']),
        'n_metodos_total': len(cf['methods']),
        'n_metodos_com_code': 0,
        'n_instrucoes': 0,
        'opcodes': set(),
        'opcode_freq': {},
        'tem_main': False,
        'usa_excecoes': False,
        'exception_entries': 0,
        'metodos': [],
        # referencias via instrucoes: (kind, mnem, classe, nome, desc)
        'refs': set(),
        'ldc_strings': 0,
    }
    for m in cf['methods']:
        if m['name'] == 'main' and m['desc'] == '([Ljava/lang/String;)V' and (m['access'] & ACC_STATIC) and (m['access'] & ACC_PUBLIC):
            res['tem_main'] = True
        c = m['code']
        if c is None:
            res['metodos'].append({'nome': m['name'], 'desc': m['desc'], 'code': False, 'instrucoes': 0, 'mnems': []})
            continue
        res['n_metodos_com_code'] += 1
        if c['exception_table']:
            res['usa_excecoes'] = True
            res['exception_entries'] += len(c['exception_table'])
        code = c['code']
        ins = disassemble(code, OPT)
        res['n_instrucoes'] += len(ins)
        mn_list = []
        for pc, op, size, info in ins:
            res['opcodes'].add(op)
            res['opcode_freq'][op] = res['opcode_freq'].get(op, 0) + 1
            mn = OPT[op]['mnem']
            mn_list.append((pc, mn))
            if op in (0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9):
                kind, cls, nm, ds = member_ref(cp, u2_operand(code, pc))
                res['refs'].add(('campo' if kind == 'Fieldref' else 'metodo', mn, cls, nm, ds))
            elif op == 0xBA:
                res['refs'].add(('invokedynamic', mn, '?', '?', '?'))
            elif op in (0xBB, 0xBD, 0xC0, 0xC1, 0xC5):
                cn = class_name(cp, u2_operand(code, pc))
                res['refs'].add(('classe', mn, cn, '', ''))
            elif op in (0x12, 0x13):
                idx = code[pc + 1] if op == 0x12 else u2_operand(code, pc)
                e = cp[idx]
                if e[0] == 'Class':
                    res['refs'].add(('classe', mn, utf8(cp, e[1]), '', ''))
                elif e[0] == 'String':
                    res['ldc_strings'] += 1
                    res['refs'].add(('string_literal', mn, 'java/lang/String', '', ''))
                elif e[0] in ('MethodType', 'MethodHandle'):
                    res['refs'].add(('mh_mt', mn, e[0], '', ''))
        res['metodos'].append({'nome': m['name'], 'desc': m['desc'], 'code': True,
                               'instrucoes': len(ins), 'mnems': mn_list,
                               'exception_table': len(c['exception_table'])})
    # classes citadas no pool (para conferencia das dependencias)
    res['cp_classes'] = set()
    for e in cp:
        if e is not None and e[0] == 'Class':
            res['cp_classes'].add(utf8(cp, e[1]))
    return res


def javap_methods(path):
    """Extrai, de uma saida javap -c, a lista de mnemonicos por metodo (ordem de aparicao)."""
    meths = []
    cur = None
    in_code = False
    for line in open(path, encoding='utf-8', errors='replace'):
        if re.match(r'^    Code:\s*$', line):
            cur = []
            meths.append(cur)
            in_code = True
            continue
        if in_code:
            m = re.match(r'^\s+(\d+): ([a-z][a-z0-9_]*)\b', line)
            if m:
                cur.append((int(m.group(1)), m.group(2)))
                continue
            if re.match(r'^\s+(LineNumberTable|LocalVariableTable|StackMapTable|Exception table|LocalVariableTypeTable):', line) or re.match(r'^  \S', line) or line.startswith('}'):
                in_code = False
    return meths


def main():
    files = sorted(os.listdir(EXDIR), key=lambda s: s.lower())
    validos, invalidos = [], []
    for fn in files:
        if not fn.endswith('.class'):
            continue
        try:
            validos.append(collect(os.path.join(EXDIR, fn)))
        except ClassFormatError as ex:
            invalidos.append((fn, str(ex)))
    tot_i = sum(v['n_instrucoes'] for v in validos)
    tot_m = sum(v['n_metodos_com_code'] for v in validos)
    tot_mt = sum(v['n_metodos_total'] for v in validos)
    print('validos:', len(validos), 'invalidos:', invalidos)
    print('instrucoes:', tot_i, 'metodos com Code:', tot_m, 'metodos total:', tot_mt)
    # conferencia com javap
    diverg = 0
    for v in validos:
        jp = os.path.join(JAVAP, v['arquivo'].replace('.class', '.txt'))
        jm = javap_methods(jp)
        mine = [m['mnems'] for m in v['metodos'] if m['code']]
        ok = (len(jm) == len(mine)) and all(a == b for a, b in zip(jm, mine))
        if not ok:
            diverg += 1
            print('DIVERGE', v['arquivo'], len(jm), len(mine))
            for a, b in zip(jm, mine):
                if a != b:
                    for x, y in zip(a, b):
                        if x != y:
                            print('   ', x, y); break
        print('%-24s main=%-5s major=%d metodos=%d/%d instr=%d distintos=%d exc=%s javap=%s' % (
            v['arquivo'], v['tem_main'], v['major'], v['n_metodos_com_code'], v['n_metodos_total'],
            v['n_instrucoes'], len(v['opcodes']), v['usa_excecoes'], 'OK' if ok else 'DIVERGE'))
    print('arquivos divergentes do javap:', diverg)
    return validos, invalidos


if __name__ == '__main__':
    main()
