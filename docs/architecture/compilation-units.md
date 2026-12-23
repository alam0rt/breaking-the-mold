---
title: Recovered Compilation-Unit Structure (SLES-01090)
category: architecture
tags: [compilation-units, link-order, file-boundaries, ghidra, rodata, psyq, glover-reference, splat]
---

# Recovered Compilation-Unit Structure (SLES-01090)

> **Updated 2026-12-23.** The game is C++, and the compiler left marks at the end
> of most original source files. Section 0 gives those boundaries; every file
> in `src/cxx/` is one of them, compiled whole. Sections 1-5 are the earlier analysis
> (2026-06/07), kept for its method and for the PSY-Q part. Where they disagree
> with section 0, section 0 is right. File *names* are ours; only the boundaries
> come from the binary.

## 0. Original source files

### The evidence

Run `tools/analysis/tu_boundaries.py` (add `--compare` for the baselines).

1. **Private copies of the base entity class.** gcc 2.7.2 writes a class's inline
   virtual functions out at the end of every source file that needs them: two
   empty functions, a 13-instruction destructor, then that file's own `operator
   delete`. This group occurs 18 times. Nothing in one file ever uses another
   file's copy.
2. **File-local data.** 23 jump tables and 188 pooled member-pointer constants
   are each used by one file only, and appear in memory in file order.
3. **The string `"END2"`.** It occurs 17 times in `.sdata`, once per file from the
   HUD on. Most copies are never used, which is what an inline function in a
   shared header leaves behind. Each copy comes before its own file's constants
   and after the previous file's. Tested: an uncalled `static inline` function
   returning `"END2"` in `src/cxx/vehicle.hh` puts the string at the start of
   `.sdata`, where the ROM has it.
4. **`$gp` use.** A small variable is reached through `$gp` only in the file that
   defines it; other files use its full address. So each `$gp` access also says
   which file owns the variable.

How strong is each one? Test 2 alone is weak on the exact address: random
boundaries break it 11.4 times on average, but 7 of 500 random sets do not break
it at all, and moving every boundary back 0x800 bytes does not either. The exact
addresses rest on 1; 3 confirms the count and the order independently.

### The files

Each row is one C++ file in `src/cxx/`, compiled in one go; its code, tables,
constants and variables all land where the ROM has them. Between and after them
are only handwritten assembly (`src/*.s`) and Sony's libraries (`src/libs/`).

| Text range | File | Contents |
|---|---|---|
| `800131FC-8001543C` | `screen.cc` | the display: buffers, video memory, palettes, primitives |
| `8001543C-80018D54` | `drawable.cc` | things that can be drawn |
| `80018D54-80019748` | `resident_seqs.cc` | the table of sprites in video memory |
| `80019748-80020848` | `entity.cc` | entities: position, animation, states |
| `80020848-80025994` | `world.cc` | entity lists, collision, camera |
| `80025994-80025C7C` | `pad.cc` | the control pads |
| `80025C7C-8002C808` | `hud.cc` | player state, HUD, pause menu |
| `8002C808-80030D0C` | `pickups.cc` | path and decor entities, pickups |
| `80030D0C-800389DC` | `effects.cc` | particles, grid, ripple, beams |
| `800389DC-80039150` | `cd.cc` | reading the disc, music tracks |
| `80039150-8003A394` | `movie.cc` | movies and loading pictures |
| `8003A394-80041498` | `enemies.cc` | enemies |
| `80041498-80045EE4` | `objects.cc` | text boxes, triggers, switches, fire |
| `80045EE4-80046D58` | `platforms.cc` | floating platforms, the bird |
| `80046D58-8004F098` | `bosses.cc` | bosses |
| `8004F098-80055790` | `shots.cc` | projectiles |
| `80055790-800596A4` | `clayball.cc` | path followers, clayballs |
| `800596A4-8006EDB8` | `player.cc` | the player |
| `8006EDB8-80070578` | `glide.cc` | Glide |
| `80070578-80073338` | `soar.cc` | Soar |
| `80073338-80074100` | `runn.cc` | Runn |
| `80074100-80074F98` | `finn.cc` | Finn |
| `80074F98-8007A150` | `menu.cc` | menus, passwords, results, ending |
| `8007A150-8007BB00` | `level_data.cc` | finding things in a loaded level |
| `8007BB00-8007BBC0` | `sprite_lookup.cc` | finding a sprite by its number |
| `8007BBC0-8007BFB8` | `sprite_ref.cc` | one sprite, and unpacking it |
| `8007BFB8-8007CCFC` | `sound.cc` | sound effects and voices |
| `8007CCFC-800828B0` | `gamestate.cc` | loading, spawning, checkpoints, cheats |
| `800828B0-80082F54` | `main.cc` | `main()`, debug menu |
| `80082F94-80083000` | `memmove.cc` | `memmove` |

A file's own order also has to come out right, which is a second test of the
boundaries. What gcc 2.7.2 does at the end of a file:

- Methods written inside a class, and destructors nobody wrote, are put after
  everything else: the last class first, and within a class the last method
  first. This happens only in the file that holds the class's first virtual
  function that is not inline.
- Virtual tables follow the same order, last class first.
- Small variables (`.sdata`) come in order of first use.
- How large a function may be and still be inlined depends on how many
  statements the file has had so far. Until the first constructor has been compiled,
  every method counts for slightly more.
- A global object with a constructor gives two extra functions, the ones that
  build and destroy it. That is what the start-up "wrapper" functions are.

### Assembler version

The game's own files were assembled with ASPSX 2.56 to 2.79, which came with PSY-Q
4.0 to 4.4. All 30 files match with 2.56, 2.67, 2.77 and 2.79 (as `maspsx` imitates
them, with `as -G0`). They do not with 2.34 or 2.86. We use 2.79
(`CXX_ASPSX_VERSION`).

The difference from 2.86 is that these versions never take the *address* of a small
variable from `$gp`. With 2.86, seven files needed second names for 17 places. Without
that, the debug menu's strings, the film names and `"%s"` turned out to be ordinary
string literals, and the counter for the menu backgrounds a `static` inside
`GameState::LoadLevel`: that is the order they have in the ROM.

### Compiler

`tools/cxx_toolchains.py` compiles all 30 files with every C++ compiler in `tools/`
and counts what matches the ROM. On 2026-12-24, of 1,843 functions:

| Compiler | Level | ASPSX | Files | Functions |
|---|---|---|---|---|
| **gcc 2.7.2, PlayStation build** | `-O3` | 2.56, 2.67, 2.77, 2.79 | **30** | **1,843** |
| same | `-O3` | 2.81, 2.86 | 23 | 1,634 |
| same | `-O3` | 2.34 | 2 | 712 |
| same | `-O2` | 2.79 | 10 | 1,095 |
| gcc 2.7.2 to 2.7.2.3, plain | `-O3` | 2.79 | 4 | 1,418 |
| gcc 2.7.1 | `-O3` | 2.79 | 4 | 896 |
| gcc 2.7.0 | `-O3` | 2.79 | 2 | 866 |
| gcc 2.6.3, PlayStation build | `-O3` | 2.79 | 0 | 229 |
| gcc 2.8.x and later | `-O3` | 2.79 | 0 | 330 or fewer |

A low count partly shows that the source was written against 2.7.2: older compilers
reject some of it. But nothing else we have reproduces the game, and 2.7.2 does so
completely.

### What an original build would still need

What we build with imitates the original tools; none of them is the original program.

| Step | Original | We use | State |
|---|---|---|---|
| C++ compiler | `CC1PLPSX.EXE`, gcc 2.7.2 by SN Systems | the same version rebuilt for Linux (decompals) | Missing. Only the C compiler of PSY-Q 4.0, `CC1PSX.EXE` 2.7.2.SN32.3.7, has turned up |
| Assembler | ASPSX 2.56 to 2.79 | `maspsx`, `cxx_rename.py`, GNU `as` | Missing for our purposes; the version is only known as a range |
| Libraries | PSY-Q 4.0, May 1997 ([survey](../compiler-quirks.md)) | the ROM's own code, partly as C | The version rests on signature packs, and on the dates in the ROM: `bios.c` 28 March 1997 |
| Linker | PSYLINK and its control file | GNU `ld` with a script made by splat | Missing. The order of the files is known, the control file is not |
| Names | file names, symbols | our own | Not in the ROM |

So the compiler version, the level and the order are established; the exact assembler,
the linker's control file and all names are not.

### Code shared between files

What several files have in common is inlined into each, which is how the headers were
found. A function the ROM never calls, but whose body turns up elsewhere, was a small
method or an inline ([unused-functions.md](unused-functions.md) lists them by address).

| Header | Shared by | Evidence |
|---|---|---|
| `entity.hh` | every file with entities | the destructor chain is repeated in each derived class; `Unscale` and `Rescale` appear inline in the player, enemies, pickups, objects, shots, Runn and Soar |
| `enemy.hh` | enemies, bosses | `TakeEvent`, `StandOnFloor`, `Puff` inline in most `OnEvent`s |
| `vehicle.hh` | Glide, Soar, Runn, Finn, gamestate | gamestate makes all four craft; each file ends with the same pair, `GetInput` and `SetInput` |
| `drawable.hh`, `layers.hh` | drawable, entity, world | three equal sets of layer setters at `800200E8`, one for each layer class |

Private copies are the other sign: a virtual or inline method that could not be inlined
is emitted again in each file that needs it, so equal copies at the end of two files mean
one header and two files.

### The game was built with `-O3`

`-O3` also inlines small functions that are not marked `inline`. The C++ files in
`src/cxx/` are built with it; only Sony's libraries in `src/libs/` use `-O2`.

- In Finn, `OnEventJump` calls `OnEventHurt`, which calls `OnEvent`. Written that
  way, all 16 C++ functions in `finn.cc` match at `-O3`; at `-O2` two fail. Marking
  them `inline` does not explain it: gcc moves such functions to the end of the
  file, and in the ROM they sit in their normal places.
- At `-O3` the pooled constants also come out in the ROM's order.
- In the gameplay files, small functions defined earlier in the same file are almost
  never called; the calls were inlined. The exceptions known are
  `Pad_SetRecording`, `Shield_Show` and `Player_IsLethal`.
### What the move corrected

- `HudShade_ctor` starts at `0x80027FD8`; we had it 0x30 bytes late, in the
  middle of the function.
- `RunnDeath_dtor` starts at `0x80074028`, where its vtable points; the
  instruction before belongs to a small setter.
- Eight tiny functions in runn and finn (`NopStub_*`, `*GetInput`, `*SetInput`)
  were glued to the ends of their neighbours.
- `LevelData_ctor_Header_void` is not about the ending: it is a second copy of the
  `LevelDataContext` constructor, next to `LevelData_Init`. Not renamed yet.

---

**Date:** 2026-06-14
**Method:** Ghidra link-order analysis (rodata→text cross-reference) + ordered
function-name clustering + PSY-Q library `*_OBJ_*` boundary markers, cross-checked
against the real Glover (PSX) source tree as a granularity reference.

**Caveat (clean-room):** Original filenames are *not* recoverable from the binary.
Names below are inferred labels for decompilation planning. What *is* hard evidence
is the **link order** and the **rodata-anchored object boundaries** — those are
derived from the binary, not guessed.

---

## 1. How the binary is linked

Ghidra memory map (authoritative):

| section | range | notes |
|---|---|---|
| `.rdata` (rodata) | `0x80010000–0x800131EF` | **all** rodata, grouped at front |
| `.text` | `0x800131F0–0x800907CF` | all code (~513 KB) |
| `.data` | `0x800907EC–0x800A5953` | |
| `.sdata` | `0x800A5954–0x800A611F` | GP-relative (`-G8`) |
| `.sbss`/`.bss` | `0x800A6120–0x800AE3DF` | |

This is **section-grouped GNU-ld output**: every object file contributes to each
section, and objects appear in the **same relative order in every section**. So the
order of rodata sub-blocks == order of text sub-blocks == link order. ROM offset =
`VRAM − 0x8000F800`.

### Link-order skeleton is confirmed (not guessed)

`get_bulk_xrefs` on the first item of each jsonnet rodata sub-segment shows which
text address first references it. Because an object's functions reference that
object's own rodata, this pins each rodata object to its text location:

| rodata seg (jsonnet) | first item | referenced by text @ | ⇒ text unit begins |
|---|---|---|---|
| ENGINE | `0x80010324` | `0x80015B40` | render core |
| OBJECT | `0x8001062C` | `0x8002ABF8` | `0x8002A378` ✓ |
| BOSS | `0x80011628` | `0x80058FE4` | `0x80058168` ✓ |
| PLAYER | `0x80011844` | `0x8005A71C` | `0x8005A630` ✓ |
| PLAYER_STATES | `0x80011D54` | `0x80070730` | `0x80071048` ✓ |
| VEHICLE | `0x80012140` | `0x8007D29C` | `0x8007D1D0` ✓ |
| MAIN | `0x80012758` | `0x80082EF8` | `0x80082EF0` ✓ |
| LIBCD | `0x80012778` | `0x800830A4` | `0x80083000` ✓ |

**Conclusion:** the 10 rodata-anchored units in `SLES_010.90.jsonnet` are real
object/object-group boundaries. The structure is sound; it is just **too coarse** —
several big text blobs bundle multiple source files that happen to carry no rodata
(so they are invisible in the rodata section and got lumped together).

---

## 2. Recovered fine structure

Boundaries are at real function starts. Evidence class:
**[R]** rodata-anchored (hard); **[L]** PSY-Q `*_OBJ_*` library marker (hard);
**[N]** clean subsystem name-cluster transition (strong); **[g]** large inter-function
gap (supporting).

### Render / engine core  (jsonnet `ENGINE*`, `0x800131F0–0x8001A0C8`)

| VRAM start | inferred unit | anchor functions |
|---|---|---|
| `0x800131F0` [R] | `gfx.c` — video/double-buffer/OT + prim pool | `Screen_Init`, `Screen_Swap`, `Screen_NewSprite..36` |
| `0x800138F0` [N] | `vram.c` — VRAM slots, heap, CLUT slots | `Screen_TakeTexture`, `AllocateFromHeap`, `Screen_TakePalette` |
| `0x8001543C` [N] | `sprite.c` — sprite + tilemap rendering | `SpriteContext_Draw`, `BigGrid_Draw` |
| `0x8001889C` [g] | `layer.c` — sprite obj + layer render-slot mgmt | `ShapeList_ctor`, `ResidentSeqs_Free`, `ResidentSeqs_Load` |
| `0x80019748` [N] | `clut_fx.c` — menu-entity base + CLUT cycle/lerp | `EntityBase_ctor`, `AnimatedPalette_Cycle` |

### Entity kernel  (jsonnet `ENGINE/entity_system`, `0x8001A0C8–0x8002A378`)

One large engine unit (≈ `entity.c`), possibly split as entity + animation +
collision + entity-list in the original. Anchors: `Placed_ctor`, parallax /
world↔screen transforms, `World_AnyInBox`, `Entity_StepAnimation`,
`Entity_Place`, `Entity_SetState`, `World_PlaceEntities`, `World_Render`,
`AddTo*List`, `World_LoadHeader`.

### OBJECT blob  (jsonnet `OBJECT`, `0x8002A378–0x80058168`, ~188 KB → ~8 files)

This single jsonnet unit is really a stack of distinct source files:

| VRAM start | inferred unit | anchor functions |
|---|---|---|
| `0x8002A378` [R] | `hud.c` — HUD + pause menu | `Hud_Refresh`, `Hud_PauseOn` |
| `0x8002BFF0` [N] | `entity_dtor.c` — generic destructor family | `HudSpin_dtor..6` |
| `0x8002C7D8` [N] | `decor.c` — path/decor entities | `Pickup_ctor_SpawnDef_u32_u8_u8`, `DecorEntityTick*` |
| `0x8002D474` [N] | `collectibles.c` — pickups | `ClayPickup_ctor`, `Init*Collectible` (PhoenixHand, PhartHead, UniverseEnema, 1970Icon, HamsterShield, SuperWillie) |
| `0x80030D0C` [N] | `effects.c` / `particles.c` — particles, grid/ripple/beam FX, password/VRAM-slot/menu-sprite/loading/fade entities | `Particle_ctor`, `WarpedGrid_Draw`, `Ripple_Draw`, `Beam_Draw`, `Debris_ctor` |
| `0x800389DC` [N] | `cd.c` — game-level CD/BLB I/O + audio track | `LoadGameAssetLocations`, `CdBLB_ReadSectors`, `PlayCDAudioTrack`, `ProcessCDStreamState` |
| `0x80039150` [N] | `movie.c` — STR movie streaming/decode | `PlayMovieFromCD`, `InitMovieDecoder`, `MovieFrameDecodeCallback` |
| `0x8003A394` [N] | `enemies.c` — enemy AI, projectiles, switches, teleporters, platforms, sound-emitters | `EntityEventHandler*`, `SnoBlo_ctor`, `LaserMonkey*`, `Init*Projectile`, `Teleporter*` |
| `0x80047288` [N] | `bosses.c` — boss state machines + homing/clay projectiles | `Staff_ctor`, `MonkeyMage_ctor`, `GlennYntis_ctor`, `ShrineyGuard_ctor`, `JoeHeadJoe_ctor`, `Phoenix_Move` |

> Note: the actual boss **state machines** (Shriney/Joe/Klogg/Glenn/MonkeyMage) live
> here at `0x80047288+`, *inside* the OBJECT blob. The segment the jsonnet currently
> *labels* `BOSS/boss` at `0x80058168` is the **next** object — see below.

### BOSS object  (jsonnet `BOSS/boss`, `0x80058168–0x8005A630`) [R]

Clayball / circular-platform / ShrineyGuard-sound code: `CircularPlatform*`,
`SwitchedPlatform_ctor`, `TimedSwitch_ctor`, `TimedSwitch_Tick`.
(The jsonnet name "BOSS" is loose; its rodata at `0x80011628` is genuinely a separate
object.)

### PLAYER  (jsonnet `PLAYER` + `PLAYER/destructor`, `0x8005A630–0x80071048`) [R]

| VRAM start | inferred unit | anchors |
|---|---|---|
| `0x800596A4`* | `player.c` — create/init + collision/coord primitives | `Player_ctor`, `Player_CanMove`, `Player_SnapY` |
| `0x8005A630` [R] | `player_states.c` — the big player FSM | `Player_Tick`, `PlayerState_*`, `PlayerCallback_*` |
| `0x8006E008` [N] | `finn.c` — FINN vehicle + subentity | `Finn*`, `FINN*`, `Glide_ctor` |

*`player.c` start (`0x800596A4`) precedes the PLAYER rodata anchor; it sits at the tail
of the prior segment in the jsonnet — `player.c` may itself be the first PLAYER-group object.

### PLAYER_STATES blob  (jsonnet `PLAYER_STATES`, `0x80071048–0x8007D1D0`) [R]

Another multi-file blob:

| VRAM start | inferred unit | anchors |
|---|---|---|
| `0x80071048` [R] | `vehicle.c` — Runn/Soar/Finn vehicle modes + moving platforms | `RunnState_*`, `SoarState_*`, `Platform*`, `Runn_ctor`, `Finn_ctor` |
| `0x80074F98` [N] | `menu.c` — cursor/buttons/options/level-select | `OptionMonkey_ctor`, `InitMenuButton*`, `OptionsMenu_Title..4`, `OptionsMenu_Input` |
| `0x80075FF4` [N] | `password.c` — password entry UI | `PasswordDisplay_ctor`, `PasswordDisplay_Press` |
| `0x80077FE8` [N] | `hud_results.c` — HUD digits + results screen | `ResultDigit_ctor`, `ResultsScreen_ctor` |
| `0x8007963C` [N] | `ending.c` — ending/credits | `ResultsScreen_Tick`, `EndingCredits*` |
| `0x8007A1BC` [N] | `level.c` — level-data context + playback sequence | `LevelData_Init`, `LevelData_Advance`, `LevelData_LoadLevel`, `LevelData_LoadByIndex` |
| `0x8007A9B0` [N] | `blb_accessors.c` — BLB/level/tile/sprite TOC accessors | `LevelData_LevelCount`, `LevelData_Tilemap`, `LevelData_FindSprite` (~120 tiny accessors) |
| `0x8007BFB8` [N] | `sound.c` — SPU upload, SFX, voice/volume/reverb, CD audio | `InitSPUDefaults`, `PlaySoundEffect`, `StartCDAudioForLevel` |
| `0x8007CCFC` [N] | `gamestate.c` — `GameState_Start`, respawn, level start | `GameState_Start`, `GameState_Respawn`, `GameState_StartOver` |

### VEHICLE blob  (jsonnet `VEHICLE/vehicle`, `0x8007D1D0–0x80082E90`) [R]

| VRAM start | inferred unit | anchors |
|---|---|---|
| `0x8007D1D0` [R] | `level_load.c` — load/setup level, game-mode loop, checkpoints, pause | `GameState_LoadLevel`, `GameState_Tick`, `GameState_Freeze`, `GameState_Pause` |
| `0x8007EFD0` [N] | `entity_init.c` — the `EntityType###_*_Init` spawn table (~120 fns) + `GameState_RenumberObjects` | `EntityType000_..._Init`, `GameState_RenumberObjects`, `GameState_LoadSprites` |
| `0x800820B4` [N] | `main.c` — cheats, `main`, debug menu | `GameState_CheckCodes`, `main`, `ProcessDebugMenuInput` |

### Tail game objects

| VRAM start | unit |
|---|---|
| `0x80082E90` [R] | static GameState ctor (`DestroyStaticGameState`, `CRT_ConstructGameState`) |
| `0x80082EF0` [R] | `blb_memory` (`EntityBase_delete_Main`) |
| `0x80082F54` [R] | libc-ish (`strcmp`,`memcpy`,`rand`,`srand`) |
| `0x80082F94` [R] | `memmove` |

---

## 3. PSY-Q libraries  (`0x80083000–0x800907CF`)

The `*_OBJ_*` symbol prefixes were named at real PSY-Q object boundaries [L]:

| VRAM start | library object(s) | markers |
|---|---|---|
| `0x80083000` | **LIBCD** — `libcd` API | `CdInit`, `CdControl`, `CdSync`, `CdIntToPos` |
| `0x80083950` | **LIBCD** — BIOS/cdrom internals | `BIOS_OBJ_*`, `CD_sync`, `CD_init`, `callback` |
| `0x800850E4` | **LIBCD** — ISO9660 / file search | `CdSearchFile`, `ISO9660_OBJ_*`, `CD_searchdir` |
| `0x80085A04` | **LIBCD** — cdread / cdread2 / cdreade | `CdRead`, `CDREAD_OBJ_*`, `CdReadFile` |
| `0x8008660C` | **LIBCD** — streaming (`St*`) + DMA | `StSetStream`, `StGetNext`, `C_011_OBJ_*`, `dma_execute` |
| `0x8008762C` | **LIBETC / libpad** — controller | `PadInit`, `PadRead`, `send_pad`, `SENDPAD_OBJ_*` |
| `0x80087C24` | **LIBETC** — vsync / interrupts / callbacks | `VSync`, `*Intr*`, `ResetCallback`, `FlushCache`, `setjmp` |
| `0x80088958` | **LIBGPU** — gpu/image/font | `SetVideoMode`, `LoadTPage`, `LoadClut`, `SetDefDrawEnv`, `FntLoad/Open/Flush` |
| `0x800892E4` | **LIBGPU** (jsonnet `LIBGPU` start) | |
| `0x8008FA60` | **LIBSPU** (jsonnet `LIBSPU` start) | |

The jsonnet's `LIBCD`/`LIBGPU`/`LIBSPU` is close but lumps libcd internals together
and omits the **LIBETC** (pad+vsync+intr) split before LIBGPU.

---

## 4. Recommendations for `SLES_010.90.jsonnet`

1. The 10-unit **rodata-anchored skeleton is correct — keep it.**
2. Subdivide the three oversized text blobs into named `asm()` (or `c()`) segments at
   the boundaries in §2: `OBJECT` → ~8 units (hud/decor/collectibles/effects/cd/movie/
   enemies/bosses); `PLAYER_STATES` → vehicle/menu/password/hud_results/ending/level/
   blb_accessors/sound/gamestate; `VEHICLE` → level_load/entity_init/main.
   Splitting at real function starts with `migrate_rodata_to_functions: false` keeps the
   single rodata segment intact and should be **byte-match-neutral** (verify with `make check`).
3. Optionally split `LIBCD` internally and add a `LIBETC` segment per §3.
4. These remain *labels*; only the boundaries are evidence-backed.
</content>

---

## 5. Split-correctness audit (2026-07-04)

Re-checked against the question "are we splitting at wrong places and reshaping the
bytes with unnatural C?" **Conclusion: the splits are structurally sound; almost all
"weird C" is genuine cc1 codegen, not split compensation.**

- **Coarse (rodata-anchored) boundaries: correct.** The 10 boundaries are
  binary-confirmed (§1). Independent checks that pass today: rodata sub-block order
  equals text order (gfx<hud<clayball<playst<vehicle<lvlload<libc in *both* sections),
  and the full link is clean — **zero** `multiple definition` / overlap / region-overflow
  errors, which a mis-placed coarse boundary would produce.
- **Fine boundaries: mostly correct, occasionally too coarse (byte-safe).** Function-level
  mis-splits do occur but are actively caught and merged in `symbol_addrs.txt` (~23
  documented, e.g. `layer.c` FindLayerSlot loop tail, `finn.c` dispatch body,
  `pickups.c` TriggerFadeOut). These do not force compensating C — the functions still
  link in the same order.

### The one real "reshaping" area: the shared `.sdata`/`.data` blobs

`.data` and `.sdata` are each a **single pooled asm segment** (`data('80FEC','data')`,
`data('96154','sdata')`), not split per owning TU. Ten game TUs reach into the sdata
blob via the **tentative-def + `--use-comm-section` gp_rel trick** (finn, gamecd, menu,
bosses, pickups, enemies, …). This yields *correct bytes* — it is a standard technique,
not a bug — but it is the "unnatural construct" the splits push onto callers. It fails
outright for **initialized** small globals (e.g. `D_800A595C = .word D_8009AE58`): the
tentative def adds storage and shifts the whole sdata segment, so `FindLayerSlot` and
~8 siblings stay shelved. The proper fix is a per-TU **data/sdata migration** (define the
global in its owning C TU, excise it from the pooled blob at its exact gp offset) — the
sdata analog of the rodata migration in `docs/plans/rodata-sdata-migration.md`.

### splat warning: `clayball` rodata jumptable alignment

`python -m splat split` emits:
> The rodata segment 'clayball' has jumptables that are not aligned properly file-wise,
> indicating one or more likely file split.  - [0x2004, rodata]

Cause (verified, byte-safe — **not a correctness bug**): the `clayball` rodata segment
(`0x80011628`–`0x80011844`) bundles **player**-owned rodata at its tail —
`Player_vtable` (`0x80011804`–`0x80011844`, an entity destructor/render callback
vtable) is referenced only by `Player_ctor` @ `0x800596E8` (player text unit
`0x800596A4`), via **absolute** `lui/%hi + addiu/%lo`, not gp_rel. Because the order is
still clayball-rodata < player-rodata < playst-rodata (matching clayball-text <
player-text < playst-text), the bytes are correct; only the *label* is coarse. splat's
jumptable-alignment heuristic correctly infers a missed file split at `0x2004`. To clear
the warning and set up a future `player.o(.rodata)` migration, split the `clayball`
rodata subsegment so `Player_vtable` (and any preceding player vtables) form a
`player` rodata segment. Byte-match-neutral; deferred (not applied this pass).

## Where the addresses are

The C++ has no addresses. A function's name and address are in `symbol_addrs.txt`,
and so are those of the files' variables, in its last part. A variable's name there
is its name in the C++. The PC port's C still uses `D_` names for them; the
translator (`port/cxx/translate.py`, `label_data`) and `tools/gen_port_stubs.py`
convert. `make lint-names` fails on a new address or placeholder name.
