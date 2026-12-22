---
title: "Sprite System"
category: systems
tags: [systems, sprites]
---

# Sprite System

Sprites in Skullmonkeys are RLE-compressed graphics with embedded palettes.

## Overview

The game uses a two-tier sprite lookup system:
1. **Tertiary container** - Level-specific sprites (enemies, pickups)
2. **Secondary bank** - Shared sprites across levels (often NULL)

Sprite IDs are **32-bit hashes** hardcoded in game code, not stored in BLB data.

## Sprite Container Structure (Asset 600)

```
Offset   Size    Description
------   ----    -----------
0x00     u32     Sprite count (N)
0x04     N×12    Sprite TOC entries

TOC Entry (12 bytes):
  0x00   u32     Sprite ID (32-bit hash)
  0x04   u32     Data size in bytes
  0x08   u32     Offset from container start
```

## Sprite Data Structure

### Sprite Header (12 bytes)

```
Offset  Size  Type    Description
------  ----  ----    -----------
0x00    2     u16     Animation count
0x02    2     u16     Frame metadata offset
0x04    4     u32     RLE data offset
0x08    4     u32     Palette offset
```

### Embedded Palette (512 bytes)

256 colors × 2 bytes (PSX 15-bit RGB):
```
Color 0: Transparent (typically 0x0000)
Bits 0-4:   Red (×8 for 8-bit)
Bits 5-9:   Green (×8 for 8-bit)
Bits 10-14: Blue (×8 for 8-bit)
Bit 15:     STP (semi-transparency)
```

### Animation Entry (12 bytes each)

Starting at offset 0x0C from sprite header:

```
Offset  Size  Type    Description
------  ----  ----    -----------
0x00    4     u32     Animation ID
0x04    2     u16     Frame count
0x06    2     u16     Frame data offset (BYTES into the frame table, i.e. first frame x 36)
0x08    2     u16     Flags (bit 0 = has frame callback)
0x0A    2     u16     Extra (usually 0)
```

### Frame Metadata (36 bytes each)

**Layout VERIFIED against `UpdateSpriteFrameData` @ 0x8001D748**, which copies each
field into the live entity (destination shown):

```
Offset  Size  Type    Field           Copied to entity / role
------  ----  ----    -----------     -----------------------
0x00    4     u32     callback_id     per-frame SFX/particle/event hook
0x04    2     u16     frame_delay     -> +0xEC frameRateDivisor  (TIMING, ticks)
0x06    2     s16     origin_x        -> +0x38 render origin X
0x08    2     s16     origin_y        -> +0x3A render origin Y
0x0A    2     u16     width           -> +0x3C
0x0C    2     u16     height          -> +0x3E
0x0E    2     s16     frame_delta_x   -> +0xE6, folded into +0xB4 vx  (MOTION)
0x10    2     s16     frame_delta_y   -> +0xE8, folded into +0xB8 vy  (MOTION)
0x12    2     s16     hitbox_x        -> +0x40
0x14    2     s16     hitbox_y        -> +0x42
0x16    2     u16     hitbox_width    -> +0x44
0x18    2     u16     hitbox_height   -> +0x46
0x1A    2     u16     reserved
0x1C    4     u32     flags
0x20    4     u32     rle_offset
```

**Correction (2026-06-30):** earlier revisions of this table mislabelled **0x04**
as "flip flags" and **0x0E** as "frame delay (timing)". That is wrong. Timing is
**0x04** (`frame_delay`, typically 1–2 ticks). **0x0E/0x10** are signed per-frame
**motion deltas** — the engine folds them into the entity's velocity (`+0xB4`/`+0xB8`),
which is how a walk/run animation actually propels the entity forward (e.g. the
running Skullmonkey's `frame_delta_x` runs `-4…-9` px/frame, while its idle is `0`).
Horizontal mirroring comes from the entity facing flag (`+0x74`), not a frame field.

## RLE Pixel Data Format

Located at `sprite_start + rle_offset + frame.rle_offset`:

```
0x00    u16     Command count
0x02+   u16×N   RLE commands
        ...     Pixel data (8bpp indexed)

Command format (u16):
  Bit 15 (0x8000):    New line flag (advance to next row)
  Bits 8-14 (0x7F00): Skip count >> 8 (transparent pixels)
  Bits 0-7 (0xFF):    Copy count (literal pixels to copy)
```

### RLE Decoder (`DecodeRLESpriteCore` @ 0x80010068)

The decoder processes commands sequentially:

```c
for (i = 0; i < command_count; i++) {
    u16 cmd = commands[i];
    
    // Check for new line
    if (cmd & 0x8000) {
        line_count--;
        if (line_count < 0) return;  // Early exit
        dst = row_start + stride;
        row_start = dst;
    }
    
    // Skip transparent pixels
    dst += (cmd & 0x7F00) >> 8;
    
    // Copy literal pixels
    u8 copy_count = cmd & 0xFF;
    memcpy(dst, src, copy_count);
    src += copy_count;
    dst += copy_count;
}
```

### Horizontal Flip

When flip flag is non-zero (`param_2[5] != 0`), the RLE decoder reverses direction:
- Normal: `dst += skip_count`  and `dst += 1` per pixel
- Mirrored: `dst -= skip_count` and `dst -= 1` per pixel

The pixels are copied in reverse order for mirroring:
```c
// Mirrored 8-byte copy (reversed)
dst[-7] = src[7];
dst[-6] = src[6];
dst[-5] = src[5];
// ... etc
```

### Optimized Copy Loops

The decoder uses unrolled loops for performance:
- **8-byte loop**: Copies 8 pixels at a time
- **4-byte loop**: Copies 4 pixels at a time  
- **1-byte loop**: Copies remaining pixels

This optimization is typical for MIPS CPUs where memory bandwidth matters.

## Sprite Lookup Chain

```
InitSpriteContext(ctx+0x78, sprite_id) @ 0x8007bc3c
    └─► LookupSpriteById(sprite_id) @ 0x8007bb10
          ├─► Search tertiary: ctx+0x70
          └─► Search secondary: ctx+0x40 (g_pSecondarySpriteBank)
                └─► FindSpriteInTOC(container, sprite_id) @ 0x8007b968
```

## Known Sprite IDs

Extracted from game code init functions:

### Player & Core

| Sprite ID | Function | Purpose |
|-----------|----------|---------|
| 0x21842018 | InitPlayerEntity | Player (Klaymen) |
| 0xe4ac9451 | CreateBossPlayerEntity | HUD digits (×18) |
| 0xec95689b | CreateBossPlayerEntity | HUD status |
| 0xaa0da270 | CreateBossPlayerEntity | HUD secondary |

### Menu/UI

| Sprite ID | Function | Purpose |
|-----------|----------|---------|
| 0xb8700ca1 | InitMenuEntity | Menu frame |
| 0xe2f188 | CreateMenuEntities | Menu items (×12) |
| 0xa9240484 | CreateMenuEntities | Buttons |
| 0x88a28194 | CreateMenuEntities | Icons |

### Entities

| Sprite ID | Function | Purpose |
|-----------|----------|---------|
| 0x168254b5 | InitEntity_168254b5 | Particles (z_order=959) |
| 0x6a351094 | InitScalableTimerEntity | Sparkle effect |
| 0x1e1000b3 | InitPhartHeadBodyEntity | Enemy type 1 |
| 0xc34aa22 | InitNegativeVelocityEntity | Flying collectible |

### Bosses

| Sprite ID | Function | Purpose |
|-----------|----------|---------|
| 0x181c3854 | InitMonkeyMageBoss | Boss element 1 |
| 0x8818a018 | InitCircularPlatformEntity | Boss element 2 (×6) |
| 0x244655d | InitMonkeyMageBoss | Boss detail |

## Entity-to-Sprite Mapping

**Critical insight**: Sprite IDs are **NOT stored in BLB entity data**. They are **hardcoded in the game executable**.

### How Entity Types Get Sprites

1. **BLB Asset 501** contains 24-byte entity definitions (position/bounds/type)
2. **entity_type** field at offset +0x12 is a small integer (e.g., 1-91)
3. **Game code** has ~91 entity init functions, each with a hardcoded sprite ID
4. When an entity spawns, code dispatches by type → calls Init → passes sprite ID

### Spawn Chain

```
LoadEntitiesFromAsset501() - copies 24-byte defs to ctx+0x28
    ↓
Entity type dispatch (switch on entity_type)
    ↓
InitEntity_XXXXXXXX(entity) - entity-specific initializer
    ↓
InitEntitySprite(entity, HARDCODED_SPRITE_ID, z_order, x, y, flags)
    ↓
InitSpriteContext() → LookupSpriteById() → FindSpriteInTOC()
```

### Player Sprite Tables

Player uses `InitEntityWithSprite` with sprite ID tables:

| Table Address | Contents |
|---------------|----------|
| 0x8009c174 | 16+ sprite IDs for player states |
| 0x8009c3a8 | 7 player sprite variants |
| 0x8009b174 | Menu cursor sprites |

`InitPlayerSpriteAvailability` (0x80059a70) checks which player sprites exist in current level.

### All Sprite ID Arrays

The game executable contains **32 sprite ID arrays** across 7 memory regions. Each array is 
null-terminated uint32 values passed to `InitEntityWithSprite()`, `CreateCollectibleWithFlags()`, 
`InitPathFollowingEnemy()`, `InitScaledPlatformEntity()`, and `CreatePlayerEntity()`.

**Ghidra script**: `scripts/ghidra_define_all_sprite_arrays.py` defines all arrays.

#### Collectibles Region (0x8009B4DC - 0x8009B55C)

| Address | Entries | Label | Init Function |
|---------|---------|-------|---------------|
| 0x8009B4DC | 4 | g_SpecialPickupSprites | InitSpecialPickupEntity @ 0x8003cfd8 |
| 0x8009B4EC | 7 | g_WalkingCollectibleSprites | InitWalkingCollectibleEnemy @ 0x8003d638 |
| 0x8009B508 | 7 | g_TempestPulsingMonkeySprites | InitTempestPulsingMonkey @ 0x8003e0fc |
| 0x8009B524 | 3 | g_SoundEmittingEnemySprites | InitSoundEmittingEnemy @ 0x8003e950 |
| 0x8009B530 | 3 | **g_CutEntitySprites_UNUSED** | **CUT CONTENT** - see below |
| 0x8009B53C | 4 | g_LevelStateCollectibleSprites | InitLevelStateCollectible @ 0x8003f704 |
| 0x8009B54C | 4 | g_CollectibleVariantSprites | InitCollectibleVariant @ 0x8003fe90 |

#### Boss Region (0x8009BA48 - 0x8009BAE4)

| Address | Entries | Label | Init Function |
|---------|---------|-------|---------------|
| 0x8009BA48 | 7 | g_MonkeyMageBossSprites | InitMonkeyMageBoss @ 0x80047fb8 |
| 0x8009BA64 | 9 | g_GlennYntisBossSprites | InitGlennYntisBoss @ 0x80049a54 |
| 0x8009BA88 | 9 | g_ShrineyGuardBossSprites | InitShrineyGuardBoss @ 0x8004af64 |
| 0x8009BAAC | 8 | g_JoeHeadJoeBossSprites | InitJoeHeadJoeBoss @ 0x8004c0e0 |
| 0x8009BACC | 6 | g_MonkeyMageLightningSprites | InitMonkeyMageBoss @ 0x80047fb8 |

#### Enemy Region (0x8009BBE0 - 0x8009BC08)

| Address | Entries | Label | Init Function |
|---------|---------|-------|---------------|
| 0x8009BBE0 | 3 | g_EnemyAISprites | InitPhoenixHandProjectile @ 0x8004f8dc |
| 0x8009BBEC | 4 | g_JoeHeadJoeBallRegularSprites | InitJoeHeadJoeBallRegular @ 0x80053afc |
| 0x8009BBFC | 3 | g_ProjectileSprites | InitProjectileWithTimer @ 0x80050970 |

#### Special / Player Region

| Address | Entries | Label | Init Function |
|---------|---------|-------|---------------|
| 0x8009C0E8 | 3 | g_JoeHeadJoeBallSprites | InitJoeHeadJoeBallSpecial |
| 0x8009C174 | 56 | **g_PlayerSprites** | CreatePlayerEntity @ 0x800596a4 |

The player sprite array is the largest with **55 sprite IDs** covering all Klaymen animations.

#### Menu Region (0x8009CBDC - 0x8009CC18)

| Address | Entries | Label | Init Function |
|---------|---------|-------|---------------|
| 0x8009CBDC | 3 | g_MenuCursorSprites | InitMenuStage1 @ 0x80076ba0 |
| 0x8009CBE8 | 4 | g_MenuButtonSprites | AttachCursorToButton @ 0x800754cc |
| 0x8009CBF8 | 4 | g_MenuLogoSprites | InitMenuStage1 |
| 0x8009CC08 | 4 | g_MenuBackgroundSprites | InitMenuStage1 |

#### Entity Type Init Region (0x8009D9FC - 0x8009DADC)

| Address | Entries | Label | Init Function |
|---------|---------|-------|---------------|
| 0x8009D9FC | 7 | g_SpriteList_Type004_Type114 | EntityType004/114_Init |
| 0x8009DA18 | 7 | g_SpriteList_Type088_ForegroundDecor | EntityType088_ForegroundDecor_Init |
| 0x8009DA34 | 7 | g_SpriteList_Type117_DecorationB | EntityType117_DecorationB_Init |
| 0x8009DA50 | 3 | g_SpriteList_Type010_InteractiveObject | EntityType010_InteractiveObject_Init |
| 0x8009DA5C | 3 | g_SpriteList_Type026_Enemy | EntityType026_Enemy_Init |
| 0x8009DA68 | 4 | g_SpriteList_Type027_PathEnemy | EntityType027_PathEnemy_Init |
| 0x8009DA78 | 5 | g_SpriteList_Type061_ScaledPlatform | EntityType061_ScaledPlatform_Init |
| 0x8009DA8C | 3 | g_SpriteList_Type062_Platform | EntityType062_Platform_Init |
| 0x8009DA98 | 3 | g_SpriteList_Type063_MovingPlatform | EntityType063_MovingPlatform_Init |
| 0x8009DAA4 | 3 | g_SpriteList_Type064_Trigger | EntityType064_Trigger_Init |
| 0x8009DAB0 | 7 | g_SpriteList_Type111_Background | EntityType111_Background_Init |
| 0x8009DACC | 5 | g_SpriteList_Type113_Hazard | EntityType113_Hazard_Init |

These arrays are iterated by `CreateMultiFrameRenderContext()` to find max width/height across all
sprite frames. The first entry is used as the initial sprite ID via `SetEntitySpriteId()`.

### Cut Content: g_CutEntitySprites_UNUSED @ 0x8009B530

This 12-byte array contains **sprite IDs that don't exist in GAME.BLB**:

```
[0] 0x1A828448 - NOT FOUND in any BLB file
[1] 0x0886CC58 - NOT FOUND in any BLB file  
[2] 0x00000000 - NULL terminator
```

**Evidence of cut content:**
- Array follows the exact same pattern as neighboring collectible arrays
- Located between `g_SoundEmittingEnemySprites` and `g_LevelStateCollectibleSprites`
- No code references this address (no xrefs in Ghidra)
- The Init function that used this array was removed, but the data remained

This suggests a cut enemy or collectible entity whose sprites were deleted from GAME.BLB
during development, but the sprite ID array was left in the executable.

## Per-Level Sprite Availability

Each level's tertiary container has different sprites:

| Level | Sprites | Notes |
|-------|---------|-------|
| MENU | 9 | UI only |
| SCIE | 22 | Has 0x09406d8a (clayball) |
| TMPL | 20 | Has 0x09406d8a |
| BOIL | 34 | More enemies |

**Implication**: Entity type → sprite ID is hardcoded. If a level doesn't include a sprite, entities using it won't render.

## Key Functions

| Function | Address | Purpose |
|----------|---------|---------|
| `InitSpriteContext` | 0x8007bc3c | Parse sprite header |
| `LookupSpriteById` | 0x8007bb10 | Find sprite by 32-bit ID |
| `FindSpriteInTOC` | 0x8007b968 | Search container TOC |
| `DecodeRLESpriteCore` | 0x80010068 | RLE decoder with flip |
| `GetFrameMetadata` | 0x8007bebc | Get 36-byte frame entry |
| `InitEntitySprite` | 0x8001c720 | Core entity sprite init |

## Global Variables

| Address | Name | Description |
|---------|------|-------------|
| 0x800a6060 | g_pSecondarySpriteBank | Secondary sprites (often NULL) |
| 0x800a6064 | g_pLevelDataContext | Points to LevelDataContext |

## Related Documentation

- [Entities](entities.md) - Entity system using sprites
- [Player Animation](player/player-animation.md) - Player sprite direction, flipping, powerups
- [Asset Types](../blb/asset-types.md) - Asset 600 details
- [Rendering Order](rendering-order.md) - Sprite z-ordering
