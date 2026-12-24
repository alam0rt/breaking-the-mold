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
| F6 | zoom out a step: smaller sprites, more of the level; after the last step back to normal |
| F7 | smooth motion on or off |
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
title menu lists the saves, newest first; erasing one has to be asked for twice. There are 32 slots: a new game takes a free one, or the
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

### Smooth motion

The game works in 50 steps a second. On a monitor that shows more than 55 pictures a
second, the port draws pictures between two steps, so that things glide instead of
stepping. `smooth = 0` in the settings (or F7) turns it off.

- Everything is shown up to 1/50 of a second later than without it, because the way to a
  step can only be drawn once the step is known.
- Only places are worked out in between: sprites, layers, and the corners of ropes and
  turning things. Animations still change their pictures 50 times a second or less.
- Something that moves more than 40 pixels in a step was put there, and is not moved.
- The game itself is not touched (`include/smooth.h`). If the computer cannot keep up, or
  while fast-forwarding, the steps are shown as they are.
- `PORT_SMOOTH=2` shows 2 pictures a step in tests, the last being the step itself.
  `PORT_LOG_PACE=1` logs how regular they are, and `PORT_REFRESH=144` pretends to have such
  a monitor.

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

### Title menu
The title page is a menu over a camera ride through the levels, without enemies or pickups; it
starts at the Monkey Shrines. The chosen level is shown while you browse Level Select, where every
level is open. New Game starts at Science Center, as the original's does. Passwords still use the
original's page. `menu = 0` in the settings brings the original title page back.

- Options changes most settings while you watch. Help lines name your own keys, or the buttons
  of the controller if one is plugged in. Escape goes back; Delete erases a saved game.
- The letters are those of the game's debug menu, read from the program (`menu_font = 1`), or the
  pen of its other pages, cut from the disc (`menu_font = 0`).
- `menu_song` is what it plays: the title song, the shown level's own, or another of the game's.

Code: `port/include/title.h` says what is where. For tests, `PORT_MENU=1` shows the menu in scripted
runs, `PORT_TITLE_SCENE=level,stage,x,y,dx,dy` chooses the view, `PORT_TITLE_BARE=1` leaves out the menu
and `PORT_PAD_NAMES=1` pretends that a controller is there.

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

### Zoom

`zoom` in the settings (or F6) is how many pixels of the window one pixel of the game takes. 1 shows
the most, 1920x1080 pixels of the level on a screen of that size; 0 is the original's height.

- There is more above and below as well then (`g_viewMarginY`), and things are made and kept that far
  out. So many more enemies are awake at once, and the game plays differently.
- It stops where the level would no longer fill the window. Menus, results and demos are not zoomed.
- Layers that were made for 240 lines end where the original's picture did. Backdrops continue as
  mirror images; pieces of scenery in front are cut off.
- `PORT_LOG_MEMORY=1` logs how much of the game's memory is left, and what it had no room for.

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
