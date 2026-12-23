#ifndef SCREEN_HH
#define SCREEN_HH
/*
 * The main block, which g_pBlbHeapBase points to: the screen, the two buffers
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
struct VramSlot { u16 rows; u8 freeRows, next, width, p5; };
/* flags: 1 = 256 colours, 2 = in use, 4 = never given back. */
struct PaletteBlock { u8 flags, p01; u16 used; Point at; };
/* A run of free 16-byte units of main memory. */
struct FreeRun { u8 *at; u16 units, next; };

struct Screen {
    s16 w, h; FrameBuffer frames[2];        /* 0004, 5044 */
    FrameBuffer *frame; u8 buffer, pA089;   /* A084: the one being filled */
    u16 nextCell;                           /* A08A */
    VramSlot slots[88]; u8 firstSlot, rows, columnsLeft, pA29F; /* A08C, A29C */
    PaletteBlock palettes[12]; u16 rowsTotal, rowsTotalBig, rowsBig, rowsSmall; /* A2A0, A300 */
    s32 swapped; u8 pA30C[0x14];            /* A308: when the buffers were swapped */
    FreeRun runs[100]; u8 *start; u32 bytes; /* A320, A640 */
    u16 firstRun, spareRun, unitsLeft, lowest; /* A648 */
    u8 *work;                               /* A650: for loading */

    void SetBackground(u8 r, u8 g, u8 b) {
        frames[0].draw.r0 = r; frames[0].draw.g0 = g; frames[0].draw.b0 = b;
        frames[1].draw.r0 = r; frames[1].draw.g0 = g; frames[1].draw.b0 = b;
    }
    /* Is there room left for more effects? */
    u8 HasRoom() { return unitsLeft >= 0xA00 && columnsLeft >= 0x10; }
    void ClearLists() asm("ClearOrderingTables");
    void Init() asm("InitGraphicsSystem");
    void SetTexturePages(u8 upper, u8 lower) asm("InitVRAMSlotTable");
    u8 TakePalette(Point *at, u8 depth) asm("AllocateCLUTSlot");
    void FreePalette(Point *at) asm("FreeCLUTSlot");
    Sprt *NewSprite() asm("AllocPrim20");
    DrMode *NewMode() asm("AllocPrim8");
    PolyFT4 *NewTexturedQuad() asm("AllocPrim40");
    PolyF3 *NewTriangle() asm("AllocPrim20_Pool3");
    PolyF4 *NewQuad() asm("AllocPrim24");
    PolyG3 *NewShadedTriangle() asm("AllocPrim28");
    PolyG4 *NewShadedQuad() asm("AllocPrim36");
    void Swap() asm("SwapBuffersAndClearOT");
    void RecyclePalettes() asm("ProcessPendingVRAMSlotFrees");
    s16 TakeTile(Point *at, u8 deep) asm("CalculateVRAMCoordinates");
    void InitRuns() asm("InitHeapFreeList");
    void FreeTexture(VramRect r) asm("FreeVRAMSlot");
    void SetMemory(u8 *start, u32 size) asm("InitHeapConfig");
    void FillMemory(s32 fill) asm("func_80014928");
    void FillFree(s32 fill) asm("ClearHeapBlocks");
    void InitSlots() asm("InitVRAMSlotArray");
    u8 FreeSlot() asm("FindFreeVRAMSlotEntry");
    u8 WidestSlot() asm("GetMaxVRAMSlotSize");
    void Nothing() asm("StubEmpty");
    u8 TakeTexture(VramRect *r, u8 depth, s16 w, s16 h) asm("AllocateVRAMSlot");
    u8 TakeAligned(Point *at, u8 w, u8 h, u8 depth) asm("AllocateVRAMSlotAligned");
    u8 TakeColumns(Point *at, u8 w, u8 h) asm("FindVRAMSlotBySize");
    void FreeColumns(Point at, u8 h) asm("FreeAndCoalesceVRAMSlot");
};
extern "C" {
extern Screen *g_pBlbHeapBase;
/* These give 0 when this frame has no room left. */
/* The frame */
void FlushDebugFontAndEndFrame(Screen *s);
void WaitForVBlankIfNeeded(Screen *s);
/* Texture memory; depth: 0 = 16 colours, 1 = 256, 2 = no palette */
u8 AllocateVRAMSlot(Screen *s, VramRect *r, u8 depth, s16 w, s16 h);
/* Main memory */
}
#define SCREEN g_pBlbHeapBase
#define ADD(p) AddPrim(SCREEN->frame->ot, p)
#endif
