/*
 * What Klogg says and does when things happen near them.
 *
 * @symbol __8ParticleUiG5PointUcisUc InitParticleEntity
 * @const KloggDefeatState D_800A5C60
 * @const KloggState_Hit D_800A5C68
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "boss.hh"
#include "cues.hh"
extern "C" {
extern u32 kloggSoundsA[] asm("D_8009BB84"), kloggSoundsB[] asm("D_8009BB90"), kloggHitSounds[] asm("D_8009BB9C");
}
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
            move = 0;
        }
        if (g_pPlayerState->bossHP == 0) SetState((TickFn)&Klogg::Dying);
        else SetState((TickFn)&Klogg::Hit);
        Particle *burst = new Particle(SPR_FX_EXPLODE_NORMAL, pos, flipX, baseScaleX, 0x3D4, 0);
        burst->ctx->SetBlend(1);
        g_pGameState->Add(burst);
        result = (s32)this;
        break;
    }
    case 0x1019:
        if (!quiet) {
            if (arg == 1) Play(FX_BOSS_KLOGG_KLAY_DIE);
            else PlaySoundEffect(ANY(kloggHitSounds), 0xA0, 0);
            quiet = 180;
        }
        break;
    case EV_ANIM_CUE:
        switch (arg) {
        case CUE_KLOGG_TALK:
            if (!quiet) {
                Play(ANY(kloggSoundsA));
                quiet = 180;
            }
            break;
        case CUE_KLOGG_MUTTER:
            if (!quiet && !(rand() & 3)) {
                Play(ANY(kloggSoundsB));
                quiet = 180;
            }
            break;
        }
        break;
    }
    return result;
}
