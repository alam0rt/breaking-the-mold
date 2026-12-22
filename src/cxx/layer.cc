/*
 * @symbol _vt.10EntityBase  g_EntityVtable_Destroyed
 * @symbol _vt.11MenuGraphic D_8001048C
 * @symbol _._11MenuGraphic  MenuEntityDestroyCallback
 */
#include "game.hh"

struct MenuGraphic : EntityBase {
    void *pixels, *clutData;                /* 1C, 20 */
    s32 p24;
    u8 clut[0x10];                          /* 28 */
    ~MenuGraphic();
};

MenuGraphic::~MenuGraphic() {
    FreeCLUTSlot(g_pBlbHeapBase, clut);
    if (pixels) FreeFromHeap(g_pBlbHeapBase, pixels, 0, 0);
    if (clutData) FreeFromHeap(g_pBlbHeapBase, clutData, 0, 0);
}
