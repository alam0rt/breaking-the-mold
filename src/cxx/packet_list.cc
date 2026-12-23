/*
 * Draws a list of ready-made packets, moved to this thing's place on screen.
 */
#include "game.hh"
#include "screen.hh"
struct Packet { u32 tag; u8 r, g, b, code; };
extern "C" {
void *memcpy(void *to, const void *from, u32 n);
}
static inline u8 Same(s32 v) { return v; }
#define AT(a, i) ((DrOffset *)((i) * 12 + (u32)this + a))
struct PacketList : Drawable {
    Packet **packets; DrOffset after[2], before[2]; DrMode mode[2]; u8 blend; /* 10, 14, 2C, 44, 54 */
    void DrawPackets() asm("SubmitPrimitiveBufferToGPU");
};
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
                p = (Packet *)g_pBlbHeapBase->NewTriangle();
                memcpy(p, packets[i], 20);
                ADD(p);
                break;
            case 0x28:
                p = (Packet *)g_pBlbHeapBase->NewQuad();
                memcpy(p, packets[i], 24);
                ADD(p);
                break;
            case 0x30:
                p = (Packet *)g_pBlbHeapBase->NewShadedTriangle();
                memcpy(p, packets[i], 28);
                ADD(p);
                break;
            case 0x38:
                p = (Packet *)g_pBlbHeapBase->NewShadedQuad();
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
