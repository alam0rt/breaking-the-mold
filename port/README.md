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
PORT_GPU_SELFTEST=1 PORT_MAX_FRAMES=3 ./build-linux-debug/skullmonkeys  # draw a synthetic OT
SKULLMONKEYS_BLB=/path/to/GAME.BLB ./build-linux-debug/skullmonkeys     # other level data
```

## Playing

Start it from the repo root, or name an image of your disc with `SKULLMONKEYS_DISC`.
An image is all it needs; `SKULLMONKEYS_BLB` names a loose GAME.BLB instead.

| Key | |
|---|---|
| Arrows or WASD | move |
| Space / Left Shift / Left Ctrl | Cross (jump) / Square (run) / Circle |
| Enter or Escape | Start |
| F6 | clay balls in random colours, on or off |
| F8 | the level editor |
| F9 | Super Clay Boy on or off |
| F10 | wide view on or off |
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
title menu lists the saves, newest first; left and right change the slot, and Erase
has to be pressed twice. There are 32 slots: a new game takes a free one, or the
oldest if none is free, and a loaded game goes on in its own. They are in
`skullmonkeys.sav`, beside the settings; `PORT_SAVES=path` uses another file. A
damaged file is renamed to `.bad`. Passwords still work, from the same page.

A run driven by a test (`PORT_MAX_FRAMES`, `PORT_AUTOINPUT`, `PORT_CAPTURE`,
`PORT_TRACE_*`) reads no settings or saves unless `PORT_CONFIG` or `PORT_SAVES` names a file, and never
freezes for a lost focus, so that it gives the
same result everywhere. None of the settings may change what the game computes,
except `wide` and `super`.

### Level editor

F8 opens the stage you are in, where you are. The game waits meanwhile.

| | |
|---|---|
| 1 Tiles | Left paints, right (or a right-drag for a block) picks up. Drag over the tiles at the side for a block too. "+Ground" copies the ground with the tiles. |
| 2 Ground | What can be stood on, walls, pits, poles and what hurts. Left paints, right picks up. |
| 3 Things | Enemies, platforms, pickups and sounds. Choose one at the side and click to add it. Drag to move, Del, Ctrl+D copies. |
| 4 Zones | Exits, wind, camera, secrets and the player's colour. Drag; the yellow corner changes the size. |
| 5 Start | Where the stage starts. |
| Wheel, middle-drag, arrows or WASD | Zoom and move. |
| G, H, L, E | Show the ground, the things, a grid; erase. |
| Ctrl+Z, Ctrl+Y, Ctrl+S | Undo, redo, save. |
| F5 / F6 | Play from the mouse / from the start of the stage. |
| F8, Esc | Back to the game, with the changes. |

The numbers at the side change with - and + or the wheel: Shift by 10, Ctrl by 100.

Ctrl+S writes `stages/PHRO-1.txt` beside the settings. It is text and says only what is different
from the disc, so it holds none of the game's art and can be shared. The port uses it
whenever that stage is loaded; delete it for the original. Changes that were not saved when the
program ended are in `PHRO-1.unsaved.txt`.

It cannot draw new tiles, make a stage bigger or change paths. A new thing that follows a path
or belongs to a switch copies its number from one already in the stage.

### Super Clay Boy

`super = 1` in the settings, or F9 at any time, makes Klaymen move like Super Meat Boy.
It is for the levels on foot; Finn, Runn, Soar and Glide play as before, and so do demos.

- He runs at 5.5 pixels a frame instead of 4, and stops and turns almost at once, on the
  ground and in the air.
- He takes off as soon as jump is pressed. A held jump is as high as the original's; let go
  for a lower one. It also works up to 6 frames after running off an edge.
- Hold towards a wall in the air to slide down it, and press jump to leap off.
- The next try starts half a second after dying, at the last checkpoint. No life is lost.

The levels were not made for this: walls can be climbed that were meant to end the level.
The numbers are at the top of `cxx/extra/super.cc`.

### HD pack

`tools/hdpack.py` makes better pictures from your own copy of the game, for the port to
show instead of the disc's:

    uv run tools/hdpack.py build --game 'Skullmonkeys.bin'

`--game` takes an image of the disc (`.bin`, `.cue`, `.img`, `.iso`) or GAME.BLB. It needs
ffmpeg, and should have a graphics card: about 20 seconds a picture on a GTX 1650. A run
that was stopped goes on where it was. `hdpack.py settings hdpack.toml` writes a file with
the settings, for `--settings`.

- It makes the stills (loading screens, Game Over, the notices and the credits; 49 in the
  PAL version), the sprites and the levels' tiles.
- Sprites keep their size and outline. The pack holds what the palette's 32 shades of each
  colour could not, and the port adds it while drawing, so fades
  and flashes work as before. There are 2755 pictures. If you have trained a model for the
  game's art with `tools/restore.py`, it is used; else the public one, which smooths more
  and needs 15 to 30 minutes on an RTX A1000.
- The tiles are cleaned as parts of the whole background, in up to four of the places where
  each is used. Colours that move through a palette stay as they are. This needs the model
  for the game's art; without it the disc's tiles are shown.
- `[films] make = "clean"` cleans the films with `tools/restore.py`. Its model is not public,
  so this needs a model of your own in `.cache/hd-films`; the default is `"off"`.
- The pictures keep their own size, 320x256, in 24-bit colour and without the marks of the
  compression. `make = "hd"` in the settings enlarges them to 1280x1024 as well.
- The pack goes to `hd/` beside the settings file, where the port looks for it; `PORT_HD=`
  names another folder, and `hd = 0` in the settings leaves it out.
- It is made of the game's art, so do not share it. The tool itself holds none, and only
  fetches a public model.

### Films and music

These are only on the disc, not in GAME.BLB. The port looks for an image (`.bin`, `.img`
or `.iso`) in the current folder, `disks/`, `disks/pal/` and beside GAME.BLB. Without one
the films are skipped and there is no music; the loading pictures and credits still show.

- **Use a raw image (2352 bytes a sector, `.bin`) if you can.** A plain `.iso` (2048)
  has lost a ninth of the sound of every film and song: 6 of every 53 ms. The port
  fills those holes with a guess from the sound around them (`spec/xa.c`).
- Any button skips one film; Start skips the whole introduction. `films = 0` in the
  settings leaves out the films and the notices before the menu.
- At Game Over, Triangle goes on and Start ends the game, as the picture says.
- Tests show no films unless `PORT_FILMS=1`, and have no music with `PORT_NO_AUDIO=1`.
  `PORT_AUDIO_DUMP=path.wav` records what is played.

### Wide view

A window wider than 4:3 shows more of the level, up to a little over 32:9. Resize
the window or go fullscreen; `wide = 0` in the settings (or F10) keeps to 4:3.

- The game goes on working with 320 pixels, and up to 272 more are shown on each side
  (`g_viewMargin`, see `include/view.h`). So menus, bosses and effects keep their
  places. The corner counters move out to the sides.
- Things are made, and kept, as far out as they can be seen. Timing can differ a
  little from 4:3: a fire that is seen earlier also starts earlier.
- The menus, results pages and recorded demos stay 4:3. Levels narrower than the
  view, such as some boss fights, are shown no wider than they are.
- Fixed backdrops are only 320 pixels wide. They continue as mirror images.
- `PORT_EDIT=60` opens the level editor at that frame, `PORT_EDIT_SCRIPT` is a file of mouse and
  key input for it (see `read_script` in `editor/editor.c`), and `PORT_STAGES` is the folder of
  stage files. Tests use no stage files unless it is set.
- `PORT_VIEW=568` opens a window that wide (times 240), also in tests.

What this changes in the game's own C++ is listed in `cxx/patches.py`.

The picture is drawn off-screen at a whole multiple of its size (320x240, or wider) and then scaled to
the window: drawn at any other size, sprites and tiles show thin lines at their edges.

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
    saves.c             the file with the saved games
    hd_pack.c, jpeg.c   pictures and films from the player's HD pack
    native_art.c        sprites for the load page, made from the disc's own art
    hal_stubs.c         weak aborting bodies for the whole PSY-Q HAL surface
    (gpu_gl.c, gte.c, spu_sdl.c, cd_files.c, pad_sdl.c, bios.c — Phase 1)
  editor/               the level editor: editor.c, stage.c (reading, changing, saving a stage)
    object_list.c       GENERATED by ../tools/gen_object_catalog.py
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
