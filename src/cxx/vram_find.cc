/*
 * Finding room in video memory for a picture.
 */
#include "screen.hh"
static inline s32 Cells(s32 v) { return (v + 15) / 16; }
u8 Screen::TakeTexture(VramRect *r, u8 depth, s16 w, s16 h) {
    Point at;
    if (depth == 0) r->w = (((w + 1) >> 2) + 1) & ~1;
    else if (depth == 1) r->w = (((w + 1) >> 1) + 1) & ~1;
    else r->w = (w + 1) & ~1;
    r->h = h;
    u8 across = Cells(r->w * 2);
    u8 down = Cells(h);
    u8 found = TakeColumns(&at, across, down);
    if (!found) {
        found = TakeAligned(&at, across, down, depth);
        if (!found) {
            u8 most = WidestSlot();
            for (u8 n = across + 1; n <= most && !found; n++) found = TakeColumns(&at, n, down);
        }
    }
    if (found) {
        r->x = (u16)this->w + (u16)at.x * 8;
        r->y = (u16)at.y * 16 + 256;
        return 1;
    }
    return 0;
}
