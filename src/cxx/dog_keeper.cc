/*
 * An enemy that lets out dogs.
 *
 * @symbol __6BadDogssUcUci InitBadDog
 */
#include "game.hh"
struct BadDog : Entity { u8 p100[0x18]; BadDog(s16 px, s16 py, u8 flip, u8 which, s32 scale); };
struct DogKeeper : Entity {
    u8 p100[6], hit, p107; Entity *collider; s32 p10C; u8 countdown, which; /* 106, 108, 110 */
    s32 OnEventBase(u16 ev, s32 arg, Entity *from) {
        s32 result = 0;
        switch (ev) {
        case 0x1002:
            hit = 1;
            if (from == collider) collider = 0;
            result = (s32)this;
            break;
        case 0x1001:
            hit = 1;
            break;
        case 0x1008:
            if (!collider) {
                collider = from;
                result = 1;
            }
            break;
        }
        return result;
    }
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerSpawnWalkingEnemy");
};
s32 DogKeeper::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEventBase(ev, arg, from);
    switch (ev) {
    case 2:
        if (countdown) {
            if (--countdown == 0) SetAnimationTargetFrameIndex(this, -1);
        } else EntityProcessCallbackQueue(this);
        break;
    case 1:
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
