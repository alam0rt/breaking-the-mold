#include "common.h"
#include "functions.h"
#include "Game/blb_records.h"
#include "Game/player_state.h"
#include "Game/callback_slot.h"
#include "Game/entity.h"
#include "Game/asset_ids.h"
#include "Game/hud_entities.h"
#include "Game/editor_entities.h"

extern void PlatformRideComplete(Entity *entity);
extern void PlatformRideStartUp(Entity *entity);
extern void PlatformRideStartDown(Entity *entity);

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

extern void InitEntityDataPointers(InputState *in, void *dataBase);

/* Zeroes a HUD entity's header counters and installs its data pointers off the
 * fixed HUD data base at 0x80780000. Returns the entity. */
typedef struct HUDEntityHeader {
    s16 field_0x0; /* 0x0 */
    s16 field_0x2; /* 0x2 */
    u8  field_0x4; /* 0x4 */
    u8  field_0x5; /* 0x5 */
} HUDEntityHeader;

HUDEntityHeader *InitHUDEntity(HUDEntityHeader *e) {
    e->field_0x0 = 0;
    e->field_0x2 = 0;
    e->field_0x4 = 0;
    e->field_0x5 = 0;
    InitEntityDataPointers((InputState *)e, (void *)0x80780000);
    return e;
}

INCLUDE_ASM("build/cxx", UpdateInputState); /* src/cxx/controller.cc */

/* Aim the InputState's replay pointers at a demo/replay data base: frame
 * count word at +0, RLE entry array at +4. (Also used by InitHUDEntity —
 * the "HUDEntityHeader" there is really this InputState.) */
void InitEntityDataPointers(InputState *in, void *dataBase) {
    in->pFrameCount = dataBase;
    in->pReplayBuffer = (u8 *)dataBase + 4;
}

/* Toggle demo input RECORDING. Ignored while playback is active. Enabling
 * zeroes the replay frame count and resets the stream cursor. */
void EnableDemoRecordingMode(InputState *in, u8 enable) {
    if (in->playback_active == 0) {
        in->record_active = enable;
        if (enable != 0) {
            in->playback_active = 0;
            *(u16 *)in->pFrameCount = 0;
            in->playback_index = 0;
            in->playback_timer = 0;
        }
    }
}

/* Toggle demo input PLAYBACK. Re-enabling while already active is a no-op.
 * Enabling stops recording, resets the stream cursor and primes the first
 * RLE entry's duration. */
void EnableDemoPlaybackMode(InputState *in, u8 enable) {
    if (in->playback_active == 0 || enable == 0) {
        in->playback_active = enable;
        if (enable != 0) {
            in->record_active = 0;
            in->playback_index = 0;
            in->playback_timer = *(u16 *)((u8 *)in->pReplayBuffer + 2);
        }
    }
}

INCLUDE_ASM("build/cxx", CRT_InitStaticData1); /* src/cxx/static_lifetimes.cc */

INCLUDE_ASM("build/cxx", BuildPasswordFromPlayerState); /* src/cxx/password_build.cc */

INCLUDE_ASM("build/cxx", DecodePassword); /* src/cxx/password_decode.cc */

/* Reset a PlayerState block to new-game defaults: 1 life-ish flags at +0/+1,
 * 5 at +0x11 (health?), everything else zeroed, +0x10 = 1, and the 10-byte
 * array at +6 cleared. Twin of InitializePlayerState (byte-identical body). */
void initPlayerState(u8 *ps) {
    s16 i;

    ps[0] = 1;
    ps[1] = 1;
    ps[0x11] = 5;
    ps[0x12] = 0;
    ps[0x14] = 0;
    ps[0x15] = 0;
    ps[0x16] = 0;
    ps[0x1C] = 0;
    ps[0x13] = 0;
    ps[0x19] = 0;
    ps[0x1A] = 0;
    ps[0x1B] = 0;
    ps[0x17] = 0;
    ps[0x18] = 0;
    ps[0x1D] = 0;
    ps[0x10] = 1;
    *(s16 *)(ps + 2) = 0;
    ps[4] = 0;
    ps[5] = 0;
    i = 0;
    do {
        /* addr temp keeps the addu base-first (a0 + i) */
        u8 *p = &ps[i];
        p[6] = 0;
        i++;
    } while (i < 10);
}

/* Zeroes the player's hamster collectible counter (PlayerState+0x1A). */
void ClearSwirlyQCount(PlayerState *p) {
    p->swirly_q_count = 0;
}

INCLUDE_ASM("build/cxx", ResetPlayerCollectibles); /* src/cxx/hud_items.cc */

/* Byte-identical twin of initPlayerState (the binary carries two copies). */
void InitializePlayerState(u8 *ps) {
    s16 i;

    ps[0] = 1;
    ps[1] = 1;
    ps[0x11] = 5;
    ps[0x12] = 0;
    ps[0x14] = 0;
    ps[0x15] = 0;
    ps[0x16] = 0;
    ps[0x1C] = 0;
    ps[0x13] = 0;
    ps[0x19] = 0;
    ps[0x1A] = 0;
    ps[0x1B] = 0;
    ps[0x17] = 0;
    ps[0x18] = 0;
    ps[0x1D] = 0;
    ps[0x10] = 1;
    *(s16 *)(ps + 2) = 0;
    ps[4] = 0;
    ps[5] = 0;
    i = 0;
    do {
        /* addr temp keeps the addu base-first (a0 + i) */
        u8 *p = &ps[i];
        p[6] = 0;
        i++;
    } while (i < 10);
}

void MarkLevelCompleteAndClearCollectibles(u8 *e) {
    s16 i;
    e[0x5] = 0;
    e[0x4] = 0;
    e[0x10] = e[0x10] + 1;
    for (i = 0; i < 0xA; i++) {
        (e + i)[6] = 0;
    }
}

/* On player death: clears the active powerup bitfield and boss HP, then spends a
 * life (guarded so it never underflows past zero). */
void DecrementPlayerLives(PlayerState *p) {
    u8 lives = p->lives;
    p->powerup_flags = 0;
    p->boss_hp = 0;
    if (lives != 0) {
        p->lives = lives - 1;
    }
}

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

INCLUDE_ASM("build/cxx", TriggerFadeTransition); /* src/cxx/hud.cc */

INCLUDE_ASM("build/cxx", CreateMenuEntities); /* src/cxx/hud_items.cc */

extern void PlaySoundEffect(u32 id, s32 vol, s32 ch);
extern void SetEntitySpriteId(Entity *e, u32 spriteId, s32 flags);

void UpdateHUDEntityVisibility(void);

void HUD_UpdateVisibilityWrapper(void) {
    UpdateHUDEntityVisibility();
}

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
void ToggleMenuSelectionHighlight(PauseMenuToggleEntity *entity) {
    u8 *rgb;

    PlaySoundEffect(0x646c2cc0u, 0xa0, 1);

    entity->selection = (entity->selection + 1) & 1;

    rgb = (u8 *)entity->items[entity->selection]->spriteContext;
    rgb[0x34] = 0x80;
    rgb[0x35] = 0x80;
    rgb[0x36] = 0x80;

    rgb = (u8 *)entity->items[(entity->selection + 1) & 1]->spriteContext;
    rgb[0x34] = 0x40;
    rgb[0x35] = 0x40;
    rgb[0x36] = 0x40;
}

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
s32 ToggleMenuOptionState(OptionsMenuTripleEntity *entity) {
    u8 *rgb;

    PlaySoundEffect(FX_MENU_SELECT, 0xa0, 1);

    if (entity->pressLatch == 0) {
        if (entity->pressedState == 0) {
            return 1;
        }
        entity->pressLatch = 1;
        entity->pressedState = 1;
        SetEntitySpriteId(entity->label, SPR_QUIT_GAME, 1);
        SetEntitySpriteId(entity->itemA, SPR_YES, 1);
        SetEntitySpriteId(entity->itemB, SPR_NO, 1);
        rgb = (u8 *)entity->itemA->spriteContext;
        rgb[0x34] = 0x40;
        rgb[0x35] = 0x40;
        rgb[0x36] = 0x40;
        rgb = (u8 *)entity->itemB->spriteContext;
        rgb[0x34] = 0x80;
        rgb[0x35] = 0x80;
        rgb[0x36] = 0x80;
    } else {
        if (entity->pressedState == 0) {
            return 2;
        }
        entity->pressLatch = 0;
        entity->pressedState = 0;
        SetEntitySpriteId(entity->label, SPR_PAUSED, 1);
        SetEntitySpriteId(entity->itemA, SPR_CONTINUE, 1);
        SetEntitySpriteId(entity->itemB, SPR_QUIT, 1);
        rgb = (u8 *)entity->itemA->spriteContext;
        rgb[0x34] = 0x80;
        rgb[0x35] = 0x80;
        rgb[0x36] = 0x80;
        rgb = (u8 *)entity->itemB->spriteContext;
        rgb[0x34] = 0x40;
        rgb[0x35] = 0x40;
        rgb[0x36] = 0x40;
    }
    return 0;
}

extern u8 *g_pBlbHeapBase;
extern void FreeEntityNoTeardown_8002c7d8(Entity *e, u32 size);
extern u8 ENTITY_DESTRUCTOR_TYPE0_VTABLE[] asm("D_800105CC");
extern u8 ENTITY_DESTRUCTOR_TYPE5_VTABLE[] asm("D_800105EC");
extern u8 ENTITY_DESTRUCTOR_SIMPLE_VTABLE[] asm("D_8001060C");

INCLUDE_ASM("build/cxx", EntityDestructor_DestroyAllChildEntities); /* src/cxx/hud_items.cc */

void func_8002C528(EditorEntity *e) {
    e->childDisabledFlag = 1;
    e->primObject->enabled = 0;
}

void EntityDestructor_Type0(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = ENTITY_DESTRUCTOR_TYPE0_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Type1(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = ENTITY_DESTRUCTOR_TYPE0_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Type2(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = ENTITY_DESTRUCTOR_TYPE0_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Type3(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = ENTITY_DESTRUCTOR_TYPE0_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Type4(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = ENTITY_DESTRUCTOR_TYPE0_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Type5(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = ENTITY_DESTRUCTOR_TYPE5_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void func_8002C794(void) {
}

void func_8002C79C(void) {
}

void EntityDestructor_Type6_Simple(Entity *entity, u32 flag) {
    entity->collisionVtable = ENTITY_DESTRUCTOR_SIMPLE_VTABLE;
    if (flag & 1) {
        FreeEntityNoTeardown_8002c7d8(entity, 0x1C);
    }
}

void FreeEntityNoTeardown_8002c7d8(Entity *e, u32 size) {
    FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
}
