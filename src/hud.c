#include "common.h"
#include "Game/asset_ids.h"
#include "Game/entity.h"

extern void PlatformRideComplete();
extern void PlatformRideStartUp();
extern void PlatformRideStartDown();

/* blb .sdata (0x800A5980..0x800A59A8): an 8-byte config header followed by the
 * platform-ride state table read by EntityDestructCallback -- three
 * {marker, callback} pairs (marker 0xFFFF0000 = -1 duration) plus an "END2"
 * sentinel and a trailing pad word. Migrated from the pooled asm sdata blob to
 * natural C definitions (sdata-under-split Phase 2). The exact D_ symbol names
 * are preserved via asm() so the unmatched EntityDestructCallback asm still
 * resolves each entry. */
u8 D_800A5980[8] asm("D_800A5980") = {0x1F, 0x63, 0x07, 0x07, 0x07, 0x07, 0x03, 0x30};
u32 D_800A5988 asm("D_800A5988") = 0xFFFF0000;
void (*D_800A598C)(Entity *) asm("D_800A598C") = PlatformRideComplete;
u32 D_800A5990 asm("D_800A5990") = 0xFFFF0000;
void (*D_800A5994)(Entity *) asm("D_800A5994") = PlatformRideStartUp;
u32 D_800A5998 asm("D_800A5998") = 0xFFFF0000;
void (*D_800A599C)(Entity *) asm("D_800A599C") = PlatformRideStartDown;

/* Zeroes a HUD entity's header counters and installs its data pointers off the
 * fixed HUD data base at 0x80780000. Returns the entity. */

INCLUDE_ASM("build/cxx", InitHUDEntity); /* src/cxx/static_lifetimes.cc */

INCLUDE_ASM("build/cxx", UpdateInputState); /* src/cxx/controller.cc */

/* Aim the InputState's replay pointers at a demo/replay data base: frame
 * count word at +0, RLE entry array at +4. (Also used by InitHUDEntity —
 * the "HUDEntityHeader" there is really this InputState.) */
INCLUDE_ASM("build/cxx", InitEntityDataPointers); /* src/cxx/hud_basics.cc */

/* Toggle demo input RECORDING. Ignored while playback is active. Enabling
 * zeroes the replay frame count and resets the stream cursor. */
INCLUDE_ASM("build/cxx", EnableDemoRecordingMode); /* src/cxx/hud_basics.cc */

/* Toggle demo input PLAYBACK. Re-enabling while already active is a no-op.
 * Enabling stops recording, resets the stream cursor and primes the first
 * RLE entry's duration. */
INCLUDE_ASM("build/cxx", EnableDemoPlaybackMode); /* src/cxx/hud_basics.cc */

INCLUDE_ASM("build/cxx", CRT_InitStaticData1); /* src/cxx/static_lifetimes.cc */

INCLUDE_ASM("build/cxx", BuildPasswordFromPlayerState); /* src/cxx/password_build.cc */

INCLUDE_ASM("build/cxx", DecodePassword); /* src/cxx/password_decode.cc */

/* Reset a PlayerState block to new-game defaults: 1 life-ish flags at +0/+1,
 * 5 at +0x11 (health?), everything else zeroed, +0x10 = 1, and the 10-byte
 * array at +6 cleared. Twin of InitializePlayerState (byte-identical body). */
INCLUDE_ASM("build/cxx", initPlayerState); /* src/cxx/hud_basics.cc */

/* Zeroes the player's hamster collectible counter (PlayerState+0x1A). */
INCLUDE_ASM("build/cxx", ClearSwirlyQCount); /* src/cxx/hud_basics.cc */

INCLUDE_ASM("build/cxx", ResetPlayerCollectibles); /* src/cxx/hud_items.cc */

/* Byte-identical twin of initPlayerState (the binary carries two copies). */
INCLUDE_ASM("build/cxx", InitializePlayerState); /* src/cxx/hud_basics.cc */

INCLUDE_ASM("build/cxx", MarkLevelCompleteAndClearCollectibles); /* src/cxx/hud_basics.cc */

/* On player death: clears the active powerup bitfield and boss HP, then spends a
 * life (guarded so it never underflows past zero). */
INCLUDE_ASM("build/cxx", DecrementPlayerLives); /* src/cxx/hud_basics.cc */

INCLUDE_ASM("build/cxx", AddGreenBullets); /* src/cxx/hud.cc */

INCLUDE_ASM("build/cxx", AddPlayerLives); /* src/cxx/hud.cc */

INCLUDE_ASM("build/cxx", AddPlayerOrbs); /* src/cxx/hud.cc */

INCLUDE_ASM("build/cxx", AddPhoenixHands); /* src/cxx/hud.cc */

INCLUDE_ASM("build/cxx", AddPhartHeads); /* src/cxx/hud.cc */

INCLUDE_ASM("build/cxx", AddUniverseEnemas); /* src/cxx/hud.cc */

INCLUDE_ASM("build/cxx", Add1970Icons); /* src/cxx/hud.cc */

INCLUDE_ASM("build/cxx", AddSwirlyQs); /* src/cxx/hud.cc */

INCLUDE_ASM("build/cxx", AddSuperWillies); /* src/cxx/hud.cc */

INCLUDE_ASM("build/cxx", ResetPlayerUnlocksByLevel); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", InitLevelTitleEntity); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", EntityTick_ScaleFadeOut); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", EntityTick_ScaleFadeIn); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", SetEntityScaleFadeOut); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", SetEntityScaleFadeIn); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", InitCountdownTimerEntity); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", EntityTick_PlatformRideIdle); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", PlatformInterpolatePosition); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", PlatformRideStartUp); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", PlatformRideStartDown); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", PlatformRideComplete); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", func_80027210); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", func_80027234); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", func_80027240); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", InitDigitDisplayEntity); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", EntityTick_DigitDisplayUpdate); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", UpdateDigitDisplay); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", InitHUDItemEntity); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", EntityTick_HUDItemUpdate); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", UpdateHUDItemVisibility); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", InitEntity_8c510186); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", PlatformOscillateWithBobbingTick); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", InitTimerDisplayEntity); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", PlatformOscillateWithRotationTick); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", InitFadeOverlayEntity); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", EntityDestructor_RemoveFromRenderList); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", TriggerFadeTransition); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", CreateMenuEntities); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", HUD_UpdateVisibilityWrapper); /* src/cxx/hud_basics.cc */

INCLUDE_ASM("build/cxx", UpdateHUDEntityVisibility); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", EntityCollision_HUDItemActivate); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", ShowPauseMenuHUD); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", HidePauseMenuHUD); /* src/cxx/hud_items.cc */

/* Pause-menu cursor move: flips the 2-option selection (e.g. between the two
 * items of a yes/no toggle) and re-tints them — the newly-selected item gets
 * the bright RGB triple (0x80,0x80,0x80), the deselected item the dim one
 * (0x40,0x40,0x40). The RGB bytes live at +0x34..+0x36 within each item's
 * sprite-context block. Plays the menu cursor-move sfx (0x646c2cc0 — asset
 * hash uncracked; a navigation blip present in every level BLB). */
INCLUDE_ASM("build/cxx", ToggleMenuSelectionHighlight); /* src/cxx/hud_basics.cc */

/* Drives the in-game PAUSE menu's quit-confirmation toggle (a 3-sprite widget:
 * a label + two option items). Cracked sprite ids make the two display states
 * explicit:
 *   un-latched ("PAUSED"):       label=PAUSED, itemA=CONTINUE (hi), itemB=QUIT (dim)
 *   latched   ("quit confirm"):  label=QUIT GAME, itemA=YES (dim), itemB=NO (hi)
 * The hi/dim tint is the RGB triple at spriteContext+0x34..0x36 (0x80=bright,
 * 0x40=dimmed); the *safe* option (CONTINUE / NO) is the bright one each time.
 * Plays FX_MENU_SELECT on entry. Return: 1 = no input yet, 2 = spurious
 * release, 0 = state toggled. Transitions by (pressLatch, pressedState):
 *   (0,0) idle -> 1 · (0,!=0) commit -> show quit-confirm, latch
 *   (!=0,0) spurious -> 2 · (!=0,!=0) release -> restore PAUSED, clear latch */
INCLUDE_ASM("build/cxx", ToggleMenuOptionState); /* src/cxx/hud_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestructor_DestroyAllChildEntities); /* src/cxx/hud_items.cc */

INCLUDE_ASM("build/cxx", func_8002C528); /* src/cxx/hud_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestructor_Type0); /* src/cxx/hud_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestructor_Type1); /* src/cxx/hud_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestructor_Type2); /* src/cxx/hud_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestructor_Type3); /* src/cxx/hud_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestructor_Type4); /* src/cxx/hud_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestructor_Type5); /* src/cxx/hud_basics.cc */

INCLUDE_ASM("build/cxx", func_8002C794); /* src/cxx/hud_basics.cc */

INCLUDE_ASM("build/cxx", func_8002C79C); /* src/cxx/hud_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestructor_Type6_Simple); /* src/cxx/hud_basics.cc */

INCLUDE_ASM("build/cxx", FreeEntityNoTeardown_8002c7d8); /* src/cxx/hud_basics.cc */
