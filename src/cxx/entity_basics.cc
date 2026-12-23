/*
 * The small functions every entity shares: scaling, bounds, facing, collision
 * checks, panned sounds, pixel buffers and the base destructors.
 *
 * @symbol _vt.10EntityBase    g_EntityVtable_Destroyed
 * @symbol _vt.10WithSprite    g_EntityVtable_PartialDestroy
 * @symbol _vt.8Animated       g_EntityVtable_SpriteBase
 * @symbol _vt.6Entity         g_EntityVtable_SpriteBase
 * @symbol _vt.11BlankEntity   g_EntityVtable_SpriteBase
 * @symbol __11BlankEntitys    InitFullEntityWithAnimation
 * @symbol _._10WithSprite     FreeWithCallback
 * @symbol _._8Animated        DestroyEntityAndFreeMemory
 * @symbol __6Placeds          InitEntityStruct
 * @symbol __9SpriteRef        ClearSpriteContextWrapper
 * @symbol __8FrameRef         ZeroEntityField
 * @symbol __11OwnedSpritesssUc PrepareSpriteVRAMSlotForContext
 * @symbol __13SpriteContexts  InitSpriteContextDefaults
 */
#include "game.hh"

/* Placed and Entity as their destructors see them. */
struct WithSprite : EntityBase {
    u8 p1C[0x18]; SpriteContext *ctx; u8 p38[0x40]; /* 34 */
    ~WithSprite() { delete ctx; }
};
struct Animated : WithSprite {
    u8 p78[0x18]; void *asset; u8 p94[0x1C]; void *pixels; /* 90, B0 */
    ~Animated();
};
Animated::~Animated() {
    if (pixels) FreeFromHeap(g_pBlbHeapBase, pixels, 0, 0);
    FreeFromHeap(g_pBlbHeapBase, asset, 4, 0);
}

struct OwnedSprite : SpriteContext { OwnedSprite(s16 z, s16 w, s16 h, u8 f); };

extern "C" {
void CalculateEntityScreenBounds(Entity *e);
void PlaySoundEffect(u32 id, s32 pan, s32 flag);
void SetVoicePanning(s32 voice, s32 pan);
s32 DispatchEventToCollidingEntity(GameState *gs, Point lo, Point hi, u16 mask, u16 ev, s32 arg, Entity *from);
s32 BroadcastBoxCollision(GameState *gs, Point lo, Point hi, u16 mask, u16 ev, s32 arg, Entity *from);
u8 CheckBoxCollision(GameState *gs, Point lo, Point hi, u16 mask);
/* game.hh declares these for their callers, with wider arguments. */
void SetFacing(Entity *e, u8 to) asm("SetEntityFacingDirection");
s32 HitBox(Entity *e, u16 mask, u16 ev, s32 arg) asm("CollisionCheckWrapper");
u8 TouchesBox(Entity *e, u16 mask) asm("CheckEntityBoxCollision");
void PlayAt(Entity *e, u32 id) asm("PlayEntityPositionSound");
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

extern "C" {
s16 GetWorldPositionX(Entity *e, s16 v) { return v + g_pGameState->camX; }
s16 GetWorldPositionY(Entity *e, s16 v) { return v + g_pGameState->camY; }
s16 CalculateParallaxXOffset(Entity *e, s16 v) {
    s32 s = e->scaleX;
    if (s == 0x10000) return v + g_pGameState->camX;
    return (v * s >> 16) + g_pGameState->camX;
}

void CreateEntityRenderContext(Entity *e, s16 w, s16 h, s16 z, u8 f) { e->ctx = new OwnedSprite(w, (u16)(h + 3) & 0xFFFC, z, f); }

void GetEntityScreenBounds(Entity *e, Rect *r) {
    CalculateEntityScreenBounds(e);
    *r = e->screen;
}
void CalculateEntityRenderBounds(Entity *e, Rect *r) { e->GetDrawBox(r); }

/* 0 right, 1 left, 2 turn round. */
void SetFacing(Entity *e, u8 to) {
    if (to == 2) to = e->flipX == 0;
    e->flipX = to;
    e->p76 = 1;
}
void func_8001AAE4(Entity *e, u8 to) {
    if (to == 2) to = e->flipY == 0;
    e->flipY = to;
    e->p76 = 1;
}
void func_8001B344(Entity *e) { if (e->p76) e->p76 = 0; }

u8 CheckPointInBox(Entity *e, s16 x, s16 y) {
    CalculateEntityScreenBounds(e);
    if (x < e->screen.l) goto out;
    if (e->screen.r < x) goto out;
    if (y < e->screen.t) goto out;
    if (e->screen.b < y) goto out;
    return 1;
out:
    return 0;
}
u8 CheckBoxOverlap(Entity *e, Point lo, Point hi) {
    CalculateEntityScreenBounds(e);
    if (e->screen.l > hi.x) return 0;
    if (e->screen.r < lo.x) return 0;
    if (e->screen.t > hi.y) return 0;
    if (e->screen.b < lo.y) return 0;
    return 1;
}
s32 HitBox(Entity *e, u16 mask, u16 ev, s32 arg) {
    CalculateEntityScreenBounds(e);
    return DispatchEventToCollidingEntity(g_pGameState, CORNER_LO(e), CORNER_HI(e), mask, ev, arg, e);
}
s32 EntityBroadcastBoxCollision(Entity *e, u16 mask, u16 ev, s32 arg) {
    CalculateEntityScreenBounds(e);
    return BroadcastBoxCollision(g_pGameState, CORNER_LO(e), CORNER_HI(e), mask, ev, arg, e);
}
u8 TouchesBox(Entity *e, u16 mask) {
    CalculateEntityScreenBounds(e);
    return CheckBoxCollision(g_pGameState, CORNER_LO(e), CORNER_HI(e), mask);
}

/* Heard from where the entity is on the screen. */
void PlayAt(Entity *e, u32 id) {
    s16 cam = e->ScrollX();
    PlaySoundEffect(id, e->WorldX() - cam, 0);
}
void UpdateEntitySoundPanning(Entity *e, s32 voice) {
    if (voice < 0) return;
    s16 cam = e->ScrollX();
    SetVoicePanning(voice, e->WorldX() - cam);
}

void AllocateEntityPixelBuffer(Entity *e) {
    e->pixelBytes = e->ctx->width * e->ctx->height;
    e->pixels = AllocateFromHeap(g_pBlbHeapBase, 1, e->pixelBytes, 0);
}
void ApplyAnimationPositionOffsets(Entity *e) {
    if (e->flipX) e->x -= e->stepDX; else e->x += e->stepDX;
    if (e->flipY) e->y -= e->stepDY; else e->y += e->stepDY;
    *(s16 *)&e->stepDX = 0;
    *(s16 *)&e->stepDY = 0;
}
void InitEntitySpriteAndPixelBuffer(Entity *e, s16 w, s16 h, s16 z, u8 f) {
    e->ctx = new OwnedSprite(w, (u16)(h + 3) & 0xFFFC, z, f);
    e->pixelBytes = e->ctx->width * e->ctx->height;
    e->pixels = AllocateFromHeap(g_pBlbHeapBase, 1, e->pixelBytes, 0);
}
}
void Entity::AllocShared(s16 z) { ctx = new SpriteContext(z); }

/* An Entity with no sprite yet. */
struct BlankEntity : Placed {
    SpriteRef sprite; FrameRef frames;
    BlankEntity(s16 z);
    void ResetAnimation() asm("InitEntityAnimationState");
};
BlankEntity::BlankEntity(s16 z) : Placed(z) { ResetAnimation(); }
