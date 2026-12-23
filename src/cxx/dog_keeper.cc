/*
 * The Head Shooter throws bad dogs.
 *
 * @symbol __6BadDogssUcUci InitBadDog
 */
#include "game.hh"
#include "events.hh"
#include "enemy.hh"
#include "shot.hh"
s32 HeadShooter::OnThrowEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev, from);
    switch (ev) {
    case EV_ANIM_END:
        if (shots) {
            if (--shots == 0) SetAnimationTargetFrameIndex(this, -1);
        } else EntityProcessCallbackQueue(this);
        break;
    case EV_ANIM_CUE:
        if (arg == 0x7048025C) {
            Point pos;
            pos.x = x - 0x23;
            pos.y = y - 0x14;
            AddEntityToSortedRenderList(g_pGameState, new BadDog(ToWorldX(pos.x), ToWorldY(pos.y), !flipX, which, baseScaleX));
            if (++which >= 3) which = 0;
        }
        break;
    }
    return result;
}
