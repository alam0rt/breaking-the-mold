---
title: C++ Class Hierarchy (SLES-01090)
category: architecture
tags: [cplusplus, vtables, classes, entity]
---

# C++ Class Hierarchy (SLES-01090)

The game uses the C++ ABI reproduced by gcc 2.7.2 (`cc1plus`).
`python3 tools/analysis/class_hierarchy.py` prints the whole tree with file, size,
overrides and the evidence for each parent (`--json` for other tools). It finds
176 tables: 142 entity tables, 16 drawables and 18 more file-private copies of `EntityBase`
(see `compilation-units.md`). `--check proto` reads the prototype the same way:
all 176 classes pair up, with the same parents and sizes.

Class names are ours. Parents are read from destructors (a gcc destructor stores
its own vtable, then its parent's) and checked against constructor calls. Only
single inheritance has been seen.

## How to read it in the binary

- A vtable entry is 8 bytes, `{s16 delta, s16 index, function}`; the first is empty.
- An entity's vtable pointer is at `+0x18`.
- The "FSM slots" `{0, -1, function}` are pointers to member functions.
  `{0, -1, fn}` pairs in `.sdata` are pooled `&Class::Method` constants.
- Functions we call `...DestroyCallback...` are mostly destructors. Flag bit 0 means
  "also free the memory".

## Entities

```
EntityBase                      800104AC   0x1C bytes: tick +0, event +8, vptr +0x18
|- World                        800104CC   constructor 8002086C
|  '- GameState                 80012100   constructor 8007CCFC
|- ScreenSprite                 800103CC   constructor 8001F944
|  '- LayerSprite               80010A88   constructor 80034A54
'- Positioned entity            8001046C
   '- Sprite entity             8001044C   0x100 bytes
      |- Pickup base            80010870   about 15 pickups
      |- Enemy                  80010DE4   JumpMonkey, SnoBlo, HeadShooter, Poke, Eat, HoverRobot...
      |    copy in platforms    80011228   FlyingBird, FloatingPlatform
      |    copy in bosses       80011388   Monkey Mage, Glenn Yntis, Shriney Guard, Joe-Head-Joe
      |    copy in shots        800115E8   BadDog
      |- Klogg                  80011268
      |- Clayball/platform base 800116E8   6 classes
      |- HUD item base          800105CC   5 classes
      |- MenuButton             80012034   10 virtuals; 80011ED4, 80011F2C, 80011F84, 80011FDC
      |- Player                 80011804
      |- Glide                  80011CF4
      |- Soar                   80011D34
      |- Runn                   80011DB4
      '- Finn                   80011E14
```

- The three entries are the destructor (+0x08), `Place` (+0x10), and `Flush`
  (+0x18). The last two are **not** the tick and event callbacks. The passes
  at 80020E1C and 80020D28 walk the same list at World+0x1C; the latter
  advances the iterator before servicing a pending removal. The transition
  sprite calls both slots back-to-back at 8007DE40 and 8007DE5C.
- 114 tables share `UpdateEntityRender` and `UploadEntityTextureIfDirty`,
  including all five ten-method menu tables. Non-sprites can use `Flush`
  to send events: 800280F8 reads HudShade+0x20, not a PlayerState flag.
- 800104EC is the **private EntityBase** of the world file, not another
  superclass. Its destructor is at 80025930. World and GameState share
  `Flush` (80020D28), but inherit different local copies of the empty `Place`.
- The Afterimage family (800109B0, 800109D0, 800109F0) inherits the Placed
  positioning code (8001AB14) and shares an upload override (8003652C).
  Both derived constructors call 800362A4 before changing the vptr.
- Glide, Soar, Runn and Finn are **not** subclasses of Player. Each is its own class.
- **There is no separate boss or platform base.** Tables 80011228, 80011388 and
  800115E8 are copies of `Enemy`. Nothing constructs them; they appear only in
  destructors, and the classes that use them all call `Enemy` constructors in
  the enemies file. gcc writes such a copy into each file when all of a class's
  virtuals are inline, as it does for `EntityBase`. Shriney Guard is an `Enemy`;
  Klogg derives straight from the sprite entity.
- `Enemy` has overloaded constructors: 8003A584 and 8003A668 (one sprite id, never
  called), 8003A5F8 (sprite list and spawn record) and 8003A6C8 (sprite list and
  position). Our names for them, `InitCollectibleEntityFromSpawn`,
  `InitCollectibleEntityDirect`, `CreateCollectibleFromSpawn` and
  `CreateCollectibleAtPosition`, are misleading.
- `ConstructStaticGameState` and `DestroyStaticGameState` are compiler-generated: they
  construct and destroy the global `GameState` object.

## Drawables

A separate, small tree: one virtual, `Draw`, on the base `8001039C`. Subclasses are
SpriteContext (`80010384`), tilemaps (`80010354`, `80010364`, `80010374`), spotlight
(`80010970`), ripple (`800109A0`), grid (`80010A30`), overlay (`80010AA8`), rope
(`80010AE8`, `80010B00`), star (`80010B18`), VRAM overlay (`80010B68`) and quad
(`80010B98`).

## Four complete files: Glide, Soar, Runn and Finn

`src/cxx/glide.cc`, `soar.cc`, `runn.cc` and `finn.cc` use the shared
`EntityBase` in `game.hh`. Its two empty inline virtuals appear in reverse
order at each file's end, followed by its destructor and sized delete.
Defining the delete body **after** the inline destructor keeps the local
call with `sizeof(EntityBase)` (0x1C); defining it first inlines the free.
These four files are linked as whole C++ objects: their code, vtables, constants
and private copies all come from the compiler. `make check` runs
`tools/analysis/cxx_units.py` to confirm that.

- `Glide` turns and thrusts. It stops at the edge of solid tiles and loses half its
  speed bouncing off others; four small tests say which side of a diagonal tile it is
  on. One sprite covers each of 16 headings. Dying throws eight pieces of `Shrapnel`.
- `Soar` runs by itself; the pad jumps and nudges the speed. Holding jump lifts for a
  few frames, and a jump pressed in the air counts for ten frames after. Leaving the
  level with fewer than three Swirly Qs sends the player to level 0x63 through zone
  0x2D. `SoarLaunch` waits 0xAA frames and slides off to the right; `SoarDeath` is
  Soar's version of `RunnDeath`.
- `Soar::Fly` had been cut into five functions plus some branch labels
  (`RunnPhysicsLandingDispatch`, `RunnLand_*`, `RunnState_SelectNextByInput`...). They
  were all branch targets inside one function and those names are gone.
- `Runn` is the player of the auto-running level: the pad moves it up and down
  and any face button fires. `RunnDeath` is the effect that replaces
  it: it throws debris and then ends the level.
- `Finn` steers left and right and carries a second sprite, shown while `hurt` is
  set. A hit from above sets `hurt`; a hit with argument 1 kills. Jumping while hurt
  drops something and clears it.
- `Entity::scaleX` and `scaleY` are `volatile`. `RunnDeath` stores each one and reads it
  straight back, and all 34 other uses matched so far agree.
  Two functions (`PlayerCallback_DebugCameraInput` and
  `EntityTick_FollowPlayerWithInterpolation`) only match with plain accesses: there the
  original moved the access into, or past, a delay slot. `PlainScaleX/Y` in `game.hh`
  marks those places. Why they differ is not known.

## Level objects and steering shots

- `TeleporterGate` types 0x68 and 0x69 open only with three Swirly Qs or three 1970
  icons (`src/cxx/objects.cc`).
- `VectorToAngle` (`8004F190`) turns a vector into a byte angle, 256 to a full turn. It
  exists twice, the second copy at `8004F3C4`. The names `MaskAngleCosineEntry` and
  `MaskAngleMagnitudeEntry` were only the delay slots of their returns and are gone.
  `ScaleBySine` (`8004F334`) had no symbol before.

## Object sizes, from `new`

| Class | Size | Class | Size |
|---|---|---|---|
| Halo | 0x30 | Glide | 0x11C |
| SpriteContext | 0x3C | Soar | 0x128 |
| HUD container | 0xB0 | Runn | 0x110 |
| Camera | 0x10C | Finn | 0x114 |
| YellowBird | 0x110 | Pickup | 0x120 |
| Switch block | 0x114 | Options menu | 0x140 |
| BadDog | 0x118 | Results screen | 0x158 |
| HUD icon | 0x1E8 | | |

Matching C++ for some of these classes is in `src/cxx/`.
