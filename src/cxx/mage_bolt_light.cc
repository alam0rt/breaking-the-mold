/*
 * The light around the Monkey Mage's lightning.
 */
#include "game.hh"
#include "events.hh"
struct ScreenSize { u16 w, h; };
#define SCREEN ((ScreenSize *)g_pBlbHeapBase)
struct BoltLight : Entity {
    u8 p100, done, left, p103; Entity *owner; s32 p108; u8 fading, p10D; /* 101, 104, 10C */
    void Tick() asm("MonkeyMageLightningLightTickCallback");
};
static inline s16 Lower(s16 a, s16 b) { return b > a ? a : b; }
void BoltLight::Tick() {
    s16 at = 0;
    s32 sum = g_pGameState->camY + SCREEN->h;
    s16 low = sum;
    Entity *o = owner;
    if (o) {
        s32 nx = o->X() + 16;
        at = o->y;
        x = nx;
    }
    y = Lower(at, low);
    baseScaleX -= 0x800;
    if (!fading && left < 12) {
        if (owner) owner->Send(EV_LIGHT, 0, this);
        SetAnimationTargetFrameIndex(this, 1);
        fading = 1;
        p10D = 1;
    }
    if (left && --left == 0) EntityProcessCallbackQueue(this);
    EntityUpdateCallback(this);
    if (done) g_pGameState->Send(EV_GAME, 0, this);
}
