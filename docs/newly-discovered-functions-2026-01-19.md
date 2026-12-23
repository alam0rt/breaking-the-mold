---
title: "Newly Discovered Functions (2026-01-19)"
category: root
tags: [newly, discovered, functions, 2026]
---

# Newly Discovered Functions (2026-01-19)

## Summary
Created 255 new functions from `found_func.csv` bookmarks using Ghidra's Aggressive Instruction Finder.
Named **56 key functions** based on decompilation analysis. **199 FUN_ functions remain** for future naming.

## Function Categories

### Entity Destructors (EntityDestructor_*)
Pattern: Called when entities are destroyed. Sets entity+0x18 to debugger symbol address, frees resources, optionally frees heap.

| Address | Name | Description |
|---------|------|-------------|
| 0x8001ee74 | BigLayer_dtor | Frees multi-alloc resources |
| 0x8001f2f0 | MidLayer_dtor | Frees type 2 resources |
| 0x8001f700 | SmallLayer_dtor | Frees type 3 resources |
| 0x80020010 | HiddenActor_dtor | Frees entity with child reference at +0x34 |
| 0x800207e4 | EntityBase_dtor_Entity | Basic destructor (FreeEntitySimple) |
| 0x80025930 | EntityBase_dtor_World | Basic destructor variant 2 |
| 0x80028068 | HudShade_dtor | Removes from render list, frees child at +0x1c |
| 0x8002bff0 | Hud_dtor | Destroys many child entities (offsets 0x20-0x9c) |
| 0x8002c53c-0x8002c7a4 | EntityDestructor_DestroyAndFree[1-7] | Entity_dtor + heap free |
| 0x8002d6cc | HaloPickup_dtor | Removes render list +0x120, frees it |
| 0x80030658-0x80030ca8 | EntityDestructor_DestroyAndFree[8-24] | More destroy variants |
| 0x80031508 | EntityDestructor_FreeChildAt1c | Frees child at +0x1c before destroying |
| 0x8003203c | PasswordSign_dtor | Removes +0x118, frees VRAM slot |
| 0x800336e0 | Ribbon_dtor | Frees +0x3c, +0x40, texture resources |
| 0x80049c78 | GlennYntis_dtor | Stops SPU voice before destroying |
| 0x8004c464 | EntityDestructor_WithVoiceReset | Resets voice ID to -1 before destroying |
| 0x80056bb8 | ClockPlatform_dtor | Cleans up child entity at +0x130 |
| 0x80059640 | EntityDestructor_Simple11 | Simple destructor (FreeEntitySimple11) |
| 0x8006df88 | Halo_dtor | Frees resource at +0x24 |
| 0x80070514 | EntityBase_dtor_Glide | Simple destructor (FreeEntitySimple13) |
| 0x80073a10 | Runn_dtor | Stops SPU + destroy + heap free |
| 0x80070fd8 | Soar_dtor | Stops SPU voice at +0x10c |

### Entity Tick Callbacks (EntityTick_*)
Pattern: Called each frame to update entity state. Takes (entity, param2, param3).

| Address | Name | Description |
|---------|------|-------------|
| 0x8001fb0c | ScreenSprite_Tick | Advances animation frame, handles callbacks |
| 0x8002cfbc | Pickup_Fly | Interpolates position using DAT_8009b240 table |
| 0x80026c50 | PauseArt_Grow | Fade out with increasing scale (+0xccc per frame) |
| 0x80026cd8 | PauseArt_Shrink | Fade in with decreasing scale |
| 0x80026f34 | HudItem_Tick | Platform idle state, transitions to HudItem_SlideIn/Down |
| 0x80027418 | HudDigit_Tick | Updates digit display HUD element |
| 0x80027860 | HudPiece_Tick | Updates HUD item visibility |
| 0x800326a4 | SignTop_Tick | Parallax layer position from camera scroll |
| 0x800347c8 | PathEntity_Flush | Uploads texture if dirty, dispatches callback |
| 0x80042e98 | Bubble_Tick | Collision check + Bubble_DropFarAway |
| 0x8002cf48 | Pickup_FollowPath | Updates entity position along path |
| 0x80050ae4 | TimedShot_Tick | Collision check, timer at +0x104, state transition |
| 0x8005163c | BadDog_Tick | Collision check, spawns particle on event |
| 0x8006dbbc | PoleFront_Tick | Mirrors parent entity's sprite/animation |
| 0x8006e388 | PlayerBird_Chase | Follows player with position interpolation, 5-frame settle |
| 0x80073a88 | Runn_Tick | Updates sound panning and scaled sprite |
| 0x80034ca8 | Shrapnel_Tick | Friction, parallax positioning, z-order change |

### Render Functions
| Address | Name | Description |
|---------|------|-------------|
| 0x80033778 | Ribbon_Draw | Renders rope/cable using POLY_GT4 segments |
| 0x80032920 | Star_Draw | 4-pair POLY_G3 triangles with ccos/csin rotation |

### Entity Collision Handlers (EntityCollision_*)
Pattern: Called when entity collision event occurs. param_2 is event type (1=touch, 0x1013=specific, etc.)

| Address | Name | Description |
|---------|------|-------------|
| 0x80056718 | Platform_OnEvent | Spawns switch block on touch |
| 0x8002abc0 | Hud_OnEvent | Activates HUD item groups (1-9) on event 0x1013 |
| 0x8002cef0 | Pickup_OnEndEvent | Sets flag on 0x1016, dispatches on event 2 |
| 0x8004e0ec | Klogg_OnEndEvent | Wraps Klogg_OnEvent, event 2 triggers queue |
| 0x80050cb8 | TimedShot_OnEndEvent | Simple handler, event 2 processes queue |

### FINN/Vehicle Functions
| Address | Name | Description |
|---------|------|-------------|
| 0x80074a40 | Finn_Move | Applies horizontal velocity with friction |
| 0x80074328 | Finn_OnEvent | Checks 0x1000 collision, screen bounds check |
| 0x80074bf4 | Finn_Drive | Initial state, sets callback, sprites 0x1b280c33/0x3da80d13 |
| 0x80075858 | PageButton_Deselect | Clears subentity at +0x100, sprite 0x39900619 |

### Boss/Enemy AI
| Address | Name | Description |
|---------|------|-------------|
| 0x800734fc | RunnDeath_OnEvent | Spawns debris particles, scrolling layers on death |
| 0x8004c9e4 | JoeHeadJoe_IdleTick | Checks attack range, transitions to attack pattern |
| 0x80049cfc | GlennYntis_IdleTick | Tick, transitions to GlennYntis_AfterIdle |
| 0x8004fdb8 | Phoenix_Move | Complex homing AI with atan lookup table |

### Collectible/Decor Functions
| Address | Name | Description |
|---------|------|-------------|
| 0x8002d548 | GreenBullet_Tick | Adds swirlys, plays sound 0x2847462 |

### Menu/UI Functions
| Address | Name | Description |
|---------|------|-------------|
| 0x80075b84 | SliderButton_Right | Increments menu selection, plays sound |
| 0x80075f94 | LayoutButton_Left | Decrements counter 0-4, plays sound 0x686c1c97 |

### BLB/Disc I/O
| Address | Name | Description |
|---------|------|-------------|
| 0x80020848 | BLB_ReadSectorsWrapper | Wrapper for CdBLB_ReadSectors |

### HUD Helpers
| Address | Name | Description |
|---------|------|-------------|
| 0x8002a378 | Hud_Tick | Simple wrapper for Hud_Refresh |

## Key Patterns Discovered

### Destructor Debug Symbols
Entity destructors set entity+0x18 to addresses in the 0x80010xxx range (debug symbols):
- 0x800103ec - ResourceType3 debug point
- 0x8001040c - ResourceType2 debug point
- 0x8001042c - MultiAlloc debug point
- 0x8001044c - ChildRef debug point
- 0x800104ac - Final cleanup debug point
- 0x800104ec - Simple2 debug point
- 0x8001050c - ChildEntities debug point
- 0x8001052c - RenderList debug point
- 0x800105cc - DestroyAndFree debug point
- 0x8001060c - Heap free debug point

### Platform State Machine
Platform entities use:
- PTR_PlatformRideStartUp_800a5994 - Transition to moving up state
- PTR_PlatformRideStartDown_800a599c - Transition to moving down state
- Entity fields: +0x10c (timer), +0x10e (direction flag), +0x111 (ride state)

### Animation Frame System
ScreenSprite_Tick shows:
- entity+0x30 = current frame index (byte)
- entity+0x31 = frame delay counter (byte)
- entity+0x1c = frame table pointer (16-byte entries)
- Calls parent callback when animation completes

## Remaining Work
**199 FUN_ functions** still need naming. Many appear to be:
- Additional destructor variants (many use identical patterns with different debug symbols)
- Entity-specific tick callbacks
- More collision handlers

The simple destructors in range 0x8002c53c-0x80030ca8 and 0x80055140-0x8005572c are nearly identical
(same code, different debug symbol address). They could be batch-named with indices.

### Notable Lookup Tables
- **DAT_8009c01c / DAT_8009c09c**: Atan lookup tables used by Phoenix_Move
- **DAT_8009b240 / DAT_8009b242**: Easing curve data used by Pickup_Fly

### Interesting Render Primitives
- **Star_Draw**: Uses POLY_G3 (gouraud shaded triangles) with ccos/csin for rotation
- **Ribbon_Draw**: Uses POLY_GT4 (textured quads) for rope/cable segments

The Ghidra script at `/home/sam/Desktop/rename_new_functions.py` can be used to batch rename
additional functions as they are analyzed.
