#!/usr/bin/env python3
"""Rewrite src/cxx/*.{cc,hh} so a modern 32-bit compiler keeps the PSX ABI.

Usage: translate.py [--mods=NAME,...] SRCDIR OUTDIR [FILE.cc ...]

With files, only those are translated, together with the headers of SRCDIR that
they include. That is for the port's own C++ (port/cxx/extra) and that of the mods.
--mods: the changes of these are made too, in that order (mods/mods.py).

The sources are written for gcc 2.7.2 and matched against the ROM, and stay
untouched. The C half of the port shares objects, vtables and function names
with them, so the host build needs these changes (helpers in psx_abi.hh):

- Member-pointer typedefs become PsxMember, which has the old layout.
- `virtual` goes away. The class that introduced it gets an explicit vptr as
  its last member, constructors and destructors store the PSX-format table
  named by "@symbol _vt.<Class>", and calls through a pointer and `delete`
  look the function up in that table.
- Each file is wrapped in its own namespace. Files define different classes
  with the same name, whose inline methods the linker would otherwise merge.
- "@symbol <gcc 2.7.2 name> <C name>" becomes an assembler alias from the host
  compiler's name, or a C function around a constructor or destructor that is
  defined in the file.
- A function that returns u8, s8, s16 or u16 also gets a wrapper returning s32.
  C code often declares such a function as returning s32, and i386 leaves the
  rest of the register undefined where MIPS code extends the value.
- Register pins are dropped.
- Variables get the D_ name that the C half knows them by (label_data).

Anything not understood is an error here or at link time, never a guess.
"""
import copy
import glob
import os
import re
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../tools'))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../mods'))
import cxx_symbols
import mods
import patches

MEMBER_TYPEDEF = re.compile(r'typedef\s+([\w ]+?[\s*]+)\((\w+)::\*(\w+)\)\s*\(([^)]*)\)\s*;')
CLASS = re.compile(r'\bstruct\s+(\w+)\s*(?::\s*(?:public\s+)?(\w+)\s*)?\{')
VIRTUAL = re.compile(r'\bvirtual\s+(?:(~)\s*\w+\s*\(\s*\)|([\w]+[\s*&]+)(\w+)\s*\(([^)]*)\))')
SYMBOL = re.compile(r'@symbol\s+(\S+)\s+(\w+)')
BASIC = {'v': 'void', 'c': 'char', 'Sc': 'signed char', 'Uc': 'unsigned char', 's': 'short',
         'Us': 'unsigned short', 'i': 'int', 'Ui': 'unsigned int', 'l': 'long',
         'Ul': 'unsigned long', 'b': 'bool'}
ITANIUM = {'v': 'v', 'c': 'c', 'Sc': 'a', 'Uc': 'h', 's': 's', 'Us': 't', 'i': 'i', 'Ui': 'j',
           'l': 'l', 'Ul': 'm', 'b': 'b'}
TYPEDEFS = {'s8': 'Sc', 'u8': 'Uc', 's16': 's', 'u16': 'Us', 's32': 'i', 'u32': 'Ui',
            'unsigned': 'Ui', 'signed': 'i'}


def blank(text):
    """The text with comments and strings replaced by spaces."""
    return re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"',
                  lambda m: re.sub(r'[^\n]', ' ', m[0]), text, flags=re.S)


def close(code, start):
    """Index of the bracket that closes the one at start."""
    depth = 0
    for i in range(start, len(code)):
        depth += (code[i] in '({[') - (code[i] in ')}]')
        if depth == 0:
            return i
    raise ValueError('unbalanced brackets')


def split_args(text):
    out, depth, last = [], 0, 0
    for i, c in enumerate(text):
        depth += (c in '({[<') - (c in ')}]>')
        if c == ',' and depth == 0:
            out.append(text[last:i])
            last = i + 1
    out.append(text[last:])
    out = [a.split('=')[0].strip() for a in out]
    return [] if out in ([''], ['void']) else out


def param_type(param):
    """'u8 *p' -> 'u8 *'"""
    m = re.fullmatch(r'((?:const\s+|struct\s+)?(?:unsigned |signed )?\w+\s*[*&\s]*?)\s*(\b\w+)?(\s*\[\])?', param)
    if not m:
        raise ValueError(f'parameter {param!r}')
    return m[1].strip() + (' *' if m[3] else '')


def old_code(ctype):
    """The gcc 2.7.2 mangling of a source type."""
    ctype = re.sub(r'\bstruct\b', '', ctype).strip()
    if ctype[-1] in '*&':
        return ('P' if ctype[-1] == '*' else 'R') + old_code(ctype[:-1])
    if ctype.startswith('const '):
        return 'C' + old_code(ctype[6:])
    for code, name in BASIC.items():
        if ctype == name:
            return code
    return TYPEDEFS.get(ctype) or f'{len(ctype)}{ctype}'


def decode(sig):
    """'PvsT1G4Rect' -> ['Pv', 's', 'Pv', '4Rect'] (argument 0 is `this`)."""
    def one(i):
        if sig[i] in 'PRC':
            end = one(i + 1)
            return end
        if sig[i] in 'US':
            return i + 2
        if sig[i].isdigit():
            m = re.match(r'\d+', sig[i:])
            return i + len(m[0]) + int(m[0])
        if sig[i] in BASIC:
            return i + 1
        raise ValueError(f'mangled signature {sig!r}')
    args, i = [None], 0
    while i < len(sig):
        if sig[i] == 'T':
            args.append(args[int(sig[i + 1])])
            i += 2
        elif sig[i] == 'N':
            args += [args[int(sig[i + 2])]] * int(sig[i + 1])
            i += 3
        else:
            start = i + (sig[i] == 'G')
            i = one(start)
            args.append(sig[start:i])
    return args[1:]


def decode_or_none(sig):
    try:
        return decode(sig)
    except ValueError:
        return None


def ctype(code):
    if code[0] in 'PR':
        return ctype(code[1:]) + (' *' if code[0] == 'P' else ' &')
    if code[0] == 'C':
        return 'const ' + ctype(code[1:])
    return BASIC.get(code) or re.sub(r'^\d+', '', code)


def itanium(space, cls, name, args):
    """The host compiler's symbol for space::cls::name(args)."""
    seen = [space, (space, cls)]

    def sub(key):
        n = seen.index(key)
        return 'S_' if n == 0 else f'S{"0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"[n - 1]}_'

    def enc(code):
        if code in ITANIUM:
            return ITANIUM[code]
        if code[0] in 'PRC':
            if code in seen:
                return sub(code)
            out = {'P': 'P', 'R': 'R', 'C': 'K'}[code[0]] + enc(code[1:])
            seen.append(code)
            return out
        key = (space, ctype(code))
        if key in seen:
            return sub(key)
        out = f'N{sub(space)}{code}E'
        seen.append(key)
        return out
    return f'_ZN{len(space)}{space}{len(cls)}{cls}{name}E' + (''.join(map(enc, args)) or 'v')


class Class:
    def __init__(self, base):
        self.base = base
        self.slots = list(base.slots) if base else []
        self.polymorphic = bool(base and base.polymorphic)
        self.ctors = []          # signatures that have a body
        self.named = []          # (signature, C name) of constructors with asm("...")
        self.dtor = 'implicit'   # or 'declared', 'defined'
        self.inline = set()      # methods with their body in the class


def read_classes(code, classes, vtables, text):
    """Record the classes in code and return the edits their bodies need."""
    edits = []
    for m in CLASS.finditer(code):
        name, start, end = m[1], m.end(), close(code, m.end() - 1)
        if m[2] and m[2] not in classes:
            raise ValueError(f'{name} derives from {m[2]}, which has not been read yet')
        cls = classes[name] = Class(classes.get(m[2]))
        introduced = not cls.polymorphic
        cls.inline = {f[1] for f in re.finditer(r'(\w+)\s*\([^(){};]*\)\s*(?=\{)', code[start:end])}
        if 'HEAP_DELETE' in code[start:end] or re.search(r'operator\s+delete\b[^;{]*\{', code[start:end]):
            cls.inline.add('__dl')
        extra = ''
        for v in VIRTUAL.finditer(code, start, end):
            cls.polymorphic = True
            method = '~' if v[1] else v[3]
            new = method not in cls.slots
            if new:
                cls.slots.append(method)
            slot = cls.slots.index(method) + 1
            if v[1]:
                extra += f' void v_Delete() {{ PsxVcall<void, int>(this, vptr, {slot}, 3); }}'
            else:
                types = [param_type(p) for p in split_args(v[4])]
                extra += (f' {v[2]}v_{method}({", ".join(f"{t} a{i}" for i, t in enumerate(types))}) {{ return '
                          f'PsxVcall<{", ".join([v[2].strip()] + types)}>({", ".join(["this", "vptr", str(slot)] + [f"a{i}" for i in range(len(types))])}); }}')
        if cls.polymorphic:
            # A zero-length int stops the host putting derived members in the
            # tail padding of this class, which gcc 2.7.2 never does.
            edits.append((end, end, (' void *vptr;' if introduced else '') + f' int psxEnd{name}[0];' + extra + ' '))
        edits += [(v.start(), v.start() + 7, '') for v in VIRTUAL.finditer(code, start, end)]
        for d in re.finditer(rf'(?<![\w:.>])(~?)\b{name}\s*\(', code[start:end]):
            if not re.search(r'\bnew\s*$', code[start:start + d.start()]):
                edits += read_structor(code, start + d.start(), start + d.end() - 1, name, bool(d[1]), cls, text)
        if cls.polymorphic and cls.dtor == 'implicit' and name in vtables:
            edits.append((end, end, f' ~{name}() {{ vptr = PsxVt_{name}; }} '))
            cls.dtor = 'defined'
    for m in re.finditer(r'\b(\w+)::(~?)\1\s*\(', code):
        if m[1] in classes:
            edits += read_structor(code, m.start(), m.end() - 1, m[1], bool(m[2]), classes[m[1]], text)
    return edits


def read_structor(code, start, paren, name, is_dtor, cls, text):
    """One constructor or destructor: note it, and store the vptr first."""
    after = close(code, paren) + 1
    tail = re.match(r'\s*(asm\s*\([^)]*\)\s*)?', code[after:])
    i = after + tail.end()
    body = None
    if code[i] == '{':
        body = i
    elif code[i] == ':':
        i += 1
        while True:
            m = re.match(r'\s*\w+\s*(?=\()', code[i:])
            i = close(code, i + m.end()) + 1
            m = re.match(r'\s*([,{])', code[i:])
            i += m.end()
            if m[1] == '{':
                body = i - 1
                break
    if body is None and (m := re.match(r'[A-Z][A-Z_]+\b', code[i:])):
        # The whole body is a macro.
        cls.dtor = 'defined'
        return [(i, i, f'{{ vptr = PsxVt_{name}; '), (i + m.end(), i + m.end(), ' }')]
    if is_dtor:
        if body or cls.dtor != 'defined':
            cls.dtor = 'defined' if body else 'declared'
    else:
        args = [old_code(param_type(p)) for p in split_args(code[paren + 1:after - 1])] if body or tail[1] else None
        if body:
            cls.ctors.append(args)
        elif tail[1]:
            cls.named.append((args, re.search(r'"(\w+)"', text[after:i])[1]))
            return [(after, i, '')]
    return [(body + 1, body + 1, f' vptr = PsxVt_{name};')] if body and cls.polymorphic else []


def apply(text, edits):
    for start, end, new in sorted(edits, key=lambda e: (e[0], e[1]), reverse=True):
        text = text[:start] + new + text[end:]
    return text


DECLARED = re.compile(r'(?<![\w~])(?!return\b|new\b|delete\b)[A-Za-z][\w \t]*[ \t*&]+(\w+)[ \t]*(\((?:[^(){};]|\([^(){};]*\))*\))[ \t]*(?=;)')


def label(text):
    """Give each method that a class only declares its name in the project,
    Class_Method, by which the C half of the port knows it. Overloaded methods
    are in tools/cxx_symbols.txt instead; bridges() sees to those."""
    code, edits = blank(text), []
    for m in CLASS.finditer(code):
        body = list(code[m.end():close(code, m.end() - 1)])
        depth = 0
        for i, c in enumerate(body):                    # leave out the bodies of methods
            depth += c == '{'
            if depth and c != '\n':
                body[i] = ' '
            depth -= c == '}'
        found = [d for d in DECLARED.finditer(''.join(body)) if d[1] not in ('operator', m[1])]
        count = [d[1] for d in found]
        edits += [(m.end() + d.end(), m.end() + d.end(), f' asm("{m[1]}_{d[1]}")') for d in found if count.count(d[1]) == 1]
    return apply(text, edits)


NARROW = re.compile(r'^(extern\s+)?(u8|s8|s16|u16)\s+(?:(\w+)::)?(\w+)\s*\(([^(){};]*)\)\s*(?=\{)', re.M)
def label_data(text, known={}):
    """Label each declaration of a variable listed in symbol_addrs.txt with its D_ name."""
    known = known or cxx_symbols.variables()
    code, edits, depth = blank(text), [], 0
    code = re.sub(r'^[ \t]*#(?:[^\n]*\\\n)*[^\n]*', lambda m: re.sub(r'[^\n]', ' ', m[0]), code, flags=re.M)
    open_c = {m.end() - 1 for m in re.finditer(r'\bextern\s*\{', code)}      # extern "C" {
    levels = []
    for m in re.finditer(r'[({]|[)}]|\b\w+\b', code):
        if m[0] in '({':
            levels.append(m.start() not in open_c)
        elif m[0] in ')}':
            levels.pop()
        elif m[0] in known and not any(levels) and code[:m.start()].rstrip()[-1] not in '&=.>':
            d = re.compile(r'(\s*\[[^\]]*\])*(?=\s*[=;,])').match(code, m.end())
            if d:
                edits.append((d.end(), d.end(), f' asm("D_{known[m[0]]:08X}")'))
    return apply(text, edits)


NARROW_METHOD = re.compile(r'\b(u8|s8|s16|u16)\s+(\w+)\s*\(([^(){};]*)\)\s*asm\s*\([^)]*\)\s*;')


def widen(text, methods):
    """Split exported definitions with a narrow result into body and wrapper."""
    code, edits = blank(text), []
    for m in NARROW_METHOD.finditer(code):
        # The body moves to Name_n; Name itself stays what callers use.
        edits.append((m.end(), m.end(), f' {m[1]} {m[2]}_n({m[3]});'))
        struct = re.findall(r'^struct\s+(\w+)[^;]*?\{', code[:m.start()], re.M)
        inside = code[code.rfind('\n', 0, m.start()) + 1:m.start() + 1].startswith(' ')
        methods[struct[-1] if inside and struct else None, m[2]] = re.search(r'"(\w+)"', text[m.start():m.end()])[1]
    for m in NARROW.finditer(code):
        linkage, result, cls, name, params = m.groups()
        if (cls and (cls, name) not in methods) or re.search(r'\b(static|inline)\b', code[code.rfind('\n', 0, m.start()) + 1:m.start()]):
            continue
        params = split_args(text[m.start(5):m.end(5)])
        names = [re.search(r'(\w+)\s*$', p)[1] for p in params]
        full = ', '.join(params)
        if cls:
            wide = ', '.join([f'{cls} *self'] + params)
            head = (f'extern "C" s32 {cls}_{name}_w({wide}) asm("{methods[cls, name]}"); '
                    f'extern "C" s32 {cls}_{name}_w({wide}) {{ return self->{name}_n({", ".join(names)}); }} '
                    f'{result} {cls}::{name}_n({full}) ')
        else:
            head = (f'extern "C" {{ {result} {name}({full}); static {result} {name}_b({full}); '
                    f's32 {name}_w({full}) asm("{methods.get((None, name), name)}"); s32 {name}_w({full}) {{ return {name}_b({", ".join(names)}); }} }} '
                    f'static {result} {name}_b({full}) ')
        edits.append((m.start(), m.end(), head))
    return apply(text, edits)


def translate(text, classes, vtables, space='', methods=None):
    text = widen(label(label_data(text)), methods if methods is not None else {})
    text = MEMBER_TYPEDEF.sub(
        lambda m: f'typedef PsxMember<{", ".join([m[2], m[1].strip()] + split_args(m[4]))}> {m[3]};', text)
    text = re.sub(r'(?<![\w>\s])(\s*)::(?=[A-Z]\w*\()', rf'\1{space}::', text)
    text = re.sub(r'(\bregister\s+[^;=()]*?)\s*\basm\s*\("\$\w+"\)', r'\1', text)
    text = apply(text, read_classes(blank(text), classes, vtables, text))
    code = blank(text)
    methods = {s for c in classes.values() for s in c.slots if s != '~'}
    edits = [(m.start(1), m.start(1), 'v_') for m in re.finditer(r'->\s*(\w+)\s*\(', code) if m[1] in methods]
    for m in re.finditer(r'(?<!operator )\bdelete\s+([^;]+);', code):
        edits.append((m.start(), m.end(), f'PsxDelete({text[m.start(1):m.end(1)]});'))
    return apply(text, edits)


def bridges(symbols, classes, space, source, noted, own):
    """C++ after the namespace that ties host names to the C names.

    noted: names from the source file itself, which have to make sense. Most of
    the rest are about classes this file does not have. own: names of functions
    that the file defines."""
    inside, aliases = [], []
    known = {}
    for old, name in symbols.items():
        m = re.fullmatch(r'(?:_\._|(\w*?)__)(\d+)(\w+)', old)
        cls = m and m[3][:int(m[2])]
        if old not in noted and (not m or cls not in classes):
            continue
        if old not in noted and old not in own and (
                classes[cls].dtor != 'declared' if old.startswith('_._') else
                not m[1] and decode_or_none(m[3][int(m[2]):]) in classes[cls].ctors):
            continue                                    # another file's to define
        if m and m[1] and cls in classes and m[1] in classes[cls].inline:
            if old in own:
                try:
                    args = decode(m[3][int(m[2]):])
                except ValueError:
                    continue
                params = ', '.join([f'{cls} *self'] + [f'{ctype(a)} a{i}' for i, a in enumerate(args)])
                values = ', '.join(f'a{i}' for i in range(len(args)))
                call = f'{cls}::operator delete(a0, a1)' if m[1] == '__dl' else f'self->{m[1]}({values})'
                if m[1] == '__dl':
                    params = 'void *a0, u32 a1'
                inside.append(f'extern "C" auto {name}({params}) {{ return {call}; }}')
            continue
        known[old] = name
    symbols = known
    for cls, info in classes.items():
        for args, name in info.named:
            for c in ('C1', 'C2'):
                aliases.append(f'__asm__(".set {itanium(space, cls, c, args)}, {name}\\n");')
    for old, name in symbols.items():
        # _GLOBAL_.I. runs file-scope constructors; the host compiler makes its own.
        if old.startswith(('_vt.', '__builtin_', '_GLOBAL_.')) or old == '__main':
            continue
        dtor = re.fullmatch(r'_\._(\d+)(\w+)', old)
        if dtor:
            cls = dtor[2]
            if cls not in classes:
                sys.exit(f'{source}: @symbol {old}: no class {cls}')
            if classes[cls].dtor == 'declared':
                labels = ' '.join(f'{itanium(space, cls, d, [])}:' for d in ('D1', 'D2'))
                aliases.append(f'__asm__(".text\\n{labels} pushl $0\\n pushl 8(%esp)\\n call {name}\\n addl $8, %esp\\n ret\\n");')
            else:
                inside.append(f'extern "C" void {name}({cls} *self, int flags) {{ if (flags & 1) delete self; else self->~{cls}(); }}')
            continue
        if '__' not in old and re.fullmatch(r'\w+', old):     # a second name for a C symbol
            aliases.append(f'__asm__(".set {old}, {name}\\n");')
            continue
        m = re.fullmatch(r'(\w*?)__(\d+)(\w+)', old)
        if not m:
            sys.exit(f'{source}: @symbol {old}: unknown form')
        n = int(m[2])
        cls, args = m[3][:n], decode(m[3][n:])
        if cls not in classes:
            sys.exit(f'{source}: @symbol {old}: no class {cls}')
        if m[1]:
            method = itanium(space, cls, {'__dl': 'dl', '__nw': 'nw'}.get(m[1], f'{len(m[1])}{m[1]}'), args)
            spelled = {'__dl': r'operator\s+delete', '__nw': r'operator\s+new'}.get(m[1], m[1])
            if re.search(rf'\b{cls}::{spelled}\s*\(', source_code[source]):
                aliases.append(f'__asm__(".globl {name}\\n.set {name}, {method}\\n");')
            else:
                aliases.append(f'__asm__(".set {method}, {name}\\n");')
        elif args in classes[cls].ctors:
            params = ', '.join(f'{ctype(a)} a{i}' for i, a in enumerate(args))
            values = ', '.join(f'a{i}' for i in range(len(args)))
            inside.append(f'extern "C" void *{name}({", ".join(filter(None, [cls + " *self", params]))}) '
                          f'{{ ::new (PsxPlace(), self) {cls}{f"({values})" if args else ""}; return self; }}')
        else:
            for c in ('C1', 'C2'):
                aliases.append(f'__asm__(".set {itanium(space, cls, c, args)}, {name}\\n");')
    return inside, aliases


source_code = {}


def include_order(src, headers):
    """The headers, each after those it includes, so that bases are read first."""
    order, visited = [], set()

    def visit(name):
        if name in visited:
            return
        visited.add(name)
        for other in re.findall(r'^#include "(\w+\.hh)"', open(os.path.join(src, name)).read(), re.M):
            if other in headers:
                visit(other)
        order.append(name)
    for name in headers:
        visit(name)
    return order


def read(path, names):
    """The text of a file. Headers of the mods with C++ in them (mods/<name>/include/*.hh) are put in
    its place: they are translated as a part of each file that uses them."""
    def put_in(m):
        found = [] if m[1] in names else glob.glob(os.path.join(os.path.dirname(os.path.abspath(mods.__file__)), '*', 'include', m[1]))
        if not found:
            return m[0]
        line = text[:m.start()].count('\n') + 2
        return f'#line 1 "{found[0]}"\n{read(found[0], names)}\n#line {line} "{os.path.abspath(path)}"'
    text = open(path).read()
    return re.sub(r'^#include "(\w+\.hh)"', put_in, text, flags=re.M)


def main():
    changes = [('port/cxx/patches.py', patches.PATCHES, patches.HEADERS)]
    if sys.argv[1].startswith('--mods='):
        for mod in filter(None, sys.argv.pop(1)[7:].split(',')):
            changes.append((f'mods/{mod}/patches.py', *mods.patches(mod)))
    src, out = sys.argv[1:3]
    os.makedirs(out, exist_ok=True)
    paths = {n: os.path.join(src, n) for n in os.listdir(src)}
    if sys.argv[3:]:
        paths = {n: p for n, p in paths.items() if n.endswith('.hh')}
        paths.update({os.path.basename(p): p for p in sys.argv[3:]})
    names = sorted(paths)
    headers = include_order(src, [n for n in names if n.endswith('.hh')])
    shared, shared_methods, inside = {}, {}, {}
    includes = {n: re.findall(r'^#include "(\w+\.hh)"', read(paths[n], names), re.M) for n in names if n.endswith(('.cc', '.hh'))}

    def reach(name, seen):
        for other in includes[name]:
            if other in inside and other not in seen:
                seen.add(other)
                reach(other, seen)
        return seen
    for name in headers + [n for n in names if n.endswith('.cc')]:
        path = os.path.abspath(paths[name])
        text = read(path, names)
        try:
            needed = []
            for where, listed, wanted in changes:
                changed = patches.apply(name, text, listed, where)
                if changed != text:
                    needed += [h for h in wanted if h not in needed]
                text = changed
        except ValueError as e:
            sys.exit(str(e))
        if name.endswith('.hh'):
            # Header classes always store the vptr; PsxVt_<Class> is per file.
            try:
                before = set(shared)
                body = f'#line 1 "{path}"\n' + translate(text, shared, shared, methods=shared_methods)
                inside[name] = set(shared) - before
            except ValueError as e:
                sys.exit(f'{name}: {e}')
        else:
            used = re.findall(r'^#include "(\w+\.hh)"', text, re.M)
            seen = {c for h in reach(name, set()) for c in inside[h]}
            classes = {c: k for c, k in copy.deepcopy(shared).items() if c in seen}
            noted = dict(SYMBOL.findall(text))
            symbols = {**cxx_symbols.names(name[:-3]), **noted}
            own = set(cxx_symbols.load().get(name[:-3], {}))
            vtables = {re.sub(r'^_vt\.\d+', '', k): v for k, v in symbols.items() if k.startswith('_vt.')}
            space = 'tu_' + name[:-3]
            source_code[name] = blank(text)
            try:
                main_text = translate(text, classes, vtables, space, dict(shared_methods) if used else {})
                bridge, aliases = bridges(symbols, classes, space, name, noted, own)
            except ValueError as e:
                sys.exit(f'{name}: {e}')
            tables = [f'extern "C" char PsxVt_{c}[] asm("{vtables.get(c, "PsxVt_unmapped")}");'
                      for c, k in classes.items() if k.polymorphic]
            body = '\n'.join(['#include "psx_abi.hh"', *(f'#include "{h}"' for h in needed), *aliases, f'namespace {space} {{', *tables,
                              f'#line 1 "{path}"', main_text, *bridge, '}', ''])
        dest = os.path.join(out, name)
        if not os.path.exists(dest) or open(dest).read() != body:
            with open(dest, 'w') as f:
                f.write(body)


if __name__ == '__main__':
    main()
