/*
 * A sprite bent out of shape: it is drawn off screen as a mesh of quads whose
 * corners move, then the part of the screen it covered is restored.
 *
 * @symbol _vt.13SpriteContext    D_80010384
 * @symbol _vt.10WarpedGrid       D_80010A30
 * @symbol _._13SpriteContext     FreeTextureResource
 * @symbol _._10WarpedGrid        DestroyGridDistortionEffect
 * @symbol __13SpriteContextsssUc PrepareSpriteVRAMSlotForContext
 * @symbol __10WarpedGridsPvUs    InitGridDistortionEffect
 */
#include "game.hh"

struct DrawLists { u8 p00[0x70]; u32 *layers; };
struct Screen { s16 w, h; u8 p04[0xA080]; DrawLists *lists; u8 buffer; };
#define SCREEN ((Screen *)g_pBlbHeapBase)
struct Sprt { u32 tag; u8 r, g, b, code; s16 x, y; u8 u, v; u16 clut; s16 w, h; };
struct PolyFT4 {
    u32 tag; u8 r, g, b, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    s16 x2, y2; u8 u2, v2; u16 pad2;
    s16 x3, y3; u8 u3, v3; u16 pad3;
};
struct DrMode { u32 p[2]; };
struct TilePrim { u32 tag; u8 r, g, b, code; s16 x, y, w, h; };
struct DrArea { u32 p[3]; };
struct DrOffset { u32 p[3]; };
struct ShortVector { s16 x, y, z, pad; };

extern "C" {
void SetSprt(void *p);
void SetTile(void *p);
void SetPolyFT4(void *p);
void SetSemiTrans(void *p, s32 on);
void SetShadeTex(void *p, s32 off);
void SetDrawTPage(void *p, s32 dfe, s32 dtd, s32 tpage);
void SetDrawOffset(void *p, u16 *xy);
void SetDrawArea(void *p, VramRect *r);
void AddPrim(void *list, void *p);
void GetEntitySpawnData(GameState *gs, u16 id, void *data, void *count);
}
#define NEW_ARRAY(T, n) ((T *)AllocateFromHeap(g_pBlbHeapBase, sizeof(T), n, 0))
#define FREE_ARRAY(p) FreeFromHeap(g_pBlbHeapBase, p, 0, 0)

/* Followed by its (cols + 1) by (rows + 1) corners. */
struct Mesh { u8 cols, p01, rows, p03; s16 w, h; };

struct WarpedGrid : SpriteContext {
    Point *corners; u16 frames, p42;        /* 3C, 40 */
    DrArea areaBack[2], area[2]; DrOffset moveBack[2], move[2]; /* 44, 5C, 74, 8C */
    DrMode mode[2]; Sprt copy[2]; TilePrim clear[2]; /* A4, B4, DC */
    PolyFT4 *quads[2]; u8 cols, rows, count, p107; /* FC, 104 */
    HEAP_DELETE
    WarpedGrid(s16 z, void *mesh, u16 n);
    void Draw() asm("RenderGridDistortionEffect");
    virtual ~WarpedGrid();
};

WarpedGrid::WarpedGrid(s16 z, void *mesh, u16 n)
    : SpriteContext(z, (u16)(((Mesh *)mesh)->w + 3) & 0xFFFC, ((Mesh *)mesh)->h, 2) {
    corners = (Point *)mesh;
    frames = n;
    SetColour(0x80, 0x80, 0x80);
    cols = ((Mesh *)corners)->cols - 1;
    rows = ((Mesh *)corners)->rows - 1;
    count = cols * rows;
    quads[0] = NEW_ARRAY(PolyFT4, count);
    quads[1] = NEW_ARRAY(PolyFT4, count);
}

WarpedGrid::~WarpedGrid() {
    FREE_ARRAY(quads[0]);
    FREE_ARRAY(quads[1]);
}

void WarpedGrid::Draw() {
    if (!ownsVram) return;
    if (!visible) return;
    if (!width) return;
    if (!height) return;
    u8 buffer = SCREEN->buffer;
    u8 cellW = (width - 1) / cols;
    u8 cellH = (height - 1) / rows;
    for (s16 i = 0; i < count; i++) {
        PolyFT4 *p = &quads[buffer][i];
        SetPolyFT4(p);
        p->r = r;
        p->g = g;
        p->b = b;
        SetShadeTex(p, !shaded);
        SetSemiTrans(p, seeThrough || ghost);
        u8 n = i * (cols + 1) / cols + 2;
        ShortVector v[4];
        v[0].x = drawX + corners[n].x;
        v[0].y = drawY + corners[n].y;
        v[1].x = drawX + corners[n + 1].x;
        v[1].y = drawY + corners[n + 1].y;
        v[2].x = drawX + corners[n + cols + 1].x;
        v[2].y = drawY + corners[n + cols + 1].y;
        v[3].x = drawX + corners[cols + n + 2].x;
        v[3].y = drawY + corners[cols + n + 2].y;
        p->x0 = v[0].x;
        p->y0 = v[0].y;
        p->x1 = v[1].x;
        p->y1 = v[1].y;
        p->x2 = v[2].x;
        p->y2 = v[2].y;
        p->x3 = v[3].x;
        p->y3 = v[3].y;
        p->u0 = texU + cellW * (i % cols);
        p->v0 = texV + cellH * (i / cols);
        p->u1 = cellW + (texU + cellW * (i % cols));
        p->v1 = texV + cellH * (i / cols);
        p->u2 = texU + cellW * (i % cols);
        p->v2 = cellH + (texV + cellH * (i / cols));
        p->u3 = cellW + (texU + cellW * (i % cols));
        p->v3 = cellH + (texV + cellH * (i / cols));
        p->clut = clutUsed;
        p->tpage = tpage;
        AddPrim(SCREEN->lists->layers, p);
    }

    s16 x = drawX;
    s16 y = drawY;
    s16 w = width;
    s16 h = height;
    s16 toX = vram.x;
    s16 toY = vram.y;
    if (x < 0) {
        w += x;
        toX -= x;
        x = 0;
    }
    s32 left = x;
    if (left + w > SCREEN->w) w = SCREEN->w - x;
    if (y < 0) {
        h += y;
        toY -= y;
        y = 0;
    }
    if (y + h > SCREEN->h) h = SCREEN->h - y;
    s16 fromY = y;
    s32 b = buffer;
    if (b) fromY += 0x100;
    u8 fromU = x & 0x3F;
    u16 at[2];
    at[0] = 0;
    at[1] = b << 8;
    SetDrawOffset(&move[buffer], at);
    AddPrim(SCREEN->lists->layers, &move[buffer]);
    VramRect clip;
    clip.x = 0;
    clip.y = b << 8;
    clip.w = SCREEN->w;
    clip.h = SCREEN->h;
    SetDrawArea(&area[buffer], &clip);
    AddPrim(SCREEN->lists->layers, &area[buffer]);
    u8 fromV = fromY;
    if (w > 0 && h > 0) {
        Sprt *s = &copy[buffer];
        SetSprt(s);
        s->r = 0xFF;
        s->g = 0xFF;
        s->b = 0xFF;
        SetShadeTex(s, 1);
        SetSemiTrans(s, 0);
        s->u = fromU;
        s->v = fromV;
        s->w = w;
        s->h = h;
        s->x = toX;
        s->y = toY;
        s->clut = 0;
        AddPrim(SCREEN->lists->layers, s);
        s32 fy = fromY;
        SetDrawTPage(&mode[buffer], 0, 0, (u16)GetTPage(2, 0, left & ~0x3F, fy & ~0xFF));
        AddPrim(SCREEN->lists->layers, &mode[buffer]);
    }
    TilePrim *t = &clear[buffer];
    SetTile(t);
    t->w = vram.w;
    t->h = vram.h;
    t->x = vram.x;
    t->y = vram.y;
    t->r = 0;
    t->g = 0;
    t->b = 0;
    AddPrim(SCREEN->lists->layers, t);
    at[0] = 0;
    at[1] = 0;
    SetDrawOffset(&moveBack[buffer], at);
    AddPrim(SCREEN->lists->layers, &moveBack[buffer]);
    clip.x = 0;
    clip.y = 0;
    clip.w = 0x400;
    clip.h = 0x200;
    SetDrawArea(&areaBack[buffer], &clip);
    AddPrim(SCREEN->lists->layers, &areaBack[buffer]);
}

struct SpawnInfo2 { u8 p00[0xC]; u16 mesh; };
extern "C" void InitGridSpriteContext(Entity *e, s16 z) {
    void *mesh;
    s32 n;
    GetEntitySpawnData(g_pGameState, (*(SpawnInfo2 **)&e->sprite)->mesh, &mesh, &n);
    e->ctx = new WarpedGrid(z, mesh, n);
}
