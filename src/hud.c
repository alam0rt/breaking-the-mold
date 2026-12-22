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

INCLUDE_ASM("asm/nonmatchings/hud", UpdateInputState);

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

INCLUDE_ASM("asm/nonmatchings/hud", CRT_InitStaticData1);

INCLUDE_ASM("asm/nonmatchings/hud", BuildPasswordFromPlayerState);

INCLUDE_ASM("asm/nonmatchings/hud", DecodePassword);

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

/* NOTE: ResetPlayerCollectibles accesses the g_pPlayerState pointer at
 * D_800A597C gp-relatively. That symbol is splat-owned initialized .sdata, so
 * cc1 can only emit gp-relative loads for it once the data definition is
 * migrated from asm/data into this TU. Left as asm until that migration. */
INCLUDE_ASM("asm/nonmatchings/hud", ResetPlayerCollectibles);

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

/* ResetPlayerUnlocksByLevel @ 0x80026B18 — reads the g_pPlayerState pointer
 * (D_800A597C) gp-relatively; a plain/asm-aliased extern emits absolute
 * lui/lw and mints a tentative sdata symbol instead. gp-rel-extern blocker;
 * shelved. */
INCLUDE_ASM("asm/nonmatchings/hud", ResetPlayerUnlocksByLevel);

INCLUDE_ASM("asm/nonmatchings/hud", InitLevelTitleEntity);

extern void EntityUpdateCallback(Entity *entity);

void EntityTick_ScaleFadeOut(u8 *e) {
    u8 t;
    e[0x101] = 0;
    t = e[0x100] - 1;
    e[0x100] = t;
    if ((t & 0xFF) != 0) {
        s32 v = *(s32 *)(e + 0x50) + 0xCCC;
        *(s32 *)(e + 0x50) = v;
        *(s32 *)(e + 0x54) = v;
    } else {
        PadSlot slot;
        s16 m1;
        register void (*fn)() PSX_REG("$3");
        *(s32 *)(e + 0x50) = 0x10000;
        *(s32 *)(e + 0x54) = 0x10000;
        __asm__ __volatile__("" ::: "memory");
        fn = (void (*)())EntityUpdateCallback;
        __asm__ __volatile__("" : : "r"(fn));
        m1 = -1;
        slot.s.markerLo = 0;
        slot.s.markerHi = m1;
        slot.s.fn = fn;
        *(CallbackSlot *)(e + 0x00) = slot.s;
    }
    EntityUpdateCallback((Entity *)e);
}

void EntityTick_ScaleFadeIn(u8 *e) {
    u8 t = e[0x100] - 1;
    e[0x100] = t;
    if ((t & 0xFF) != 0) {
        s32 v = *(s32 *)(e + 0x50) - 0xCCC;
        *(s32 *)(e + 0x50) = v;
        *(s32 *)(e + 0x54) = v;
    } else {
        PadSlot slot;
        s16 m1;
        register void (*fn)() PSX_REG("$3");
        m1 = -1;
        *(s32 *)(e + 0x50) = 0;
        *(s32 *)(e + 0x54) = 0;
        __asm__ __volatile__("" ::: "memory");
        fn = (void (*)())EntityUpdateCallback;
        slot.s.markerLo = 0;
        slot.s.markerHi = m1;
        slot.s.fn = fn;
        *(CallbackSlot *)(e + 0x00) = slot.s;
        e[0x101] = 1;
    }
    EntityUpdateCallback((Entity *)e);
}

INCLUDE_ASM("asm/nonmatchings/hud", SetEntityScaleFadeOut);

INCLUDE_ASM("asm/nonmatchings/hud", ResetEntityScaleState);

extern void EntityTick_ScaleFadeIn();

void SetEntityScaleFadeIn(u8 *e) {
    PadSlot slot;
    s16 m1;
    register void (*fn)() PSX_REG("$3");
    fn = (void (*)())EntityTick_ScaleFadeIn;
    __asm__ __volatile__("" : : "r"(fn));
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x00) = slot.s;
    *(s32 *)(e + 0x50) = 0x10000;
    *(s32 *)(e + 0x54) = 0x10000;
    e[0x100] = 0x14;
}

INCLUDE_ASM("asm/nonmatchings/hud", InitCountdownTimerEntity);

INCLUDE_ASM("asm/nonmatchings/hud", EntityTick_PlatformRideIdle);

/* Per-tick eased platform move (render-slot callback): counter at +0x10B,
 * duration at +0x10A. First half approaches with delta>>k, second half with
 * delta - (delta>>k); when the counter passes the duration, snap to the
 * target Y (+0x100) and fire the queued-slot callback. */
void PlatformInterpolatePosition(u8 *e) {
    s32 raw;
    u8 next;
    u32 dur;
    s16 delta;

    raw = e[0x10B] + 1;
    next = raw;
    dur = e[0x10A];
    e[0x10B] = raw;
    if (dur < next) {
        *(s16 *)(e + 0x6A) = *(u16 *)(e + 0x100);
        EntityProcessCallbackQueue((Entity *)e);
    } else {
        dur >>= 1; /* half; hoisted into the branch delay slot */
        if (next <= dur) {
            s32 k = dur - next + 1;
            *(s16 *)(e + 0x6A) = *(u16 *)(e + 0x102) + (*(s16 *)(e + 0x104) >> k);
        } else {
            s32 k = next - dur + 1;
            delta = *(s16 *)(e + 0x104);
            *(s16 *)(e + 0x6A) = *(u16 *)(e + 0x102) + (delta - (delta >> k));
        }
    }
}

/* Begin a platform ride toward the "up" anchor (+0x106): record start/target
 * Y, install PlatformInterpolatePosition on the render slot and
 * PlatformRideComplete on the queued slot, direction flag (+0x10E) = 1. */
void PlatformRideStartUp(Entity *entity) {
    PadSlot slot;
    s16 m1;
    /* Pins reproduce the target's register file: the two worldY reads stay
     * separate loads (hard regs block the cse merge) and both callback
     * addresses materialise up front in $a3/$t0. */
    register u16 y1 PSX_REG("$5");
    register u16 y2 PSX_REG("$6");
    register void (*fnI)() PSX_REG("$7");
    register void (*fnD)() PSX_REG("$8");
    register u16 tgt PSX_REG("$3");
    u8 *e = (u8 *)entity;

    fnI = PlatformInterpolatePosition;
    fnD = (void (*)())PlatformRideComplete;
    y1 = *(u16 *)(e + 0x6A);
    /* coalesce barrier: force the second worldY read to stay a real load */
    __asm__ volatile("" : "=r"(y1) : "0"(y1));
    tgt = *(u16 *)(e + 0x106);
    y2 = *(u16 *)(e + 0x6A);
    e[0x10F] = 0;
    e[0x110] = 0;
    e[0x10A] = 0x14;
    e[0x10B] = 0;
    /* fence: keep the start-Y store from hoisting above this pair */
    do {
        *(s16 *)(e + 0x100) = tgt;
        tgt -= y2;
    } while (0);
    *(s16 *)(e + 0x102) = y1;
    *(s16 *)(e + 0x104) = tgt;
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fnI;
    *(CallbackSlot *)(e + 0x1C) = slot.s;
    e[0x10E] = 1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fnD;
    *(CallbackSlot *)(e + 0x98) = slot.s;
}

/* Mirror of PlatformRideStartUp toward the "down" anchor (+0x108);
 * direction flag (+0x10E) = 0. */
void PlatformRideStartDown(Entity *entity) {
    PadSlot slot;
    s16 m1;
    register u16 y1 PSX_REG("$5");
    register u16 y2 PSX_REG("$6");
    register void (*fnI)() PSX_REG("$7");
    register void (*fnD)() PSX_REG("$8");
    register u16 tgt PSX_REG("$3");
    u8 *e = (u8 *)entity;

    fnI = PlatformInterpolatePosition;
    fnD = (void (*)())PlatformRideComplete;
    y1 = *(u16 *)(e + 0x6A);
    __asm__ volatile("" : "=r"(y1) : "0"(y1));
    tgt = *(u16 *)(e + 0x108);
    y2 = *(u16 *)(e + 0x6A);
    e[0x10A] = 0x14;
    m1 = -1;
    e[0x10F] = 0;
    e[0x110] = 0;
    e[0x10B] = 0;
    /* fence: keep the start-Y store from hoisting above this pair */
    do {
        *(s16 *)(e + 0x100) = tgt;
        tgt -= y2;
    } while (0);
    *(s16 *)(e + 0x102) = y1;
    *(s16 *)(e + 0x104) = tgt;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fnI;
    *(CallbackSlot *)(e + 0x1C) = slot.s;
    e[0x10E] = 0;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fnD;
    *(CallbackSlot *)(e + 0x98) = slot.s;
}

/* Default "ride complete / idle" state for platform-ride entities (installed
 * via D_800A598C). Clears the render FSM slot (block-copy of a zeroed
 * CallbackSlot into renderMarker/renderCallback so the entity stops advancing
 * its ride animation), then raises two "settled" bytes in the extended entity
 * region (offsets 0x10E-0x110 — the struct's field names there belong to other
 * overlaid entity types, so accessed by raw offset). PaddedSlotPair pins the
 * 0x18 leaf frame (slot at sp+4). */
void PlatformRideComplete(Entity *entity) {
    PaddedSlotPair slot;

    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = 0;
    slot.s[0].fn = NULL;
    *(CallbackSlot *)&entity->renderMarker = slot.s[0];
    *((u8 *)entity + 0x10F) = 1;
    if (*((u8 *)entity + 0x10E) == 0) {
        *((u8 *)entity + 0x110) = 1;
    }
}

/* Three tiny UNREFERENCED helpers (dead code) that trailed PlatformRideComplete
 * in its pre-split asm blob — same platform-ride field cluster (+0x10C timer,
 * +0x110/+0x111 flags). No callers or data refs anywhere in the ROM (Ghidra +
 * binary ptr-scan agree), so they keep splat's anonymous func_ names. */
void func_80027210(u8 *e) {
    e[0x110] = 0;
    if (*(u16 *)(e + 0x10C) < 0x78) {
        *(u16 *)(e + 0x10C) = 0x78;
    }
}

void func_80027234(u8 *e) {
    e[0x111] = 1;
}

void func_80027240(u8 *e) {
    e[0x111] = 0;
    *(u16 *)(e + 0x10C) = 0;
}

INCLUDE_ASM("asm/nonmatchings/hud", InitDigitDisplayEntity);

INCLUDE_ASM("asm/nonmatchings/hud", EntityTick_DigitDisplayUpdate);

INCLUDE_ASM("asm/nonmatchings/hud", UpdateDigitDisplay);

INCLUDE_ASM("asm/nonmatchings/hud", InitHUDItemEntity);

INCLUDE_ASM("asm/nonmatchings/hud", EntityTick_HUDItemUpdate);

/* Toggles a HUD sub-entity's hidden flag (byte +0x37 of the pointer at +0x34):
 * shows it (1) while the current item index is still within the item count,
 * hides it (0) otherwise. */
void UpdateHUDItemVisibility(u8 *hud) {
    if (hud[0x114] >= hud[0x116] + 1) {
        *(*(u8 **)(hud + 0x34) + 0x37) = 0;
    } else {
        *(*(u8 **)(hud + 0x34) + 0x37) = 1;
    }
}

INCLUDE_ASM("asm/nonmatchings/hud", InitEntity_8c510186);

INCLUDE_ASM("asm/nonmatchings/hud", PlatformOscillateWithBobbingTick);

INCLUDE_ASM("asm/nonmatchings/hud", InitTimerDisplayEntity);

INCLUDE_ASM("asm/nonmatchings/hud", PlatformOscillateWithRotationTick);

INCLUDE_ASM("asm/nonmatchings/hud", InitFadeOverlayEntity);

INCLUDE_ASM("asm/nonmatchings/hud", EntityDestructor_RemoveFromRenderList);

INCLUDE_ASM("build/cxx", TriggerFadeTransition); /* src/cxx/hud.cc */

INCLUDE_ASM("asm/nonmatchings/hud", CreateMenuEntities);

extern void PlaySoundEffect(u32 id, s32 vol, s32 ch);
extern void SetEntitySpriteId(Entity *e, u32 spriteId, s32 flags);

void UpdateHUDEntityVisibility(void);

void HUD_UpdateVisibilityWrapper(void) {
    UpdateHUDEntityVisibility();
}

INCLUDE_ASM("asm/nonmatchings/hud", UpdateHUDEntityVisibility);

INCLUDE_ASM("asm/nonmatchings/hud", EntityCollision_HUDItemActivate);

INCLUDE_ASM("asm/nonmatchings/hud", ShowPauseMenuHUD);

INCLUDE_ASM("asm/nonmatchings/hud", HidePauseMenuHUD);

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

INCLUDE_ASM("build/cxx", EntityDestructor_DestroyAllChildEntities); /* src/cxx/hud_edtor.cc */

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
