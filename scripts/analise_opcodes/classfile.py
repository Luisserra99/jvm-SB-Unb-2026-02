# -*- coding: utf-8 -*-
"""Parser proprio do formato .class (JVMS SE 8, cap. 4) e desmontador de code[].

Nao depende de nada fora da biblioteca padrao. A tabela de opcodes (mnemonico,
tamanho dos operandos, categoria, status de cor) e lida da secao 3.3 de
INSTRUCOES_JVM.md; as listas vermelha/amarela sao lidas da secao 2 e conferidas.
"""
import re
import struct

# ---------------------------------------------------------------------------
# Tabela de opcodes a partir de INSTRUCOES_JVM.md
# ---------------------------------------------------------------------------

VARIAVEL = None  # tamanho de operandos variavel (tableswitch, lookupswitch, wide)


def _split_md_row(line):
    # separa por '|' nao escapado ('\|' aparece dentro da coluna de operandos)
    cells = re.split(r'(?<!\\)\|', line)
    return [c.strip() for c in cells[1:-1]]


def load_opcode_table(md_path):
    with open(md_path, encoding='utf-8') as f:
        text = f.read()
    lines = text.splitlines()

    # --- secao 3.3: tabela completa ---
    i0 = next(i for i, l in enumerate(lines) if l.startswith('### 3.3'))
    i1 = next(i for i in range(i0 + 1, len(lines)) if lines[i].startswith('## '))
    table = {}
    for line in lines[i0:i1]:
        m = re.match(r'^\| `0x([0-9A-Fa-f]{2})` / (\d+) \|', line)
        if not m:
            continue
        cells = _split_md_row(line)
        op = int(m.group(1), 16)
        assert op == int(m.group(2))
        mn = re.match(r'`([a-z0-9_]+)`', cells[1]).group(1)
        cat = cells[2]
        opnd = cells[3]
        status_txt = cells[-1]
        if opnd.startswith('—'):
            nbytes = 0
        elif opnd.startswith('variável'):
            nbytes = VARIAVEL
        else:
            nbytes = int(re.match(r'(\d+) bytes?', opnd).group(1))
        if 'amarelo' in status_txt:
            status = 'amarelo'
        elif 'vermelho' in status_txt:
            status = 'vermelho'
        elif 'fora do PDF' in status_txt:
            status = 'fora_do_pdf'
        elif 'implementar' in status_txt:
            status = 'implementar'
        else:
            raise ValueError(line)
        table[op] = dict(op=op, mnem=mn, cat=cat, nbytes=nbytes, status=status,
                         operandos=opnd)

    # --- secao 2: listas por cor (conferencia cruzada) ---
    def section_ops(prefix):
        j0 = next(i for i, l in enumerate(lines) if l.startswith(prefix))
        j1 = next(i for i in range(j0 + 1, len(lines)) if lines[i].startswith('### ') or lines[i].startswith('## '))
        ops = []
        for l in lines[j0:j1]:
            mm = re.match(r'^\| `0x([0-9A-Fa-f]{2})` \| (\d+) \| `([a-z0-9_]+)`', l)
            if mm:
                ops.append(int(mm.group(1), 16))
        return ops

    vermelhos = section_ops('### 2.1')
    amarelos = section_ops('### 2.2')
    assert sorted(vermelhos) == sorted(o for o, t in table.items() if t['status'] == 'vermelho'), vermelhos
    assert sorted(amarelos) == sorted(o for o, t in table.items() if t['status'] == 'amarelo'), amarelos
    # conferencias de sanidade com a JVMS SE 8
    assert sorted(table) == list(range(0x00, 0xCB)) + [0xFE, 0xFF], sorted(table)
    assert table[0xAA]['nbytes'] is VARIAVEL and table[0xAB]['nbytes'] is VARIAVEL and table[0xC4]['nbytes'] is VARIAVEL
    assert table[0xB9]['nbytes'] == 4 and table[0xBA]['nbytes'] == 4 and table[0xC5]['nbytes'] == 3
    assert table[0x84]['nbytes'] == 2 and table[0xC8]['nbytes'] == 4 and table[0xC9]['nbytes'] == 4
    assert table[0x11]['nbytes'] == 2 and table[0x10]['nbytes'] == 1 and table[0xBC]['nbytes'] == 1
    return table, sorted(vermelhos), sorted(amarelos)


# ---------------------------------------------------------------------------
# Leitura do .class
# ---------------------------------------------------------------------------

class ClassFormatError(Exception):
    pass


class Reader(object):
    def __init__(self, data):
        self.d = data
        self.p = 0

    def need(self, n):
        if self.p + n > len(self.d):
            raise ClassFormatError('fim inesperado do arquivo em 0x%X (+%d)' % (self.p, n))

    def u1(self):
        self.need(1); v = self.d[self.p]; self.p += 1; return v

    def u2(self):
        self.need(2); v = struct.unpack_from('>H', self.d, self.p)[0]; self.p += 2; return v

    def u4(self):
        self.need(4); v = struct.unpack_from('>I', self.d, self.p)[0]; self.p += 4; return v

    def raw(self, n):
        self.need(n); v = self.d[self.p:self.p + n]; self.p += n; return v


def decode_mutf8(b):
    """UTF-8 modificado (JVMS 4.4.7): 0x0000 como C0 80, suplementares como pares de surrogates."""
    out = []
    i = 0
    n = len(b)
    while i < n:
        c = b[i]
        if c < 0x80:
            out.append(c); i += 1
        elif (c & 0xE0) == 0xC0 and i + 1 < n:
            out.append(((c & 0x1F) << 6) | (b[i + 1] & 0x3F)); i += 2
        elif (c & 0xF0) == 0xE0 and i + 2 < n:
            out.append(((c & 0x0F) << 12) | ((b[i + 1] & 0x3F) << 6) | (b[i + 2] & 0x3F)); i += 3
        else:
            out.append(0xFFFD); i += 1
    # junta pares de surrogates
    s = []
    k = 0
    while k < len(out):
        u = out[k]
        if 0xD800 <= u <= 0xDBFF and k + 1 < len(out) and 0xDC00 <= out[k + 1] <= 0xDFFF:
            s.append(chr(0x10000 + ((u - 0xD800) << 10) + (out[k + 1] - 0xDC00))); k += 2
        else:
            s.append(chr(u)); k += 1
    return ''.join(s)


TAGS = {1: 'Utf8', 3: 'Integer', 4: 'Float', 5: 'Long', 6: 'Double', 7: 'Class', 8: 'String',
        9: 'Fieldref', 10: 'Methodref', 11: 'InterfaceMethodref', 12: 'NameAndType',
        15: 'MethodHandle', 16: 'MethodType', 18: 'InvokeDynamic'}


def parse_class(data):
    r = Reader(data)
    magic = r.u4()
    if magic != 0xCAFEBABE:
        raise ClassFormatError('magic invalido 0x%08X' % magic)
    cf = {'magic': magic}
    cf['minor'] = r.u2()
    cf['major'] = r.u2()
    n = r.u2()
    cp = [None] * n
    i = 1
    while i < n:
        tag = r.u1()
        if tag == 1:
            ln = r.u2(); cp[i] = ('Utf8', decode_mutf8(r.raw(ln)))
        elif tag == 3:
            cp[i] = ('Integer', struct.unpack('>i', r.raw(4))[0])
        elif tag == 4:
            cp[i] = ('Float', struct.unpack('>f', r.raw(4))[0])
        elif tag == 5:
            cp[i] = ('Long', struct.unpack('>q', r.raw(8))[0])
        elif tag == 6:
            cp[i] = ('Double', struct.unpack('>d', r.raw(8))[0])
        elif tag == 7:
            cp[i] = ('Class', r.u2())
        elif tag == 8:
            cp[i] = ('String', r.u2())
        elif tag in (9, 10, 11):
            cp[i] = (TAGS[tag], r.u2(), r.u2())
        elif tag == 12:
            cp[i] = ('NameAndType', r.u2(), r.u2())
        elif tag == 15:
            cp[i] = ('MethodHandle', r.u1(), r.u2())
        elif tag == 16:
            cp[i] = ('MethodType', r.u2())
        elif tag == 18:
            cp[i] = ('InvokeDynamic', r.u2(), r.u2())
        else:
            raise ClassFormatError('tag %d invalida no pool, entrada #%d' % (tag, i))
        i += 2 if tag in (5, 6) else 1   # long/double ocupam 2 slots
    cf['cp'] = cp
    cf['cp_count'] = n
    cf['access'] = r.u2()
    cf['this_class'] = r.u2()
    cf['super_class'] = r.u2()
    cf['interfaces'] = [r.u2() for _ in range(r.u2())]

    def read_attrs():
        attrs = []
        for _ in range(r.u2()):
            name = utf8(cp, r.u2())
            ln = r.u4()
            attrs.append((name, r.raw(ln)))
        return attrs

    def read_members():
        ms = []
        for _ in range(r.u2()):
            acc = r.u2(); nm = utf8(cp, r.u2()); ds = utf8(cp, r.u2())
            ms.append({'access': acc, 'name': nm, 'desc': ds, 'attrs': read_attrs()})
        return ms

    cf['fields'] = read_members()
    cf['methods'] = read_members()
    cf['attrs'] = read_attrs()
    if r.p != len(data):
        raise ClassFormatError('%d bytes sobrando no fim' % (len(data) - r.p))
    for m in cf['methods']:
        m['code'] = None
        for an, ab in m['attrs']:
            if an == 'Code':
                m['code'] = parse_code(ab, cp)
    cf['this_name'] = class_name(cp, cf['this_class'])
    cf['super_name'] = class_name(cp, cf['super_class']) if cf['super_class'] else None
    cf['interface_names'] = [class_name(cp, x) for x in cf['interfaces']]
    return cf


def parse_code(b, cp):
    r = Reader(b)
    c = {'max_stack': r.u2(), 'max_locals': r.u2()}
    ln = r.u4()
    c['code'] = r.raw(ln)
    c['exception_table'] = [(r.u2(), r.u2(), r.u2(), r.u2()) for _ in range(r.u2())]
    attrs = []
    for _ in range(r.u2()):
        nm = utf8(cp, r.u2()); al = r.u4(); attrs.append((nm, r.raw(al)))
    c['attrs'] = attrs
    if r.p != len(b):
        raise ClassFormatError('atributo Code com tamanho inconsistente')
    return c


def utf8(cp, i):
    e = cp[i]
    if e is None or e[0] != 'Utf8':
        raise ClassFormatError('indice %d nao e Utf8' % i)
    return e[1]


def class_name(cp, i):
    e = cp[i]
    if e is None or e[0] != 'Class':
        raise ClassFormatError('indice %d nao e Class' % i)
    return utf8(cp, e[1])


def nat(cp, i):
    e = cp[i]
    assert e[0] == 'NameAndType'
    return utf8(cp, e[1]), utf8(cp, e[2])


def member_ref(cp, i):
    e = cp[i]
    assert e[0] in ('Fieldref', 'Methodref', 'InterfaceMethodref'), e
    cls = class_name(cp, e[1])
    n, d = nat(cp, e[2])
    return e[0], cls, n, d


# ---------------------------------------------------------------------------
# Desmontador
# ---------------------------------------------------------------------------

WIDE_OK = {0x15, 0x16, 0x17, 0x18, 0x19, 0x36, 0x37, 0x38, 0x39, 0x3A, 0xA9, 0x84}


def s4(code, p):
    return struct.unpack_from('>i', code, p)[0]


def disassemble(code, optable):
    """Percorre code[] e devolve lista de instrucoes (pc, opcode, tamanho, info)."""
    out = []
    pc = 0
    n = len(code)
    while pc < n:
        op = code[pc]
        t = optable.get(op)
        if t is None or op in (0xCA, 0xFE, 0xFF):
            raise ClassFormatError('opcode invalido/reservado 0x%02X em pc=%d' % (op, pc))
        info = {}
        if op == 0xAA:  # tableswitch
            pad = (4 - ((pc + 1) % 4)) % 4          # alinhamento relativo ao inicio do code[]
            q = pc + 1 + pad
            if q + 12 > n:
                raise ClassFormatError('tableswitch truncado')
            default, low, high = s4(code, q), s4(code, q + 4), s4(code, q + 8)
            if low > high:
                raise ClassFormatError('tableswitch low > high')
            cnt = high - low + 1
            offs = [s4(code, q + 12 + 4 * k) for k in range(cnt)]
            size = 1 + pad + 12 + 4 * cnt
            info = {'pad': pad, 'default': default, 'low': low, 'high': high, 'offsets': offs}
        elif op == 0xAB:  # lookupswitch
            pad = (4 - ((pc + 1) % 4)) % 4
            q = pc + 1 + pad
            default, npairs = s4(code, q), s4(code, q + 4)
            if npairs < 0:
                raise ClassFormatError('lookupswitch npairs < 0')
            pairs = [(s4(code, q + 8 + 8 * k), s4(code, q + 12 + 8 * k)) for k in range(npairs)]
            size = 1 + pad + 8 + 8 * npairs
            info = {'pad': pad, 'default': default, 'pairs': pairs}
        elif op == 0xC4:  # wide
            op2 = code[pc + 1]
            if op2 not in WIDE_OK:
                raise ClassFormatError('wide aplicado a opcode invalido 0x%02X' % op2)
            size = 6 if op2 == 0x84 else 4
            info = {'op2': op2}
        else:
            size = 1 + t['nbytes']
            if size > 1:
                info['operand_bytes'] = bytes(code[pc + 1:pc + size])
        if pc + size > n:
            raise ClassFormatError('instrucao 0x%02X truncada em pc=%d' % (op, pc))
        out.append((pc, op, size, info))
        pc += size
    if pc != n:
        raise ClassFormatError('code[] nao termina numa fronteira de instrucao')
    return out


def u2_operand(code, pc):
    return struct.unpack_from('>H', code, pc + 1)[0]
