/*
 * The moving layers behind and in front of the level: three kinds of tile
 * layer, and an animated strip.
 *
 * @symbol _vt.10EntityBase    g_EntityVtable_Destroyed
 * @symbol _vt.8BigLayer       g_EntityVtable_ResourceType1
 * @symbol _vt.8MidLayer       g_EntityVtable_ResourceType2
 * @symbol _vt.10SmallLayer    g_EntityVtable_ResourceType3
 * @symbol _vt.12ScreenSprite  g_EntityVtable_ResourceType4
 * @symbol __8BigLayerPvsT1T1G4RectUsUsUcUcUc InitLayerRenderContext_Standard
 * @symbol __8MidLayerPvsT1T1G4RectUsUssUcUcUc InitLayerRenderContext_Medium
 * @symbol __10SmallLayerPvsT1T1G4RectUsUssUcUcUc InitLayerRenderContext_Small
 * @symbol __12ScreenSpriteP10StripFramesssUc InitLayerScrollContext
 * @symbol _._8BigLayer EntityDestructor_FreeMultiAlloc
 * @symbol _._8MidLayer EntityDestructor_FreeResourceType2
 * @symbol _._10SmallLayer EntityDestructor_FreeResourceType3
 * @symbol _._12ScreenSprite FreeResourceType4
 * @symbol __12StripContexts InitSpriteObject
 * @symbol __7BigGridPvsT1T1G4RectssUc InitTilemapLayerRendering
 * @symbol __7MidGridPvsT1T1G4RectsUcUcUc InitTilemapLayer16x16
 * @symbol __9SmallGridPvsT1T1G4RectsssUc InitTileLayerPrimitives
 * @symbol _._7BigGrid FreeMultiAllocResource
 * @symbol _._7MidGrid FreeResourceType2
 * @symbol _._9SmallGrid FreeResourceType3
 */
#include "game.hh"

#define LAYER_FIELDS \
    s32 scrollX, scrollY;                   /* 20: share of the camera's movement */ \
    s32 driftX, driftY;                     /* 28: in eighths of a pixel */ \
    s16 speedX, speedY, w, h;               /* 30, 34: size in tiles */ \
    u8 wrapX, wrapY, fromRight, fromBottom; /* 38, 3A */

struct Grid { s16 x, y; };
struct BigGrid : Grid {
    u8 p[0x80]; HEAP_DELETE ~BigGrid();
    BigGrid(void *map, s16 z, void *tiles, void *pal, Rect r, s16 w, s16 h, u8 f);
};
struct MidGrid : Grid {
    u8 p[0x6C]; HEAP_DELETE ~MidGrid();
    MidGrid(void *map, s16 z, void *tiles, void *pal, Rect r, s16 n, u8 wrapX, u8 wrapY, u8 f);
};
struct SmallGrid : Grid {
    u8 p[0x7C]; HEAP_DELETE ~SmallGrid();
    SmallGrid(void *map, s16 z, void *tiles, void *pal, Rect r, s16 n, s16 w, s16 h, u8 f);
};

inline EntityBase::EntityBase(s16 z) {
    tick = 0;
    event = 0;
    allocSize = z;
    active = 1;
    mask = 0;
}

struct BigLayer : EntityBase {
    BigGrid *grid; LAYER_FIELDS             /* 1C */
    BigLayer(void *map, s16 z, void *tiles, void *pal, Rect r, u16 w, u16 h, u8 wx, u8 wy, u8 f);
    ~BigLayer();
    void Scroll() asm("UpdateParallaxScrollWithWrap_Standard");
};
struct MidLayer : EntityBase {
    MidGrid *grid; LAYER_FIELDS
    MidLayer(void *map, s16 z, void *tiles, void *pal, Rect r, u16 w, u16 h, s16 n, u8 wx, u8 wy, u8 f);
    ~MidLayer();
    void Scroll() asm("UpdateParallaxScrollWithWrap_Medium");
};
struct SmallLayer : EntityBase {
    SmallGrid *grid; LAYER_FIELDS
    SmallLayer(void *map, s16 z, void *tiles, void *pal, Rect r, u16 w, u16 h, s16 n, u8 wx, u8 wy, u8 f);
    ~SmallLayer();
    void Scroll() asm("UpdateParallaxScrollWithWrap_Small");
};

BigLayer::BigLayer(void *map, s16 z, void *tiles, void *pal, Rect r, u16 pw, u16 ph, u8 wx, u8 wy, u8 f) : EntityBase(30000) {
    w = pw;
    h = ph;
    wrapX = wx;
    wrapY = wy;
    s16 cols = 0;
    if (wrapX) cols = w;
    s16 rows = 0;
    if (wrapY) rows = h;
    grid = new BigGrid(map, z, tiles, pal, r, cols, rows, f);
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
    delete grid;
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
    grid->x = -pos;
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
    grid->y = -pos;
}
MidLayer::MidLayer(void *map, s16 z, void *tiles, void *pal, Rect r, u16 pw, u16 ph, s16 n, u8 wx, u8 wy, u8 f) : EntityBase(30000) {
    grid = new MidGrid(map, z, tiles, pal, r, n, wx, wy, f);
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
    delete grid;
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
    grid->x = -pos;
    if (!fromBottom) pos = (g_pGameState->camY * scrollY) >> 16;
    else pos = -((15 - h) << 4) - ((u32)(g_pGameState->camY * scrollY) >> 16);
    if (wrapY && speedY) {
        pos += driftY >> 3;
        driftY -= speedY;
        s32 span = h << 7;
        if (driftY > span) driftY -= span;
        if (driftY < 0) driftY += span;
    }
    grid->y = -pos;
}
SmallLayer::SmallLayer(void *map, s16 z, void *tiles, void *pal, Rect r, u16 pw, u16 ph, s16 n, u8 wx, u8 wy, u8 f) : EntityBase(30000) {
    w = pw;
    h = ph;
    wrapX = wx;
    wrapY = wy;
    s16 cols = 0;
    if (wrapX) cols = w;
    s16 rows = 0;
    if (wrapY) rows = h;
    grid = new SmallGrid(map, z, tiles, pal, r, n, cols, rows, f);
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
    delete grid;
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
    grid->x = -pos;
    if (!fromBottom) pos = (g_pGameState->camY * scrollY) >> 16;
    else pos = -((15 - h) << 4) - ((u32)(g_pGameState->camY * scrollY) >> 16);
    if (wrapY && speedY) {
        pos += driftY >> 3;
        driftY -= speedY;
        s32 span = h << 7;
        if (driftY > span) driftY -= span;
        if (driftY < 0) driftY += span;
    }
    grid->y = -pos;
}

/* An animated strip placed in the level or fixed to the screen. */
struct StripFrame { s32 texture; u8 duration, p5; Rect box; u16 pE; };
struct StripContext : SpriteContext { u8 p3C[0x1C]; StripContext(s16 z); };
struct ScreenSprite : EntityBase {
    StripFrame *frames; SpriteContext *ctx; /* 1C, 20 */
    Rect box; s16 x, y; u8 frame, timer, fixed; /* 24, 2C, 30 */
    ScreenSprite(StripFrame *f, s16 z, s16 px, s16 py, u8 onScreen);
    ~ScreenSprite();
    void Place() asm("UpdateEntityScreenPosition");
    void Tick() asm("EntityTick_AnimationFrameAdvance");
};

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
    *(s32 *)&ctx->vram = frames[frame].texture;
}

ScreenSprite::~ScreenSprite() {
    if (ctx) FreeFromHeap(g_pBlbHeapBase, ctx, 0, 0);
}

void ScreenSprite::Place() {
    if (ctx) {
        if (fixed) {
            ctx->d00 = x + box.l;
            ctx->d02 = y + box.t;
        } else {
            s32 cx = g_pGameState->camX;
            ctx->d00 = box.l + (x - cx);
            s32 cy = g_pGameState->camY;
            ctx->d02 = box.t + (y - cy);
        }
        *(s32 *)&ctx->vram = frames[frame].texture;
    }
}
