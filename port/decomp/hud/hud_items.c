/* The HUD items' slide and fade methods, for the PC port. The ROM build uses
 * the C++ versions in src/cxx/hud_items.cc; these are the matched C bodies that
 * src/hud.c had before. */
#include "common.h"
#include "functions.h"
#include "Game/callback_slot.h"
#include "Game/entity.h"

extern void EntityUpdateCallback(Entity *entity);
void PlatformRideComplete(Entity *entity);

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
