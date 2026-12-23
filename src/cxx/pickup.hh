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
    u8 phase, taken, gone;                  /* 11C .. 11E */
    Pickup(SpawnDef *d, u32 image, u8 flag, u8 still);
    Pickup(SpawnDef *d, u32 *images, u8 still);
    Pickup(s16 px, s16 py, u32 image, u8 flag);
    Pickup(s16 px, s16 py, u32 *images);
    void Setup(SpawnDef *d, u8 still);
    void Tick();
    void FollowPath();
    void FlyTo(s16 tx, s16 ty, u8 burst);
    void Fly();
    void Sparkle();
    void TakeZoneColour();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from);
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
    void Tick();
};
/* Drawn as a ring instead of a sprite. */
struct HaloPickup : Pickup {
    Star *ring; u8 done;                    /* 120, 124 */
    HaloPickup(SpawnDef *d);
    ~HaloPickup();
    void Tick();
    void Place();
    void Flush();
};
struct YellowBird : Pickup {
    YellowBird(SpawnDef *d);
    void Tick();
};
/* One clayball. A hundred make an extra life. */
struct ClayPickup : Pickup {
    ClayPickup(SpawnDef *d);
    void Tick();
};
/* Stands on the ground, and is already reached if the player last restarted
 * here. Armed again once the player has left it. */
struct CheckpointFlag : Pickup {
    u8 reached, armed;                      /* 120 */
    CheckpointFlag(SpawnDef *d);
    void Tick();
    void Unchecked();
    void Checked();
    void CheckFirst();
    void CheckAgain();
};
struct ExtraLife : Pickup {
    ExtraLife(SpawnDef *d);
    void Tick();
};
struct PhoenixHand : Pickup {
    PhoenixHand(SpawnDef *d);
    void Tick();
};
struct PhartHead : Pickup {
    Pickup *body;                           /* 120 */
    PhartHead(SpawnDef *d);
    void Tick();
};
struct UniverseEnema : Pickup {
    UniverseEnema(SpawnDef *d);
    void Tick();
};
struct Shrink : Pickup {
    Shrink(SpawnDef *d);
    void Tick();
};
struct Grow : Pickup {
    Grow(SpawnDef *d);
    void Tick();
};
struct Icon1970 : Pickup {
    Icon1970(SpawnDef *d);
    void Tick();
};
struct SwirlyQ : Pickup {
    SwirlyQ(SpawnDef *d);
    void Tick();
};
struct SuperWillie : Pickup {
    SuperWillie(SpawnDef *d);
    void Tick();
};
/* Waits a random time between blinks. */
struct Hamster : Pickup {
    u8 timer;                               /* 120 */
    Hamster(SpawnDef *d);
    void Tick();
    void Blink();
    void Wait();
};
/* Hurts to touch, but bursts when jumped on and leaves what its spawn record
 * names. */
struct PresentBall : Pickup {
    PresentBall(SpawnDef *d);
    void Tick();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from);
    void Burst();
    void Open();
    void Vanish();
};
/* What a present ball holds by default: five clayballs. */
struct FiveClay : Pickup {
    FiveClay(s16 px, s16 py);
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
};
#endif
