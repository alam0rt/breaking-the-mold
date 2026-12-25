# Mods

Everything that changes the game or adds to it. The repository has three layers, and
each one only knows about those above it:

| Layer | Where | What it may do |
|---|---|---|
| Original | `src/` | Matches the disc byte for byte (`make check`). Never contains a feature. |
| Port | `port/` | What is needed to run on a PC: picture, sound, input, files. It plays as the original does. |
| Mods | `mods/<name>/` | Everything else. |

The port has empty hooks (`port/include/port_hooks.h`) and does not know who fills them.
**evil-engine** does: it is the mod that all others are built on, and gives them settings,
keys and a say in each frame (`evil-engine/include/evil.h`).

| Mod | What it does | Keys |
|---|---|---|
| `evil-engine` | what the others need; goes straight to the menu (`skip_intro`); saved games only, without passwords (`passwords`) | |
| `wide-view` | wide windows show more of the level; zooming out | F10, F6 |
| `smooth-motion` | pictures between two steps of the game; far layers glide by less than a pixel | F7 |
| `level-editor` | changes a level while playing | F8 |
| `modern-feel` | Klaymen moves like in a modern platformer | F9 |
| `better-enemies` | fixes in how the enemies behave | |
| `camera` | a smoother camera that stays calm while Klaymen jumps and turns | |
| `better-water` | reflections with waves, which answer to what lands in the water; the lava lamp and the slime falls bend without kinks; water in the canals where Klaymen swims with Finn (off by default) | |
| `clean-picture` | walls with depth without bends and steps in their light; soft shadows; whole echoes in the 1970's; Klaymen and enemies fade from the light of one place to the next | |
| `records` | counts what happens in each stage, and keeps the best results | |
| `replays` | records the buttons of every run, and shows the quickest ones again; F5 starts a stage once more | |
| `phantoms` | white phantoms of how you died, and messages left in the levels; off by default, in Klassic too | |
| `title-menu` | one menu, over a ride through the levels and when a level is paused | |
| `arena` | SPACE ARENA, a map of its own in Custom Game, made from the disc's pictures | |
| `atmosphere` | FREE FALL, a map from space down through the clouds, in Custom Game | |

## Builds

```bash
make check                          # the original
make port                           # the port with all mods
make port MODS=none                 # the port by itself
make port MODS=title-menu,wide-view # these, and what they need
python3 mods/mods.py graph          # what needs what
python3 mods/mods.py new my-mod     # a mod to start from, which builds as it is
python3 mods/mods.py check          # do all changes to the game's code fit? Takes no time
```

A PSX build with mods does not exist yet; `builds` in `mod.toml` is ready for it.

## What a mod consists of

```
mods/<name>/
  mod.toml       description, builds ("pc", "psx"), needs (other mods)
  patches.py     its changes to the game's code: PATCHES and the HEADERS they use
  include/       headers
  game/*.cc      C++ like the game's own, translated with it (port/cxx/README.md)
  pc/*.c         C for the PC only
```

- All parts but `mod.toml` are optional, except that a C file defines the mod's
  `EvilMod`: `evil_modern_feel` for `modern-feel`.
- `needs` makes a graph without circles. A mod comes after what it needs, both when the
  game's code is changed and when the hooks are called. Every mod needs `evil-engine`;
  that does not have to be written down.
- `patches.py` replaces text in a copy of `src/cxx`, never in the files themselves. The
  build stops if the text is not there as often as expected. Two mods that change the
  same line do not go together, unless one needs the other and expects its text.
- File names in `game/` must be different in all mods.
- A setting with a label is in the options of the title menu by itself.
- A mod that is off changes nothing. The settings of mods that are not in a build stay
  in the settings file.

## What happens in the game

Set `.event` in the mod's `EvilMod` to be told when a stage starts or is left, of every step, and
when Klaymen jumps, bounces, lands, is hurt, dies, picks something up, uses something or finds a
secret, and when an enemy is beaten. It needs no change to the game's code, and any number of
mods can listen. `evil-engine/include/events.h` lists them. `PORT_LOG_EVENTS=1` logs them.

```c
static void event(const EvilEvent *e) {
    if (e->what == EVIL_ENEMY_BEATEN) port_log("one less, at %d,%d", e->x, e->y);
}
const EvilMod evil_my_mod = { .name = "my-mod", .event = event };
```

## Klassic, ReSkullpted and custom games

New Game asks for one of the first two (`evil-engine/include/play.h`). Klassic is the game as on the
PlayStation: all that changes how it plays or looks is off. A mod asks `evil_classic()` for that
where it asks its own setting; `EvilMod.rule` must return 0 then. In a ReSkullpted game the settings
of the mods have values that belong to it, and the player's own come back afterwards. A setting says
which with `.play`, and has `.locked = evil_locked`:

| `.play` | in ReSkullpted | where it is shown |
|---|---|---|
| `EVIL_PART` | on | Custom Game |
| `EVIL_BOX + n` | a box at New Game, off at first; the number is in the saves | New Game, Custom Game |
| `EVIL_FIXED` | as in a new settings file | Custom Game |
| 0 | the player's own | Options |

A setting that only changes the picture says so with `.looks = 1`. Options, Check Mods tests that
promise (mods/replays), so nothing in the game may depend on it: no rand(), no entity, no memory of
the game.

What changes how the game plays is a box, not a part. `classic = 1` in the settings (All As In
Klassic) does the same for custom games. Tests are neither: there the settings count as they are.

## Replays

A run is recorded as its buttons, and has to come out the same when it is played again
(`mods/replays/README.md`). So a mod that changes the game does not go by the clock, by what is
drawn, or by what it remembers of the stage before: forget that at `EVIL_STAGE_START`. An address is no
sign that something is the same as before; the next Klaymen is often made where the last one was.
`tools/check_replays.py port/build/skullmonkeys` tries it in many levels.
What counts things leaves out events with `e->watched`: a replay is being shown.

## Official runs

`mods/records` marks a stage that was finished with everything as in the original. A mod with a
`rule` counts against that by itself. One that has none, but does make a difference, sets
`EvilMod.unofficial`: the wide view and the calm camera do, because things begin when they come
into the picture. "It only changes the picture" has to be tried: the same input for 1000 steps with
the setting on and off, and the events (`PORT_LOG_EVENTS=1`) and the state of the game have to be
the same. On 2026-12-25 that was so in levels 2, 3, 6 and 13 for clean picture, better water without
the canals, and smooth motion.

## Checking

`PORT_CC=... python3 tools/check_mods.py` builds the port without mods, with all, and with
each one alone, and plays the same input through all of them with the mods off. The state
of the game in every step and the picture have to be the same.
`--only my-mod` leaves out the other mods by themselves.
