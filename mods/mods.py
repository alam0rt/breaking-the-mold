#!/usr/bin/env python3
"""Which mods go into a build, and in which order.

    mods.py order BUILD MODS     the mods, one a line, what is needed first
    mods.py table BUILD MODS     the C table of them, for mods/evil-engine
    mods.py graph                what needs what

BUILD is pc or psx. MODS is all, none, or names with commas between; what they
need is added. See mods/README.md for what a mod consists of.
"""
import os
import sys
import tomllib

HERE = os.path.dirname(os.path.abspath(__file__))
BUILDS = ('pc', 'psx')
ENGINE = 'evil-engine'


class ModError(Exception):
    pass


def load(root=HERE):
    """{name: what its mod.toml says}"""
    mods = {}
    for name in sorted(os.listdir(root)):
        path = os.path.join(root, name, 'mod.toml')
        if not os.path.exists(path):
            continue
        with open(path, 'rb') as f:
            mod = tomllib.load(f)
        unknown = set(mod) - {'description', 'builds', 'needs'}
        if unknown:
            raise ModError(f'{path}: unknown {", ".join(sorted(unknown))}')
        mod.setdefault('needs', [])
        if not mod.get('builds') or set(mod['builds']) - set(BUILDS):
            raise ModError(f'{path}: builds must be some of {", ".join(BUILDS)}')
        if name != ENGINE and ENGINE not in mod['needs']:
            mod['needs'] = [ENGINE] + mod['needs']
        mods[name] = mod
    return mods


def resolve(build, wanted, mods=None):
    """The names in an order in which each comes after what it needs."""
    mods = load() if mods is None else mods
    if build not in BUILDS:
        raise ModError(f'no build {build!r}; there are {", ".join(BUILDS)}')
    if wanted == 'all':
        names = [n for n in mods if build in mods[n]['builds']]
    else:
        names = [] if wanted in ('', 'none') else [n.strip() for n in wanted.split(',')]
    order, path = [], []

    def visit(name):
        if name in path:
            raise ModError('mods need each other: ' + ' -> '.join(path[path.index(name):] + [name]))
        if name in order:
            return
        by = f' (needed by {path[-1]})' if path else ''
        if name not in mods:
            raise ModError(f'no mod {name!r}{by}; there are {", ".join(mods)}')
        if build not in mods[name]['builds']:
            raise ModError(f'{name} is not for the {build} build{by}')
        path.append(name)
        for other in sorted(mods[name]['needs']):
            visit(other)
        path.pop()
        order.append(name)
    for name in sorted(names):
        visit(name)
    return order


def table(names):
    symbols = ['evil_' + n.replace('-', '_') for n in names if n != ENGINE]
    return '\n'.join(['/* Made by mods/mods.py. */', '#include "evil.h"',
                      *(f'extern const EvilMod {s};' for s in symbols),
                      'const EvilMod *const g_evilMods[] = { ' + ''.join(f'&{s}, ' for s in symbols) + '0 };', ''])


def patches(name):
    """(PATCHES, HEADERS) of a mod: its changes to src/cxx and the headers these use."""
    path = os.path.join(HERE, name, 'patches.py')
    if not os.path.exists(path):
        return [], []
    found = {}
    with open(path) as f:
        exec(compile(f.read(), path, 'exec'), found)
    return found['PATCHES'], found.get('HEADERS', [])


def main():
    try:
        if sys.argv[1:2] == ['graph'] and len(sys.argv) == 2:
            for name, mod in load().items():
                print(f'{name} [{", ".join(mod["builds"])}]' + ''.join(f'\n    needs {n}' for n in mod['needs']))
        elif sys.argv[1:2] in (['order'], ['table']) and len(sys.argv) == 4:
            names = resolve(*sys.argv[2:])
            print('\n'.join(names) if sys.argv[1] == 'order' else table(names))
        else:
            sys.exit(__doc__)
    except ModError as e:
        sys.exit(f'mods: {e}')


if __name__ == '__main__':
    main()
