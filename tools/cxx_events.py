#!/usr/bin/env python3
"""Give raw event ids in C++ files the names in src/cxx/events.hh.

Usage: cxx_events.py FILE.cc ...

Only touches a number where it must be an event: sent, compared with `ev`, or a
case of `switch (ev)`.
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NAMES = {int(v, 0): n for n, v in re.findall(r'#define (EV_\w+)\s+(\w+)', open(ROOT + '/src/cxx/events.hh').read())}
NUM = r'(0x10[01][0-9A-Fa-f]|[123])\b'
SENT = [r'((?:\.|->|\b)Send\()', r'(\bSendMessageToPlayer(?:Variant)?\([^,()]+, \w+, )',
        r'(\bCollisionCheckWrapper\([^,()]+, \w+, )', r'(\bCheckEntityPointCollisionWithOffsets\([^,()]+, \w+, )',
        r'(\bCheckPointCollisionAndNotify\((?:[^,()]+, ){2}[^,]+, \w+, )', r'(\bev [!=]= )']


def name(value):
    return NAMES.get(int(value, 0), value)


def cases(text):
    """Name the cases that belong directly to a switch (ev)."""
    out, stack, at = [], [], 0
    for m in re.finditer(r'/\*.*?\*/|"[^"\n]*"|switch \((\w+)\) \{|[{}]|case ' + NUM + ':', text, re.S):
        if m[1]:
            stack.append(m[1])
        elif m[0] == '{':
            stack.append(stack[-1] if stack else '')
        elif m[0] == '}':
            stack.pop()
        elif m[2] and stack and stack[-1] == 'ev':
            out += text[at:m.start()], 'case ' + name(m[2]) + ':'
            at = m.end()
    return ''.join(out) + text[at:]


for path in sys.argv[1:]:
    old = open(path).read()
    new = old
    for p in SENT:
        new = re.sub(p + NUM, lambda m: m[1] + name(m[2]), new)
    new = cases(new)
    if new == old:
        continue
    if 'events.hh' not in new and os.path.basename(path) != 'game.hh':
        new = re.sub(r'^(#include [^\n]*\n)(?!#include)', r'\1#include "events.hh"\n', new, count=1, flags=re.M)
    open(path, 'w').write(new)
    left = re.findall(r'[^\n]*\b0x10(?:0[0-9A-F]|1[0-8])\b[^\n]*', new)
    print(path + ':', len(re.findall(r'\bEV_\w+', new)), 'named', *left, sep='\n    ' if left else ' ')
