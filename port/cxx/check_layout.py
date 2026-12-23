#!/usr/bin/env python3
"""Compare every struct's size and member offsets in src/cxx between the
original compiler (cc1plus 2.7.2) and the host build.

Usage: check_layout.py TRANSLATED_DIR HOST_CC [FILE.cc ...]

A difference means the C++ and C halves of the port would disagree about where
a field lives, so this exits non-zero.
"""
import os
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from translate import CLASS, blank, close  # noqa: E402

REPO = os.path.dirname(os.path.dirname(HERE))
SRC = os.path.join(REPO, 'src/cxx')
CC1PLUS = os.path.join(REPO, 'tools/gcc-2.7.2-psx/cc1plus')


def members(code, start, end):
    """Data member names declared directly in a class body."""
    body = code[start:end]
    while True:                                   # drop nested bodies
        m = re.search(r'\{[^{}]*\}', body)
        if not m:
            break
        body = body[:m.start()] + ';' + body[m.end():]
    names = []
    body = re.sub(r'<[^<>;]*>', '', body)         # template arguments
    for statement in body.split(';'):
        if '(' in statement or re.match(r'\s*(typedef|static|enum|struct\s+\w+\s*$)', statement):
            continue
        for part in statement.split(','):
            m = re.search(r'(\w+)\s*(\[[^\]]*\]\s*)*$', part)
            if m and (',' in statement or re.search(r'\w+[\s*&]+\w+\s*(\[|$)', part)):
                names.append(m[1])
    return names


def probes(name):
    """(label, expression) for everything visible in one .cc file."""
    out, texts = [], []
    text = open(os.path.join(SRC, name)).read()
    headers = []
    def visit(code):
        for header in re.findall(r'#include "(\w+\.hh)"', code):
            if header not in headers:
                headers.append(header)
                texts.append(open(os.path.join(SRC, header)).read())
                visit(texts[-1])
    visit(text)
    for source in texts + [text]:
        code = blank(source)
        spans = [(m[1], m.end(), close(code, m.end() - 1)) for m in CLASS.finditer(code)]
        for cls, start, end in spans:
            if any(s < start and end < e for _, s, e in spans):
                continue                          # nested: covered by the outer size
            if re.search(r'template\s*<[^<>]*>\s*$', code[:code.rfind('struct', 0, start)]):
                continue                          # a template has no size of its own
            # Local structs inside a function cannot be named from outside it.
            if code[:start].count('{') - code[:start].count('}') - 1 > code[:start].count('extern  '):
                if re.search(r'\)\s*\{[^}]*$', code[:start - 1]):
                    continue
            out.append((f'sizeof({cls})', f'sizeof({cls})'))
            for field in members(code, start, end):
                out.append((f'{cls}.{field}', f'((unsigned)&(({cls} *)0x1000)->{field} - 0x1000)'))
    return out


def values(asm):
    """The .word values after psxLayout: in an assembly file."""
    body = asm.split('psxLayout:', 1)[1]
    out = []
    for line in body.splitlines()[1 if body.startswith('\n') else 0:]:
        m = re.match(r'\s*\.(word|long|zero|space)\s+(\S+)', line)
        if not m:
            break
        out += [0] * (int(m[2]) // 4) if m[1] in ('zero', 'space') else [int(m[2], 0)]
    return out


def check(args):
    name, translated, host = args
    todo = probes(name)
    table = 'extern "C" { extern const unsigned psxLayout[]; const unsigned psxLayout[] = {\n' + ',\n'.join(e for _, e in todo) + '\n}; }\n'
    with tempfile.TemporaryDirectory() as tmp:
        old, new = os.path.join(tmp, 'old.cc'), os.path.join(tmp, 'new.cc')
        # `struct` and `class` differ only in default access, but keep the
        # probe inside the namespace the translator wrapped the file in.
        open(old, 'w').write(open(os.path.join(SRC, name)).read() + table)
        text = open(os.path.join(translated, name)).read()
        cut = text.rindex('\n}')
        open(new, 'w').write(text[:cut] + '\n' + table + text[cut:])
        subprocess.run([host, '-E', '-x', 'c++', '-P', '-nostdinc', '-undef', '-I', SRC, '-I', os.path.join(SRC, '../../include'), old, '-o', old + '.ii'], check=True)
        a = subprocess.run([CC1PLUS, '-quiet', '-O2', '-G8', '-mcpu=3000', old + '.ii', '-o', old + '.s'], capture_output=True, text=True, stdin=subprocess.DEVNULL)
        b = subprocess.run([host, '-x', 'c++', '-std=gnu++14', '-m32', '-S', '-fpermissive', '-w', '-I', translated, '-I', os.path.join(SRC, '../../include'), '-I', HERE, '-I', os.path.join(HERE, '../include'), new, '-o', new + '.s'], capture_output=True, text=True)
        try:
            va, vb = values(open(old + '.s').read()), values(open(new + '.s').read())
        except (OSError, IndexError, ValueError) as e:
            return name, 0, [f'probe failed: {e!r} {a.stderr[-300:]} {b.stderr[-300:]}']
    if not len(va) == len(vb) == len(todo):
        return name, 0, [f'probe failed: {len(todo)} expected, {len(va)} old, {len(vb)} host']
    return name, len(todo), [f'{l}: PSX 0x{x:X}, host 0x{y:X}' for (l, _), x, y in zip(todo, va, vb) if x != y]


def main():
    translated, host = sys.argv[1:3]
    files = sys.argv[3:] or sorted(f for f in os.listdir(SRC) if f.endswith('.cc'))
    total, bad = 0, 0
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        for name, count, problems in pool.map(check, [(f, translated, host) for f in files]):
            total += count
            bad += len(problems)
            for p in problems[:6]:
                print(f'{name}: {p}')
    print(f'{total} sizes and offsets checked in {len(files)} files, {bad} problems')
    sys.exit(bool(bad))


if __name__ == '__main__':
    main()
