/*
 * An enemy that lets out dogs.
 *
 * @symbol __6BadDogssUcUci InitBadDog
 */
#include "game.hh"
#include "events.hh"
#include "enemy.hh"
struct BadDog : Entity { u8 p100[0x18]; BadDog(s16 px, s16 py, u8 flip, u8 which, s32 scale); };
struct DogKeeper : Foe {
    HARM_FIELDS
    u8 countdown, which;                    /* 110 */
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerSpawnWalkingEnemy");
};
s32 DogKeeper::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev, from);
    switch (ev) {
    case EV_ANIM_END:
        if (countdown) {
            if (--countdown == 0) SetAnimationTargetFrameIndex(this, -1);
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
