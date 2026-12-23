/*
 * Drawing the one-pixel probe: the pixel of the picture under the overlay is
 * drawn into a spare corner of VRAM, where HitsKeyColour reads it back.
 *
 * @symbol Draw__11VRAMOverlay RenderVRAMSlotOverlay
 */
#include "game.hh"

struct DrawPart { u32 p[3]; };
struct DrMode { u32 p[2]; };
struct Sprt { u32 tag; u8 r0, g0, b0, code; s16 x0, y0; u8 u0, v0; u16 clut; s16 w, h; };
struct Tile1 { u32 tag; u8 r0, g0, b0, code; s16 x0, y0; };
struct DrawLists { u8 p00[0x70]; u32 *layers; };
struct Screen { s16 w, h; u8 p04[0xA080]; DrawLists *lists; u8 buffer; };
#define SCREEN ((Screen *)g_pBlbHeapBase)
#define ADD(p) AddPrim(SCREEN->lists->layers, p)
extern "C" {
void SetDrawOffset(void *p, Point *at);
void SetDrawArea(void *p, VramRect *r);
void SetDrawTPage(void *p, s32 dfe, s32 dtd, s32 tpage);
void SetSprt(void *p);
void SetTile1(void *p);
void SetShadeTex(void *p, s32 on);
void SetSemiTrans(void *p, s32 on);
void AddPrim(void *list, void *p);
}
static inline s32 Wide(s16 v) { return v; }
static inline u8 Same(s32 v) { return v; }
struct VRAMOverlay : Drawable {
    u8 allocated, p11[5];                   /* 10 */
    VramRect vram; u8 p1E[2];               /* 16 */
    DrawPart fullArea[2], area[2], noOffset[2], offset[2]; /* 20, 38, 50, 68 */
    DrMode mode[2]; Sprt sprt[2]; Tile1 dot[2]; /* 80, 90, B8 */
    void Draw();
};

void VRAMOverlay::Draw() {
    if (visible) {
        s32 page = SCREEN->buffer;
        u8 buffer = Same(page);
        s16 px = drawX;
        s16 py = drawY;
        s16 sy = py;
        if (page) sy += 0x100;
        Point at;
        at.x = 0;
        at.y = page << 8;
        DrawPart *o = &offset[page];
        SetDrawOffset(o, &at);
        ADD(o);
        VramRect r;
        r.x = 0;
        r.y = page << 8;
        r.w = SCREEN->w;
        r.h = SCREEN->h;
        DrawPart *a = &area[page];
        SetDrawArea(a, &r);
        ADD(a);
        u8 u = px & 0x3F;
        u8 v = sy;
        if (px >= 0 && px < SCREEN->w && py >= 0 && py < SCREEN->h) {
            Sprt *p = &sprt[page];
            SetSprt(p);
            p->r0 = 0;
            p->g0 = 0;
            p->b0 = 0;
            SetShadeTex(p, 1);
            SetSemiTrans(p, 0);
            p->w = 1;
            p->h = 1;
            p->x0 = vram.x;
            p->y0 = vram.y;
            p->u0 = u;
            p->v0 = v;
            p->clut = 0;
            ADD(p);
            u16 tpage = GetTPage(2, 0, Wide(px) & ~0x3F, Wide(sy) & ~0xFF);
            DrMode *m = &mode[page];
            SetDrawTPage(m, 0, 0, tpage);
            ADD(m);
        }
        Tile1 *t = &dot[buffer];
        SetTile1(t);
        t->x0 = vram.x;
        t->y0 = vram.y;
        t->r0 = 0;
        t->g0 = 0;
        t->b0 = 0;
        ADD(t);
        at.x = 0;
        at.y = 0;
        DrawPart *o2 = &noOffset[buffer];
        SetDrawOffset(o2, &at);
        ADD(o2);
        r.x = 0;
        r.y = 0;
        r.w = 0x400;
        r.h = 0x200;
        DrawPart *a2 = &fullArea[buffer];
        SetDrawArea(a2, &r);
        ADD(a2);
    }
}
