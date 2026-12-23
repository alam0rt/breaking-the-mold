#!/usr/bin/env python3
"""Turn C-style callbacks into the methods they are.

Usage: cxx_methods.py FILE.cc ...

A free function `s32 CName(Kind *e, ...)` whose symbol a class of the file, or of
a header it includes, declares as `s32 Name(...) asm("CName")` becomes `s32 Kind::Name(...)`; `e->x` in
its body becomes `x` and `e` becomes `this`. Calls of such functions become calls
of the method, and their prototypes go. Where a local or parameter has the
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
            if d['ret'].startswith('static'):
                continue
            out.setdefault(d['sym'], []).append((m[1], d['name'], d['args'], m.end()))
    return out, base


def headers(path, seen=None):
    """The text of every shared header a file includes."""
    seen = {} if seen is None else seen
    for name in re.findall(r'^#include "(\w+\.hh)"', open(path).read(), re.M):
        header = os.path.join(os.path.dirname(path), name)
        if name not in seen and os.path.exists(header):
            seen[name] = open(header).read()
            headers(header, seen)
    return ''.join(seen.values())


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
                if depth == 0:
                    line = re.sub(r'^extern (?!")', 'extern "C" ', line)
                if depth == 0 and re.match(r'(?!extern|typedef|struct|static|#)\w', line) and '::' not in line.split('(')[0]:
                    many = '{' not in line and re.sub(r'/\*.*?\*/|//.*', '', line).count(';') > 1
                    line = 'extern "C" { ' + line.rstrip('\n') + ' }\n' if many else 'extern "C" ' + line
                depth += braces(line)
                out.append(line)
        else:
            out += lines[i:end + 1]
        i = end + 1
    return ''.join(out)


def arguments(text, start):
    """Split the arguments that begin at start; also gives where the ) is."""
    depth, at, found, i, quote = 0, start, [], start, ''
    while True:
        c = text[i]
        if quote:
            if c == '\\':
                i += 1
            elif c == quote:
                quote = ''
        elif c in '"\'':
            quote = c
        elif c in '([{':
            depth += 1
        elif c in ')]}' and depth:
            depth -= 1
        elif c == ')' or c == ',' and not depth:
            found.append(text[at:i].strip())
            at = i + 1
            if c == ')':
                return found, i
        i += 1


def reach(thing):
    """How to write `thing->` for the argument that is the object."""
    if thing == 'this':
        return ''
    if re.fullmatch(r'&[\w.>\[\]-]+', thing):
        return thing[1:] + '.'
    if re.fullmatch(r'\w[\w.>\[\]-]*(\(\))?', thing):
        return thing + '->'
    return f'({thing})->'


def callers(text, methods, nearest):
    """Change F(object, ...) to object->Name(...) for each symbol F that is a method."""
    names, count = dict(methods), 0
    for m in re.finditer(r'^(?!typedef)\w[\w ]*?[ *]+(\w+)\([^()]*\) asm\("(\w+)"\);\n', text, re.M):
        if m[2] in methods and m[1] not in ('return',):
            names[m[1]] = methods[m[2]]
    for symbol, (owner, name, params) in names.items():
        if symbol not in text:
            continue
        text = re.sub(rf'^(?:extern "C" )?(?!return|else)\w[\w ]*?[ *]+{symbol}\([^()]*\)(?: asm\("\w+"\))?;\n', '', text, flags=re.M)
        at = 0
        while True:
            m = re.compile(rf'(?<![\w>.:"]){symbol}\(').search(text, at)
            if not m:
                break
            line = text[text.rfind('\n', 0, m.start()) + 1:m.start()]
            if re.match(r'(extern "C" )?\w[\w ]*[ *]+$', line) and not re.match(r'\s|return|else', line) or line.startswith(' *'):
                at = m.end()                    # still a function of its own
                continue
            args, end = arguments(text, m.end())
            if not args[0] or len(args) != len(params.split(',')) + (params != ''):
                at = m.end()
                continue
            to = reach(args[0])
            if not to:                          # a method of a nearer class may hide it
                here = re.findall(r'^\w[^;\n]*?\b(\w+)::[~\w]+[^;\n]*\{', text[:m.start()], re.M)
                if here and nearest(here[-1], name) != owner:
                    to = owner + '::'
            text = f"{text[:m.start()]}{to}{name}({', '.join(args[1:])}){text[end + 1:]}"
            at = m.start()
            count += 1
    return text, count


def convert(path):
    text = open(path).read()
    decls, base = classes(text)
    shared, more = classes(headers(path))
    base = {**more, **base}
    for symbol, found in shared.items():
        decls.setdefault(symbol, []).extend(d[:3] + (0,) for d in found)
    alias = dict((b, a) for a, b in re.findall(r'^typedef (\w+) (\w+);', text, re.M))
    done = {}
    free = set(re.findall(r'^(?:extern "C" |static |inline )*\w[\w ]*?[ *]+(\w+)\([^;]*?\) \{', text, re.M))

    def ancestors(cls):
        while cls:
            yield cls
            cls = base.get(cls)

    def nearest(cls, name):
        """The class whose method a plain call of name inside cls reaches."""
        for kind in ancestors(cls):
            if any(d[0] == kind and d[1] == name for known in decls.values() for d in known):
                return kind

    def swap(m):
        cls = alias.get(m['cls'], m['cls'])
        found = [d for d in decls.get(m['name'], []) if d[0] in ancestors(cls) and d[3] < m.start()]
        if not found:                           # written for a base of the one class that has it
            found = [d for d in decls.get(m['name'], []) if cls in ancestors(d[0]) and d[3] < m.start()]
            if len(found) != 1:
                return m[0]
            cls = found[0][0]
        owner, name, args, _ = found[0]
        if 'static' in m['ret']:
            return m[0]
        if owner != cls and re.search(rf'^struct {cls}\b[^;]*\{{', text, re.M):
            return m[0]                         # a class of this file, with helpers of its own
        cls = owner
        var, body = m['var'], m['body']
        mine = m['rest'].lstrip(', ')
        if mine and [a.split()[-1] for a in mine.split(',')] != [a.split()[-1] for a in args.split(',')][:mine.count(',') + 1]:
            args = mine if mine.count(',') == args.count(',') else args
        local = set(re.findall(r'\b\w+[ *]+(\w+)\s*(?==|;|,|\[|$)', body)) - {'return'}
        local |= set(re.findall(r'(\w+)(?:,|$)', args))
        body = re.sub(rf'\b{var}->(\w+)', lambda f: ('this->' if f[1] in local else '') + f[1], body)
        # A free function with the name of a method needs its scope spelled out.
        body = re.sub(r'(?<![\w>.:~])(\w+)(?=\()', lambda c: '::' + c[1] if c[1] in free and nearest(cls, c[1]) else c[1], body)
        def call(c):
            for kind, method, _, _ in decls.get(c[1], []):
                if kind in ancestors(cls) and method not in local:
                    scope = '' if nearest(cls, method) == kind else kind + '::'
                    return f'{scope}{method}(' + (c[2] or '')
            return c[0]
        body = re.sub(rf'(?<![\w>.:])(\w+)\({var}(?:(\))|, )', call, body)
        body = re.sub(rf'(?<!\.)(?<!->)\b{var}\b', 'this', body)
        done[m['name']] = name
        return f"{m['ret']}{owner}::{name}({args}) {{{body}"
    new = FUNC.sub(swap, text)
    new, calls = callers(new, {s: d[0][:3] for s, d in decls.items() if len(set(x[0] for x in d)) == 1}, nearest)
    open(path, 'w').write(unwrap(new) if done else new)
    if done or calls:
        print(f'{path}: {len(done)} methods, {calls} calls')


for f in sys.argv[1:]:
    convert(f)
