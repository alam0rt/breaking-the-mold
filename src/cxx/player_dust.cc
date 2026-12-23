/*
 * Dust and splashes the player's animations ask for by name.
 */
#include "game.hh"
extern "C" void SpawnPlayerColoredParticle(Player *p, u32 id);
struct DustPlayer : Player {
    s32 OnBase(u16 ev, s32 arg, Entity *from) asm("PlayerEntityEventHandler");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_AnimFrameParticleHandler");
};
#define DUST (*(Entity **)((u8 *)this + 0x1A0))
#define DUST_SIDE (((u8 *)this)[0x1A4])
s32 DustPlayer::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnBase(ev, arg, from);
    if (ev == 2) EntityProcessCallbackQueue(this);
    switch (ev) {
    case 0x1009:
        if (from == DUST) DUST = 0;
        return result;
    case 1:
        switch ((u32)arg) {
        case 0x11022025:
            DUST_SIDE = 0;
            SpawnPlayerColoredParticle(this, 0x54608016);
            return result;
        case 0x1020AC7D:
            DUST_SIDE = 0;
            SpawnPlayerColoredParticle(this, 0x4260C8B5);
            return result;
        case 0x70032814:
            DUST_SIDE = 0;
            if (PlainScaleY() != 0x10000) {
                DUST_SIDE = 2;
                if (scaleX == 0xC000) {
                    s32 step = ((u16)y + 2) & 3;
                    if (step == 1 || step == 2) DUST_SIDE = 3;
                }
            }
            SpawnPlayerColoredParticle(this, 0x5838CC16);
            return result;
        case 0x1002A434:
            DUST_SIDE = 0;
            SpawnPlayerColoredParticle(this, 0xD167C005);
            DUST->ctx->SetBlend(1);
            return result;
        case 0x20833814:
            DUST_SIDE = 0;
            SpawnPlayerColoredParticle(this, 0x91A9D01D);
            DUST->ctx->SetBlend(1);
            return result;
        }
        break;
    }
    return result;
}
