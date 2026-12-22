/*
 * The classes every entity is built on: EntityBase, Placed and Entity.
 *
 * @symbol _vt.10EntityBase g_EntityVtable_Destroyed
 * @symbol _vt.6Placed      g_EntityVtable_PartialDestroy
 * @symbol _vt.6Entity      g_EntityVtable_SpriteBase
 * @symbol __10EntityBases InitMenuEntityWithVtable
 * @symbol __6Placeds       InitEntityStruct
 * @symbol __6EntityUisssUc InitEntitySprite
 * @symbol __6EntityPUisss  InitEntityWithSprite
 * @symbol __9SpriteRef     ClearSpriteContextWrapper
 * @symbol __8FrameRef      ZeroEntityField
 * @symbol __11OwnedSpritesssUc PrepareSpriteVRAMSlotForContext
 * @symbol __9SpriteRefUi   InitSpriteContextWrapper
 */
#include "game.hh"

struct OwnedSprite : SpriteContext { OwnedSprite(s16 z, s16 w, s16 h, u8 f); };
struct ScreenSize { s16 w, h; };
#define SCREEN ((ScreenSize *)g_pBlbHeapBase)

EntityBase::EntityBase(s16 z) {
    tick = 0;
    event = 0;
    allocSize = z;
    active = 1;
    mask = 0;
}

struct PlacedCallbacks : EntityBase { s32 Ignore(u16 ev, s32 arg, Entity *from) asm("StubReturnZero"); };

Placed::Placed(s16 z) : EntityBase(z) {
    SetEvent((EventFn)&PlacedCallbacks::Ignore);
    render = 0;
    xform = 0;
    yform = 0;
    x = 0;
    y = 0;
    ctx = 0;
    flipX = 0;
    flipY = 0;
    box.l = 0; box.t = 0; box.r = 0; box.b = 0;
    bx0 = 0; by0 = 0; bx1 = 0; by1 = 0;
    screen.l = 0; screen.t = 0; screen.r = 0; screen.b = 0;
    boundsValid = 0;
    p70 = 0;
    baseScaleX = 0x10000;
    baseScaleY = 0x10000;
    scaleX = 0x10000;
    scaleY = 0x10000;
    rotation = 0;
    parallax = 0x10000;
    p64 = 0x10000;
    xf = 0;
    yf = 0;
    p76 = 0;
}

/* Off the left, right and bottom of the screen, by more than 16 pixels. */
extern "C" {
u8 IsEntityOffScreenLeft(Placed *e) {
    Rect r;
    e->GetDrawBox(&r);
    s16 cam = e->ScrollX();
    return e->ToWorldX(r.r) - cam < -0x10;
}
u8 IsEntityOffScreenRight(Placed *e) {
    Rect r;
    e->GetDrawBox(&r);
    s16 cam = e->ScrollX();
    return e->ToWorldX(r.l) - cam > SCREEN->w + 0x10;
}
u8 IsEntityOffScreenY(Placed *e) {
    Rect r;
    e->GetDrawBox(&r);
    s16 cam = e->ScrollY();
    return e->ToWorldY(r.t) - cam > SCREEN->h + 0x10;
}

void BroadcastPointCollision(GameState *gs, s16 x, s16 y, u16 mask, u16 ev, s32 arg, Entity *from);
void EntityBroadcastPointCollision(Entity *e, u16 mask, u16 ev, s32 arg) {
    BroadcastPointCollision(g_pGameState, e->WorldX(), e->WorldY(), mask, ev, arg, e);
}
}

Entity::Entity(u32 id, s16 z, s16 px, s16 py, u8 shared) : Placed(0x44C) {
    ResetAnimation();
    sharedPixels = shared;
    SetTick((TickFn)&Entity::Update);
    if (!sharedPixels) AllocOwn(z, id);
    else AllocShared(z);
    x = px;
    y = py;
    SetEntitySpriteId(this, id, 1);
    if (ctx) {
        ctx->SetColour(g_pGameState->tint[0], g_pGameState->tint[1], g_pGameState->tint[2]);
        ctx->p33 = 1;
    }
}

Entity::Entity(u32 *ids, s16 z, s16 px, s16 py) : Placed(0x44C) {
    ResetAnimation();
    SetTick((TickFn)&Entity::Update);
    AllocForAll(z, ids);
    x = px;
    y = py;
    SetEntitySpriteId(this, *ids, 1);
    if (ctx) {
        ctx->SetColour(g_pGameState->tint[0], g_pGameState->tint[1], g_pGameState->tint[2]);
        ctx->p33 = 1;
    }
}

void Entity::ResetAnimation() {
    pFE = 1;
    drawAlways = 0;
    pF6 = 1;
    sharedPixels = 0;
    pF8 = 0;
    xf = 0;
    yf = 0;
    spriteId = 0;
    frame = 0;
    loopFrame = 0;
    lastFrame = 0;
    pF0 = 0;
    pF1 = 1;
    pF2 = 1;
    animFrame = 0;
    stepX = 0;
    stepY = 0;
    stepDX = 0;
    stepDY = 0;
    animFlags = 0;
    p94 = 0;
    queued = 0;
    state = 0;
    onExit = 0;
    pixels = 0;
    pixelBytes = 0;
    anim = AllocateFromHeap(g_pBlbHeapBase, 0x18, 1, 0);
    aheadSprite = 0;
    aheadFrame = 0;
    decoding = 0;
    aheadStep = 0;
    aheadFlipX = 0;
    aheadFlipY = 0;
    cleared = 0;
}

void Entity::AllocOwn(s16 z, u32 id) {
    sprite.Load(id);
    s16 w = (u16)(sprite.Size().x + 3) & 0xFFFC;
    s16 h = sprite.Size().y;
    ctx = new OwnedSprite(z, w, h, 1);
    pixelBytes = ctx->d04 * ctx->d06;
    pixels = AllocateFromHeap(g_pBlbHeapBase, 1, pixelBytes, 0);
}

/* Sized for the largest of several sprites; the list ends with 0. */
void Entity::AllocForAll(s16 z, u32 *ids) {
    sprite.Load(*ids);
    s16 w = 0;
    s16 h = 0;
    while (*ids) {
        SpriteRef r(*ids);
        if (r.Size().x > w) w = r.Size().x;
        if (r.Size().y > h) h = r.Size().y;
        ids++;
    }
    s16 ww = (u16)(w + 3) & 0xFFFC;
    ctx = new OwnedSprite(z, ww, h, 1);
    pixelBytes = ctx->d04 * ctx->d06;
    pixels = AllocateFromHeap(g_pBlbHeapBase, 1, pixelBytes, 0);
}

void Entity::StepSequence() {
    if (onExit) {
        TickFn f = onExit;
        onExit = 0;
        (this->*f)();
    }
    state = ((TickFn *)p94)[seqPos];
    if (++seqPos >= seqLen) p94 = 0;
    (this->*state)();
}

void Entity::ProcessQueue() {
    if (onExit) {
        TickFn f = onExit;
        onExit = 0;
        (this->*f)();
    }
    if (queued) {
        state = queued;
        queued = 0;
        (this->*state)();
    } else if (p94) {
        StepSequence();
    } else {
        state = 0;
    }
}

extern "C" {
void CheckPointCollisionAndNotify(GameState *gs, s16 x, s16 y, u16 mask, u16 ev, s32 arg, Entity *from);
void CheckEntityPointCollisionWithOffsets(Entity *e, u16 mask, u16 ev, s32 arg) {
    CheckPointCollisionAndNotify(g_pGameState, e->WorldX(), e->WorldY(), mask, ev, arg, e);
}
}

/* A sprite that follows the camera or the level (IsFixed). */
struct ScreenSprite : EntityBase {
    void *frameList; SpriteContext *ctx;    /* 1C, 20 */
    s16 dx, dy, p28, p2A, x, y; u8 frame, p31, fixed; /* 24 .. 32 */
    void Place() asm("UpdateEntityScreenPosition");
};
struct FrameEntry { s32 texture, p4, p8, pC; };
void ScreenSprite::Place() {
    if (ctx) {
        if (fixed) {
            ctx->d00 = x + dx;
            ctx->d02 = y + dy;
        } else {
            s32 cx = g_pGameState->camX;
            ctx->d00 = dx + (x - cx);
            s32 cy = g_pGameState->camY;
            ctx->d02 = dy + (y - cy);
        }
        *(s32 *)&ctx->vram = ((FrameEntry *)frameList)[frame].texture;
    }
}
