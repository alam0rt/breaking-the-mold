/*
 * The classes every entity is built on: EntityBase, Placed and Entity.
 *
 * @symbol _vt.10EntityBase       g_EntityVtable_Destroyed
 * @symbol _vt.6Placed            g_EntityVtable_PartialDestroy
 * @symbol _vt.6Entity            g_EntityVtable_SpriteBase
 * @symbol __10EntityBases        InitMenuEntityWithVtable
 * @symbol __6Placeds             InitEntityStruct
 * @symbol __6EntityUisssUc       InitEntitySprite
 * @symbol __6EntityPUisss        InitEntityWithSprite
 * @symbol __9SpriteRef           ClearSpriteContextWrapper
 * @symbol __8FrameRef            ZeroEntityField
 * @symbol __13SpriteContextsssUc PrepareSpriteVRAMSlotForContext
 * @symbol __9SpriteRefUi         InitSpriteContextWrapper
 * @symbol __11HiddenActor        InitPlayerEntity
 * @symbol _vt.11HiddenActor      D_800103AC
 */
#include "game.hh"
#include "asset_names.hh"
#include "screen.hh"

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
    goesWithHead = 0;
    baseScaleX = 0x10000;
    baseScaleY = 0x10000;
    scaleX = 0x10000;
    scaleY = 0x10000;
    rotation = 0;
    parallax = 0x10000;
    parallaxY = 0x10000;
    xf = 0;
    yf = 0;
    changed = 0;
}

/* Off the left, right and bottom of the screen, by more than 16 pixels. */
u8 Placed::IsOffLeft() {
    Rect r;
    GetDrawBox(&r);
    s16 cam = ScrollX();
    return ToWorldX(r.r) - cam < -0x10;
}
u8 Placed::IsOffRight() {
    Rect r;
    GetDrawBox(&r);
    s16 cam = ScrollX();
    return ToWorldX(r.l) - cam > SCREEN->w + 0x10;
}
u8 Placed::IsOffY() {
    Rect r;
    GetDrawBox(&r);
    s16 cam = ScrollY();
    return ToWorldY(r.t) - cam > SCREEN->h + 0x10;
}

void Entity::HitAllAtPoint(u16 mask, u16 ev, s32 arg) {
    g_pGameState->SendToAllAt(WorldX(), WorldY(), mask, ev, arg, this);
}

Entity::Entity(u32 id, s16 z, s16 px, s16 py, u8 shared) : Placed(0x44C) {
    ResetAnimation();
    sharedPixels = shared;
    SetTick((TickFn)&Entity::Update);
    if (!sharedPixels) AllocOwn(z, id);
    else AllocShared(z);
    x = px;
    y = py;
    SetSprite(id, 1);
    if (ctx) {
        ctx->SetColour(g_pGameState->tint[0], g_pGameState->tint[1], g_pGameState->tint[2]);
        ctx->shaded = 1;
    }
}

Entity::Entity(u32 *ids, s16 z, s16 px, s16 py) : Placed(0x44C) {
    ResetAnimation();
    SetTick((TickFn)&Entity::Update);
    AllocForAll(z, ids);
    x = px;
    y = py;
    SetSprite(*ids, 1);
    if (ctx) {
        ctx->SetColour(g_pGameState->tint[0], g_pGameState->tint[1], g_pGameState->tint[2]);
        ctx->shaded = 1;
    }
}

void Entity::ResetAnimation() {
    halfRate = 1;
    drawAlways = 0;
    useBlend = 1;
    sharedPixels = 0;
    paletteChanged = 0;
    xf = 0;
    yf = 0;
    spriteId = 0;
    frame = 0;
    loopFrame = 0;
    lastFrame = 0;
    backwards = 0;
    loops = 1;
    animating = 1;
    animFrame = 0;
    stepX = 0;
    stepY = 0;
    stepDX = 0;
    stepDY = 0;
    animFlags = 0;
    sequence = 0;
    queued = 0;
    state = 0;
    onExit = 0;
    pixels = 0;
    pixelBytes = 0;
    unpacker = (Unpacker *)AllocateFromHeap(g_pBlbHeapBase, sizeof(Unpacker), 1, 0);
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
    ctx = new SpriteContext(z, w, h, 1);
    pixelBytes = ctx->width * ctx->height;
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
    ctx = new SpriteContext(z, ww, h, 1);
    pixelBytes = ctx->width * ctx->height;
    pixels = AllocateFromHeap(g_pBlbHeapBase, 1, pixelBytes, 0);
}

void Entity::StepSequence() {
    if (onExit) {
        TickFn f = onExit;
        onExit = 0;
        (this->*f)();
    }
    state = sequence[seqPos];
    if (++seqPos >= seqLen) sequence = 0;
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
    } else if (sequence) {
        StepSequence();
    } else {
        state = 0;
    }
}

s32 Entity::HitAtPoint(u16 mask, u16 ev, s32 arg) {
    return g_pGameState->SendAt(WorldX(), WorldY(), mask, ev, arg, this);
}

HiddenActor::HiddenActor() : Entity(SPR_TILE_ANIM_001, 10000, 160, 120, 0) {
    SetTick((TickFn)&Entity::Update);
    if (ctx) ctx->visible = 0;
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
}
