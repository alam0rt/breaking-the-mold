---
title: "Forensic Analysis: Skullmonkeys Development Methods"
category: analysis
tags: [analysis, forensic, development, methods]
---

# Forensic Analysis: Skullmonkeys Development Methods

Sections 1–2 distinguish evidence in the PAL executable from properties of
the reconstruction. The later design and production notes are hypotheses:
recovered names and source file boundaries are not original symbols or build records.

---

## 1. Compiler & Toolchain

**GCC 2.7.2 PSX is compatible; the original build is not identified.**
> The compiler comparison below was made on 2026-12 fragments that no longer
> exist, by a part of `build_history.py` since removed; the script now only prints
> the fingerprints. `tools/cxx_check.py` compares whole files with the ROM.

The results came from `python3 tools/analysis/build_history.py`, run in the development shell from
the repository root with the existing `build/SLES_010.90.elf`. The probe
uses that ELF for symbol addresses only, links each callback at its PAL
address, and compares all instructions, including relocated calls, against
`bin/SLES_010.90`. `--identify-only` omits compilation and needs no ELF.

Results for `src/cxx/playst.cc` with the project's C++ flags (`-O3 -G8
-fno-builtin -mno-abicalls -mcpu=3000`), GNU as/ld 2.46 and maspsx:

| PSX cc1plus | maspsx profile | RidingPlatformPhysics | WalkingOnPlatform | IdleOnPlatform |
|---|---|---:|---:|---:|
| 2.7.2 | 2.86 (default) | exact 3200 B | exact 3580 B | exact 2872 B |
| 2.7.2 | 2.56 | exact 3200 B | exact 3580 B | exact 2872 B |
| 2.8.1 | 2.86 | differs 3152 B | differs 3552 B | differs 2820 B |

2.5.7 and 2.6.3 reject member-pointer conversions in the recovered translation
unit, not necessarily in the historical source. The CDK cc1plus was not
executable. The 2.7.2 PSX banner identifies a rebuild compiled by GCC 9.4.0.
These samples cannot distinguish the two assembler profiles. Neither profile
runs Sony's assembler, and GNU ld resolving known addresses does not identify
the original linker, link order, or control file.

**Historical environment.** The supplied Win32 `CC1PSX.EXE` contains
`2.7.2.SN32.3.7.0002` (SHA1 `728ce58aac328cbeba82a66348b71f9f79f2965a`).
This is the **C** compiler, not the C++ frontend. It was inspected, not run:
neither Wine nor DOSBox was on PATH. No matching historical C++ frontend,
CCPSX driver, ASPSX, PSYLINK or SDK library archives were found with the
supplied tools and headers. Replaying a period build would need those
components, a compatible host and a reconstructed link description; the
current reproducible path is a compatibility toolchain, not that environment.

**Language: evidence for C++** includes:

- **Pointers to member functions.** The "FSM slot" `{s16 lo, s16 hi, fn}` is gcc
  2.7.2's `{delta, index, pfn}`: `index < 0` calls `pfn` directly, `index > 0`
  looks it up in the vtable, 0 is null. The `0xFFFF0000, fn` pairs in `.sdata`
  are `&Class::Method` constants.
- **Destructors.** `DestroyEntityAndFreeMemory` @ 0x8001CA60 stores three vtable
  pointers in turn and ends with `if (flags & 1) free(this)`. That is three
  nested destructors, inlined, plus gcc's hidden "delete" argument. The constant
  3 passed when it frees the render context is the same argument in
  `delete ctx`.
- **Vtables.** Entity+0x18 points to 8-byte `{delta, index, pfn}` entries, the
  first of them empty.

Tested: `PlayerCallback_IdleOnPlatform`, `PlayerCallback_RidingPlatformPhysics`
and `PlayerCallback_WalkingOnPlatform` byte-match as ordinary C++ with no
register pins (`src/cxx/playst.cc`). There are no mangled names because
the binary carries no symbols.

---

## 2. SDK & Standard Library

**Sony runtime libraries.** PAL file offsets `0x3190`, `0x3444` and
`0x3648` contain RCS IDs for `bios.c` 1.86 (1997-03-28), `intr.c` 1.76
(1997-02-12) and `sys.c` 1.129 (1996-12-25). The Sony copyright at
`0x8EB60` ends in 1997. These date components, not the game build.

The [earlier signature survey](../compiler-quirks.md) favors **4.0**
(108 matches vs 87 for 3.7 and 47 for 4.1). These are prior results,
not fresh measurements: the external signature packs were absent. Supply
`--signatures PATH` pointing at the version directories to rerun
`tools/psyq-version-detect.py`. The separate `psyq-version-compare.py`
currently has a syntax error at line 121; do not treat its historical
pairwise counts as independently reproduced. Library matches cannot establish
which assembler or compiler built game code.

In contrast, `disks/psyq/readme.txt` identifies **4.7, February 2000**.
Counting physical headers, 55 carry 4.7 markers, five 4.6 and one none.
These are reference headers, not evidence for a 4.7 retail build.

| Library | Usage |
|---------|-------|
| `libcd` | CD streaming, BLB loading, TOC traversal |
| `libgte` | Fixed-point math cop2 access — **lighting only**, not geometry |
| `libgpu` | Ordering Tables, DMA transfers, framebuffer swap |
| `libspu` | SPU voice allocation, ADPCM sample bank upload |
| `libpad` | Controller polling, digital/analog input |
| `libetc` | VSync, hsync, interrupt hooks |
| `libpress` | The supplied header declares DCT decompression, not cheat recognition; linkage unconfirmed |

Custom allocation or inlined memory operations do not rule out linked libc routines.

**No floating-point.** Every physics/camera/animation value is S16.15 or S32.16
fixed-point (0x10000 scale). The PS1 has no FPU; using floats would have been a
performance trap.

### Comparing the releases

`python3 tools/analysis/compare_releases.py` pairs the functions, vtables and
strings of the PAL game with four other executables (`--help` lists the options).
Pairing in library code is less reliable than in game code.

| Build | EXE date | Functions | Paired with PAL | Vtables |
|---|---|---:|---:|---:|
| PAL retail, SLES-01090 | 1997-12-16 16:06 | 1841 | | 176 |
| Prototype, SLUS-006.01 | 1997-12-16 12:23 | 1877 | 1834 (1753 same) | 176 |
| Japan, SLPS-01501 | | 1983 | 1755 | 177 |
| Demo disc, `N2` | 1998-07-21 | 1988 | 1744 | 177 |
| Demo disc, `N1` | 1998-07-22 | 2106 | 3, all trivial | 0 |

- **Debug and release builds came from one source tree.** The prototype is dated
  under four hours before the PAL game and has the same classes. The differences
  are mostly debug code: text, timing, overlays, and one extra virtual function per
  entity class. See [`prototype-debug-prints.md`](prototype-debug-prints.md).
- **PAL is a conditional build.** `RespawnAfterDeath` in the prototype, Japanese and
  demo builds reduces a level height of 256 to 240 when the level has flag 0x40.
  The PAL build lacks this, as its screen is 256 lines high. `InitGameState` also
  reads the level flags in those three builds and not in PAL.
- **The Japanese version probably added vibration.** 40 calls to a new function
  (Japan `8007C278`) sit in hit, death, pickup and landing code. It checks a flag,
  makes a library call, and stores four bytes that look like two motor values and
  two durations, larger for deaths than for pickups. Not traced to the pad driver. PAL has
  no counterpart; `StubVibrateOff` is misnamed (see below).
- **It also added memory-card saves**, in a new block of code between Finn and the menus,
  with one new class, a changed password button and the save name
  `BISLPS-01501NH00`. The demo's `N2` contains that code and name too, so it was
  built from the later Japanese source.
- **`N1`**, a different game on that disc, shares no recognizable game code.
- **Level data:** the PAL and US retail BLB files are identical. The French, German, Japanese
  and beta files differ; beta and PAL differ in only about 13 sectors.

### Global constructors

`main` first calls a gcc startup routine (`8008E6E0`) that runs a list of four
constructors at `800907D0`; `8008E750` runs three destructors from `800907E0`.
Each entry is one source file with global objects:

| Constructor | Destructor | Global |
|---|---|---|
| `StubVibrateOff` | `StubEmpty` | unknown; both functions are empty |
| `80019700` | `FreeAllLayerRenderSlotsWrapper` | the layer render slots |
| `CRT_InitStaticData1` | none | two pads, `8009B14C` and `8009B160` |
| `ConstructStaticGameState` | `DestroyStaticGameState` | the `GameState` |

So the two "stubs" are not vibration code. They are probably what gcc wrote for a
global object whose constructor and destructor do nothing. The Japanese build has a fifth
constructor (Japan `8002C520`) in the HUD file, filling in a small record of byte values.

---

## 3. Engine Architecture

**Entity system** (the heart of the engine):

- **128-byte base struct** (some variants extend to 256+ bytes)
- **Vtable pointer at entity+0x18** — per-type callback set (init/tick/draw)
- **Global dispatch table at `0x8009d5f8`** — 121 entity types indexed by
  internal ID (after layer-dependent remapping)
- Callback composition can coexist with C++ inheritance and virtual dispatch.

**Memory management:**

- **Fixed-size arena allocator** (`AllocateFromHeap @ 0x8001XXXX`)
- **No free / no GC** — memory is reclaimed by resetting the arena on level
  transition
- Global heap base at `blbHeaderBufferBase` (see `docs/systems/heap.md`)
- This is typical of PS1-era games: RAM is 2MB, and a bump allocator is fast
  and predictable.

**Rendering:**

- **Ordering Table** (OT) per frame — primitives sorted by Z into a linked list,
  then DMA'd to GPU
- Double-buffered framebuffers at `0x0,0` and `0x0,256` in VRAM
- **Immediate-mode polygon submission** via libgpu macros (not scenegraph)
- Sprite RLE decoder hand-written (see `docs/systems/sprites.md`)

**No scripting layer.** Every AI, cutscene beat, menu transition is a compiled
C state machine. The "behavior table" at `0x8009d5f8` is the closest thing to
a scripting runtime.

---

## 4. Data-Driven vs Code-Driven Split

**Data (in BLB):**
- Level geometry (tile maps, tile collision, spawn tables)
- Entity placements (Asset 501: 24 bytes each, type + position + flags)
- Tile graphics, palettes, palette animation
- Sprites, sprite animations
- Audio samples + SPU settings
- Demo replay data (Asset 700)
- Password tables

**Code (in EXE):**
- All gameplay behavior (121 entity types, ~128 player callbacks)
- State machines for menus, bosses, cutscenes
- Rendering pipeline, collision response, camera logic
- Audio mixing policy

The BLB TOC format is sophisticated (3-level nesting with container/raw
distinction) — the team clearly invested in tooling for content pipeline.
But logic is 100% native code.

---

## 5. Coding Conventions (inferred from symbol names)

**Naming:**
- `CamelCase` function names
- Lifecycle suffixes: `Init*`, `Tick*`, `Draw*`, `*Callback`
- Loader pattern: `Load*FromBLB`, `Parse*Asset`
- Globals: `g_` prefix (e.g. `g_GameFlags`, `g_CurrentLevel`)
- Pointers: `p_` prefix used sparsely (mostly on globals)

**Structure:**
- Per-system callback triplets (Init/Tick/Draw) enforced by dispatcher
- Flat file layout — no deep namespacing, everything lives in a few translation
  units
- Liberal use of `static` for TU-local functions — kept the final symbol table
  small

**Error handling:**
- **Silent fallback everywhere.** Failed BLB parse? Return null, caller uses
  default. Missing asset? Fall through to empty. No asserts in shipped code.
- This is extremely PS1-era — you cannot pop up an error dialog on a console.

---

## 6. Performance Strategies

- **Hand-tuned MIPS assembly** for hot paths:
  - Hand-written `memset`
  - Parts of player physics that the decompiler can't cleanly reconstruct
  - Tile rendering inner loops
- **Lookup tables** for things that would otherwise need runtime math:
  - Palette cycle tables
  - Sprite animation frame tables
  - Trig (sin/cos) as precomputed tables, S16.15 fixed
- **Fixed-point math everywhere** (no FPU on PS1)
- **GTE for lighting**, not geometry — unusual for PS1 but correct for a 2D
  game that still wants lit sprites
- **Static VRAM layout** — no dynamic texture paging, everything planned at
  compile time

---

## 7. Debug Leftovers

- **CD subsystem `printf` calls** shipped in the retail ROM (strings like
  `"CD: …"` in the string table)
- **Hidden debug menu** gated by `g_GameFlags & 0x80` — accessible via cheat
- Cheat codes are not evidence of `libpress` use.
- **Hidden credits slideshow** (Asset 700 has the replay data for it)

---

## 8. Team Scale & Timeline (inferred)

- **API consistency** across 100+ files suggests **1–2 core engineers** owned
  the engine + **3–5 content designers** using tooling
- **12–18 month development cycle** — typical of late-PS1 licensed titles
  (1997–1998 window)
- Vendor: **Neversoft / Dreamworks Interactive**, 1998
- Architectural kinship with **The Neverhood (PC, 1996)** — probably shared
  tooling lineage with PS1-specific rewrites for GTE/SPU/OT

---

## 9. Platform-Specific Patterns

- **CD streaming**: `TickCDStreamBuffer` polls a ring buffer filled by libcd
  async reads. Audio and demo data stream this way.
- **Static VRAM allocation** — tile pages, sprite pages, palette CLUTs all
  assigned fixed slots by BLB Asset 502 definitions
- **No MIDI/SEQ audio** — only streamed ADPCM samples (Asset 601/602 via SPU)
- **OT per frame** — standard PS1 rendering idiom
- **VBlank-driven tick** — 50Hz PAL / 60Hz NTSC, one tick per frame

---

## 10. Code Maturity Assessment

| Dimension | Grade | Notes |
|-----------|-------|-------|
| Architecture | A | Callback composition + TOC data pipeline is clean |
| Optimization | A | Hand assembly where it counts, fixed-point throughout |
| Consistency | A | API naming and call patterns hold across 100+ files |
| Error handling | D | Silent fallback everywhere; no asserts in retail |
| Maintainability | C | No docs in code; 121-entity table is tribal knowledge |
| Build system | B (inferred) | PSY-Q makefiles were standard; exact setup unknown |

---

## 11. Summary

Skullmonkeys is a textbook late-PS1 licensed 2D platformer:

- **GCC 2.7.2-compatible C++** with Sony runtime library evidence favoring 4.0
- **Member-function pointers and virtual dispatch** for entity behavior
- **Fixed-point math, no floats** (PS1 constraint)
- **BLB asset archive** with strong TOC-based pipeline — significant tooling
  investment
- **No scripting** — pure compiled state machines
- **Arena allocator, silent errors, lookup tables** — all standard era idioms
- **Small core team** vibe from API consistency; large content team from asset
  volume

The code is more sophisticated than it first appears (the entity dispatch table
and BLB format are real engineering), but the simplicity of the runtime loop
(tick → collide → render) is what keeps it fast enough to hit 50/60fps on PS1.

---

## Related Documentation

- [`../decompilation-guide.md`](../decompilation-guide.md) — dependency-ordered decomp plan
- [`../SYSTEMS_INDEX.md`](../SYSTEMS_INDEX.md) — per-system documentation index
- [`../blb/README.md`](../blb/README.md) — BLB asset archive format
- [`../reference/player-callback-inventory.md`](../reference/player-callback-inventory.md)
  — full player callback worklist
