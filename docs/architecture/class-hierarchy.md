---
title: C++ Class Hierarchy (SLES-01090)
category: architecture
tags: [cplusplus, vtables, classes, entity]
---

# C++ Class Hierarchy (SLES-01090)

The game is C++ built with gcc 2.7.2 (`cc1plus`). The binary holds 174 vtables,
about 155 distinct classes; the rest are private per-file copies of the base
entity class (see `compilation-units.md`). Class names are ours. Parent links are
read from destructors: a gcc destructor stores its own vtable, then its
parent's. Only single inheritance has been seen.

## How to read it in the binary

- A vtable entry is 8 bytes, `{s16 delta, s16 index, function}`; the first is empty.
- An entity's vtable pointer is at `+0x18`.
- The "FSM slots" `{0, -1, function}` are pointers to member functions.
  `{0, -1, fn}` pairs in `.sdata` are pooled `&Class::Method` constants.
- Functions we call `...DestroyCallback...` are mostly destructors. Flag bit 0 means
  "also free the memory".

## Entities

```
Entity base                     800104AC   0x1C bytes: tick +0, event +8, vptr +0x18
|- World base                   800104EC
|  '- (InitEntityWithTable)     800104CC
|     '- GameState              80012100
'- Positioned entity            8001046C
   '- Sprite entity             8001044C   0x100 bytes
      |- Pickup base            80010870   about 15 pickups
      |- Enemy base             80010DE4   JumpMonkey, SnoBlo, HeadShooter, Poke, Eat, HoverRobot...
      |- Sound enemy/platform   80011228   FlyingBird, FloatingPlatform
      |- Boss base              80011388   Monkey Mage, Glenn Yntis, Joe-Head-Joe
      |- Clayball/platform base 800116E8   6 classes
      |- HUD item base          800105CC   5 classes
      |- MenuButton             80012034   10 virtuals; 80011ED4, 80011F2C, 80011F84, 80011FDC
      |- Player                 80011804
      |- Glide                  80011CF4
      |- Soar                   80011D34
      |- Runn                   80011DB4
      '- Finn                   80011E14
```

- The base virtuals are the destructor, the position/render update, and the
  texture upload at the end of the frame. 114 vtables share the sprite versions
  (`UpdateEntityRender`, `UploadEntityTextureIfDirty`).
- Glide, Soar, Runn and Finn are **not** subclasses of Player. Each is its own class.
- Shriney Guard and Klogg probably use the boss base; that is not proven.
- `ConstructStaticGameState` and `DestroyStaticGameState` are compiler-generated: they
  construct and destroy the global `GameState` object.

## Drawables

A separate, small tree: one virtual, `Draw`, on the base `8001039C`. Subclasses are
SpriteContext (`80010384`), tilemaps (`80010354`, `80010364`, `80010374`), spotlight
(`80010970`), ripple (`800109A0`), grid (`80010A30`), overlay (`80010AA8`), rope
(`80010AE8`, `80010B00`), star (`80010B18`), VRAM overlay (`80010B68`) and quad
(`80010B98`).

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
