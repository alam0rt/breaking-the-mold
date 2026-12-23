/*
 * The small functions every entity shares: scaling, bounds, facing, collision
 * checks, panned sounds, pixel buffers and the base destructors.
 *
 * @symbol _vt.10EntityBase       g_EntityVtable_Destroyed
 * @symbol _vt.6Placed            g_EntityVtable_PartialDestroy
 * @symbol _vt.6Entity            g_EntityVtable_SpriteBase
 * @symbol __6Entitys             InitFullEntityWithAnimation
 * @symbol _._6Placed             FreeWithCallback
 * @symbol _._6Entity             DestroyEntityAndFreeMemory
 * @symbol __6Placeds             InitEntityStruct
 * @symbol __9SpriteRef           ClearSpriteContextWrapper
 * @symbol __8FrameRef            ZeroEntityField
 * @symbol __13SpriteContextsssUc PrepareSpriteVRAMSlotForContext
 * @symbol __13SpriteContexts     InitSpriteContextDefaults
 */
#include "game.hh"

Placed::~Placed() { delete ctx; }
Entity::~Entity() {
    if (pixels) FreeFromHeap(g_pBlbHeapBase, pixels, 0, 0);
    FreeFromHeap(g_pBlbHeapBase, unpacker, 4, 0);
}

extern "C" {
void SetVoicePanning(s32 voice, s32 pan);
/* game.hh declares these for their callers, with wider arguments. */
}
#define CORNER_LO(e) (*(Point *)&(e)->screen.l)
#define CORNER_HI(e) (*(Point *)&(e)->screen.r)

/* One read each: the scales are volatile. */
s16 Placed::ScaleX(s16 v) {
    s32 s = scaleX;
    if (s == 0x10000) return v;
    return v * s >> 16;
}
s16 Placed::ScaleY(s16 v) {
    s32 s = scaleY;
    if (s == 0x10000) return v;
    return v * s >> 16;
}
s16 Placed::ParallaxY(s16 v) {
    s32 s = scaleY;
    if (s == 0x10000) return v + g_pGameState->camY;
    return (v * s >> 16) + g_pGameState->camY;
}
s16 Placed::FixedX(s16 v) { return v + g_pGameState->camX; }
s16 Placed::FixedY(s16 v) { return v + g_pGameState->camY; }
s16 Placed::ParallaxX(s16 v) {
    s32 s = scaleX;
    if (s == 0x10000) return v + g_pGameState->camX;
    return (v * s >> 16) + g_pGameState->camX;
}


void Placed::MakeContext(s16 w, s16 h, s16 z, u8 f) { ctx = new SpriteContext(w, (u16)(h + 3) & 0xFFFC, z, f); }

void Placed::GetScreenBox(Rect *r) {
    UpdateScreenBox();
    *r = screen;
}
void Placed::GetDrawnBox(Rect *r) { GetDrawBox(r); }

/* 0 right, 1 left, 2 turn round. */
void Placed::SetFlipX(u8 to) {
    if (to == 2) to = flipX == 0;
    flipX = to;
    changed = 1;
}
void Placed::SetFlipY(u8 to) {
    if (to == 2) to = flipY == 0;
    flipY = to;
    changed = 1;
}
void Placed::Flush() { if (changed) changed = 0; }

u8 Placed::Contains(s16 x, s16 y) {
    UpdateScreenBox();
    if (x < screen.l) goto out;
    if (screen.r < x) goto out;
    if (y < screen.t) goto out;
    if (screen.b < y) goto out;
    return 1;
out:
    return 0;
}
u8 Placed::Overlaps(Point lo, Point hi) {
    UpdateScreenBox();
    if (screen.l > hi.x) return 0;
    if (screen.r < lo.x) return 0;
    if (screen.t > hi.y) return 0;
    if (screen.b < lo.y) return 0;
    return 1;
}
s32 Entity::HitBox(u16 mask, u16 ev, s32 arg) {
    UpdateScreenBox();
    return g_pGameState->SendInBox(CORNER_LO(this), CORNER_HI(this), mask, ev, arg, this);
}
void Entity::HitAllInBox(u16 mask, u16 ev, s32 arg) {
    UpdateScreenBox();
    g_pGameState->SendToAllInBox(CORNER_LO(this), CORNER_HI(this), mask, ev, arg, this);
}
u8 Entity::Touches(u16 mask) {
    UpdateScreenBox();
    return g_pGameState->AnyInBox(CORNER_LO(this), CORNER_HI(this), mask);
}

/* Heard from where the entity is on the screen. */
s32 Placed::Play(u32 id) {
    s16 cam = ScrollX();
    return PlaySoundEffect(id, WorldX() - cam, 0);
}
void Placed::PanVoice(s32 voice) {
    if (voice < 0) return;
    s16 cam = ScrollX();
    SetVoicePanning(voice, WorldX() - cam);
}

void Entity::AllocPixels() {
    pixelBytes = ctx->width * ctx->height;
    pixels = AllocateFromHeap(g_pBlbHeapBase, 1, pixelBytes, 0);
}
void Entity::MoveByFrame() {
    if (flipX) x -= stepDX; else x += stepDX;
    if (flipY) y -= stepDY; else y += stepDY;
    *(s16 *)&stepDX = 0;
    *(s16 *)&stepDY = 0;
}
void Entity::MakeContextAndPixels(s16 w, s16 h, s16 z, u8 f) {
    ctx = new SpriteContext(w, (u16)(h + 3) & 0xFFFC, z, f);
    pixelBytes = ctx->width * ctx->height;
    pixels = AllocateFromHeap(g_pBlbHeapBase, 1, pixelBytes, 0);
}
void Entity::AllocShared(s16 z) { ctx = new SpriteContext(z); }

/* With no sprite yet. */
Entity::Entity(s16 z) : Placed(z) { ResetAnimation(); }
