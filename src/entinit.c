#include "common.h"
#include "Game/asset_ids.h"

/* ===========================================================================
 * EntityType<NNN>_..._Init: callbacks installed in g_EntityTypeCallbackTable
 * [121] @ 0x8009D5F8 and dispatched at spawn time (see RemapEntityTypesForLevel
 * for the type-remap pass that feeds this table). Standard wrapper shape:
 *   1) AllocateFromHeap(g_pBlbHeapBase, allocSize, 1, 0)  -- entity struct
 *   2) per-type Init...()  -- sets up sprite/FSM/physics, returns entity
 *   3) AddEntityToSortedRenderList(list, entity)  -- z-sorted draw list
 *   4) AddToUpdateQueue(list, entity)  -- per-frame tick queue
 * The D_8009DAxx pointer args are per-type config blobs; trailing ints toggle
 * sub-variants. Variants that omit step 4 are static (no per-frame logic);
 * variants that use AddToZOrderList instead are tiny manager entities.
 * =========================================================================== */
/* Type 000/003/004: generic collectible / pickup (config COLLECTIBLE_CONFIG_DEFAULT). */
INCLUDE_ASM("build/cxx", EntityType000_003_004_PickupVariant_Init); /* src/cxx/entinit_basics.cc */

/* Types 086/087/088: hazard-style pickup (config COLLECTIBLE_CONFIG_HAZARD). */
INCLUDE_ASM("build/cxx", EntityType086_087_088_InvisibleHazard_Init); /* src/cxx/entinit_basics.cc */

/* Types 106/107/108: idling/eating skullmonkey that runs when triggered. */
INCLUDE_ASM("build/cxx", EntityType106_107_108_EatMonkey_Init); /* src/cxx/entinit_basics.cc */

/* Types 112/113/114: animated decor pickup (COLLECTIBLE_CONFIG_DEFAULT, anim flag=1). */
INCLUDE_ASM("build/cxx", EntityType112_113_114_AnimatedDecor_Init); /* src/cxx/entinit_basics.cc */

/* Types 115/116/117: parallax-layer decor pickup (COLLECTIBLE_CONFIG_PARALLAX, parallax=1). */
INCLUDE_ASM("build/cxx", EntityType115_116_117_ParallaxDecor_Init); /* src/cxx/entinit_basics.cc */

/* --- Path-following enemy family (alloc 0x130 PathEnemyEntity; each entry
 *     selects a different config blob + behaviour-flag triple). --- */
/* Type 010: 'Egg Beater' patrolling enemy (config PATH_ENEMY_CONFIG_EGG_BEATER). */
INCLUDE_ASM("build/cxx", EntityType010_EggBeater_Init); /* src/cxx/entinit_basics.cc */

/* Type 026: flying patrolling enemy (config PATH_ENEMY_CONFIG_FLYING). */
INCLUDE_ASM("build/cxx", EntityType026_FlyingEnemy_Init); /* src/cxx/entinit_basics.cc */

/* Type 027: flying-enemy variant (config PATH_ENEMY_CONFIG_FLYING_VARIANT, second-arg flag set). */
INCLUDE_ASM("build/cxx", EntityType027_FlyingEnemyVariant_Init); /* src/cxx/entinit_basics.cc */

/* Type 076: path enemy (config PATH_ENEMY_CONFIG_STANDARD, last-arg=0 -> non-looping path). */
INCLUDE_ASM("build/cxx", EntityType076_PathEnemy_Init); /* src/cxx/entinit_basics.cc */

/* Types 024/118: jumping skullmonkey and green death-burst variant. */
INCLUDE_ASM("build/cxx", EntityType024_118_JumpMonkey_Init); /* src/cxx/entinit_basics.cc */

/* Type 099: poking skullmonkey. */
INCLUDE_ASM("build/cxx", EntityType099_PokeMonkey_Init); /* src/cxx/entinit_basics.cc */

/* Type 109: animated collectible with a despawn timer. */
INCLUDE_ASM("build/cxx", EntityType109_TimedCollectible_Init); /* src/cxx/entinit_basics.cc */

/* Type 084: another path enemy (config PATH_ENEMY_CONFIG_ALT). */
INCLUDE_ASM("build/cxx", EntityType084_PathEnemyAlt_Init); /* src/cxx/entinit_basics.cc */

/* Type 096: path-following platform-style enemy (config PATH_ENEMY_CONFIG_PLATFORM). */
INCLUDE_ASM("build/cxx", EntityType096_PathPlatformEnemy_Init); /* src/cxx/entinit_basics.cc */

/* Type 120: hovering robot with a hover-effect child sprite. */
INCLUDE_ASM("build/cxx", EntityType120_HoverRobot_Init); /* src/cxx/entinit_basics.cc */

/* --- InitGenericSpriteEntity family (alloc 0x124, sprite selected by hash). --- */
/* Type 001: 'boss entity' sprite (hash SPR_PLATFORM_BALL_A). Despite the name it shares
 * the generic-sprite path with the moving platforms below. */
INCLUDE_ASM("build/cxx", EntityType001_BossEntity_Init); /* src/cxx/entinit_basics.cc */

/* Type 005: moving platform variant A (sprite hash SPR_PLATFORM_BALL_B). */
INCLUDE_ASM("build/cxx", EntityType005_MovingPlatformA_Init); /* src/cxx/entinit_basics.cc */

/* Type 006: moving platform variant B (sprite hash SPR_PLATFORM_BALL_C). */
INCLUDE_ASM("build/cxx", EntityType006_MovingPlatformB_Init); /* src/cxx/entinit_basics.cc */

/* Type 012: moving platform variant C (hash SPR_PLATFORM_VARIANT_D, behaviour flag=1). */
INCLUDE_ASM("build/cxx", EntityType012_MovingPlatformC_Init); /* src/cxx/entinit_basics.cc */

/* Type 017: enemy-cluster sprite (hash SPR_ENEMY_CLUSTER_A). */
INCLUDE_ASM("build/cxx", EntityType017_EnemyCluster_Init); /* src/cxx/entinit_basics.cc */

/* Type 018: enemy-cluster sibling (hash SPR_ENEMY_CLUSTER_B). */
INCLUDE_ASM("build/cxx", EntityType018_EnemyCluster_Init); /* src/cxx/entinit_basics.cc */

/* --- Clock platform family (alloc 0x13C; timer-driven appear/disappear). --- */
/* Type 019: clock-platform variant A. */
INCLUDE_ASM("build/cxx", EntityType019_ClockPlatformA_Init); /* src/cxx/entinit_basics.cc */

/* Type 020: clock-platform variant B. */
INCLUDE_ASM("build/cxx", EntityType020_ClockPlatformB_Init); /* src/cxx/entinit_basics.cc */

/* Type 021: clock-platform variant C. */
INCLUDE_ASM("build/cxx", EntityType021_ClockPlatformC_Init); /* src/cxx/entinit_basics.cc */

/* --- Clayball-on-path family (alloc 0x128). These are clayball-form enemies
 *     driven along a path (each just selects a different sprite hash), NOT the
 *     bosses themselves -- earlier 'Boss*' labels were misleading. --- */
/* Type 049: clayball-on-path sprite A (hash SPR_PLATFORM_BALL_A). */
INCLUDE_ASM("build/cxx", EntityType049_ClayballOnPathA_Init); /* src/cxx/entinit_basics.cc */

/* Type 050: clayball-on-path sprite B (hash SPR_PLATFORM_BALL_B). */
INCLUDE_ASM("build/cxx", EntityType050_ClayballOnPathB_Init); /* src/cxx/entinit_basics.cc */

/* Type 051: clayball-on-path sprite C (hash SPR_PLATFORM_BALL_C). */
INCLUDE_ASM("build/cxx", EntityType051_ClayballOnPathC_Init); /* src/cxx/entinit_basics.cc */

/* --- Waypoint-clayball family (alloc 0x12C, clayballs stationed at waypoints). --- */
/* Type 057: waypoint clayball A (same sprite hash as type 049). */
INCLUDE_ASM("build/cxx", EntityType057_WaypointClayballA_Init); /* src/cxx/entinit_basics.cc */

/* Type 058: waypoint clayball B. */
INCLUDE_ASM("build/cxx", EntityType058_WaypointClayballB_Init); /* src/cxx/entinit_basics.cc */

/* Type 059: waypoint clayball C. */
INCLUDE_ASM("build/cxx", EntityType059_WaypointClayballC_Init); /* src/cxx/entinit_basics.cc */

/* --- Generic-sprite clayball variants. These OMIT AddToUpdateQueue --
 *     they only need to render (no per-frame tick logic). --- */
/* Type 062: clayball variant A. */
INCLUDE_ASM("build/cxx", EntityType062_ClayballVariantA_Init); /* src/cxx/entinit_basics.cc */

/* Type 063: clayball variant B. */
INCLUDE_ASM("build/cxx", EntityType063_ClayballVariantB_Init); /* src/cxx/entinit_basics.cc */

/* Type 064: particle / passive decor sprite. */
INCLUDE_ASM("build/cxx", EntityType064_Particle_Init); /* src/cxx/entinit_basics.cc */

/* Type 066: clayball variant C (parallax-layer flag bit set). */
INCLUDE_ASM("build/cxx", EntityType066_ClayballVariantC_Init); /* src/cxx/entinit_basics.cc */

/* Type 067: clayball variant D (parallax). */
INCLUDE_ASM("build/cxx", EntityType067_ClayballVariantD_Init); /* src/cxx/entinit_basics.cc */

/* Type 068: clayball variant E (parallax). */
INCLUDE_ASM("build/cxx", EntityType068_ClayballVariantE_Init); /* src/cxx/entinit_basics.cc */

/* --- Switch-block clayball family (alloc 0x12C, clayball wired to a switch). --- */
/* Type 090: switch-clayball A. */
INCLUDE_ASM("build/cxx", EntityType090_SwitchClayballA_Init); /* src/cxx/entinit_basics.cc */

/* Type 091: switch-clayball B. */
INCLUDE_ASM("build/cxx", EntityType091_SwitchClayballB_Init); /* src/cxx/entinit_basics.cc */

/* Type 092: switch-clayball C. */
INCLUDE_ASM("build/cxx", EntityType092_SwitchClayballC_Init); /* src/cxx/entinit_basics.cc */

/* Type 093: bonus / score clayball (large 0x130 entity). */
INCLUDE_ASM("build/cxx", EntityType093_BonusClayball_Init); /* src/cxx/entinit_basics.cc */

/* Type 002: green bullets ammo pickup. */
INCLUDE_ASM("build/cxx", EntityType002_GreenBullets_Init); /* src/cxx/entinit_basics.cc */

/* Type 022: decor entity that also shows a HUD icon. Name 'EnemyCluster'
 * is misleading -- inner init is InitDecorEntityWithHUDIcon. */
INCLUDE_ASM("build/cxx", EntityType022_EnemyCluster_Init); /* src/cxx/entinit_basics.cc */

/* Type 007: clayball with randomised colour tint. */
INCLUDE_ASM("build/cxx", EntityType007_Clayball_Init); /* src/cxx/entinit_basics.cc */

/* Type 011: extra-life pickup (inner init is the transparent-decor variant). */
INCLUDE_ASM("build/cxx", EntityType011_ExtraLife_Init); /* src/cxx/entinit_basics.cc */

/* Type 009: checkpoint flag (SQ_OBJECT_FLAG_*). */
INCLUDE_ASM("build/cxx", EntityType009_CheckpointFlag_Init); /* src/cxx/entinit_basics.cc */

/* Type 023: Phoenix Hand powerup pickup. */
INCLUDE_ASM("build/cxx", EntityType023_PhoenixHand_Init); /* src/cxx/entinit_basics.cc */

/* Type 025: PhartHead collectible (bonus head pickup). */
INCLUDE_ASM("build/cxx", EntityType025_PhartHeadCollectible_Init); /* src/cxx/entinit_basics.cc */

/* Type 028: shrink pickup (SQ_OBJECT_SHRINK). */
INCLUDE_ASM("build/cxx", EntityType028_ShrinkCollectible_Init); /* src/cxx/entinit_basics.cc */

/* Type 029: grow pickup (SQ_OBJECT_GROW) -- restores normal size. */
INCLUDE_ASM("build/cxx", EntityType029_GrowCollectible_Init); /* src/cxx/entinit_basics.cc */

/* Type 061: 'Universe Enema' bonus pickup. */
INCLUDE_ASM("build/cxx", EntityType061_UniverseEnema_Init); /* src/cxx/entinit_basics.cc */

/* Type 069: '1970 icon' (era-themed bonus pickup). */
INCLUDE_ASM("build/cxx", EntityType069_1970Icon_Init); /* src/cxx/entinit_basics.cc */

/* Type 070: Hamster Shield defensive powerup. */
INCLUDE_ASM("build/cxx", EntityType070_SwirlyQ_Init); /* src/cxx/entinit_basics.cc */

/* Type 072: Super Willie powerup. */
INCLUDE_ASM("build/cxx", EntityType072_SuperWillie_Init); /* src/cxx/entinit_basics.cc */

/* Type 075: Yellow Bird collectible. */
INCLUDE_ASM("build/cxx", EntityType075_YellowBird_Init); /* src/cxx/entinit_basics.cc */

/* Type 081: path-following decor sprite (alt init path). */
INCLUDE_ASM("build/cxx", EntityType081_Hamster_Init); /* src/cxx/entinit_basics.cc */

/* Type 083: interactive decor (responds to player touch/proximity). */
INCLUDE_ASM("build/cxx", EntityType083_InteractiveDecor_Init); /* src/cxx/entinit_basics.cc */

/* Type 119: respawn checkpoint marker. */
INCLUDE_ASM("build/cxx", EntityType119_TextBox_Init); /* src/cxx/entinit_basics.cc */

/* --- Below: variants that skip AddToUpdateQueue (static / one-shot entities). --- */
/* Type 030: fire ball (SQ_OBJECT_FIRE_BALL, no tick queue). */
INCLUDE_ASM("build/cxx", EntityType030_FireBall_Init); /* src/cxx/entinit_basics.cc */

/* Types 031/032/033: scaled-moving platforms (SCALED_PLATFORM_CONFIG_MOVING config). Render only. */
INCLUDE_ASM("build/cxx", EntityType031_032_033_ScaledMovingPlatform_Init); /* src/cxx/entinit_basics.cc */

/* Types 034/035/036: trigger-actuated platforms (SCALED_PLATFORM_CONFIG_TRIGGER config). */
INCLUDE_ASM("build/cxx", EntityType034_035_036_TriggerPlatform_Init); /* src/cxx/entinit_basics.cc */

/* Types 037/038: directional scaled entities (config arg=0). */
INCLUDE_ASM("build/cxx", EntityType037_038_DirectionalScaled_Init); /* src/cxx/entinit_basics.cc */

/* Type 046: fire wall (SQ_OBJECT_FIRE_WALL). */
INCLUDE_ASM("build/cxx", EntityType046_FireWall_Init); /* src/cxx/entinit_basics.cc */

/* Types 039/052: floating platform-style enemy. */
INCLUDE_ASM("build/cxx", EntityType039_052_FloatingEnemy_Init); /* src/cxx/entinit_basics.cc */

/* Type 040: small bird flying along a path. */
INCLUDE_ASM("build/cxx", EntityType040_FlyingBird_Init); /* src/cxx/entinit_basics.cc */

/* Type 041: jumping skullmonkey with alternating jump animations. */
INCLUDE_ASM("build/cxx", EntityType041_JumpMonkey2_Init); /* src/cxx/entinit_basics.cc */

/* Types 042-44 / 53-55 / 60: 'Sno Blo' enemies. Wrapper name reads as a
 * contiguous 42-thru-60 range, but the actual slots are non-contiguous
 * (see ENTITY_TYPE_*_SNO_BLO entries in entity_types.h) -- the dispatch
 * table just maps each of those slots to this same callback. */
INCLUDE_ASM("build/cxx", EntityType042_thru_060_SnoBlo_Init); /* src/cxx/entinit_basics.cc */

/* Types 047/048: skullmonkey that shoots its own head. */
INCLUDE_ASM("build/cxx", EntityType047_048_HeadShooterMonkey_Init); /* src/cxx/entinit_basics.cc */

/* Type 080: tiny (0x2C, ~menu-base sized) timer-driven manager entity.
 * Uses AddToZOrderList (not AddToUpdateQueue) -- behaves like a UI element. */
INCLUDE_ASM("build/cxx", EntityType080_TimerMenu_Init); /* src/cxx/entinit_basics.cc */

/* Type 045: bounceable clay block. */
INCLUDE_ASM("build/cxx", EntityType045_BounceClay_Init); /* src/cxx/entinit_basics.cc */

/* Type 065: password-input entity (render only, no per-frame tick here). */
INCLUDE_ASM("build/cxx", EntityType065_Password_Init); /* src/cxx/entinit_basics.cc */

/* --- Boss inits. Each is a single, large entity allocated for one specific
 *     boss encounter (allocSize varies per-boss because each carries its own
 *     state machine workspace). --- */
/* Type 071: Monkey Mage boss (largest entity at 0x148). */
INCLUDE_ASM("build/cxx", EntityType071_Boss_MonkeyMage_Init); /* src/cxx/entinit_basics.cc */

/* Type 100: Glenn Yntis boss. */
INCLUDE_ASM("build/cxx", EntityType100_Boss_GlennYntis_Init); /* src/cxx/entinit_basics.cc */

/* Type 101: Shriney Guard boss. */
INCLUDE_ASM("build/cxx", EntityType101_Boss_ShrineyGuard_Init); /* src/cxx/entinit_basics.cc */

/* Type 102: Joe Head Joe boss. */
INCLUDE_ASM("build/cxx", EntityType102_Boss_JoeHeadJoe_Init); /* src/cxx/entinit_basics.cc */

/* Type 103: Klogg boss. */
INCLUDE_ASM("build/cxx", EntityType103_Boss_Klogg_Init); /* src/cxx/entinit_basics.cc */

/* Type 079: tiny (0x30) enemy-spawner manager entity (z-order list, not tick queue). */
INCLUDE_ASM("build/cxx", EntityType079_EnemySpawner_Init); /* src/cxx/entinit_basics.cc */

/* Type 082: path-following hazard (damages on touch). */
INCLUDE_ASM("build/cxx", EntityType082_PathHazard_Init); /* src/cxx/entinit_basics.cc */

/* Types 085/104/105: invisible trigger-zone entity (render-list only). */
INCLUDE_ASM("build/cxx", EntityType085_104_105_TriggerZone_Init); /* src/cxx/entinit_basics.cc */

/* Types 089/097/098/110/111: grid/parallax helper. Unique among inits because
 * it inspects spawnData+0x12 (entity subtype) to pick a size + flag triple
 * before allocating the small (0x80) entity header. */
INCLUDE_ASM("build/cxx", EntityType089_097_098_110_111_GridHelper_Init); /* src/cxx/entinit_basics.cc */

/* Type 094: indexed sprite entity. Clamps spawnData[3] (sprite index) into
 * the valid range [0xB5, 0xDC] before init; out-of-range gets snapped to 0xB5. */
INCLUDE_ASM("build/cxx", EntityType094_IndexedSprite_Init); /* src/cxx/entinit_basics.cc */

/* Type 095: camera-tracked sound emitter (tiny 0x28, z-order list). Either the
 * wrapper name ('SoundEmitterPanning') or the inner init name
 * ('InitCameraTrackingEntity') is the wrong half of the same entity --
 * likely it's a positional audio source that pans with the camera. */
INCLUDE_ASM("build/cxx", EntityType095_SoundEmitterPanning_Init); /* src/cxx/entinit_basics.cc */

/* Type 008: intentionally empty stub. The Klogg-fight catchable ball is
 * spawned/managed directly by the Klogg boss script rather than via the
 * generic spawn dispatch table -- the slot exists only so the type index
 * remains valid in the BLB entity defs. (Signature also differs: no args.) */
INCLUDE_ASM("build/cxx", EntityType008_KloggCatchableBall_Init); /* src/cxx/entinit_basics.cc */

/* Pre-spawn pass over the level's EntityDefinition[] (GameState+0x28): rewrites
 * each .entityType field per the current level so that BLB's logical type ids
 * map to the right index in g_EntityTypeCallbackTable. Implemented as a big
 * jump table (jtbl_80012158) keyed on the raw BLB type byte; same logical
 * type can resolve to a different concrete callback in e.g. KLOG vs SOAR. */
INCLUDE_ASM("build/cxx", RemapEntityTypesForLevel); /* src/cxx/entity_types.cc */

/* Uploads the level's sprite-hash array (LEVEL_SPRITE_HASH_TABLE) into VRAM, plus one
 * extra sprite (SPR_LEVEL_FLAG2_EXTRA) when the current level has flag bit 2 set. */
INCLUDE_ASM("build/cxx", LoadLevelSpriteAssets); /* src/cxx/entinit_basics.cc */

/* Slope-tile height lookup: returns the per-subpixel ground height for the
 * given tile type from the 16-entry-per-row SLOPE_HEIGHT_TABLE table. */
INCLUDE_ASM("build/cxx", GetSlopeHeightAtSubpixel); /* src/cxx/entinit_basics.cc */

/* Points the game at a controller: stores it in GameState and passes it on to
 * the player (+0x100) and the HUD (+0x1C). The level-flag tests change nothing,
 * since every path hands it to the player. Inlined in the original, so this
 * copy is never called. */
INCLUDE_ASM("build/cxx", SetGameStateInput); /* src/cxx/entinit_basics.cc */

/* Alternate-spawn iterator. Walks alternate_entity_data[] (gameState+0x164,
 * 64-byte stride, alternate_entity_count entries), tests each slot's AABB
 * against the player's scaled visible bounds (+/-0x10 margin), and for any
 * in-range slot whose +0x3C 'spawned' flag is clear: allocates a 0x10C-byte
 * entity, runs InitAlternateEntity, links it into the sorted render list,
 * and marks the slot consumed. Drives the streamed spawn flow used by
 * auto-scroller / boss arenas. */
INCLUDE_ASM("build/cxx", SpawnEntitiesAlternateSystem); /* src/cxx/level_lists.cc */

/* Resets the per-slot 'already spawned' flag (+0x3C) on every entry in the
 * alternate-spawn table so SpawnEntitiesAlternateSystem can re-spawn them
 * (used on checkpoint restore / level restart). */
INCLUDE_ASM("build/cxx", ClearAlternateEntitySpawnFlags); /* src/cxx/entinit_basics.cc */

/* Links a render primitive node into one of 256 depth buckets stored at
 * gameState+0x16C. Bucket index = (node->depth >> 1), clamped to 255.
 * Each bucket is a singly-linked list (node->next at offset 0); newest node
 * inserted at the head. Drained later by FlushDepthBuckets. */
INCLUDE_ASM("build/cxx", AddToDepthBucket); /* src/cxx/entinit_basics.cc */

/* Walks the 256 depth buckets (entity+0x16C) front-to-back, calling SetPolyGT4
 * on each primitive and inserting it into the active GPU ordering table
 * (heap+0xA084 -> +0x70). Clears each bucket head as it goes; this is the
 * per-frame drain that turns the bucket queue into GPU draw commands. */
INCLUDE_ASM("build/cxx", FlushDepthBuckets); /* src/cxx/entinit_basics.cc */

/* Zeroes all 256 entries of the depth-bucket head array (state+0x16C).
 * Called at frame start to reset the bucket queue before any AddToDepthBucket
 * calls accumulate the next frame's primitives. */
INCLUDE_ASM("build/cxx", ClearEntityPoolArray); /* src/cxx/entinit_basics.cc */

/* Returns 1 if this is a normal side-scrolling platformer level, 0 if it's
 * any special mode (boss arena, glide/SOAR, auto-scroll, FINN vehicle, etc.).
 * The cascade of GetLevelFlags checks short-circuits to 0 on any special-mode
 * bit; result is the inverted bit-2 ('use parallax / standard layers') test. */
INCLUDE_ASM("build/cxx", IsNormalPlatformLevel); /* src/cxx/entinit_basics.cc */

/* .data island 0x8009D9FC..0x8009DAE0 (228B, entinit collectible/enemy config + sprite hash tables) migrated from asm. */
/* Packed 32-bit config/sprite-id sub-lists (null-terminated), carved by the
 * word-aligned +N aliases into per-entity config tables. */
u32 D_8009D9FC[57] asm("D_8009D9FC") = {
    SPR_SKULL_NORM_RUN_2, SPR_SKULL_NORM_IDLE_02, 0x40189A1D, 0xE398D28D,
    0x75189608, 0x75189608, 0x00000000, 0xF8494814,
    SPR_YNT_NORM_IDLE_01, SPR_YNT_NORM_IDLE_TURN_02, SPR_YNT_NORM_BLINK, SPR_YNT_NORM_LOOK,
    SPR_YNT_NORM_IDLE_02, 0x00000000, 0x404C5919, SPR_SKULL_NORM_IDLE_02,
    0x40189A1D, 0xE398D28D, 0x75189608, 0x75189608,
    0x00000000, SPR_SKULL_FLY, SPR_SKULL_FLY_TURN, 0x00000000,
    SPR_SKULL_STRONG_FLY_1, SPR_SKULL_STRONG_FLY_TURN, 0x00000000, SPR_SKULL_NORM_FLY_2,
    SPR_SKULL_NORM_FLY_2_TURN, 0x425A399C, 0x00000000, 0x040A2110,
    0x040A2110, 0x00000000, 0xA00A0C30, 0xA00A0C30,
    0x00000000, SPR_YNT_STRONG_FLY_1, SPR_YNT_STRONG_FLY_TURN, 0x00000000,
    0x84004480, 0xFB260440, 0x00000000, 0x84004480,
    0x9B2204A0, 0x00000000, 0x88A28194, SPR_OBJECT_BALL_COLLECT_FIVE,
    SPR_OBJECT_BALL_COLLECT_ONE, 0xE8628689, 0x80E85EA0, SPR_PREFIX_ONE_UP,
    SPR_PREFIX_STATUSNUMBERS, 0x9158A0F6, SPR_PREFIX_WILLIE, 0x000AC607,
    0x00000000,
};
asm(".globl D_8009DA18\n.set D_8009DA18, D_8009D9FC + 28\n.globl D_8009DA34\n.set D_8009DA34, D_8009D9FC + 56\n.globl D_8009DA50\n.set D_8009DA50, D_8009D9FC + 84\n.globl D_8009DA5C\n.set D_8009DA5C, D_8009D9FC + 96\n.globl D_8009DA68\n.set D_8009DA68, D_8009D9FC + 108\n.globl D_8009DA78\n.set D_8009DA78, D_8009D9FC + 124\n.globl D_8009DA84\n.set D_8009DA84, D_8009D9FC + 136\n.globl D_8009DA90\n.set D_8009DA90, D_8009D9FC + 148\n.globl D_8009DA9C\n.set D_8009DA9C, D_8009D9FC + 160\n.globl D_8009DAA8\n.set D_8009DAA8, D_8009D9FC + 172\n.globl D_8009DAB4\n.set D_8009DAB4, D_8009D9FC + 184\n");
