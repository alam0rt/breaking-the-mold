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
