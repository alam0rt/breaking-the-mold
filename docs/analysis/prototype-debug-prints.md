---
title: "Prototype debug prints (recoverable instrumentation)"
category: analysis
tags: [analysis, prototype, debug, prints]
---

# Prototype debug prints (recoverable instrumentation)

Status: **in-flight / partial retail mapping confirmed (2026-06-21).** Source =
beta debug build `disks/prototype/ext/SLUS_006.01` (US, 639 KB, Dec 16 1997).
Retail target = `SLES_010.90` (PAL). Addresses below are **prototype vaddrs**
unless marked "retail". The prototype is *not* symbol-rich — no `.SYM`, no
`assert(__FILE__)` strings. The only recoverable instrumentation is game
`printf`/`FntPrint` call sites whose format strings name the values they print.

## Two debug output channels

- **`printf`** (proto `0x8008cd78`) — TTY/console. **Stripped from retail**:
  none of the `printf` format strings below survive in the retail binary
  (verified: `Layers = %d`, `TUs = %d`, `ram u=%d`, `FC8B=%d`, `ProgEnd = `,
  `MISSING SEQ` all return zero hits in `bin/SLES_010.90`). The whole call
  blocks were `#ifdef`-compiled out, so there is usually **no retail function
  to add them back to** — they'd be reconstructed as DEBUG-only code.
- **`FntPrint`** (on-screen font, retail `0x800892E4`) — **partly survives in
  retail**. Retail has exactly **5** `FntPrint` call sites (verified via `jal`
  scan of `.text`):
  - `0x80061014` + `0x80061150` — `PlayerCallback_DebugCameraUpdate` (#4 below)
  - `0x80082C90` + `0x80082CA8` + `0x80082CB8` — `ProcessDebugMenuInput`
    (new finding, see §5).

  No other HUD survives.

*(Corrected 2026-12-23: proto `0x8008cd78` pairs with retail `FntPrint`, so the
sites marked "printf" below print on screen, not to a console. The strings are
still absent from retail.)*

## Shared debug globals

*(Corrected 2026-12-23. This page used to say that these were separate from the
retail globals.)* They are the same variables, in the same `$gp` slots:

| Prototype | Retail | Name | Role |
|---|---|---|---|
| `0x800AAE50` (`$gp+0`) | `0x800A5954` | `g_pBlbHeapBase` | graphics context and heap; the counters below are fields of it |
| `0x800AAE54` (`$gp+4`) | `0x800A5958` | `g_GameFlags` | debug flags |

### What the debug flags do

`ProcessDebugMenuInput` (proto `0x80086248`) toggles these while pad bit `0x100`
is held. "Pad" is the bit tested in the new-presses word.

| Flag | Pad | Effect in the prototype | In retail |
|---|---|---|---|
| `0x001` | `0x0010` | player debug camera, tile-cell overlay | camera only, cheat 14 |
| `0x002` | `0x0008` | `main` waits two vertical blanks per frame; clears `0x004` | yes, by cheat |
| `0x004` | `0x0002` | frame-step loop in `main`; clears `0x002` | the wait test (`& 6`) remains, not the loop |
| `0x008` | `0x0040` | a cross at each entity's position | no |
| `0x010` | `0x0080` | each entity's `+0x48` rectangle | no |
| `0x020` | `0x0020` | each entity's sprite box; also read by `LoadTileDataToVRAM` | no |
| `0x040` | `0x0004` | memory, layer and timing text; clears `0x080` | no |
| `0x080` | `0x0001` | level menu; clears `0x040` | yes, by cheat |
| `0x100` | `0x1000` | two extra drawing passes in `FlushDebugFontAndEndFrame` (`80016288`, `800165FC`), not examined | no |

Pad `0x4000` in the same function fills the player's inventory: 99 lives, 20 orbs,
7 of several power-ups.

### A virtual function that only the debug build has

Every prototype entity vtable has one more entry than its retail twin: 4 against
3, and 11 against 10 for menu buttons. The extra one sits between `Place` and `Flush`. The
base version (proto `0x800204AC`) draws the overlays for `0x008`, `0x010` and
`0x020`. The player overrides it (proto `0x8005D8F8`) to draw the tile cells around it.

### Frame timing text

With `0x040` set, `main` times each part of the frame. The letters are in the
binary; what they stand for is not.

| Text | Printed after |
|---|---|
| `A=` | the tick |
| `R=` | the `Place` pass (`EntityTickLoop`) |
| `FW=` | `WaitForVBlank` |
| `D=` | `RenderEntities` |
| `BW=`, `B=` | `DrawSync` |
| `L=` | the `Flush` pass |

### Loading-screen entries `PIRA` and `LEGL`

Decoded from the PAL data file: `PIRA` (sector 2) is an anti-piracy warning
("PIRACY harms Consumers as well as legitimate Developers..."), and `LEGL`
(sector 12) is the copyright and trademark notice. An earlier version of this page
paired each name with the next entry's picture; see `../blb/header.md`.

### Error messages, by retail function

| Message | Function in `src/cxx` |
|---|---|
| `MISSING SEQ $%x` | `Entity::ApplyChanges` |
| `hold count = 0` | `Entity::LoadFrame`, which divides by `holdCount` |
| `event not found` | `Entity::FindEvent` |
| `No tile anim seq!!` | `TileAnim::TileAnim` |
| `Overlay has no size!` | two functions that make a sprite's drawing area |
| `Too many resident seqs!` | `ResidentSeqs::Load` |
| `Master has no size!!` | `Afterimage::Afterimage` |
| `sndEfx Overflow` | `UploadAudioToSPU` |
| `Invalid level (num == 0)`, `(num > SubLevels)` | the level loader; `LevelData::StageCount` gives the limit |

These give some of the developers' own words: a sprite animation is a **seq**, a
frame has a **hold count** and may have an **event**, and frames kept in VRAM are
**resident**. The C++ uses them. Two are only noted:

- **SubLevels** is what we call stages. "Stage" is used everywhere here and is
  just as clear, so it stays.
- **Overlay** is probably the sprite's drawing area (`SpriteContext`). This
  message is the only place with the word, so nothing is renamed.

## Recovered call sites

### 1. Sprite sequences — `"MISSING SEQ $%x"`  (printf)
*(Corrected 2026-12-23: this was described as an audio loader.)*
- Proto format string `0x80010578`, call site `0x8001F388`.
- Retail host: `ApplyPendingSpriteState`. The "sequence" is a sprite animation:
  entity `+0xCC` is the sprite id it prints, and `+0xD8` is the frame count, which
  is 0 when the sprite was not found.

### 2. Renderer HUD — `"Layers = %d, AL# = %d"` + `"TUs = %d, (%d%%)"`  (printf)
- One function. `Layers`/`AL#` at `0x80023220`, `TUs`/`%` at `0x8002325C`.
- Gated by `0x800AAE54 & 0x40`.
- `TUs` percentage computed by reciprocal-multiply (magic `0x2e8ba2e9`) =
  `TUs * 100 / budget` → there is a fixed texture-upload budget per frame.
- Naming leads: per-frame render stats — layer count, "AL#" (active list?), and
  texture-upload count vs budget.
- Retail status: stripped — the `0x2e8ba2e9` magic constant has zero hits in
  the retail binary (verified). The whole HUD was compiled out.

### 3. Heap HUD — `"ram u=%d mu=%d f=%d"`, `"FC8B=%d, CA=%d"`, `"ProgEnd = 0x%x"`  (printf)
- One function (`0x80085D44`–`0x80085DF4`), gated by `0x800AAE54 & 0x40`.
- *(Corrected 2026-12-23: the struct is not double-buffered. `lui at,0x1; addu`
  only builds a large field offset, so read `base + parity*0x10000` below as `base`.)*
- Heap accounted in **16-byte units** (`<<4`). Stats struct fields (relative to
  `base + parity*0x10000`):
  - `+0xC094` lw — heap top / limit (`v1`)
  - `+0xC09C` lhu — used (units) → `u = top - used*16`
  - `+0xC09E` lhu — max-used (units) → `mu = top - maxused*16`; `f = used*16`
  - `+0xC0A0` lw — `ProgEnd` (program end address)
  - `+0xBC08` lhu / `+0xBC0C` lhu — `FC8B` / `CA` counters (unknown subsystem)
- Candidate struct definition (proto-only; not yet applied to a retail global):

  ```c
  /* Proto per-frame stats / heap-accounting struct (double-buffered by
   * frame parity: read at base + parity*0x10000). 0xBC08/0xBC0C are in
   * an earlier sub-region than the heap fields. */
  typedef struct {
      /* ... */
      /* 0xBC08 */ u16 fc8b_counter;     /* "FC8B" — unknown subsystem  */
      /* 0xBC0A */ u16 _pad_bc0a;
      /* 0xBC0C */ u16 ca_counter;       /* "CA"   — unknown subsystem  */
      /* ... */
      /* 0xC094 */ u32 heap_top;         /* heap top / limit address    */
      /* 0xC098 */ u32 _pad_c098;
      /* 0xC09C */ u16 heap_used_units;  /* heap allocated, /16 units   */
      /* 0xC09E */ u16 heap_peak_units;  /* heap peak-used, /16 units   */
      /* 0xC0A0 */ u32 program_end;      /* `ProgEnd` (low water mark?) */
  } ProtoStatsBuffer;
  ```
- Naming leads: a heap/memory accounting struct; these directly name several
  retail globals once the struct base is located.

### 4. On-screen coords — `"%d:(%d,%d)"`  (FntPrint, **survives in retail**)
- Retail format string: `D_80011774 = "%d:(%d,%d)\n"` (verified at file off
  `0x1f74`).
- Retail callers: `PlayerCallback_DebugCameraUpdate` (`0x80060FE8`, prints
  `(stage_index, x_pixel, y_pixel)` via two `FntPrint`s — first one is the
  `"%s\n"` level-name formatter at `D_800A5EC8`, second is the coord print).
- This one can be re-added to the matched function directly under a guard.

### 5. Debug menu (level / sub-stage selector) — `"> "`, `"  "`, `"\n"` + `"sub NN"`  (FntPrint, **survives in retail**)
**New in 2026-06-21 pass.** This is the *only* fully-intact debug HUD in the
retail build. All three remaining `FntPrint` call sites in retail live inside
one function:

- Retail host: `ProcessDebugMenuInput` (`0x80082C10`, size `0x280`), called
  once per frame from `main` near the end of the tick.
- Gate: `g_GameFlags & 0x80` (retail debug-flag word at `0x800A5958`, the same
  variable as the proto's `0x800AAE54`).
- Render loop (visible window of up to 20 items starting at scroll-top):
  ```
  FntPrint(cursor==i ? "> " : "  ");   /* D_800A6114 / D_800A6118 */
  FntPrint(g_DebugMenuItemNames[i]);   /* D_8009DDE0[i] -> "sub 01".."sub 10" */
  FntPrint("\n");                       /* D_800A611C */
  ```
- Input read via active-pad pointer `g_pCurrentInputState` at `0x800A6120`
  (`lhu 0x0` = buttons held, `lhu 0x2` = buttons pressed this frame). D-Up
  `0x1000`, D-Down `0x4000`, Start `0x40` (commit). On commit, calls
  `SetSequenceIndexByMode(&g_pGameState->stage_ctx, mode, level)` and stuffs
  the chosen level index into `GameState.direct_level_load (+0x148)`.
- "END2" sentinel item (`D_800A60A8 = "END2"`) is `strcmp`-tested against
  `g_DebugMenuItemNames[cursor]` to pick between sequence-mode `1` and `4`.

**Retail globals named from this analysis (added to `symbol_addrs.txt`):**

| vaddr        | name                      | type   | role |
|--------------|---------------------------|--------|------|
| `0x800A5958` | `g_GameFlags`             | `u16`  | bit `0x80` = debug menu enabled |
| `0x800A60B8` | `g_DebugMenuScrollTop`    | `u16`  | first visible item index |
| `0x800A60BA` | `g_DebugMenuCursor`       | `u16`  | currently selected item |
| `0x800A60C0` | `g_TotalMenuItems`        | `u8`   | upper bound on cursor |
| `0x800A6120` | `g_pCurrentInputState`    | `InputState *` | active input ptr (defaults to player 1), read by debug-menu nav |
| `0x8009DDE0` | `g_DebugMenuItemNames`    | `char *[10]` | "sub 01" … "sub 10" |
| `0x800A60A8` | `g_DebugMenuSentinelStr`  | `char[8]`    | `"END2"` — terminator marker |
| `0x800A60C4` | `g_DebugMenuSubLevelStrs` | `char[10][8]`| 10 × `"sub NN\0"` |
| `0x800A6114` | `g_DebugMenuArrowStr`     | `char[4]`    | `"> "` cursor prefix |
| `0x800A6118` | `g_DebugMenuIndentStr`    | `char[4]`    | `"  "` indent prefix |
| `0x800A611C` | `g_DebugMenuNewlineStr`   | `char[2]`    | `"\n"` |
| `0x80011774` | `g_FntFmt_StagePos`       | `char[12]`   | `"%d:(%d,%d)\n"` (#4) |
| `0x800A5EC8` | `g_FntFmt_PercentS`       | `char[4]`    | `"%s\0"` (#4 level-name) |

## Next steps

1. **DONE 2026-06-21** — Locate the retail debug HUD that survives → it's
   `ProcessDebugMenuInput` (§5). 13 retail globals named.
2. **DONE 2026-12-23** — `0x800AAE50` / `0x800AAE54` are `g_pBlbHeapBase` /
   `g_GameFlags`.
3. **DONE 2026-12-23** — #1 is `ApplyPendingSpriteState`.
4. Add a `DEBUG`-guarded print macro + debug make target; re-add #4 first (it
   maps to an already-matched function), then the reconstructed HUD fns.
