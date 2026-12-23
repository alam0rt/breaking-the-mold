/*
 * Draws a list of ready-made packets, moved to this thing's place on screen.
 */
#include "game.hh"
struct DrawPart { u32 p[3]; };
struct DrMode { u32 p[2]; };
struct Packet { u32 tag; u8 r, g, b, code; };
struct DrawLists { u8 p00[0x70]; u32 *layers; };
struct Screen { s16 w, h; u8 p04[0xA080]; DrawLists *lists; u8 buffer; };
#define SCREEN ((Screen *)g_pBlbHeapBase)
extern "C" {
Packet *AllocPrim20_Pool3(void *heap);
Packet *AllocPrim24(void *heap);
Packet *AllocPrim28(void *heap);
Packet *AllocPrim36(void *heap);
void *memcpy(void *to, const void *from, u32 n);
void SetDrawOffset(void *p, Point *at);
void SetDrawTPage(void *p, s32 dfe, s32 dtd, s32 tpage);
void AddPrim(void *list, void *p);
}
static inline u8 Same(s32 v) { return v; }
#define AT(a, i) ((DrawPart *)((i) * 12 + (u32)this + a))
struct PacketList : Drawable {
    Packet **packets; DrawPart after[2], before[2]; DrMode mode[2]; u8 blend; /* 10, 14, 2C, 44, 54 */
    void DrawPackets() asm("SubmitPrimitiveBufferToGPU");
};
#define ADD(p) AddPrim(SCREEN->lists->layers, p)
void PacketList::DrawPackets() {
    if (visible) {
        Point at;
        s32 page = SCREEN->buffer;
        u8 buffer = Same(page);
        at.x = 0;
        at.y = page << 8;
        SetDrawOffset(&after[page], &at);
        ADD(AT(0x14, page));
        for (u16 i = 0; packets && packets[i]; i++) {
            Packet *p;
            switch (packets[i]->code & 0xFC) {
            case 0x20:
                p = AllocPrim20_Pool3(g_pBlbHeapBase);
                memcpy(p, packets[i], 20);
                ADD(p);
                break;
            case 0x28:
                p = AllocPrim24(g_pBlbHeapBase);
                memcpy(p, packets[i], 24);
                ADD(p);
                break;
            case 0x30:
                p = AllocPrim28(g_pBlbHeapBase);
                memcpy(p, packets[i], 28);
                ADD(p);
                break;
            case 0x38:
                p = AllocPrim36(g_pBlbHeapBase);
                memcpy(p, packets[i], 36);
                ADD(p);
                break;
            }
        }
        if (drawX < 0) at.x = drawX - 0x8000;
        else at.x = drawX;
        u32 down = buffer << 8;
        if ((s32)(drawY + down) < 0) { s32 to = down - 0x8000; at.y = drawY + to; }
        else at.y = drawY + down;
        SetDrawOffset(&before[buffer], &at);
        ADD(AT(0x2C, buffer));
        DrMode *m = &mode[buffer];
        SetDrawTPage(m, 0, 0, (u16)GetTPage(0, blend, 0, 0));
        ADD(m);
    }
}
