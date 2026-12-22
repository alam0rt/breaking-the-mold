/*
 * @symbol _._6Entity            DestroyEntityAndFreeMemory
 * @symbol _vt.11VRAMOverlay     D_80010B68
 * @symbol _vt.15MultiPartEntity D_80010B48
 * @symbol _._15MultiPartEntity  EntityDestructor_WithVRAMSlotFree
 */
#include "game.hh"

#include "vram_overlay.hh"
inline VRAMOverlay::~VRAMOverlay() VRAM_OVERLAY_DTOR_BODY

struct MultiPartEntity : Entity {
    u8 p100[0x18];
    VRAMOverlay *overlay;                   /* 118 */
    u8 hit, dead;                           /* 11C, 11D */
    ~MultiPartEntity();
};
MultiPartEntity::~MultiPartEntity() {
    RemoveFromRenderList(g_pGameState, overlay);
    delete overlay;
}

extern "C" void UploadEntityTextureIfDirty(Entity *e);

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

extern "C" {
u8 CheckVRAMSlotPixelColor(VRAMOverlay *o) {
    return o->HitsKeyColour();
}

void MultiPartEntityRenderTick(MultiPartEntity *e) {
    UploadEntityTextureIfDirty(e);
    e->hit = e->overlay->HitsKeyColour();
    if (e->dead) g_pGameState->Send(3, 0, e);
}
}

/* Built straight on Placed: it has no animated sprite, only a countdown. */
struct FadingPart : Placed { u8 p78[8], frames, p81[3], brightness; }; /* 80, 84 */
extern "C" void EntityFadeOutTickCallback(FadingPart *e) {
    if (e->frames) {
        if (--e->frames == 0) g_pGameState->Send(3, 0, (Entity *)e);
    }
    if (e->brightness) e->brightness -= 2;
    e->ctx->SetColour(e->brightness, e->brightness, e->brightness);
}
