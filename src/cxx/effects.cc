/*
 * @symbol _._6Entity            DestroyEntityAndFreeMemory
 * @symbol _vt.11VRAMOverlay     D_80010B68
 * @symbol _vt.15MultiPartEntity D_80010B48
 * @symbol _._15MultiPartEntity  EntityDestructor_WithVRAMSlotFree
 */
#include "game.hh"
#include "events.hh"

#include "vram_overlay.hh"
inline VRAMOverlay::~VRAMOverlay() VRAM_OVERLAY_DTOR_BODY

struct MultiPartEntity : Entity {
    u8 p100[0x18];
    VRAMOverlay *overlay;                   /* 118 */
    u8 hit, dead;                           /* 11C, 11D */
    ~MultiPartEntity();
    void Place() asm("EntityRenderCallbackUpdateScreenPos");
    void Flush() asm("MultiPartEntityRenderTick");
};
MultiPartEntity::~MultiPartEntity() {
    RemoveFromRenderList(g_pGameState, overlay);
    delete overlay;
}

/* Reads one pixel back from VRAM and compares it with a fixed colour. */
inline u8 VRAMOverlay::HitsKeyColour() {
    u8 hit = 0;
    if (allocated) {
        VramRect r;
        u16 px[2];
        r.x = vram.x;
        r.y = vram.y;
        r.w = 1;
        r.h = 1;
        StoreImage(&r, px);
        DrawSync(0);
        hit = px[0] == 0x3C0F;
    }
    return hit;
}

extern "C" u8 CheckVRAMSlotPixelColor(VRAMOverlay *o) {
    return o->HitsKeyColour();
}

void MultiPartEntity::Flush() {
    Entity::Flush();
    hit = overlay->HitsKeyColour();
    if (dead) g_pGameState->Send(EV_GAME, 0, this);
}
