/*
 * The pad's demo recorder, the player's totals, and the pause menu's choices.
 *
 * @symbol _._6Entity       DestroyEntityAndFreeMemory
 * @symbol __8PadState      InitHUDEntity
 * @symbol _vt.5ItemA       D_800105CC
 * @symbol _._5ItemA        EntityDestructor_Type0
 * @symbol _vt.5ItemB       D_800105CC
 * @symbol _._5ItemB        EntityDestructor_Type1
 * @symbol _vt.5ItemC       D_800105CC
 * @symbol _._5ItemC        EntityDestructor_Type2
 * @symbol _vt.5ItemD       D_800105CC
 * @symbol _._5ItemD        EntityDestructor_Type3
 * @symbol _vt.5ItemE       D_800105CC
 * @symbol _._5ItemE        EntityDestructor_Type4
 * @symbol _vt.5ItemF       D_800105EC
 * @symbol _._5ItemF        EntityDestructor_Type5
 * @symbol _vt.5Plain       D_8001060C
 * @symbol _._5Plain        EntityDestructor_Type6_Simple
 * @symbol __dl__5PlainPvUi FreeEntityNoTeardown_8002c7d8
 */
#include "game.hh"

/* A pad, and the recording it is being written to or played back from:
 * run lengths, in memory only development machines had. */
struct PadState {
    u16 held, pressed;
    u8 recording, playing; u16 p06;         /* 04 */
    u16 *count;                             /* 08 */
    struct Run { u16 buttons, frames; } *runs; /* 0C */
    u16 index, timer;                       /* 10 */
    PadState();
};
struct Totals : PlayerState {
    void Reset() {
        p00[0] = 1;
        p00[1] = 1;
        lives = 5;
        orbs = 0;
        phoenixHands = 0;
        phartHeads = 0;
        universeEnemas = 0;
        superWillies = 0;
        bullets = 0;
        icons1970 = 0;
        swirlyQs = 0;
        swirlyQTotal = 0;
        powerups = 0;
        p18 = 0;
        bossHP = 0;
        p10 = 1;
        total = 0;
        p04 = 0;
        p05 = 0;
        for (s16 i = 0; i < 10; i++) worlds[i] = 0;
    }
};
struct PauseMenu {
    u8 p00[0x94];
    Entity *title, *items[2];               /* 94, 98 */
    u8 choice, asking;                      /* A0 */
    void Light(u8 which, u8 level) { items[which]->ctx->SetColour(level, level, level); }
};
struct Removable { u8 p00[0x1C]; Drawable *shape; u8 removed; }; /* 1C, 20 */

extern "C" {
void InitEntityDataPointers(PadState *p, void *where);
s32 PlaySoundEffect(u32 id, s32 pan, s32 flag);
void UpdateHUDEntityVisibility(PauseMenu *m);
}
PadState::PadState() {
    held = 0;
    pressed = 0;
    recording = 0;
    playing = 0;
    InitEntityDataPointers(this, (void *)0x80780000);
}
extern "C" {
void InitEntityDataPointers(PadState *p, void *where) {
    p->count = (u16 *)where;
    p->runs = (PadState::Run *)((u8 *)where + 4);
}
void EnableDemoRecordingMode(PadState *p, u8 on) {
    if (!p->playing) {
        p->recording = on;
        if (on) {
            p->playing = 0;
            *p->count = 0;
            p->index = 0;
            p->timer = 0;
        }
    }
}
void EnableDemoPlaybackMode(PadState *p, u8 on) {
    if (!p->playing || !on) {
        p->playing = on;
        if (on) {
            p->recording = 0;
            p->index = 0;
            p->timer = p->runs->frames;
        }
    }
}
void initPlayerState(Totals *t) { t->Reset(); }
void ClearSwirlyQCount(Totals *t) { t->swirlyQs = 0; }
void InitializePlayerState(Totals *t) { t->Reset(); }
void MarkLevelCompleteAndClearCollectibles(Totals *t) {
    t->p05 = 0;
    t->p04 = 0;
    t->p10++;
    for (s16 i = 0; i < 10; i++) t->worlds[i] = 0;
}
void DecrementPlayerLives(Totals *t) {
    t->powerups = 0;
    t->bossHP = 0;
    if (t->lives) t->lives--;
}
void HUD_UpdateVisibilityWrapper(PauseMenu *m) { UpdateHUDEntityVisibility(m); }
void ToggleMenuSelectionHighlight(PauseMenu *m) {
    PlaySoundEffect(0x646C2CC0, 0xA0, 1);
    m->choice = (m->choice + 1) & 1;
    m->Light(m->choice, 0x80);
    m->Light((m->choice + 1) & 1, 0x40);
}
/* Quitting asks first. 1 = carry on playing, 2 = quit the game. */
s32 ToggleMenuOptionState(PauseMenu *m) {
    PlaySoundEffect(0x90810000, 0xA0, 1);
    if (!m->asking) {
        if (!m->choice) return 1;
        m->asking = 1;
        m->choice = 1;
        SetEntitySpriteId(m->title, 0x69C8F473, 1);
        SetEntitySpriteId(m->items[0], 0x2AD0F011, 1);
        SetEntitySpriteId(m->items[1], 0x29C0E211, 1);
        m->items[0]->ctx->SetColour(0x40, 0x40, 0x40);
        m->items[1]->ctx->SetColour(0x80, 0x80, 0x80);
    } else {
        if (!m->choice) return 2;
        m->asking = 0;
        m->choice = 0;
        SetEntitySpriteId(m->title, 0x0AD0F813, 1);
        SetEntitySpriteId(m->items[0], 0x69C04050, 1);
        SetEntitySpriteId(m->items[1], 0x68C0F413, 1);
        m->items[0]->ctx->SetColour(0x80, 0x80, 0x80);
        m->items[1]->ctx->SetColour(0x40, 0x40, 0x40);
    }
    return 0;
}
void func_8002C528(Removable *r) {
    r->removed = 1;
    r->shape->visible = 0;
}
}
struct ItemA : Entity { ~ItemA(); };
ItemA::~ItemA() { }
struct ItemB : Entity { ~ItemB(); };
ItemB::~ItemB() { }
struct ItemC : Entity { ~ItemC(); };
ItemC::~ItemC() { }
struct ItemD : Entity { ~ItemD(); };
ItemD::~ItemD() { }
struct ItemE : Entity { ~ItemE(); };
ItemE::~ItemE() { }
struct ItemF : Entity { ~ItemF(); };
ItemF::~ItemF() { }
extern "C" {
void func_8002C794(void) { }
void func_8002C79C(void) { }
}

/* EntityBase with its delete operator called, not inlined. */
struct Plain {
    u8 p00[0x18];
    void operator delete(void *p, unsigned n);
    virtual ~Plain();
};
Plain::~Plain() { }
void Plain::operator delete(void *p, unsigned n) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }
