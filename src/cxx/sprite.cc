/*
 * @symbol _vt.13SpriteContext D_80010384
 * @symbol _._13SpriteContext  FreeTextureResource
 */
#include "game.hh"

SpriteContext::~SpriteContext() {
    if (ownsAny) {
        if (ownsVram) FreeVRAMSlot(g_pBlbHeapBase, vram);
        if (clutUsed) FreeCLUTSlot(g_pBlbHeapBase, clut);
    }
}
