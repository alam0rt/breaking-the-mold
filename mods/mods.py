#!/usr/bin/env python3
"""Which mods go into a build, and in which order.

    mods.py order BUILD MODS     the mods, one a line, what is needed first
    mods.py table BUILD MODS     the C table of them, for mods/evil-engine
    mods.py graph                what needs what
    mods.py check                do all changes to the game's code fit? Builds nothing
    mods.py new NAME             a mod to start from, which builds as it is

BUILD is pc or psx. MODS is all, none, or names with commas between; what they
need is added. See mods/README.md for what a mod consists of.
"""
import difflib
import os
import re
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


def game_files():
    """The game's code as the port has it: {file: text}, before any mod."""
    src = os.path.join(os.path.dirname(HERE), 'src', 'cxx')
    files = {n: open(os.path.join(src, n)).read() for n in sorted(os.listdir(src)) if n.endswith(('.cc', '.hh'))}
    path = os.path.join(os.path.dirname(HERE), 'port', 'cxx', 'patches.py')
    found = {}
    with open(path) as f:
        exec(compile(f.read(), path, 'exec'), found)
    for file, old, new, _ in found['PATCHES']:
        files[file] = files[file].replace(old, new)
    return files


def nearest(old, text):
    """The line of the text that is most like the start of `old`, and how much."""
    first = next((l.strip() for l in old.splitlines() if l.strip()), '')
    best, at = 0, 0
    match = difflib.SequenceMatcher(None, '', first, autojunk=False)
    for i, line in enumerate(text.splitlines(), 1):
        match.set_seq1(line.strip())
        if match.real_quick_ratio() > best and match.quick_ratio() > best and match.ratio() > best:
            best, at = match.ratio(), i
    return at, best


def misfits(names, files):
    """What does not fit when these mods go into one build, as text."""
    files, before, found = dict(files), {}, []
    for name in names:
        for file, old, new, count in patches(name)[0]:
            if file not in files:
                found.append(f'{name}: there is no file {file}')
                continue
            text = files[file]
            there = text.count(old)
            if there == count:
                files[file] = text.replace(old, new)
                before.setdefault(file, []).append((name, text))
                continue
            first = next((l.strip() for l in old.splitlines() if l.strip()), '')
            say = f'{name}: {file} has this {there} times instead of {count}:\n        {first[:100]}'
            # The last change after which it no longer fitted.
            steps = before.get(file, [])
            culprit = next((steps[i][0] for i in reversed(range(len(steps))) if steps[i][1].count(old) == count), None)
            if culprit:
                say += f'\n    it fitted until {culprit} changed that place'
            elif not there:
                line, like = nearest(old, text)
                if like > 0.6:
                    say += f'\n    most like it, with the mods before: line {line}:\n        {text.splitlines()[line - 1].strip()[:100]}'
            found.append(say)
    return found


def check(mods=None):
    """[(which build, what does not fit)]: all mods together, and each with what it needs."""
    mods = load() if mods is None else mods
    files, bad, said = game_files(), [], set()
    for build in BUILDS:
        for wanted in ['all'] + [n for n in mods if build in mods[n]['builds']]:
            for say in misfits(resolve(build, wanted, mods), files):
                if say not in said:
                    said.add(say)
                    bad.append((f'{build}, {wanted}', say))
    for name in mods:
        folder = os.path.join(HERE, name, 'pc')
        for file in sorted(os.listdir(folder)) if os.path.isdir(folder) else []:
            with open(os.path.join(folder, file)) as f:
                text = f.read()
            table = re.search(r'PortSetting k_settings\[\] = \{\n(.*?)^\};', text, re.S | re.M)
            said = re.search(r'\.settingCount = (\d+)', text)
            if table and said and int(said[1]) != (has := len(re.findall(r'^    \{ "', table[1], re.M))):
                bad.append((name, f'{file} has {has} settings, but .settingCount = {said[1]}: the rest cannot be reached'))
    seen = {}
    for name in mods:
        folder = os.path.join(HERE, name, 'game')
        for file in sorted(os.listdir(folder)) if os.path.isdir(folder) else []:
            if file in seen or file in files:
                bad.append(('game/', f'{file} is in {name} and in {seen.get(file, "src/cxx")}'))
            seen[file] = name
    return bad


NEW = {
    'mod.toml': """description = "What it does, in one line"
builds = ["pc"]
needs = ["evil-engine"]
""",
    'README.md': """# {title}

What it does, for a player. `{c} = 1` in the settings or the menu turns it on;
`PORT_{C}=1` does in a test.

With it off, and in demos, the game plays as before.
""",
    'patches.py': '''"""Changes to the game's code (src/cxx), see include/{c}.h. All do nothing when it is off.

Each is (file, text that is there, text instead, how often it is there).
`python3 mods/mods.py check` says whether they fit, without building.
"""
HEADERS = ['{c}.h']
PATCHES = [
    # Klaymen on foot, once a step.
    ('player.cc', '    push = 0;\\n    driftY = 0;\\n    if (!g_pGameState->worldFrozen) {{\\n        CheckTiles();',
     '    push = 0;\\n    driftY = 0;\\n    {c}_step(this);\\n    if (!g_pGameState->worldFrozen) {{\\n        CheckTiles();', 1),
]
''',
    'include/{c}.h': """/* {c}.h  --  what {name} does, and where it is called from. */
#ifndef MOD_{C}_H
#define MOD_{C}_H
#ifdef __cplusplus
extern "C" {{
#endif

int  {c}_wanted(void);          /* the setting */
void {c}_step(void *player);    /* once a step of 20 ms, after he has moved */

#ifdef __cplusplus
}}
#endif
#endif
""",
    'game/{c}.cc': """/*
 * {title}: the part that knows the game. C++ like the game's own
 * (port/cxx/README.md). Speeds are 16.16 pixels a step, of which there are 50 a second.
 */
#include "player.hh"
#include "{c}.h"

static u8 On() {{ return {c}_wanted() && !g_pGameState->demo; }}

extern "C" void {c}_step(void *player) {{
    Player *p = (Player *)player;
    if (!On()) return;
    /* For a start: p->x, p->y, p->velY, p->pInput->pressed & jumpButton ... */
    (void)p;
}}
""",
    'pc/{c}_pc.c': """/* {title}: the setting. What else a mod can do is in mods/evil-engine/include/evil.h. */
#include <stdlib.h>

#include "evil.h"
#include "{c}.h"

static int s_on;

int {c}_wanted(void) {{
    static int forced = -1;
    if (forced < 0) {{
        const char *env = getenv("PORT_{C}");
        forced = env && atoi(env);
    }}
    return forced || s_on;
}}

static const PortSetting k_settings[] = {{
    {{ "{c}", &s_on, 0, 1, "what it does, for the settings file",
      SETTING_GAME, "{LABEL}", "WHAT IT DOES, FOR THE MENU" }},
}};
const EvilMod evil_{c} = {{ .name = "{name}", .settings = k_settings, .settingCount = 1 }};
""",
}


def new(name, root=HERE):
    """Write mods/NAME. Returns the files."""
    if not re.fullmatch(r'[a-z][a-z0-9]*(-[a-z0-9]+)*', name):
        raise ModError(f'{name!r}: small letters and digits, with - between words')
    if os.path.exists(os.path.join(root, name)):
        raise ModError(f'mods/{name} is there already')
    c = name.replace('-', '_')
    words = dict(name=name, c=c, C=c.upper(), LABEL=name.replace('-', ' ').upper(), title=name.replace('-', ' ').capitalize())
    taken = {f for m in load(root) for part in ('game', 'include', 'pc') if os.path.isdir(os.path.join(root, m, part))
             for f in os.listdir(os.path.join(root, m, part))} | set(game_files())
    written = {path.format(**words): text if path == 'mod.toml' else text.format(**words) for path, text in NEW.items()}
    for path in written:
        if path.count('/') and os.path.basename(path) in taken:
            raise ModError(f'there is a file {os.path.basename(path)} already; take another name')
    for path, text in written.items():
        full = os.path.join(root, name, path)
        os.makedirs(os.path.dirname(full), exist_ok=True)
        with open(full, 'w') as f:
            f.write(text)
    return [f'mods/{name}/{path}' for path in written]


def main():
    try:
        if sys.argv[1:2] == ['graph'] and len(sys.argv) == 2:
            for name, mod in load().items():
                print(f'{name} [{", ".join(mod["builds"])}]' + ''.join(f'\n    needs {n}' for n in mod['needs']))
        elif sys.argv[1:] == ['check']:
            bad = check()
            for build, say in bad:
                print(f'[{build}] {say}')
            if bad:
                sys.exit(f'mods: {len(bad)} do not fit')
            print('mods: all changes fit')
        elif sys.argv[1:2] == ['new'] and len(sys.argv) == 3:
            print('\n'.join(new(sys.argv[2])))
        elif sys.argv[1:2] in (['order'], ['table']) and len(sys.argv) == 4:
            names = resolve(*sys.argv[2:])
            print('\n'.join(names) if sys.argv[1] == 'order' else table(names))
        else:
            sys.exit(__doc__)
    except ModError as e:
        sys.exit(f'mods: {e}')


if __name__ == '__main__':
    main()
