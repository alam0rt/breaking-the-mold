#ifndef SCREEN_HH
#define SCREEN_HH
/*
 * The main block, which g_pScreen points to: the screen, the two buffers
 * drawn to in turn, and what hands out texture memory and main memory.
 */
#include "gpu.hh"

/* One kind of packet; emptied at the start of a frame. */
template <class T, int N> struct Pool { T items[N]; s16 used, p; };
struct FrameBuffer {
    DrawEnv draw; DispEnv disp;             /* 00, 5C */
    u32 *ot;                                /* 70: what is drawn */
    Pool<Sprt, 200> sprites;                /* 74 */
    Pool<DrMode, 200> modes;                /* 1018 */
    Pool<PolyFT4, 100> quadsTextured;       /* 165C */
    Pool<PolyF3, 100> triangles;            /* 2600 */
    Pool<PolyF4, 100> quads;                /* 2DD4 */
    Pool<PolyG3, 100> trianglesShaded;      /* 3738 */
    Pool<PolyG4, 100> quadsShaded;          /* 422C */
};
/* Texture memory is cut into columns 8 wide; each has sixteen rows of 16. */
struct VramSlot { u16 rows; u8 freeRows, next, width; };
/* flags: 1 = 256 colours, 2 = in use, 4 = never given back. */
struct PaletteBlock { u8 flags, unused; u16 used; Point at; };
/* A run of free 16-byte units of main memory. */
struct FreeRun { u8 *at; u16 units, next; };

/* The game has the memory up to here. The stack is above. */
#define MEMORY_END 0x801FC000

struct Screen {
    s16 w, h; FrameBuffer frames[2];        /* 0004, 5044 */
    FrameBuffer *frame; u8 buffer;          /* A084: the one being filled */
    u16 nextCell;                           /* A08A */
    VramSlot slots[88]; u8 firstSlot, rows, columnsLeft; /* A08C, A29C */
    PaletteBlock palettes[12]; u16 rowsTotal, rowsTotalBig, rowsBig, rowsSmall; /* A2A0, A300 */
    s32 swapped; s32 unused[5];             /* A308: when the buffers were swapped */
    FreeRun runs[100]; u8 *start; u32 bytes; /* A320, A640 */
    u16 firstRun, spareRun, unitsLeft, lowest; /* A648 */
    u8 *work;                               /* A650: for loading */

    Screen() { }
    ~Screen() { }
    void SetBackground(u8 r, u8 g, u8 b) {
        frames[0].draw.r0 = r; frames[0].draw.g0 = g; frames[0].draw.b0 = b;
        frames[1].draw.r0 = r; frames[1].draw.g0 = g; frames[1].draw.b0 = b;
    }
    /* Is there room left for more effects? */
    u8 HasRoom() { return unitsLeft >= 0xA00 && columnsLeft >= 0x10; }
    void ClearLists();
    void UsePal();
    void Init();
    void SetTexturePages(u8 upper, u8 lower);
    u8 TakePalette(Point *at, u8 depth);
    void FreePalette(Point *at);
    Sprt *NewSprite();
    DrMode *NewMode();
    PolyFT4 *NewTexturedQuad();
    PolyF3 *NewTriangle();
    PolyF4 *NewQuad();
    PolyG3 *NewShadedTriangle();
    PolyG4 *NewShadedQuad();
    void Swap();
    void RecyclePalettes();
    s16 TakeTile(Point *at, u8 deep);
    void InitRuns();
    void FreeTexture(VramRect r);
    void SetMemory(u8 *start, u32 size);
    void FillMemory(s32 fill);
    void FillFree(s32 fill);
    void InitSlots();
    u8 FreeSlot();
    u8 WidestSlot();
    u8 TakeTexture(VramRect *r, u8 depth, s16 w, s16 h);
    u8 TakeAligned(Point *at, u8 w, u8 h, u8 depth);
    u8 TakeColumns(Point *at, u8 w, u8 h);
    void FreeColumns(Point at, u8 h);
};
extern "C" {
extern Screen *g_pScreen;
/* These give 0 when this frame has no room left. */
/* The frame */
void FlushDebugFontAndEndFrame(Screen *s);
void WaitForVBlankIfNeeded(Screen *s);
/* Texture memory; depth: 0 = 16 colours, 1 = 256, 2 = no palette */
/* Main memory */
}
#define SCREEN g_pScreen
#define ADD(p) AddPrim(SCREEN->frame->ot, p)
#endif
