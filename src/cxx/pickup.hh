/*
 * Everything the player collects.
 */
#ifndef PICKUP_HH
#define PICKUP_HH
#include "game.hh"
#include "events.hh"
#include "cues.hh"
struct Star;

/* Anything the player collects by touching it. It hangs still, or follows the
 * path of its spawn record, and flies to its place on the HUD once taken. */
struct Pickup : Entity {
    SpawnDef *spawn; Point home; Point *points; s16 count, along; /* 100, 104, 108, 10C, 10E */
    Point to, from; u8 right, down; u16 step; /* 110, 114, 118, 11A */
    u8 phase, taken, gone, p11F;            /* 11C .. 11E */
    Pickup(SpawnDef *d, u32 image, u8 flag, u8 still);
    Pickup(SpawnDef *d, u32 *images, u8 still);
    Pickup(s16 px, s16 py, u32 image, u8 flag);
    Pickup(s16 px, s16 py, u32 *images);
    void Setup(SpawnDef *d, u8 still) asm("InitPathFollowingDecorEntity");
    void Tick() asm("DecorEntityTickWithOffscreenCheck");
    void PlainTick() asm("EntityUpdateCallback");
    void FollowPath() asm("EntityTick_PathFollowUpdate");
    void FlyTo(s16 tx, s16 ty, u8 burst) asm("InitDecorEntityWithScreenOffset");
    void Fly() asm("EntityTick_EasedMovementInterpolation");
    void Sparkle() asm("SpawnDecorParticleEffect");
    void TakeZoneColour() asm("UpdateDecorEntityTriggerColors");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityCollisionHandler_SpecialTrigger");
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from) asm("EntityCollision_FlagAndDispatch");
    /* The Super Willie shot collects things for the player with EV_TAKE. */
    s32 TakeEvent(u16 ev) {
        s32 result = 0;
        if (ev == EV_TAKE) {
            taken = 1;
            mask = 0;
            result = (s32)this;
        }
        return result;
    }
    void FreeSpawn() {
        if (spawn) {
            spawn->flags &= ~1;
            spawn = 0;
        }
    }
};

struct GreenBullet : Pickup {
    GreenBullet(SpawnDef *d);
    void Tick() asm("CollectibleGreenBulletsTickCallback");
};
/* Drawn as a ring instead of a sprite. */
struct HaloPickup : Pickup {
    Star *ring; u8 done;                    /* 120, 124 */
    HaloPickup(SpawnDef *d);
    ~HaloPickup();
    void Tick() asm("HaloPickup_Tick");
    void Place() asm("EntityRenderWithScaledPosition");
    void Flush() asm("HaloPickup_Flush");
};
struct YellowBird : Pickup {
    YellowBird(SpawnDef *d);
    void Tick() asm("CollectibleYellowBirdTickCallback");
};
/* One clayball. A hundred make an extra life. */
struct ClayPickup : Pickup {
    ClayPickup(SpawnDef *d);
    void Tick() asm("CollectibleClaySingleTickCallback");
};
/* Stands on the ground, and is already reached if the player last restarted
 * here. Armed again once the player has left it. */
struct CheckpointFlag : Pickup {
    u8 reached, armed;                      /* 120 */
    CheckpointFlag(SpawnDef *d);
    void Tick() asm("CheckpointFlag_Tick");
    void Unchecked() asm("CheckpointFlagState_Unchecked");
    void Checked() asm("CheckpointFlagState_Checked");
    void CheckFirst() asm("CheckpointFlagState_CheckFirst");
    void CheckAgain() asm("CheckpointFlagState_CheckAgain");
};
struct ExtraLife : Pickup {
    ExtraLife(SpawnDef *d);
    void Tick() asm("CollectibleExtraLifeTickCallback");
};
struct PhoenixHand : Pickup {
    PhoenixHand(SpawnDef *d);
    void Tick() asm("CollectiblePhoenixHandTickCallback");
};
struct PhartHead : Pickup {
    Pickup *body;                           /* 120 */
    PhartHead(SpawnDef *d);
    void Tick() asm("CollectiblePhartHeadTickCallback");
};
struct UniverseEnema : Pickup {
    UniverseEnema(SpawnDef *d);
    void Tick() asm("CollectibleUniverseEnemaTickCallback");
};
struct Shrink : Pickup {
    Shrink(SpawnDef *d);
    void Tick() asm("CollectibleShrinkTickCallback");
};
struct Grow : Pickup {
    Grow(SpawnDef *d);
    void Tick() asm("CollectibleGrowTickCallback");
};
struct Icon1970 : Pickup {
    Icon1970(SpawnDef *d);
    void Tick() asm("Collectible1970IconTickCallback");
};
struct SwirlyQ : Pickup {
    SwirlyQ(SpawnDef *d);
    void Tick() asm("CollectibleSwirlyQTickCallback");
};
struct SuperWillie : Pickup {
    SuperWillie(SpawnDef *d);
    void Tick() asm("CollectibleSuperWillieTickCallback");
};
/* Waits a random time between blinks. */
struct Hamster : Pickup {
    u8 timer;                               /* 120 */
    Hamster(SpawnDef *d);
    void Tick() asm("CollectibleHamsterTickCallback");
    void Blink() asm("DecorStartWithRandomTimer");
    void Wait() asm("DecorSetRandomTimer");
};
/* Hurts to touch, but bursts when jumped on and leaves what its spawn record
 * names. */
struct PresentBall : Pickup {
    PresentBall(SpawnDef *d);
    void Tick() asm("DecorEntityTickWithCollision");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("DecorEntityCollisionHandler");
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from) asm("DecorEntityCollisionHandlerExt");
    void Burst() asm("DecorPlaySoundAndAnimate");
    void Open() asm("SpawnEntityOrTriggerZone");
    void Vanish() asm("DecorEntityDestroyWithParticles");
};
/* What a present ball holds by default: five clayballs. */
struct FiveClay : Pickup {
    FiveClay(s16 px, s16 py);
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("FiveClay_OnEvent");
};
#endif
