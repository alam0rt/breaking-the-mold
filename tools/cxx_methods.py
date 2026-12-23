#!/usr/bin/env python3
"""Turn C-style callbacks into the methods they are.

Usage: cxx_methods.py FILE.cc ...

A free function `s32 CName(Kind *e, ...)` whose symbol a class in the same file
declares as `s32 Name(...) asm("CName")` becomes `s32 Kind::Name(...)`; `e->x` in
its body becomes `x` and `e` becomes `this`. Where a local or parameter has the
name of the member, `this->` stays. The code gcc makes is the same; run
tools/cxx_check.py afterwards.
"""
import os
import re
import sys

FUNC = re.compile(r'^(?:extern "C" )?(?P<ret>\w[\w ]*?[ *]+)(?P<name>\w+)\((?P<cls>\w+) \*(?P<var>\w+)(?P<rest>[^)]*)\) \{(?P<body>(?:[^\n]*\})|(?:\n.*?\n\}))$', re.M | re.S)
DECL = re.compile(r'^    (?P<ret>\w[\w ]*?[ *]+)(?P<name>\w+)\((?P<args>[^()]*)\) asm\("(?P<sym>\w+)"\);', re.M)


def classes(text):
    out, base = {}, {}
    for m in re.finditer(r'^struct (\w+)(?: : (\w+))? \{\n(.*?)^\};', text, re.M | re.S):
        base[m[1]] = m[2]
        for d in DECL.finditer(m[3]):
            out.setdefault(d['sym'], []).append((m[1], d['name'], d['args'], m.end()))
    return out, base


def braces(line):
    code = re.sub(r"/\*.*?\*/|//.*|\"[^\"]*\"|'[^']*'", '', line)
    return code.count('{') - code.count('}')


def unwrap(text):
    """Take the functions out of `extern "C" { }` blocks that have methods in them:
    there this old g++ reads `()` as `(...)`."""
    lines, out, i = text.splitlines(True), [], 0
    while i < len(lines):
        if lines[i] != 'extern "C" {\n':
            out.append(lines[i])
            i += 1
            continue
        end, depth = i + 1, 1
        while True:
            depth += braces(lines[end])
            if depth == 0:
                break
            end += 1
        block = lines[i + 1:end]
        if any(re.match(r'\w[^;(]*\b\w+::\w+\(', line) for line in block):
            depth = 0
            for line in block:
                if depth == 0 and re.match(r'(?!extern|typedef|struct|static|#)\w', line) and '::' not in line.split('(')[0]:
                    line = 'extern "C" ' + line
                depth += braces(line)
                out.append(line)
        else:
            out += lines[i:end + 1]
        i = end + 1
    return ''.join(out)


def convert(path):
    text = open(path).read()
    decls, base = classes(text)
    shared, more = classes(open(os.path.join(os.path.dirname(path), 'game.hh')).read())
    base = {**more, **base}
    for symbol, found in shared.items():
        decls.setdefault(symbol, []).extend(d[:3] + (0,) for d in found)
    alias = dict((b, a) for a, b in re.findall(r'^typedef (\w+) (\w+);', text, re.M))
    done = []

    def ancestors(cls):
        while cls:
            yield cls
            cls = base.get(cls)

    def swap(m):
        cls = alias.get(m['cls'], m['cls'])
        found = [d for d in decls.get(m['name'], []) if d[0] in ancestors(cls) and d[3] < m.start()]
        if not found:
            return m[0]
        owner, name, args, _ = found[0]
        if owner != cls or 'static' in m['ret']:
            return m[0]
        var, body = m['var'], m['body']
        mine = m['rest'].lstrip(', ')
        if mine and [a.split()[-1] for a in mine.split(',')] != [a.split()[-1] for a in args.split(',')][:mine.count(',') + 1]:
            args = mine if mine.count(',') == args.count(',') else args
        local = set(re.findall(r'\b\w+[ *]+(\w+)\s*(?==|;|,|\[|$)', body)) - {'return'}
        local |= set(re.findall(r'(\w+)(?:,|$)', args))
        body = re.sub(rf'\b{var}->(\w+)', lambda f: ('this->' if f[1] in local else '') + f[1], body)
        def call(c):
            for kind, method, _, _ in decls.get(c[1], []):
                if kind in ancestors(cls) and method not in local:
                    return f'{method}(' + (c[2] or '')
            return c[0]
        body = re.sub(rf'(?<![\w>.:])(\w+)\({var}(?:(\))|, )', call, body)
        body = re.sub(rf'\b{var}\b', 'this', body)
        done.append(m['name'])
        return f"{m['ret']}{owner}::{name}({args}) {{{body}"
    new = FUNC.sub(swap, text)
    open(path, 'w').write(unwrap(new) if done else text)
    print(f'{path}: {len(done)} methods')


for f in sys.argv[1:]:
    convert(f)
