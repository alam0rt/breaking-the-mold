#include "common.h"
#include "functions.h"
#include "globals.h"

/* player .sdata (0x800A5D20..0x800A5D38): three {marker=0xFFFF0000, state-init
 * callback} descriptor pairs consumed by CreatePlayerEntity and the playst
 * player-state callbacks. Migrated from the pooled asm sdata blob
 * (sdata-under-split Phase 4). Address order == declaration order (cc1 2.7.2
 * emits initialized .sdata in decl order). The state-init callbacks are defined
 * in playst.c. D_800A5D30/D_800A5D34 also carry friendly names
 * (PlayerElevatorExitMarker / PlayerElevatorExitFn) via tentative defs in playst.c that
 * merge with these strong defs. */
extern void PlayerStateInit_Idle(PlayerEntity *e);
extern void PlayerState_HideAndClearBounce(PlayerEntity *e);
extern void PlayerStateInit_Fall(PlayerEntity *e);
u32 D_800A5D20 asm("D_800A5D20") = 0xFFFF0000;
EntityCallback D_800A5D24 asm("D_800A5D24") = (EntityCallback)PlayerStateInit_Idle;
u32 D_800A5D28 asm("D_800A5D28") = 0xFFFF0000;
EntityCallback D_800A5D2C asm("D_800A5D2C") = (EntityCallback)PlayerState_HideAndClearBounce;
u32 D_800A5D30 asm("D_800A5D30") = 0xFFFF0000;
EntityCallback D_800A5D34 asm("D_800A5D34") = (EntityCallback)PlayerStateInit_Fall;

/*
 * Constructor for the main platformer PlayerEntity (0x1B4 used, 0x3E8
 * allocated for scratch). Installs PlayerCallbackTable @ D_80011804,
 * PlayerTickCallback, position/scale callbacks, and seeds soundHandle
 * (+0x174) to -1.
 */
INCLUDE_ASM("build/cxx", CreatePlayerEntity); /* src/cxx/player_create.cc */

/*
 * Probes the (up to 7) per-pose player sprite contexts via
 * InitSpriteContextWrapper and records the available ones into the
 * entity's sprite-pointer table at +0x180, with the available count
 * tracked at +0x19C. Caches which player sprites this level provides.
 *
 * A candidate is "available" when its freshly-built SpriteContext has both
 * a nonzero width (+0xC) and nonzero height (+0xE). currentSpriteIndex
 * (+0x19D) is seeded to 0xFF; availableSpriteCount (+0x19C) starts at 0.
 * The candidate sprite-id table is u32 D_8009C3A8[7]; the id (not the
 * context) is what gets stored into availableSpriteIds[]. */
INCLUDE_ASM("build/cxx", InitPlayerSpriteAvailability); /* src/cxx/player.cc */

/*
 * PlayerDestroy callback (slot 0x08 of PlayerCallbackTable @ 0x80011804).
 * Re-pins the vtable, stops the active SPU voice held in soundHandle
 * (+0x174), then tears down the entity and optionally frees its heap
 * allocation when called with flags & 1.
 */
INCLUDE_ASM("build/cxx", EntityDestructor_WithSPUVoiceStop); /* src/cxx/player_collision.cc */

/*
 * Horizontal wall probe: tests tiles two pixels in the player's facing
 * direction (a1=0 right/+2, non-zero left/-2) at four body heights
 * (head/chest/waist/knee, y-0xF/-0x10/-0x20/-0x30) and filters them
 * through CheckTileCollisionOverride. Used for side-wall blocking. */
INCLUDE_ASM("build/cxx", CheckWallCollision); /* src/cxx/player.cc */

/*
 * Ceiling presence probe at (x, y-0x40) - roughly head height for a
 * normal-size player. Returns true when the tile there is NOT the
 * passable tile PLAYER_TILE_PASSABLE (i.e. something solid is overhead).
 */
INCLUDE_ASM("build/cxx", CheckCollisionAbove40); /* src/cxx/player_collision.cc */

/*
 * Specific tile-type probe one pixel higher than CheckCollisionAbove40
 * (y-0x41). Returns true only when the overhead tile is exactly
 * PLAYER_TILE_SPECIAL_MARKER -
 * a special marker tile (likely water surface / hazard signal above).
 */
INCLUDE_ASM("build/cxx", CheckCollisionAbove41); /* src/cxx/player_collision.cc */

/*
 * Tile-type probe one pixel below the player's feet (y+1). Returns true
 * when the underlying tile is exactly PLAYER_TILE_SPECIAL_MARKER - the
 * same special marker as Above41, consistent with a water-surface /
 * submerged-hazard check.
 */
INCLUDE_ASM("build/cxx", CheckCollisionBelow1); /* src/cxx/player_collision.cc */

/* ---- Entity coordinate-transform + scale family ----------------------------
 * Four siblings that map a coordinate through the entity's move-callback FSM
 * slot (same dispatch as anim.c Transform{X,Y}Coord) and then divide by the
 * entity's powerup scale to project it into world/screen space. They differ
 * only in axis, in how the pre-divide value is rounded, and whether they apply
 * the 0xC000 "snap":
 *   TransformYCoordWithScale         Y  round up   (val | 0xF)          / scaleY(+0x5C)
 *   TransformXCoordWithScale         X  round down (val & ~0xF)         / scaleX(+0x58)
 *   TransformYCoordWithScaleSnapped  Y  round down (val & ~0xF)         / scaleY  + snap
 *   TransformXCoordWithScaleSnapped  X  round up   ((val & ~0xF)+0x10)  / scaleX  + snap
 * Snap: when scalePowerupX == 0xC000 (the 0.75 zoom) and the quotient mod 4 is
 * 1 or 2, nudge the result up by one to correct fixed-point rounding.
 * ------------------------------------------------------------------------- */

/* Y axis, round DOWN, /scaleY, with 0xC000 snap. See family header above. */
INCLUDE_ASM("build/cxx", TransformYCoordWithScaleSnapped); /* src/cxx/player_collision.cc */

/* X axis, round DOWN, /scaleX, no snap. See family header above. */
INCLUDE_ASM("build/cxx", TransformXCoordWithScale); /* src/cxx/player_collision.cc */

/* X axis, round UP ((val & ~0xF)+0x10), /scaleX, with 0xC000 snap. See family
 * header. The snap reuses the just-divided scalePowerupX load (not reloaded). */
INCLUDE_ASM("build/cxx", TransformXCoordWithScaleSnapped); /* src/cxx/player_collision.cc */

/* Y axis, round UP (val | 0xF), /scaleY, no snap. See family header above. */
INCLUDE_ASM("build/cxx", TransformYCoordWithScale); /* src/cxx/player_collision.cc */

/*
 * Combines both X and Y animation/transform callbacks for the player,
 * then calls GetSlopeHeightAtSubpixel on g_pGameState to settle the
 * player onto the floor slope at the resulting subpixel position.
 * The post-physics "snap to ground" step.
 */
INCLUDE_ASM("build/cxx", PlayerApplyPositionWithCollision); /* src/cxx/player.cc */

/*
 * Proximity test: runs the same X+Y transform pipeline as
 * PlayerApplyPositionWithCollision, computes a slope-relative Y, and
 * returns true when the diff against a reference Y (u16 passed as 5th
 * arg via stack) is < 10. Used by sound triggers but likely should be
 * named generically (IsEntityNearPoint/EntityWithinSlopeRange).
 */
INCLUDE_ASM("build/cxx", IsEntityNearSoundTrigger); /* src/cxx/player.cc */

/*
 * Powerup-aware tile filter: when the player's invincibilityTimer
 * (+0x128) is non-zero, rewrites certain destructible tile codes
 * (0xB5-0xB7, 0xC9, 0xCB, 0xDD-0xDF) to the passable tile,
 * letting an invincible/charged player phase through them.
 */
INCLUDE_ASM("build/cxx", CheckTileCollisionOverride); /* src/cxx/player_collision.cc */

/* .data island 0x8009C3A8..0x8009C3C4 (28B, player candidate sprite-id table) migrated from asm. */
/* 7 packed 32-bit player sprite ids probed by InitPlayerSpriteAvailability. */
u32 D_8009C3A8[7] asm("D_8009C3A8") = {
    0x48608484, SPR_KLAY_IDLE_JUGGLE_NIPPLES, 0xFA20CD14, 0x5D2CE434,
    SPR_KLAY_IDLE_DROP_PANTS, SPR_KLAY_IDLE_FLOWER_HEAD, SPR_KLAY_IDLE_EXPLODE_BODY,
};
