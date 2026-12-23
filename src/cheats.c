#include "common.h"

/* Per-frame cheat-code detector: appends the latest pad-edge word to GameState's
 * 8-entry circular buffer (+0x17C, idx @ +0x18C) and scans g_CheatCodeTable for
 * any matching sequence, dispatching cheat side-effects (sfx + jump table). */
INCLUDE_ASM("build/cxx", CheckCheatCodeInput); /* src/cxx/cheats.cc */

/* GameState accessor: read background-color RGB triple from +0x199..0x19B
 * (bg_color_r/g/b). Wrapper used by code holding GameState as an opaque u8*. */
INCLUDE_ASM("build/cxx", GetGameStateBgColor); /* src/cxx/cheats_basics.cc */

/* GameState accessor: write background-color RGB triple to +0x199..0x19B
 * (bg_color_r/g/b). Sibling setter to GetGameStateBgColor. */
INCLUDE_ASM("build/cxx", SetGameStateBgColor); /* src/cxx/cheats_basics.cc */

/* GameState accessor: read byte at +0x198 (_reserved_198, normally 0). */
INCLUDE_ASM("build/cxx", GetGameStateReserved198); /* src/cxx/cheats_basics.cc */

/* GameState accessor: write byte at +0x198 (_reserved_198, normally 0). */
INCLUDE_ASM("build/cxx", SetGameStateReserved198); /* src/cxx/cheats_basics.cc */

/* Look up the password/save slot index for the level currently embedded in
 * GameState. Forwards the LevelDataContext at +0x84 plus the global save-slot
 * name table (D_800A608C) to the generic lookup. */
INCLUDE_ASM("build/cxx", FindSaveSlotForCurrentLevel); /* src/cxx/cheats_basics.cc */

/* GameState accessor: write boss defeat record (+0x19C boss_defeated,
 * +0x19D boss_facing). Used by the boss defeat callback @ 0x8004906c. */
INCLUDE_ASM("build/cxx", SetGameStateBossDefeatRecord); /* src/cxx/cheats_basics.cc */

/* GameState accessor: read boss_defeated flag at +0x19C. */
INCLUDE_ASM("build/cxx", GetGameStateBossDefeated); /* src/cxx/cheats_basics.cc */

/* Extract the level's "debug enable" bit (bit 15) from the embedded
 * LevelDataContext flags. Returns 1 when debug overlays/menus are allowed. */
INCLUDE_ASM("build/cxx", GameState_HasSplashes); /* src/cxx/cheats_basics.cc */

/* Extract the level's "show HUD" bit (bit 14) from the embedded
 * LevelDataContext flags. */
INCLUDE_ASM("build/cxx", GetLevelShowHUDFlag); /* src/cxx/cheats_basics.cc */

/* GameState accessor: read checkpoint_active flag at +0x14A. */
INCLUDE_ASM("build/cxx", GetGameStateCheckpointActive); /* src/cxx/cheats_basics.cc */

/* GameState accessor: write demo_return_flag at +0x152 (returns to menu
 * when the attract-mode demo finishes). */
INCLUDE_ASM("build/cxx", SetGameStateDemoReturnFlag); /* src/cxx/cheats_basics.cc */

/* GameState accessor: write level_active flag at +0x170 (whether the current
 * level slot has a valid asset index). */
INCLUDE_ASM("build/cxx", SetGameStateLevelActive); /* src/cxx/cheats_basics.cc */

/* GameState accessor: read spawn_freeze_flag at +0x161 (suppresses entity
 * spawning while a checkpoint restore is in progress). */
INCLUDE_ASM("build/cxx", GetGameStateSpawnFreezeFlag); /* src/cxx/cheats_basics.cc */

/* GameState accessor: write spawn_freeze_flag at +0x161. */
INCLUDE_ASM("build/cxx", SetGameStateSpawnFreezeFlag); /* src/cxx/cheats_basics.cc */

/* GameState accessor: install alternate-entity-system spawn list -- stores the
 * 64-byte-stride entity array pointer at +0x164 (alternate_entity_data) and the
 * entry count at +0x168 (alternate_entity_count). Used by vehicle/boss modes. */
INCLUDE_ASM("build/cxx", SetGameStateAlternateEntityList); /* src/cxx/cheats_basics.cc */

/* GameState accessor: read hud_entity_ptr at +0x14C (entity created by
 * CreateMenuEntities for HUD rendering). Return type is s32 in the
 * decomp but semantically this is a pointer. */
INCLUDE_ASM("build/cxx", GetGameStateHudEntityPtr); /* src/cxx/cheats_basics.cc */

/* GameState accessor: read checkpoint_powerup_state at +0x14B (powerup byte
 * snapshotted at checkpoint, restored to PlayerState+0x18 on respawn). */
INCLUDE_ASM("build/cxx", GetGameStateCheckpointPowerupState); /* src/cxx/cheats_basics.cc */

/* GameState accessor: write checkpoint_powerup_state at +0x14B. */
INCLUDE_ASM("build/cxx", SetGameStateCheckpointPowerupState); /* src/cxx/cheats_basics.cc */

/* GameState accessor: write level_clear_pending flag at +0x144 (triggers
 * ClearEntitiesAndFadeToBlack at end-of-frame). */
INCLUDE_ASM("build/cxx", SetGameStateLevelClearPending); /* src/cxx/cheats_basics.cc */

/* GameState accessor: read checkpoint_restore_pending flag at +0x149. */
INCLUDE_ASM("build/cxx", GetGameStateCheckpointRestorePending); /* src/cxx/cheats_basics.cc */

/* GameState accessor: write checkpoint_restore_pending flag at +0x149
 * (cleared after the respawn has been performed). */
INCLUDE_ASM("build/cxx", SetGameStateCheckpointRestorePending); /* src/cxx/cheats_basics.cc */

/* GameState accessor: write direct_level_load flag at +0x148 (bypasses normal
 * level sequencing, used by debug menu and cheats). */
INCLUDE_ASM("build/cxx", SetGameStateDirectLevelLoad); /* src/cxx/cheats_basics.cc */

/* GameState accessor: write advance_level_flag at +0x146 (causes the next
 * frame to advance the level sequence via AdvanceLevelSequence). */
INCLUDE_ASM("build/cxx", SetGameStateAdvanceLevelFlag); /* src/cxx/cheats_basics.cc */

/* Extract the level's "auto-scroll camera" bit (bit 11) from the embedded
 * LevelDataContext flags (set on rail/scroller levels). */
INCLUDE_ASM("build/cxx", GetLevelAutoScrollFlag); /* src/cxx/cheats_basics.cc */

/* Empty stub. Likely a debug or build-variant hook compiled to a no-op in
 * the retail build (e.g. dev-only profiling/logging callback). */
INCLUDE_ASM("build/cxx", MainNoopCallback_8008283C); /* src/cxx/cheats_basics.cc */

/* Empty stub. Sibling of MainNoopCallback_8008283C; another dev/profiling slot left
 * as a no-op for retail. */
INCLUDE_ASM("build/cxx", MainNoopCallback_80082844); /* src/cxx/cheats_basics.cc */

/* Destroy/cleanup callback for a "special" entity kind whose post-render
 * callback context lives at the static block D_80012120. Restores entity+0x18
 * to that fallback context, and (when flags&1) releases the entity body via
 * the BLB heap free wrapper. Installed via the standard entity destroy hook. */
INCLUDE_ASM("build/cxx", SpecialEntityDestroyCallback_2120); /* src/cxx/cheats_basics.cc */

/* Thin wrapper around FreeFromHeap that releases a block back to the BLB heap
 * (g_pBlbHeapBase). Name is historical -- the function itself is generic and
 * the called signature accepts a second size arg (0x1C above) that this
 * decompiled prototype ignores; likely should be FreeFromBlbHeap. */
INCLUDE_ASM("build/cxx", FreeSpecialEntity2120Memory); /* src/cxx/cheats_basics.cc */
