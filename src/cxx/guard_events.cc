/*
 * What happens to the Shriney Guard while it attacks.
 *
 * @symbol __9SlideShotssUc InitDirectionalPositionEntity
 * @symbol __11FadeOverlay  CreateFadeOverlayEntity
 * @const ShrineyGuardDeathState D_800A5BF8
 * @const ShrineyGuardStartLoopingAttackState D_800A5C00
 */
#include "enemy.hh"
#include "events.hh"
#include "boss.hh"
#include "shot.hh"
#include "cues.hh"
s32 ShrineyGuard::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_SHOT:
        if (open) LoseHeart();
        if (from == attacker) attacker = 0;
        result = (s32)this;
        break;
    case EV_STOMPED:
        if (open) LoseHeart();
        break;
    case EV_CLAIM:
        if (!attacker) {
            attacker = from;
            result = 1;
        }
        break;
    case EV_ANIM_CUE:
        if (arg == CUE_GUARD_SHOOT) {
            Point pos;
            s16 dx = -0x38;
            if (flipX) dx = 0x38;
            pos.x = x + dx;
            pos.y = y - 0x32;
            g_pGameState->Add(new SlideShot(pos.x, pos.y, !flipX));
        } else if (arg == CUE_THUMP) g_pGameState->shake = 20;
        else if (arg == CUE_FADE_OUT) {
            g_pGameState->canPause = 0;
            g_pGameState->AddTicking(new FadeOverlay);
        }
        break;
    }
    return result;
}
