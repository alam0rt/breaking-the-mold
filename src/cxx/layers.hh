/*
 * The tile layers of a level, and the grids of tiles that draw them.
 * level_layers.cc picks the kind for each layer in the level file.
 */
#ifndef LAYERS_HH
#define LAYERS_HH
#include "game.hh"
#include "screen.hh"

/* Large layers: only the tiles on screen exist, and are refilled on scrolling. */
struct BigGrid : Drawable {
    Sprt16 *sprites[2]; DrMode *modes[2];   /* 10, 18 */
    DrOffset reset[2], move[2]; Point seen[2];
    DrMode *first[2]; Sprt16 *last[2];      /* 58, 60 */
    TileInfo *tiles; u16 *map; Color *colors; Rect area; s16 wrapW, wrapH; u8 blend; /* 68 .. 80 */
    HEAP_DELETE
    BigGrid(Color *c, s16 z, TileInfo *t, u16 *m, Rect r, s16 w, s16 h, u8 f);
    ~BigGrid();
    void Draw() asm("RenderTilemapLayerWithScroll");
    void ScrollX() asm("RenderTilemapHorizontalScroll");
    void ScrollY() asm("RenderTilemapVerticalScroll");
    void Queue() asm("SetupTilemapPrimitives");
    void Fill(u8 buffer, s16 px, s16 py, s16 col, s16 row, s16 mapX, s16 mapY, s16 cols, s16 rows) asm("RenderTilemapSprites16x16");
};
/* Middling layers: every tile exists, sorted by texture page. */
struct MidGrid : Drawable {
    DrMode *modes[2]; Sprt16 *sprites[2];   /* 10, 18 */
    DrOffset reset[2], move[2]; DrMode *first[2]; Sprt16 *last[2]; /* 50, 58 */
    Rect area; Color *colors; u8 wrapX, wrapY; /* 60 .. 6C */
    HEAP_DELETE
    MidGrid(Color *c, s16 z, TileInfo *t, u16 *m, Rect r, s16 count, u8 wx, u8 wy, u8 f);
    ~MidGrid();
    void Queue();
    void Draw() asm("RenderTilemapPrimitivesWithBounds");
};
/* Small layers: every tile exists, chained by column or row. */
struct Chain { DrMode *head; void *tail; };
struct SmallGrid : Drawable {
    Sprt16 *sprites[2]; DrMode *modes[2];   /* 10, 18 */
    DrOffset reset[2], move[2], wrapped[2]; Chain *chains[2]; Rect area; Color *colors; s16 wrapW, wrapH; /* 68 .. 7E */
    HEAP_DELETE
    SmallGrid(Color *c, s16 z, TileInfo *t, u16 *m, Rect r, s16 count, s16 w, s16 h, u8 f);
    ~SmallGrid();
    void Draw() asm("RenderTilemapWithWrapAround");
    /* Queues chains start .. start + n - 1, as far as the layer has them. */
    void Add(u8 b, s16 start, s16 n, s16 first, s16 count) {
        s16 i = start - first;
        s16 len = n;
        if (i < 0) {
            len = n + i;
            i = 0;
        }
        if (i + len > count) len = count - i;
        for (s16 k = i; k < i + len; k++) {
            Chain *c = &chains[b][k];
            if (c->head) AddPrims(SCREEN->frame->ot, c->head, c->tail);
        }
    }
};

/* What the three kinds have in common. */
struct Layer : EntityBase {
    Drawable *grid;                         /* 1C */
    s32 scrollX, scrollY;                   /* 20: share of the camera's movement */
    s32 driftX, driftY;                     /* 28: in eighths of a pixel */
    s16 speedX, speedY, w, h;               /* 30, 34: size in tiles */
    u8 wrapX, wrapY, fromRight, fromBottom; /* 38, 3A */
    Layer();
};
struct BigLayer : Layer {
    BigLayer(Color *tint, s16 z, TileInfo *tiles, u16 *map, Rect r, s16 w, s16 h, u8 wx, u8 wy, u8 f);
    ~BigLayer();
    void Scroll() asm("UpdateParallaxScrollWithWrap_Standard");
    void SetFromBottom(u8 v) asm("SetLayerReverseScrollY_80020160");
    void SetFromRight(u8 v) asm("SetLayerReverseScrollX_80020168");
    void SetSpeedY(s16 v) asm("SetLayerAutoScrollSpeedY_80020170");
    void SetSpeedX(s16 v) asm("SetLayerAutoScrollSpeedX_80020178");
    void SetScrollY(s32 v) asm("SetLayerScrollFactorY_80020180");
    void SetScrollX(s32 v) asm("SetLayerScrollFactorX_80020188");
    Drawable *Grid() asm("GetLayerField1C_80020190");
};
struct MidLayer : Layer {
    MidLayer(Color *tint, s16 z, TileInfo *tiles, u16 *map, Rect r, s16 w, s16 h, s16 n, u8 wx, u8 wy, u8 f);
    ~MidLayer();
    void Scroll() asm("UpdateParallaxScrollWithWrap_Medium");
    void SetFromBottom(u8 v) asm("SetLayerReverseScrollY_80020124");
    void SetFromRight(u8 v) asm("SetLayerReverseScrollX_8002012c");
    void SetSpeedY(s16 v) asm("SetLayerAutoScrollSpeedY_80020134");
    void SetSpeedX(s16 v) asm("SetLayerAutoScrollSpeedX_8002013c");
    void SetScrollY(s32 v) asm("SetLayerScrollFactorY_80020144");
    void SetScrollX(s32 v) asm("SetLayerScrollFactorX_8002014c");
    Drawable *Grid() asm("GetLayerField1C_80020154");
};
struct SmallLayer : Layer {
    SmallLayer(Color *tint, s16 z, TileInfo *tiles, u16 *map, Rect r, s16 w, s16 h, s16 n, u8 wx, u8 wy, u8 f);
    ~SmallLayer();
    void Scroll() asm("UpdateParallaxScrollWithWrap_Small");
    void SetFromBottom(u8 v) asm("SetLayerReverseScrollY");
    void SetFromRight(u8 v) asm("SetLayerReverseScrollX");
    void SetSpeedY(s16 v) asm("SetLayerAutoScrollSpeedY");
    void SetSpeedX(s16 v) asm("SetLayerAutoScrollSpeedX");
    void SetScrollY(s32 v) asm("SetLayerScrollFactorY");
    void SetScrollX(s32 v) asm("SetLayerScrollFactorX");
    Drawable *Grid() asm("GetLayerField1C");
};

/* A level's palette, which may turn its colours round or fade between tints. */
struct Tone { s8 r, g, b; };
struct PaletteMotion { u8 flags, from, to, speed; }; /* flags: 1 = moves, 2 = backwards */
struct AnimatedPalette : EntityBase {
    u16 *colours, *shown; Tone *tints;       /* 1C, 20, 24 */
    Point clut; u16 clutId;                 /* 28, 2C */
    u16 steps, step, lastStep;              /* 2E .. 32 */
    u8 depth, first, last, backwards, period, timer; /* 34 .. 39 */
    AnimatedPalette(u8 d);
    ~AnimatedPalette();
    void SetColours(void *src) asm("CopyTextureData");
    void Upload(u16 *c) asm("UploadTextureOrClut");
    void Cycle() asm("CLUTPaletteCycleTickCallback");
    void Tint() asm("CLUTColorLerpTickCallback");
    void StartCycle(u8 speed, u8 from, u8 to, u8 back) asm("SetTexturePageParams");
    void StartTint(Tone *t, u16 n, u8 speed, u8 from, u8 to) asm("InitCLUTColorLerpEffect");
    u16 *Shown() asm("GetObjectField20");
};

#endif
