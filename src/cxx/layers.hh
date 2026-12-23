/*
 * The tile layers of a level, and the grids of tiles that draw them.
 * level_layers.cc picks the kind for each layer in the level file.
 */
#ifndef LAYERS_HH
#define LAYERS_HH
#include "drawable.hh"
#include "screen.hh"

struct TileInfo { u16 tpage, clut; u8 u, v, semi, p07; };

/* Large layers: only the tiles on screen exist, and are refilled on scrolling. */
struct BigGrid : Drawable {
    Sprt16 *sprites[2]; DrMode *modes[2];   /* 10, 18 */
    DrOffset reset[2], move[2]; Point seen[2];
    DrMode *first[2]; Sprt16 *last[2];      /* 58, 60 */
    TileInfo *tiles; u16 *map; Color *colors; Rect area; s16 wrapW, wrapH; u8 blend; /* 68 .. 80 */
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
    MidGrid(Color *c, s16 z, TileInfo *t, u16 *m, Rect r, s16 count, u8 wx, u8 wy, u8 f);
    ~MidGrid();
    void Draw() asm("RenderTilemapPrimitivesWithBounds");
};
/* Small layers: every tile exists, chained by column or row. */
struct Chain { DrMode *head; void *tail; };
struct SmallGrid : Drawable {
    Sprt16 *sprites[2]; DrMode *modes[2];   /* 10, 18 */
    DrOffset reset[2], move[2], wrapped[2]; Chain *chains[2]; Rect area; Color *colors; s16 wrapW, wrapH; /* 68 .. 7E */
    SmallGrid(Color *c, s16 z, TileInfo *t, u16 *m, Rect r, s16 count, s16 w, s16 h, u8 f);
    ~SmallGrid();
    void Draw() asm("RenderTilemapWithWrapAround");
};

#endif
