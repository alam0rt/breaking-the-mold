/*
 * What happens to the Shriney Guard while it attacks.
 *
 * @symbol __9SlideShotssUc InitDirectionalPositionEntity
 * @symbol __11FadeOverlay CreateFadeOverlayEntity
 * @const ShrineyGuardDeathState D_800A5BF8
 * @const ShrineyGuardStartLoopingAttackState D_800A5C00
 */
#include "enemy.hh"
#include "events.hh"
struct SlideShot : Entity { u8 p100[8]; SlideShot(s16 px, s16 py, u8 left); };
struct Guard : Foe {
    u8 p10C[9], open;                       /* 115 */
    void Beaten() asm("ShrineyGuardDeathState");
    void Hurt() asm("ShrineyGuardStartLoopingAttackState");
    void LoseHeart() {
        g_pPlayerState->bossHP--;
        if (g_pPlayerState->bossHP == 0) EntitySetState(this, (TickFn)&Guard::Beaten);
        else EntitySetState(this, (TickFn)&Guard::Hurt);
    }
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("ShrineyGuardBossEventHandler");
};
s32 Guard::OnEvent(u16 ev, s32 arg, Entity *from) {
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
        if (arg == 0x400B43A0) {
            Point pos;
            s16 dx = -0x38;
            if (flipX) dx = 0x38;
            pos.x = x + dx;
            pos.y = y - 0x32;
            AddEntityToSortedRenderList(g_pGameState, new SlideShot(pos.x, pos.y, !flipX));
        } else if (arg == 0x18443181) g_pGameState->shake = 20;
        else if (arg == 0x46384180) {
            g_pGameState->canPause = 0;
            AddToZOrderList(g_pGameState, new FadeOverlay);
        }
        break;
    }
    return result;
}
