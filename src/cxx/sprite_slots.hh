/*
 * Sprites whose every picture is in video memory at once, up to twenty of them.
 * A FrameRef (drawable.hh) finds one of them again.
 */
#ifndef SPRITE_SLOTS_HH
#define SPRITE_SLOTS_HH
#include "drawable.hh"

struct SlotFrame {
    Frame *frame; VramRect vram;            /* 00, 04 */
    u16 tpage; u8 u, v, owned, p11[3];      /* 0C .. 10 */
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
    void Load(u32 id) asm("LoadSpriteFramesToVRAM");
    void Free(u8 n) asm("FreeLayerRenderSlot");
    void LoadList(u32 *ids) asm("LoadSpriteHashArrayToVRAM");
    void FreeId(u32 id) asm("FreeLayerSlotByEntityPointer");
    void FreeList(u32 *ids) asm("FreeLayerSlotsByEntityList");
    Slot *FindSlot(u32 id) asm("SlotTable_FindSlot");
};
extern "C" SlotTable *spriteTable asm("D_800A595C");

#endif
