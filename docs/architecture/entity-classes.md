# Entity classes

The original game is C++. Every function named here matches the ROM as C++
source in `src/cxx/`. Class and member names are ours.

| Class | Vtable | Adds | Source |
|---|---|---|---|
| `EntityBase` | `g_EntityVtable_Destroyed` | tick and event callbacks, depth, collision mask, active flag (to 0x1C) | `entity_core.cc` |
| `Placed : EntityBase` | `g_EntityVtable_PartialDestroy` | render and coordinate callbacks, position, scale, bounds, screen parallax (to 0x78) | `entity_core.cc` |
| `Entity : Placed` | `g_EntityVtable_SpriteBase` | animated sprite, frame decoding, state callbacks (to 0x100) | `entity_core.cc`, `entity_anim.cc` |
| `BigLayer`, `MidLayer`, `SmallLayer` : `EntityBase` | `g_EntityVtable_ResourceType1` to `3` | the three kinds of scrolling tile layer | `anim_layers.cc` |
| `ScreenSprite : EntityBase` | `g_EntityVtable_ResourceType4` | an animated strip fixed to the screen or the level | `anim_layers.cc` |

Evidence for the order: each constructor stores the vtables of its bases in
turn. `InitEntityStruct` stores `Destroyed` then `PartialDestroy`, and the
sprite constructors go on to store `SpriteBase`. `InitMenuEntityWithVtable` is
the `EntityBase` constructor compiled on its own.

## Things that draw

These are not entities. They derive from `Drawable` (position, sort depth, visible flag, vtable at +0x0C)
and turn themselves into drawing packets.

| Class | Vtable | What it is | File |
|---|---|---|---|
| `Drawable` | `D_8001039C` | base class | `game.hh` |
| `SpriteContext` | `D_80010384` | one sprite: a plain packet if unscaled and unturned, a quad otherwise | `sprite.cc` |
| `BigGrid` | `D_80010374` | large tile layers: packets for one screen of tiles, 21 wide, refilled as the view scrolls | `tile_grids.cc` |
| `MidGrid` | `D_80010364` | every tile has a packet, sorted by texture page (44 lists); culled as a whole | `tile_grids.cc` |
| `SmallGrid` | `D_80010354` | every tile has a packet, one chain per column (or row), so the layer can wrap around | `tile_grids.cc` |

Each grid keeps two copies of its packets, one per screen buffer, and moves them with a drawing offset.
The class names are ours. `layer.cc` also has two helpers:

- `SlotTable`: 20 sprites kept decoded in video memory. `FrameRef` looks one up by sprite id. Its loader,
  `LoadSpriteFramesToVRAM`, is not matched yet.
- `AnimatedPalette : EntityBase` (`D_8001048C`): owns a palette in video memory and either rotates a range
  of its colours or fades it through a list of tints. The ROM symbols call it a "menu entity", which is wrong.

## The heads-up display and the results screen

| Class | Vtable | What it is |
|---|---|---|
| `Hud : EntityBase` | `D_8001050C` | owns all the items, in nine groups; constructor `CreateMenuEntities` |
| `HudItem : Entity` | `D_800105CC` | an icon that slides in for 120 frames, or while held, then slides out |
| `HudDigit : HudItem` | `D_800105AC` | one decimal place of a counter that counts towards its new value |
| `HudPiece : HudItem` | `D_8001058C` | one of three pieces (1970 icons, Swirly Qs) |
| `HudGlow`, `HudSpin` : `HudItem` | `D_8001056C`, `D_8001054C` | the two items that wobble |
| `PauseArt : Entity` | `D_800105EC` | the pause title and its two options; grows and shrinks |
| `HudShade : EntityBase` | `D_8001052C` | darkens the screen while paused |
| `ResultsScreen : Entity` | `D_80011E54` | the results screen, with the password as twelve letters |
| `ResultDigit : Entity` | `D_80011E74` | one decimal place of a results counter |

Source: `hud_items.cc` and `results.cc`. Many ROM symbols here are wrong:
`InitCountdownTimerEntity` is the `HudItem` constructor, `InitLevelTitleEntity`
is the `PauseArt` constructor, and the `Platform...` functions are how HUD items
slide and wobble. They have nothing to do with platforms.

`CreateMenuEntities` is 8,660 bytes because `-O3` copied the constructors into
it for every item. The original file also defined `g_pPlayerState`: its code
reaches the pointer through `$gp`, so `hud_items.cc` defines it too.

## Player event handlers

Nine player states have their own event handler (`src/cxx/playst_events.cc`).
Each begins with an inlined copy of the same base handler, which deals with
zones, shrinking and leaving the level (events 0x100C to 0x1017).

## Switch tables

A C++ function with a `switch` uses the table splat already extracts. Add
`@switch <function> <table symbol>` to the file's header comment, one line per
switch, in order. `tools/cxx_check.py` reports any case that is out of place.

## Replacing C with C++

The PC port compiles `src/*.c`, so a C body replaced by `INCLUDE_ASM("build/cxx", ...)`
becomes an empty stub there. Move the C body to `port/decomp/` when replacing it.
