#include "game.hh"

/* The palette-group fields of GameState (the function name is a wrong guess). */
struct PaletteGroups { u8 p00[0x110]; EntityBase **list; u8 count; };

extern "C" {
void RemoveFromZOrderList(PaletteGroups *z) {
    for (s16 i = 0; i < z->count; i++) delete z->list[i];
    if (z->list) {
        FreeFromHeap(g_pBlbHeapBase, z->list, 0, 0);
        z->list = 0;
        z->count = 0;
    }
}
}
