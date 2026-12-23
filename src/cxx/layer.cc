/*
 * Sprites kept decoded in video memory, and the palette effects.
 *
 * @symbol __9SlotTable          ClearAllLayerRenderSlots
 * @symbol _._9SlotTable         DestroyLayerRendererObject
 * @symbol _GLOBAL_.I.__9SlotTable ClearAllLayerRenderSlots_CrtInit
 * @symbol _GLOBAL_.D.__9SlotTable FreeAllLayerRenderSlotsWrapper
 * @symbol __builtin_delete      builtin_delete
 * @symbol __8FrameRefUi         FindLayerSlotByEntityPointer
 * @symbol __9SpriteRefUi        InitSpriteContextWrapper
 * @symbol _vt.10EntityBase      g_EntityVtable_Destroyed
 * @symbol _vt.15AnimatedPalette     D_8001048C
 * @symbol __15AnimatedPaletteUc InitMenuSpriteRenderContext
 * @symbol _._15AnimatedPalette   MenuEntityDestroyCallback
 */
#include "game.hh"

extern "C" {
u8 AllocateVRAMSlot(u8 *heap, VramRect *r, u8 depth, s16 w, s16 h);
u8 AllocateCLUTSlot(u8 *heap, void *clut, u8 depth);
u16 GetClut(s32 x, s32 y);
void LoadImage(void *rect, void *pixels);
u16 LoadClut(void *colours, s32 x, s32 y);
void DrawSync(s32 mode);
void memset_entrypoint(void *p, s32 size, s32 v);
void RenderSprite(SpriteRef *s, u16 frame, u8 *dst, s16 stride, s32 flipX, s32 flipY);
void memmove(void *d, void *s, s32 n);
}

struct Frame { s32 event; u16 duration; Rect box; u8 p0E[0x16];
    s16 Stride() { return (u16)(box.r + 3) & 0xFFFC; } };
struct SlotFrame {
    Frame *frame; VramRect vram;            /* 00, 04 */
    u16 tpage; u8 u, v, owned, p11[3];      /* 0C .. 10 */
    s32 VramX() { return vram.x; }
    s32 VramY() { return vram.y; }
};
struct Slot {
    u32 id; SlotFrame *frames; Point size;  /* 00 .. 08 */
    Point clut; u16 count, clutId;          /* 0C, 10, 12 */
    u8 blend, p15[3];
};
struct SlotTable {
    Slot slots[20];
    SlotTable();
    ~SlotTable();
    void FreeAll() asm("FreeAllLayerRenderSlots");
    Slot *Find(u32 id) {
        for (s16 i = 0; i < 20; i++)
            if (slots[i].id == id) return &slots[i];
        return 0;
    }
    void Load(u32 id) asm("LoadSpriteFramesToVRAM"); /* not matched yet */
    void Free(u8 n) asm("FreeLayerRenderSlot");
};
extern "C" { SlotTable *D_800A595C; }

SlotTable::SlotTable() {
    for (s16 i = 0; i < 20; i++) slots[i].id = 0;
}

SlotTable::~SlotTable() { FreeAll(); }

#ifndef TARGET_PC
SlotTable spriteSlots asm("D_8009AE58");
#endif

void SlotTable::Free(u8 n) {
    if (slots[n].clutId) FreeCLUTSlot(g_pBlbHeapBase, &slots[n].clut);
    SlotFrame *p = slots[n].frames;
    for (s16 i = 0; i < slots[n].count; i++, p++)
        if (p->owned) FreeVRAMSlot(g_pBlbHeapBase, p->vram);
    FreeFromHeap(g_pBlbHeapBase, slots[n].frames, 0, 0);
    slots[n].id = 0;
}

FrameRef::FrameRef(u32 id) { data = D_800A595C->Find(id); }
void FrameRef::Set(u32 id) { data = D_800A595C->Find(id); }
u8 FrameRef::IsSet() { return data != 0; }
Point FrameRef::Size() { return ((Slot *)data)->size; }

struct Rgb { s8 r, g, b; };
struct Pal16 { u16 c[16]; };
struct Pal256 { u16 c[256]; };
/* Owns a palette in video memory and can animate it. */
struct AnimatedPalette : EntityBase {
    u16 *colours, *shown; Rgb *tints;       /* 1C, 20, 24 */
    Point clut; u16 clutId;                 /* 28, 2C */
    u16 steps, step, lastStep;              /* 2E .. 32 */
    u8 depth, first, last, backwards, period, timer; /* 34 .. 39 */
    AnimatedPalette(u8 d);
    ~AnimatedPalette();
    void SetColours(void *src) asm("CopyTextureData");
    void Upload(u16 *c) asm("UploadTextureOrClut");
    void Cycle() asm("CLUTPaletteCycleTickCallback");
    void Tint() asm("CLUTColorLerpTickCallback");
    void StartTint(Rgb *t, u16 n, u8 speed, u8 from, u8 to) asm("InitCLUTColorLerpEffect");
};
inline EntityBase::EntityBase(s16 z) {
    tick = 0;
    event = 0;
    allocSize = z;
    active = 1;
    mask = 0;
}

AnimatedPalette::AnimatedPalette(u8 d) : EntityBase(0) {
    depth = d;
    AllocateCLUTSlot(g_pBlbHeapBase, &clut, depth);
    clutId = GetClut(clut.x, clut.y);
    colours = 0;
    first = 0;
    last = 0xFF;
    backwards = 0;
    period = 1;
    timer = 0;
    shown = 0;
    tints = 0;
    steps = 0;
    step = 0;
    lastStep = 0;
    active = 0;
}

AnimatedPalette::~AnimatedPalette() {
    FreeCLUTSlot(g_pBlbHeapBase, (u8 *)&clut);
    if (colours) FreeFromHeap(g_pBlbHeapBase, colours, 0, 0);
    if (shown) FreeFromHeap(g_pBlbHeapBase, shown, 0, 0);
}

void AnimatedPalette::Cycle() {
    if (--timer == 0) {
        if (colours) {
            if (!backwards) {
                u16 c = colours[first];
                memmove(&colours[first], &colours[first + 1], (last - first) * 2);
                colours[last] = c;
            } else {
                u16 c = colours[last];
                memmove(&colours[first + 1], &colours[first], (last - first) * 2);
                colours[first] = c;
            }
            Upload(colours);
        }
        timer = period;
    }
}

void AnimatedPalette::Tint() {
    if (--timer == 0) {
        lastStep = step;
        if (++step >= steps) step = 0;
        timer = period;
    }
    s32 p = period;
    s8 dr = tints[lastStep].r + (s16)(tints[step].r - tints[lastStep].r) * (p - timer + 1) / (u8)p;
    s8 dg = tints[lastStep].g + (s16)(tints[step].g - tints[lastStep].g) * (p - timer + 1) / (u8)p;
    s8 db = tints[lastStep].b + (s16)(tints[step].b - tints[lastStep].b) * (p - timer + 1) / (u8)p;
    for (u8 i = first; i < last; i++) {
        u16 c = colours[i];
        s16 r = c & 0x1F;
        s16 cg = (c >> 5) & 0x1F;
        s16 cb = (c >> 10) & 0x1F;
        r += dr;
        if (r > 31) r = 31;
        if (r < 0) r = 0;
        s16 g = cg + dg;
        if (g > 31) g = 31;
        if (g < 0) g = 0;
        s16 bl = cb + db;
        if (bl > 31) bl = 31;
        if (bl < 0) bl = 0;
        shown[i] = r | (c & 0x8000 | bl << 10 | g << 5);
    }
    Upload(shown);
}

void AnimatedPalette::SetColours(void *src) {
    if (depth == 0) {
        if (!colours) colours = (u16 *)AllocateFromHeap(g_pBlbHeapBase, 2, 16, 0);
        *(Pal16 *)colours = *(Pal16 *)src;
    } else if (depth == 1) {
        if (!colours) colours = (u16 *)AllocateFromHeap(g_pBlbHeapBase, 2, 256, 0);
        *(Pal256 *)colours = *(Pal256 *)src;
    }
}

void AnimatedPalette::StartTint(Rgb *t, u16 n, u8 speed, u8 from, u8 to) {
    if (colours) {
        tints = t;
        steps = n;
        step = 0;
        lastStep = 0;
        first = from;
        last = to;
        period = speed;
        timer = speed;
        SetTick((TickFn)&AnimatedPalette::Tint);
        if (!shown) shown = (u16 *)AllocateFromHeap(g_pBlbHeapBase, 2, 256, 0);
        *(Pal256 *)shown = *(Pal256 *)colours;
    }
}
