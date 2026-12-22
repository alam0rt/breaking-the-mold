/*
 * @symbol _vt.8Drawable       D_8001039C
 * @symbol _vt.13SpriteContext D_80010384
 * @symbol __13SpriteContexts  InitSpriteContextDefaults
 * @symbol _._13SpriteContext  FreeTextureResource
 */
#include "game.hh"

SpriteContext::~SpriteContext() {
    if (ownsAny) {
        if (ownsVram) FreeVRAMSlot(g_pBlbHeapBase, vram);
        if (clutUsed) FreeCLUTSlot(g_pBlbHeapBase, clut);
    }
}

SpriteContext::SpriteContext(s16 depthKey) : Drawable(depthKey) {
    SetColour(0x40, 0x40, 0x40);
    f37 = 0;
    f38 = 0;
    ownsAny = 0;
    d04 = 0;
    d06 = 0;
    depth = 0;
    p33 = 1;
    sx = 0x10000;
    sy = 0x10000;
    p28 = 0;
    p2A = 0;
    p2C = 0;
    ownsVram = 0;
    tpage = 0;
    p30 = 0;
    p31 = 0;
}
struct Fader : Entity {
}
;
extern "C" void EntityFadeOutTickCallback(Fader *e) {
    if (e->p78[8]) {
        if (--e->p78[8] == 0) g_pGameState->Send(3, 0, e);
    }
    if (e->p78[12]) e->p78[12] -= 2;
    e->ctx->SetColour(e->p78[12], e->p78[12], e->p78[12]);
}
