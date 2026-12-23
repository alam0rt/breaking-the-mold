/*
 * Sprites whose every picture is in video memory at once, up to twenty of them.
 * The prototype calls one a resident seq ("Too many resident seqs!").
 * A FrameRef (drawable.hh) finds one of them again.
 */
#ifndef RESIDENT_SEQS_HH
#define RESIDENT_SEQS_HH
#include "drawable.hh"

struct ResidentFrame {
    Frame *frame; VramRect vram;            /* 00, 04 */
    u16 tpage; u8 u, v, owned;              /* 0C .. 10 */
};
struct ResidentSeq {
    u32 id; ResidentFrame *frames; Point size;  /* 00 .. 08 */
    Point clut; u16 count, clutId;          /* 0C, 10, 12 */
    u8 blend;
};
struct ResidentSeqs {
    ResidentSeq slots[20];
    ResidentSeqs();
    ~ResidentSeqs();
    void FreeAll();
    ResidentSeq *Find(u32 id) {
        for (s16 i = 0; i < 20; i++)
            if (slots[i].id == id) return &slots[i];
        return 0;
    }
    void Load(u32 id);
    void Free(u8 n);
    void LoadList(u32 *ids);
    void FreeId(u32 id);
    void FreeList(u32 *ids);
    ResidentSeq *FindSlot(u32 id);
};
extern "C" ResidentSeqs *residentSeqs;

#endif
