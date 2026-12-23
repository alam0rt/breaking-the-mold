/*
 * What Klogg says and does when things happen near them.
 *
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 * @const KloggDefeatState D_800A5C60
 * @const KloggState_Hit D_800A5C68
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
extern "C" {
void PlaySoundEffect(u32 id, s32 pan, s32 a);
extern u32 D_8009BB84[], D_8009BB90[], D_8009BB9C[];
}
struct Klogg : Entity {
    SpawnDef *spawn; s16 p104; u8 type, p107; s32 p108; u8 stage, p10D[3]; s32 voice; u8 p114[2]; u16 quiet; /* 100 .. 116 */
    void Defeat() asm("KloggDefeatState");
    void Hit() asm("KloggState_Hit");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("KloggEventHandler");
};
#define ANY(t) t[(u8)(rand() % 3)]
s32 Klogg::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_SHOT: {
        Point pos;
        pos.x = from->x;
        pos.y = from->y;
        g_pPlayerState->bossHP--;
        if (stage < 4) {
            stage++;
            p107 = 0;
        }
        if (g_pPlayerState->bossHP == 0) EntitySetState(this, (TickFn)&Klogg::Defeat);
        else EntitySetState(this, (TickFn)&Klogg::Hit);
        Particle *burst = new Particle(SPR_FX_EXPLODE_NORMAL, pos, flipX, baseScaleX, 0x3D4, 0);
        burst->ctx->SetBlend(1);
        AddEntityToSortedRenderList(g_pGameState, burst);
        result = (s32)this;
        break;
    }
    case 0x1019:
        if (!quiet) {
            if (arg == 1) PlayEntityPositionSound(this, FX_BOSS_KLOGG_KLAY_DIE);
            else PlaySoundEffect(ANY(D_8009BB9C), 0xA0, 0);
            quiet = 180;
        }
        break;
    case EV_ANIM_CUE:
        switch (arg) {
        case 0x308B4800:
            if (!quiet) {
                PlayEntityPositionSound(this, ANY(D_8009BB84));
                quiet = 180;
            }
            break;
        case 0x24825800:
            if (!quiet && !(rand() & 3)) {
                PlayEntityPositionSound(this, ANY(D_8009BB90));
                quiet = 180;
            }
            break;
        }
        break;
    }
    return result;
}
