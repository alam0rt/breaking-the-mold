#ifndef PICKUP_HH
#define PICKUP_HH
#include "events.hh"
/* Anything the player collects by touching it. It hangs still, or follows the
 * path of its spawn record, and flies to its place on the HUD once taken. */
struct Pickup : Entity {
    SpawnDef *spawn; Point home; Point *points; s16 count; u16 along; /* 100, 104, 108, 10C, 10E */
    Point to, from; u8 p118[2]; u16 step;   /* 110, 114, 11A */
    u8 phase, taken, gone, p11F;            /* 11C .. 11E */
    Pickup(SpawnDef *d, u32 image, u8 flag, u8 still);
    Pickup(SpawnDef *d, u32 *images, u8 still);
    Pickup(s16 px, s16 py, u32 image, u8 flag);
    Pickup(s16 px, s16 py, u32 *images);
    ~Pickup();
    void Setup(SpawnDef *d, u8 still) asm("InitPathFollowingDecorEntity");
    void Tick() asm("DecorEntityTickWithOffscreenCheck");
    void FollowPath() asm("EntityTick_PathFollowUpdate");
    void FlyTo(s16 tx, s16 ty, u8 burst) asm("InitDecorEntityWithScreenOffset");
    /* The Super Willie shot collects things for the player with EV_TAKE. */
    s32 TouchEvent(u16 ev) {
        s32 result = 0;
        if (ev == EV_TAKE) {
            taken = 1;
            mask = 0;
            result = (s32)this;
        }
        return result;
    }
    s32 OnTouch(u16 ev, s32 arg, Entity *from) asm("EntityCollisionHandler_SpecialTrigger");
    s32 OnTouchOrEnd(u16 ev, s32 arg, Entity *from) asm("EntityCollision_FlagAndDispatch");
};
#endif
