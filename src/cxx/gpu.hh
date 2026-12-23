#ifndef GPU_HH
#define GPU_HH
/*
 * What the PlayStation's own library uses for drawing: the packets, with the
 * field names of the Sony manuals, and the calls that fill and queue them.
 */
#include "types.hh"

/* The length of a packet, in words, is the last byte of its tag. */
#define setlen(p, len) (((u8 *)(p))[3] = (u8)(len))

struct SonyRect { s16 x, y, w, h; };
struct DrawEnv { SonyRect clip; s16 ofs[2]; SonyRect tw; u16 tpage; u8 dtd, dfe, isbg, r0, g0, b0; u32 dr[16]; };
struct DispEnv { SonyRect disp, screen; u8 isinter, isrgb24, pad[2]; };

struct DrMode { u32 tag, code[1]; };
struct DrArea { u32 tag, code[2]; };
struct DrOffset { u32 tag, code[2]; };
struct TilePrim { u32 tag; u8 r0, g0, b0, code; s16 x0, y0, w, h; };
struct TilePrim1 { u32 tag; u8 r0, g0, b0, code; s16 x0, y0; };
struct Sprt { u32 tag; u8 r0, g0, b0, code; s16 x0, y0; u8 u0, v0; u16 clut; s16 w, h; };
struct Sprt16 { u32 tag; u8 r0, g0, b0, code; s16 x0, y0; u8 u0, v0; u16 clut; };
struct PolyF3 { u32 tag; u8 r0, g0, b0, code; s16 x0, y0, x1, y1, x2, y2; };
struct PolyF4 { u32 tag; u8 r0, g0, b0, code; s16 x0, y0, x1, y1, x2, y2, x3, y3; };
struct PolyG3 {
    u32 tag; u8 r0, g0, b0, code;
    s16 x0, y0; u8 r1, g1, b1, pad1;
    s16 x1, y1; u8 r2, g2, b2, pad2;
    s16 x2, y2;
};
struct PolyG4 {
    u32 tag; u8 r0, g0, b0, code;
    s16 x0, y0; u8 r1, g1, b1, pad1;
    s16 x1, y1; u8 r2, g2, b2, pad2;
    s16 x2, y2; u8 r3, g3, b3, pad3;
    s16 x3, y3;
};
struct PolyFT4 {
    u32 tag; u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    s16 x2, y2; u8 u2, v2; u16 pad1;
    s16 x3, y3; u8 u3, v3; u16 pad2;
};
struct PolyGT4 {
    u32 tag; u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut; u8 r1, g1, b1, p1;
    s16 x1, y1; u8 u1, v1; u16 tpage; u8 r2, g2, b2, p2;
    s16 x2, y2; u8 u2, v2; u16 pad2; u8 r3, g3, b3, p3;
    s16 x3, y3; u8 u3, v3; u16 pad3;
};

struct Matrix { s16 m[3][3]; s32 t[3]; };
struct ShortVector { s16 x, y, z, pad; };
struct Vector { s32 x, y, z, pad; };

extern "C" {
void SetSprt(void *p);
void SetSprt16(void *p);
void SetTile(void *p);
void SetTile1(void *p);
void SetPolyG3(void *p);
void SetPolyFT4(void *p);
void SetPolyGT4(void *p);
void SetSemiTrans(void *p, s32 on);
void SetShadeTex(void *p, s32 off);
void SetDrawTPage(void *p, s32 dfe, s32 dtd, s32 tpage);
void SetDrawOffset(void *p, void *xy);
void SetDrawArea(void *p, VramRect *r);
s32 DrawSync(s32 mode);
void AddPrim(void *list, void *p);
void AddPrims(void *list, void *first, void *last);
void CatPrim(void *a, void *b);
u16 GetClut(s32 x, s32 y);
void ClearOTag(u32 *ot, s32 n);
void SetTransMatrix(Matrix *m);
void SetRotMatrix(Matrix *m);
void RotMatrixZ(s32 angle, Matrix *m);
void RotTrans(ShortVector *in, Vector *out, s32 *flag);
/* Setting up, and the screen. */
s32 ResetCallback();
void ResetGraph(s32 mode);
s32 GetFrameReadyFlag();
s32 SetGraphDebug(s32 level);
s32 SetVideoMode(s32 mode);
void SetDispMask(s32 on);
s32 VSync(s32 mode);
s32 VSyncCallback(void (*f)());
DrawEnv *SetDefDrawEnv(DrawEnv *e, s32 x, s32 y, s32 w, s32 h);
DispEnv *SetDefDispEnv(DispEnv *e, s32 x, s32 y, s32 w, s32 h);
DrawEnv *PutDrawEnv(DrawEnv *e);
DispEnv *PutDispEnv(DispEnv *e);
void DrawOTag(u32 *ot);
s32 ClearImage(SonyRect *r, u8 red, u8 green, u8 blue);
s32 LoadImage(void *rect, void *pixels);
u16 LoadClut(void *colours, s32 x, s32 y);
/* Debugging text. */
void FntLoad(s32 x, s32 y);
s32 FntOpen(s32 x, s32 y, s32 w, s32 h, s32 clear, s32 size);
void SetDumpFnt(s32 id);
void FntPrint(char *fmt, ...);
u32 *FntFlush(s32 id);
/* Mathematics. */
void InitGeom();
s32 csin(s32 angle);
s32 ccos(s32 angle);
s32 csqrt(s32 x);
}
#endif
