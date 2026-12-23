---
title: "Items Reference"
category: reference
tags: [reference, items]
---

# Items Reference

This document provides technical details for all collectible items in Skullmonkeys (SLES-01090).

All item data verified via Ghidra decompilation and runtime tracing.

## Collectible Items

### Clay (Clayball)

**Gameplay:** Collect 100 for an extra life (1up).

**Technical Details:**
- Entity Type: 2 (BLB type 2, no remapping)
- Callback: `Platform_Tick` @ 0x80056518 (renamed from ClayballTickCallback)
- Init: `Platform_Setup` @ 0x800561D4 (renamed from ClayballInitCallback)
- Storage: `g_pPlayerState[0x12]` (u8, orb/clay count)
- Collection Logic: Type mask = 2, special fast path via `World_SendInBox` @ 0x800226f8
- Count: 5,727 total across all levels
- Sprite ID: 0x09406d8a
- Collision Flow:
  1. Clayball tick checks entity+0x110 flag
  2. Calls `Entity_HitBox` @ 0x8001b47c with type_mask=2
  3. `World_SendInBox` checks player at GameState+0x2c directly (optimization)
  4. On collision: Calls GameState callback with message 3 (COLLECTED)
  5. Clayball disappears, score increments

**Note:** The "Clayball" callback names were misleading - these are generic sprite entity 
callbacks used by 12+ entity types including enemies and collectibles. The sprite hash 
parameter determines the actual visual and behavior.

**Verified:** 2025-01-13 via Ghidra decompilation of 0x80056518

---

### Halo (Invincibility Powerup)

**Gameplay:** Allows taking an extra hit from enemies. Collecting 2 halos gives you some clay.

**Technical Details:**
- Entity Type: 8 (Item pickup with variant)
- Init Callback: `EntityType008_InitCallback` @ 0x80081504 (empty stub)
- Storage: `g_pPlayerState[0x17]` bit 0x01 (powerup_flags)
- Visual Effect: `Halo_ctor` @ 0x8006de98 creates halo ring entity following player
- Player Entity Reference: Player entity+0x168 stores halo entity pointer
- Duration: Timed via player entity+0x144 (powerup_timer)
- Sprite ID: 0x0c34aa22 (Item type)

**Note:** This is the pickup item, distinct from the visual halo effect entity.

**Verified:** 2025-01-13 via Ghidra @ 0x8006de98, game-loop.md lines 521-522, 540

---

### Swirly Q (Bonus Room Collectible)

**Gameplay:** Collect 3 in a level to open the bonus room. A game-wide total is kept for the secret ending.

- Storage: `g_pPlayerState[0x1A]` (`swirly_q_count`, max 3) and `[0x1B]` (`total_swirly_qs`, max 48)
- Pickup: entity type 70, sprite `0x80e85ea0` (`SQ_OBJECT_CURLY_BONUS_EXIT`), sound `FX_PICKUP_CURLY`
- Functions: `PlayerState_AddSwirlyQs` @ 0x80026954, `PlayerState_NoSwirlyQs` @ 0x8002615c, read by `TeleporterIn_Tick`
- Cheat: 0x0A "Get all Swirly Q's" sets `[0x1A]` to 3

---

### Hamsters (Orbiting Shield)

See [Hamster Shield](#hamster-shield) below. They have no PlayerState counter.

---

### Green Bullets (Projectile Ammo)

**Gameplay:** Ranged projectile weapon. Press Circle to fire at enemies.

**Technical Details:**
- Storage: `g_pPlayerState[0x13]` (`green_bullets`)
- Pickup: entity type 2, sprite `SQ_OBJECT_BALL_SHOOT`, sound `FX_PICKUP_BULLET`, via `PlayerState_AddBullets` @ 0x800262cc
- Fired by: `Player_Shoot` @ 0x8005ad54, on the `SHOOT_PROJECTILE` animation event
- Cheat: 0x03 "Max Green Bullets" sets it to 20
- Max Count: 20 (per game manual)
- Button: Circle
- Attack: Player fires green energy ball projectile

**Correction (2026-12-22):** earlier revisions swapped `[0x13]` and `[0x1A]` and claimed the cheat names
were wrong. The published sequences match rows 3 and 10 of ROM table `D_8009DAE0`, and those rows set
`[0x13] = 20` and `[0x1A] = 3`.

**Verified:** 2026-01-16 - storage location needs confirmation

---

### 1up (Extra Life)

**Gameplay:** Grants an extra life. Looks like Klaymen's head.

**Technical Details:**
- Storage: `g_pPlayerState[0x11]` (u8, lives count)
- Conversion: 100 clayballs → 1up automatic conversion
- Total 1ups: `g_pPlayerState[0x05]` (u8, total_1ups, returned on reset)
- Cheat: 0x05 @ 0x800822A8 sets lives to 99
- Death Handler: `PlayerState_LoseLife` @ 0x800262ac
- Respawn: `GameState_Respawn` @ 0x8007cfc0

**Verified:** 2025-01-13 via player-system.md line 16, death handling functions

---

### 1970 Icons

**Gameplay:** Only 3 exist in the entire game. Collecting all 3 unlocks the special SEVN bonus level (1970s-themed psychedelic area with extra lives reward).

**Technical Details:**
- Entity Type: 95 (0x5F)
- Init Callback: `EntityType095_InitCallback` @ 0x800814A4
- BLB Types: 213, 214, 221 remapped to internal type 95 (variant at entity+0xC)
- Storage: `g_pPlayerState[0x19]` (u8, "1970" icon count)
- Max Count: 3
- Unlock: When count == 3, portal in level 11 bonus room opens
- SEVN Level: special_level_id = 99, accessible from level 11
- Cheat: 0x0B @ 0x800823B0 sets "1970" icons to 3
- HUD Display: game-loop.md line 1113 ("1970" icons × 3)
- Add Function: `PlayerState_Add1970Icons` @ 0x80026884

**Verified:** 2026-01-17 via Ghidra decompilation @ 0x80026884

---

## Powerup Items (7 MAX each)

All powerup items stored in `g_pPlayerState` with max count of 7. Use buttons L1/L2/R1/R2.

### Fart Clone (Universe Enemas)

**Gameplay:** Creates a gas clone of yourself. Acts like an extra life without checkpoint respawn.

**Technical Details:**
- Storage: `g_pPlayerState[0x16]` (u8, universe enemas count)
- Max Count: 7
- Button: R1 (0x0008 mask)
- Cheat: 0x06 @ 0x800822D0 sets count to 7
- HUD Slot: Powerup icon 3 (pause menu +0x78)
- Effect: Screen-clearing attack

**Verified Functions (Ghidra):**
| Address | Function | Purpose |
|---------|----------|---------|
| 0x8006c0d8 | Player_UniverseEnema | Activation callback |
| 0x8006c278 | Player_KillAllEnemies | Kill all entities with flag 0x04 |

**Activation Flow:**
1. R1 pressed → checks `g_pPlayerState[0x16] > 0`
2. Broadcasts MSG_UNIVERSE_ENEMA (0x1018) to entities
3. Iterates collision list, sends MSG_PROJECTILE_HIT (0x1002) to killable entities
4. Decrements count, clears screen effect flag

- Add Function: `PlayerState_AddUniverseEnemas` @ 0x800267b4

**Verified:** 2026-01-17 via Ghidra decompilation @ 0x800267b4

---

### Bird (Phoenix Hands)

**Gameplay:** Attacks the closest enemy when released.

**Technical Details:**
- Storage: `g_pPlayerState[0x14]` (u8, phoenix hands count)
- Max Count: 7
- Button: L1 (0x0004 mask)
- Cheat: 0x07 @ 0x800822F8 sets count to 7
- HUD Slot: Powerup icon 1 (pause menu +0x5C)
- Effect: Spawns homing bird projectile entity on use
- Add Function: `PlayerState_AddPhoenixHands` @ 0x80026614

**Verified:** 2026-01-17 via Ghidra decompilation @ 0x80026614

---

### Super Power (Super Willies)

**Gameplay:** Pink ball of energy that auto-collects all items on screen.

**Technical Details:**
- Storage: `g_pPlayerState[0x1C]` (u8, super willies count)
- Max Count: 7
- Button: R2 (0x0002 mask)
- Cheat: 0x08 @ 0x80082320 sets count to 7
- HUD Slot: Powerup icon 4 (pause menu +0x84)
- Effect: Auto-collect all items on screen
- Add Function: `PlayerState_AddSuperWillies` @ 0x80026a48

**Verified:** 2026-01-17 via Ghidra decompilation @ 0x80026a48

---

### Head (Phart Heads)

**Gameplay:** Spins on screen as a ghostly scout clone.

**Technical Details:**
- Storage: `g_pPlayerState[0x15]` (u8, phart heads count)
- Max Count: 7
- Button: L2 (0x0001 mask)
- Cheat: 0x09 @ 0x80082348 sets count to 7 + resets flags
- HUD Slot: Powerup icon 2 (pause menu +0x68)
- Effect: Spawns ghostly scout clone entity
- Add Function: `PlayerState_AddPhartHeads` @ 0x800266e4

**Verified:** 2026-01-17 via Ghidra decompilation @ 0x800266e4

---

## Special Powerups

### Hamster Shield

**Gameplay (manual):** Three hamsters circle Klaymen, killing the first three enemies they touch, then wander off.

- Pickup: entity type 81, sprite `0xa9228088` (`SQ_OBJECT_HAMSTER`)
- `Hamster_Tick` @ 0x8002f934 creates `HamsterShield_ctor` @ 0x80052678: sprite
  `0xa89d0ad0` (`SQ_PROJECTILE_HAMSTER`), lifetime 0x4B0 frames, following the player
- The first entity's event handler (`HamsterShield_OnMakeEvent`) has two more spawn sites, which would make three
- There is no PlayerState counter. An earlier "NOT IMPLEMENTED" verdict here came from treating `[0x1A]` as a
  hamster count; that byte is the Swirly Q count.

**Evidence:** static analysis only, not confirmed at runtime.

---

### Yellow Bird (Glide Ability)

**Gameplay:** Follows player and allows gliding by holding 'X' button.

**Technical Details:**
- Storage: `g_pPlayerState[0x17]` bit 0x02 (powerup_flags, "Trail" bit)
- Creator: `PlayerBird_ctor` @ 0x8006e1d8
- Visual Effect: Trail entity following player
- Player Entity Reference: Player entity+0x16c stores trail entity pointer
- Input: Hold 'X' (jump button) while falling to activate glide
- Physics: Reduces fall velocity when active

**Verified:** 2025-01-15 via player-system.md lines 30-33, Ghidra @ 0x8006e1d8

---

## Key Function References

| Address | Name | Purpose |
|---------|------|--------|
| 0x80056518 | Platform_Tick | Generic sprite entity tick (was ClayballTickCallback) |
| 0x800561D4 | Platform_Setup | Generic sprite entity init (was ClayballInitCallback) |
| 0x800560A8 | Platform_ctor_SpawnDef_u32_u8_u8 | Base init for 12+ entity types (was InitClayballEntity) |
| 0x800226f8 | World_SendInBox | Main collision detection (type mask routing) |
| 0x8001b47c | Entity_HitBox | Wraps World_SendInBox with entity bbox |
| 0x8006de98 | Halo_ctor | Create halo powerup visual effect |
| 0x8006e1d8 | PlayerBird_ctor | Create yellow bird / glide trail entity |
| 0x8005ad54 | Player_Shoot | Fire a green bullet (takes one from `[0x13]`) |
| 0x8003cfd8 | JumpMonkey_ctor | Init special pickup (entity type 118/24) |
| 0x800418a4 | FireBall_ctor | Init collectible entity (sprite 0x88210498) |
| 0x80081504 | EntityType008_InitCallback | Item pickup init (empty stub) |
| 0x800814A4 | EntityType095_InitCallback | "1970" icon init handler |
| 0x800820B4 | GameState_CheckCodes | Cheat code entry point (22 handlers) |
| 0x800262ac | PlayerState_LoseLife | Decrement lives counter |
| 0x800262cc | PlayerState_AddBullets | Add swirly Qs (max 20), notify HUD |
| 0x8002639c | PlayerState_AddLives | Add lives (max 99), notify HUD |
| 0x8002646c | PlayerState_AddOrbs | Add orbs, 100→1up conversion |
| 0x80026614 | PlayerState_AddPhoenixHands | Add phoenix hands (max 7), notify HUD |
| 0x800266e4 | PlayerState_AddPhartHeads | Add phart heads (max 7), notify HUD |
| 0x800267b4 | PlayerState_AddUniverseEnemas | Add universe enemas (max 7), notify HUD |
| 0x80026884 | PlayerState_Add1970Icons | Add 1970 icons (max 3), notify HUD |
| 0x80026a48 | PlayerState_AddSuperWillies | Add super willies (max 7), notify HUD |
| 0x8002615c | PlayerState_NoSwirlyQs | Clear held Swirly Q count on level start |
| 0x80026164 | PlayerState_LeaveLevel | Reset collectibles on death/level start |
| 0x8007cfc0 | GameState_Respawn | Respawn player after death |

**Weapon Button Mappings:**
| Button | Weapon | Storage | Notes |
|--------|--------|---------|-------|
| L1 | Phoenix Hand | [0x14] | Homing bird attack |
| L2 | Phart Head | [0x15] | Ghostly scout/clone |
| R1 | Universe Enema | [0x16] | Screen-clear attack |
| R2 | Super Willie | [0x1C] | Auto-collect items on screen |
| Circle | Green Bullet | [0x13] | Projectile |

**Note:** Collection handling occurs via GameState callback mechanism (message 3) invoked from ClayballTickCallback. The actual score/counter increment logic is dispatched through GameState+0xC callback table.

---

## Player State Structure Reference

`g_pPlayerState` @ 0x8009DC20:

| Offset | Type | Field | Description |
|--------|------|-------|-------------|
| 0x05 | u8 | total_1ups | Total 1-ups collected (returned on reset) |
| 0x11 | u8 | lives | Current lives (default: 5) |
| 0x12 | u8 | orb_count | Clay/orb count (100 → 1up) |
| 0x13 | u8 | green_bullets | **Green Bullets** (shot ammo, max 20) |
| 0x14 | u8 | phoenix_hands | Phoenix Hand count (max 7, L1) |
| 0x15 | u8 | phart_heads | Phart Head count (max 7, L2) |
| 0x16 | u8 | universe_enemas | Universe Enema count (max 7, R1) |
| 0x17 | u8 | powerup_flags | Bit 0x01=Halo, 0x02=Yellow Bird |
| 0x18 | u8 | shrink_mode | Player is shrunk (mini mode) |
| 0x19 | u8 | icon_1970_count | "1970" icon count (max 3) |
| 0x1A | u8 | swirly_q_count | **Swirly Qs held** (3 opens the bonus room) |
| 0x1b | u8 | total_swirly_qs | **Total Swirly Qs** (secret ending, need 48+) |
| 0x1C | u8 | super_willies | Super Willie count (max 7, R2) |

---

## Documentation Status

- ✅ **Verified:** Clay, Halo, Energy Ball, Swirl, 1up, 1970 Icons, Fart Clone, Bird, Super Power, Head, Yellow Bird
- ⚠️ **Partial:** Hamster Shield (code path found, not runtime-confirmed)

**Last Updated:** 2026-01-17
**Verification Method:** Ghidra decompilation + runtime trace analysis + cheat code reverse engineering

## Collectible Add Functions Summary

All verified via Ghidra decompilation on 2026-01-17:

| Function | Address | Offset | Max | HUD Msg |
|----------|---------|--------|-----|--------|
| `PlayerState_AddLives` | 0x8002639c | 0x11 | 99 | 2 |
| `PlayerState_AddOrbs` | 0x8002646c | 0x12 | 99→0 | 1 |
| `PlayerState_AddBullets` | 0x800262cc | 0x13 | 20 | 3 |
| `PlayerState_AddPhoenixHands` | 0x80026614 | 0x14 | 7 | 6 |
| `PlayerState_AddPhartHeads` | 0x800266e4 | 0x15 | 7 | 7 |
| `PlayerState_AddUniverseEnemas` | 0x800267b4 | 0x16 | 7 | 8 |
| `PlayerState_Add1970Icons` | 0x80026884 | 0x19 | 3 | 4 |
| `PlayerState_AddSuperWillies` | 0x80026a48 | 0x1C | 7 | 9 |
| `PlayerState_NoSwirlyQs` | 0x8002615c | 0x1A | (clear) | - |
