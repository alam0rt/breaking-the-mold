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
    ~MultiPartEntity();
};
MultiPartEntity::~MultiPartEntity() {
    RemoveFromRenderList(g_pGameState, overlay);
    delete overlay;
}
