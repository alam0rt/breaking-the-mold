/* @const DecorPlaySoundAndAnimate D_800A59D8 */
#include "game.hh"

extern "C" void DecorEntityTickWithOffscreenCheck(Entity *e);
extern "C" void SpawnDecorParticleEffect(Entity *e);
extern "C" void SpawnEntityOrTriggerZone(Entity *e);

struct Pickup : Entity {
    u8 p100[0x1D], taken;                   /* 11D */
    void PlaySoundAndAnimate() asm("DecorPlaySoundAndAnimate");

    s32 OnEventBase(u16 ev, s32 arg, Entity *from) {
        s32 result = 0;
        if (ev == 0x1016) {
            taken = 1;
            mask = 0;
            result = (s32)this;
        }
        return result;
    }
    s32 OnEvent(u16 ev, s32 arg, Entity *from) {
        s32 result = OnEventBase(ev, arg, from);
        switch (ev) {
        case 0x1001:
            EntitySetState(this, (TickFn)&Pickup::PlaySoundAndAnimate);
            break;
        case 1:
            if (arg == 0x10022814) SpawnEntityOrTriggerZone(this);
            break;
        }
        return result;
    }
};

extern "C" {
void CollectibleYellowBirdTickCallback(Pickup *e) {
    DecorEntityTickWithOffscreenCheck(e);
    if (e->taken || CheckEntityBoxCollision(e, 2)) {
        g_pPlayerState->powerups |= 2;
        g_pGameState->Send(3, 0, e);
        SpawnDecorParticleEffect(e);
        PlayEntityPositionSound(e, 0x6082C120);
    }
}
s32 DecorEntityCollisionHandler(Pickup *e, u16 ev, s32 arg, Entity *from) {
    return e->OnEvent(ev, arg, from);
}
s32 DecorEntityCollisionHandlerExt(Pickup *e, u16 ev, s32 arg, Entity *from) {
    s32 result = e->OnEvent(ev, arg, from);
    if (ev == 2) EntityProcessCallbackQueue(e);
    return result;
}
void DecorEntityDestroyWithParticles(Entity *e) {
    g_pGameState->Send(3, 0, e);
    SpawnDecorParticleEffect(e);
}
}
