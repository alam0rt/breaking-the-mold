# Skullmonkeys PC port (`port/`)

A native PC build of the Skullmonkeys decompilation. It reuses the shared game C
in `../src/` unchanged and replaces the PlayStation hardware libraries (PSY-Q:
libgpu / libgte / libspu / libcd / BIOS) with PC backends. The MIPS byte-match
build (`make check` in the repo root) is completely unaffected — the port is
additive and invisible to it.

See the full roadmap in [`../docs/plans/pc-port.md`](../docs/plans/pc-port.md).

## Status

**Phase 1 HAL backends complete.** All six SPEC backends (`gpu_gl`, `gte`,
`cd_files`, `pad_sdl`, `spu_sdl`, `bios`) provide real behaviour — 42 game-called
PSY-Q HAL symbols are strongly defined, none stubbed. `port_boot.c` drives a live
50 Hz bring-up loop (SDL2 window + GL2.1, VRAM texture, ordering-table walk,
input, VSync callback). The CD backend reads **GAME.BLB directly** as a flat
sector device; films and music come from an image of the disc. Remaining fidelity work — pixel-exact GPU
CLUT/texture sampling and SPU-ADPCM audio mixing — co-develops with Phase 2,
which converts the boot/frame/render spine to functional C and wires
`port_game_main` to the real game boot.

Quick self-tests (headless-friendly):

```bash
PORT_MAX_FRAMES=25 ./build-linux-debug/skullmonkeys      # run 25 frames then exit
PORT_FAST=1 PORT_MAX_FRAMES=1000 ./build-linux-debug/skullmonkeys  # the same steps, without waiting for the clock
PORT_GPU_SELFTEST=1 PORT_MAX_FRAMES=3 ./build-linux-debug/skullmonkeys  # draw a synthetic OT
SKULLMONKEYS_BLB=/path/to/GAME.BLB ./build-linux-debug/skullmonkeys     # other level data
```

## Playing

Start it, and drop an image of your disc on the window: `.bin`, `.cue`, `.iso` or `.img`.
That copies the game into the library, which takes some seconds and 500 MB. The image is
not needed after that. See "Game files and languages".

To play an image where it is, name it when starting (`skullmonkeys 'My disc.cue'`), or put it
into the `game/` folder beside the settings, which Enter opens. The line `game` in the
settings remembers it; Options, Game files can import it later.

- The European, French, German and US versions play. The Japanese one does not yet.
- GAME.BLB alone is enough to play, without music and films.
- In the repository, `disks/blb/GAME.BLB` and the images in `disks/` are found by themselves.
- `SKULLMONKEYS_DISC=path` or `SKULLMONKEYS_BLB=path` is for one run, and is not remembered.
- A test (`host_options_scripted`) never asks: without a game it ends with 1.

| Key | |
|---|---|
| Arrows or WASD | move |
| Space / Left Shift / Left Ctrl | Cross (jump) / Square (run) / Circle |
| Enter or Escape | Start |
| F11 or Alt+Enter | fullscreen |
| P or Pause | freeze the port (the game's own pause is Start) |
| Backspace, held | fast-forward, up to 4x |
| - and = | volume |
| F12 | screenshot, saved beside the settings file |
| Ctrl+Q | quit |

A controller works too, and can be plugged in at any time. The game also freezes
while another window has the focus.

The settings and all button bindings are in `skullmonkeys.ini`, which the first
run writes (on Linux in `~/.local/share/skullmonkeys/`; the log prints the path).
`PORT_CONFIG=path` uses another file. Quick keys that a binding also uses do both.

The results screen after each world saves the game by itself. "Load game" on the
title menu lists the saves, newest first; erasing one has to be asked for twice. There are 32 slots: a new game takes a free one, or the
oldest if none is free, and a loaded game goes on in its own. They are in
`skullmonkeys.sav`, beside the settings; `PORT_SAVES=path` uses another file. A
damaged file is renamed to `.bad`. Passwords still work, from the same page, unless a mod turns them off: evil-engine does,
and its setting `passwords=1` brings them back. Without saves there are always passwords.

A run driven by a test (`PORT_MAX_FRAMES`, `PORT_AUTOINPUT`, `PORT_CAPTURE`,
`PORT_TRACE_*`) reads no settings or saves unless `PORT_CONFIG` or `PORT_SAVES` names a file, and never
freezes for a lost focus, so that it gives the
same result everywhere. None of the port's own settings may change what the game computes.

### Game files and languages

More discs can be dropped on the window at any time. Options, Game files lists them, and says
which one gives the levels (the base). Options, Language takes the menu pictures, loading and
result screens, credits and films from a disc in another language. Pictures inside the levels,
and the original pause page, stay those of the base. Both change at the next start.

    library/<SHA-256 of the image>.txt      the receipt
    library/objects/<SHA-256 of the file>   GAME.BLB, films, music and the program, each once

- What several discs have in common is stored once: a second language takes 250 MB.
- A receipt names the source file and its SHA-256, the `.cue`, the disc ID, and the place and
  SHA-256 of every file that was kept. Verify files compares them. That shows that nothing has
  changed since the import. "Known release" means that GAME.BLB and the program are those of a
  European, French, German or US disc.
- Dropping the same disc again repairs damaged files.
- The music is the same on all discs. If there is an `.iso` and a `.bin`, the `.bin` gives the
  films and music, as it has all of the sound.
- Japanese discs are kept, but cannot be chosen.

### Films and music

These are only on the disc, not in GAME.BLB. If the port plays from GAME.BLB,
it looks for an image (`.bin`, `.img` or `.iso`) in the current folder, `disks/`,
`disks/pal/`, `game/` and beside GAME.BLB. Without one the films are skipped and there is no music; the loading pictures and credits still show.

- **Use a raw image (2352 bytes a sector, `.bin`) if you can.** A plain `.iso` (2048)
  has lost a ninth of the sound of every film and song: 6 of every 53 ms. The port
  fills those holes with a guess from the sound around them (`spec/xa.c`).
- Any button skips one film; Start skips the whole introduction. `films = 0` in the
  settings leaves out the films and the notices before the menu.
- At Game Over, Triangle goes on and Start ends the game, as the picture says.
- Tests show no films unless `PORT_FILMS=1`, and have no music with `PORT_NO_AUDIO=1`.
  `PORT_AUDIO_DUMP=path.wav` records what is played.

## Mods

Whatever changes the game or adds to it is a mod in `../mods`, built in unless you say
otherwise: `make port MODS=none`. See [mods/README.md](../mods/README.md). F6 to F10 and the
title menu are theirs. Code in `port/` must not refer to a mod; it offers hooks
(`include/port_hooks.h`).

## Building

Inside the Nix dev shell (`nix develop` / `direnv allow`), which provides the
32-bit toolchain (`port-cc` → `gcc_multi`), 32-bit SDL2/OpenGL, CMake and Ninja:

```bash
cd port
cmake --preset linux-debug        # configure (Ninja); auto-generates the stub TUs
cmake --build --preset linux-debug
./build-linux-debug/skullmonkeys   # opens a window, aborts on first stub (Phase 0)
```

Presets: `linux-debug`, `linux-release`, `linux-debug-make` (Make instead of
Ninja), plus `windows` / `macos` placeholders.

If SDL2 isn't found, the build falls back to a **windowless** boot that still
links and exercises the HAL-abort path (enough to validate the toolchain).

## How it works (the coexistence mechanism)

The MIPS build never defines `TARGET_PC` and never sees `port/`, so it stays
byte-identical. The PC build differs only through a preprocessor pivot injected
by CMake (`-include port_config.h -DTARGET_PC`):

- **`INCLUDE_ASM(...)` → empty** on PC ([`include/port_config.h`](include/port_config.h)
  defines it before `common.h`). Each shelved function's symbol is satisfied by
  a **weak stub**, or by a real functional-C body once written.
- **Register pins / clobber fences** — the decomp's MIPS-only
  `register T x asm("$N")` pins and `__asm__ volatile("" ::: "$N")` fences are
  swept by [`../tools/portize.py`](../tools/portize.py) to `PSX_REG("$N")` /
  `PSX_CLOBBER("$N")`, which expand to the identical tokens on MIPS (byte-neutral)
  and to nothing on x86.
- **`_autostubs.c`** (generated): a weak `void NAME(void){ port_stub("NAME"); }`
  for every asm-only function. Weak → a real strong body overrides it.
- **`_autoglobals.c`** (generated): weak backing storage for every absolute-address
  global (from `../symbol_addrs.txt` + `asm("D_…")` aliases). Weak → a real C
  definition overrides it.
- Both generated by [`../tools/gen_port_stubs.py`](../tools/gen_port_stubs.py),
  re-run automatically at CMake configure time.

As functions byte-match (or get functional-C bodies), the strong definition
shadows the weak stub — the port strictly improves with no divergence and
nothing to hand-sync.

## Layout

```
port/
  CMakeLists.txt        native 32-bit build; globs ../src + spec/ + decomp/
  CMakePresets.json     linux/windows/macos presets (Ninja default)
  include/
    port_config.h       TARGET_PC pivot: 32-bit assert, INCLUDE_ASM no-op
    psyq_pc.h           PC reconstruction of PSY-Q TYPES (32-bit layouts)
    LIB{API,GTE,GPU,CD,SPU,ETC,PAD}.H  thin shims -> psyq_pc.h
    port_runtime.h      port_stub / port_log / port_panic / port_game_main
  spec/                 SPEC_PSXPC layer — hardware REPLACED on PC
    port_runtime.c      port_stub(), logging, weak port_game_main
    host_main.c         SDL window + real main(); drives the game boot
    host_options.c      the settings file (skullmonkeys.ini)
    game_files.c        finds the player's copy of the game, or asks for it
    library.c           the imported games, and which files are played
    library_store.c     importing and checking them
    language.c          levels of one disc with the language of another
    saves.c             the file with the saved games
    native_art.c        sprites for the load page, made from the disc's own art
    hal_stubs.c         weak aborting bodies for the whole PSY-Q HAL surface
    (gpu_gl.c, gte.c, spu_sdl.c, cd_files.c, pad_sdl.c, bios.c — Phase 1)
  cxx/                  builds ../src/cxx for the host; extra/ is the port's own C++
  decomp/
    _autostubs.c        GENERATED weak function stubs
    _autoglobals.c      GENERATED weak global backing storage
```

## Invariants

- **Never regress the byte-match.** Every port change must keep `make check`
  green in the repo root. The pin/fence sweep expands byte-identically on MIPS.
- **32-bit is load-bearing**, not a preference: the engine overlays pointers at
  fixed struct offsets and strides 8-byte callback slots. A `_Static_assert` in
  `port_config.h` hard-fails a 64-bit build.
