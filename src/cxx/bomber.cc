/*
 * An enemy that drops something, then sends a shot out to each side of it.
 *
 * @symbol __8ParticleUiG5PointUcisUc InitParticleEntity
 * @symbol __8SoftBallssUc            InitEntity_ScaledSprite2
 */
#include "enemy.hh"
#include "asset_names.hh"
#include "events.hh"
#include "shot.hh"
#include "cues.hh"
s32 HoverRobot::OnShootEvent(u16 ev, s32 arg, Entity *from) {
    Point pos;
    if (ev == EV_SHOT) {
        if (g_pGameState->freezeWorld) {
            hit = 1;
            if (from == attacker) attacker = 0;
        } else {
            pos.x = from->x;
            pos.y = from->y;
            Particle *puff = new Particle(SPR_OBJECT_RICOCHET_1, pos, flipX, baseScaleX, 0x3D4, 0);
            puff->ctx->SetBlend(1);
            g_pGameState->Add(puff);
        }
        return (s32)this;
    }
    if (ev == EV_ANIM_CUE) {
        if (arg == CUE_LET_GO) {
            pos.x = x;
            pos.y = y;
            Particle *puff = new Particle(SPR_FX_ROBOT_SHOOT, pos, flipX, baseScaleX, 0x3D4, 0);
            puff->ctx->SetBlend(1);
            puff->SetFlipX(1);
            g_pGameState->Add(puff);
            dropped.x = x;
            dropped.y = y;
        } else if (arg == CUE_DROP_BALLS) {
            g_pGameState->Add(new SoftBall(dropped.x, dropped.y, 1));
            g_pGameState->Add(new SoftBall(dropped.x, dropped.y, 0));
        }
    }
    return 0;
}
