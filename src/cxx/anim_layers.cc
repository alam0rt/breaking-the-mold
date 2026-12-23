/*
 * The moving layers behind and in front of the level: three kinds of tile
 * layer, and an animated strip.
 *
 * @symbol _vt.10EntityBase    g_EntityVtable_Destroyed
 * @symbol _vt.8BigLayer       g_EntityVtable_ResourceType1
 * @symbol _vt.8MidLayer       g_EntityVtable_ResourceType2
 * @symbol _vt.10SmallLayer    g_EntityVtable_ResourceType3
 * @symbol _vt.12ScreenSprite  g_EntityVtable_ResourceType4
 * @symbol __8BigLayerP5ColorsP8TileInfoPUsG4RectssUcUcUc InitLayerRenderContext_Standard
 * @symbol __8MidLayerP5ColorsP8TileInfoPUsG4RectsssUcUcUc InitLayerRenderContext_Medium
 * @symbol __10SmallLayerP5ColorsP8TileInfoPUsG4RectsssUcUcUc InitLayerRenderContext_Small
 * @symbol __12ScreenSpriteP10StripFramesssUc InitLayerScrollContext
 * @symbol _._8BigLayer EntityDestructor_FreeMultiAlloc
 * @symbol _._8MidLayer EntityDestructor_FreeResourceType2
 * @symbol _._10SmallLayer EntityDestructor_FreeResourceType3
 * @symbol _._12ScreenSprite FreeResourceType4
 * @symbol __12StripContexts InitSpriteObject
 * @symbol __7BigGridP5ColorsP8TileInfoPUsG4RectssUc InitTilemapLayerRendering
 * @symbol __7MidGridP5ColorsP8TileInfoPUsG4RectsUcUcUc InitTilemapLayer16x16
 * @symbol __9SmallGridP5ColorsP8TileInfoPUsG4RectsssUc InitTileLayerPrimitives
 * @symbol _._7BigGrid FreeMultiAllocResource
 * @symbol _._7MidGrid FreeResourceType2
 * @symbol _._9SmallGrid FreeResourceType3
 */
#include "layers.hh"


inline EntityBase::EntityBase(s16 z) {
    tick = 0;
    event = 0;
    allocSize = z;
    active = 1;
    mask = 0;
}


inline Layer::Layer() : EntityBase(30000) { }

BigLayer::BigLayer(Color *tint, s16 z, TileInfo *tiles, u16 *map, Rect r, s16 pw, s16 ph, u8 wx, u8 wy, u8 f) {
    w = pw;
    h = ph;
    wrapX = wx;
    wrapY = wy;
    s16 cols = 0;
    if (wrapX) cols = w;
    s16 rows = 0;
    if (wrapY) rows = h;
    grid = new BigGrid(tint, z, tiles, map, r, cols, rows, f);
    scrollX = 0x10000;
    scrollY = 0x10000;
    SetTick((TickFn)&BigLayer::Scroll);
    driftX = 0;
    driftY = 0;
    speedX = 0;
    speedY = 0;
    fromRight = 0;
    fromBottom = 0;
}
BigLayer::~BigLayer() {
    delete (BigGrid *)grid;
}
void BigLayer::Scroll() {
    u16 pos;
    if (!fromRight) pos = (g_pGameState->camX * scrollX) >> 16;
    else pos = -((20 - w) << 4) - ((u32)(g_pGameState->camX * scrollX) >> 16);
    if (wrapX && speedX) {
        s32 span = w << 7;
        span *= 0x7FFFFFFF / span;
        driftX -= speedX;
        if (driftX > span) driftX -= span;
        if (driftX < 0) driftX += span;
        pos += driftX >> 3;
    }
    grid->drawX = -pos;
    if (!fromBottom) pos = (g_pGameState->camY * scrollY) >> 16;
    else pos = -((15 - h) << 4) - ((u32)(g_pGameState->camY * scrollY) >> 16);
    if (wrapY && speedY) {
        s32 span = h << 7;
        span *= 0x7FFFFFFF / span;
        driftY -= speedY;
        if (driftY > span) driftY -= span;
        if (driftY < 0) driftY += span;
        pos += driftY >> 3;
    }
    grid->drawY = -pos;
}
MidLayer::MidLayer(Color *tint, s16 z, TileInfo *tiles, u16 *map, Rect r, s16 pw, s16 ph, s16 n, u8 wx, u8 wy, u8 f) {
    grid = new MidGrid(tint, z, tiles, map, r, n, wx, wy, f);
    scrollX = 0x10000;
    scrollY = 0x10000;
    w = pw;
    h = ph;
    wrapX = wx;
    wrapY = wy;
    driftX = 0;
    driftY = 0;
    speedX = 0;
    speedY = 0;
    fromRight = 0;
    fromBottom = 0;
    SetTick((TickFn)&MidLayer::Scroll);
}
MidLayer::~MidLayer() {
    delete (MidGrid *)grid;
}
void MidLayer::Scroll() {
    u16 pos;
    if (!fromRight) pos = (g_pGameState->camX * scrollX) >> 16;
    else pos = -((20 - w) << 4) - ((u32)(g_pGameState->camX * scrollX) >> 16);
    if (wrapX && speedX) {
        pos += driftX >> 3;
        driftX -= speedX;
        s32 span = w << 7;
        if (driftX > span) driftX -= span;
        if (driftX < 0) driftX += span;
    }
    grid->drawX = -pos;
    if (!fromBottom) pos = (g_pGameState->camY * scrollY) >> 16;
    else pos = -((15 - h) << 4) - ((u32)(g_pGameState->camY * scrollY) >> 16);
    if (wrapY && speedY) {
        pos += driftY >> 3;
        driftY -= speedY;
        s32 span = h << 7;
        if (driftY > span) driftY -= span;
        if (driftY < 0) driftY += span;
    }
    grid->drawY = -pos;
}
SmallLayer::SmallLayer(Color *tint, s16 z, TileInfo *tiles, u16 *map, Rect r, s16 pw, s16 ph, s16 n, u8 wx, u8 wy, u8 f) {
    w = pw;
    h = ph;
    wrapX = wx;
    wrapY = wy;
    s16 cols = 0;
    if (wrapX) cols = w;
    s16 rows = 0;
    if (wrapY) rows = h;
    grid = new SmallGrid(tint, z, tiles, map, r, n, cols, rows, f);
    scrollX = 0x10000;
    scrollY = 0x10000;
    SetTick((TickFn)&SmallLayer::Scroll);
    driftX = 0;
    driftY = 0;
    speedX = 0;
    speedY = 0;
    fromRight = 0;
    fromBottom = 0;
}
SmallLayer::~SmallLayer() {
    delete (SmallGrid *)grid;
}
void SmallLayer::Scroll() {
    u16 pos;
    if (!fromRight) pos = (g_pGameState->camX * scrollX) >> 16;
    else pos = -((20 - w) << 4) - ((u32)(g_pGameState->camX * scrollX) >> 16);
    if (wrapX && speedX) {
        pos += driftX >> 3;
        driftX -= speedX;
        s32 span = w << 7;
        if (driftX > span) driftX -= span;
        if (driftX < 0) driftX += span;
    }
    grid->drawX = -pos;
    if (!fromBottom) pos = (g_pGameState->camY * scrollY) >> 16;
    else pos = -((15 - h) << 4) - ((u32)(g_pGameState->camY * scrollY) >> 16);
    if (wrapY && speedY) {
        pos += driftY >> 3;
        driftY -= speedY;
        s32 span = h << 7;
        if (driftY > span) driftY -= span;
        if (driftY < 0) driftY += span;
    }
    grid->drawY = -pos;
}

/* An animated strip placed in the level or fixed to the screen. */
ScreenSprite::ScreenSprite(StripFrame *f, s16 z, s16 px, s16 py, u8 onScreen) : EntityBase(0x44C) {
    x = px;
    fixed = onScreen;
    y = py;
    SetTick((TickFn)&ScreenSprite::Tick);
    frames = f;
    frame = 0;
    timer = frames->duration + 1;
    box = frames[frame].box;
    ctx = new StripContext(z);
    *(void ***)&ctx->vram = frames[frame].shapes;
}

ScreenSprite::~ScreenSprite() {
    if (ctx) FreeFromHeap(g_pBlbHeapBase, ctx, 0, 0);
}

void ScreenSprite::Place() {
    if (ctx) {
        if (fixed) {
            ctx->drawX = x + box.l;
            ctx->drawY = y + box.t;
        } else {
            s32 cx = g_pGameState->camX;
            ctx->drawX = box.l + (x - cx);
            s32 cy = g_pGameState->camY;
            ctx->drawY = box.t + (y - cy);
        }
        *(void ***)&ctx->vram = frames[frame].shapes;
    }
}
