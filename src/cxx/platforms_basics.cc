/*
 * The small birds that run and fly about, and two enemies' animation sequences.
 *
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @symbol _vt.10EntityBase    D_80011248
 * @symbol _vt.9NoisyBird      D_800111E8
 * @symbol _vt.8BirdBase       D_80011228
 * @symbol _._9NoisyBird       SoundEntityDestroyCallback
 * @symbol _vt.7BirdOne        D_80011228
 * @symbol _._7BirdOne         EnemyDestroyCallback_0x80011228
 * @symbol _vt.7BirdTwo        D_80011228
 * @symbol _._7BirdTwo         EntityDestroyCallback_Vt80011228
 * @symbol _vt.5Plain          D_80011248
 * @symbol _._5Plain           EntityDestroyCallback_Vt80011248
 * @symbol __dl__5PlainPvUi    FreeEntityNoTeardown_80046d28
 */
#include "game.hh"
#include "Game/entity_events.h"
#include "asset_names.hh"

struct Bird : Entity {
    u8 p100[0x10], delay, p111[7];          /* 110 */
    s32 voice;                              /* 118 */
    void Tick() asm("CollectibleScaledTickCallback");
    void Walk() asm("EntityGroundSnapMovementCallback");
    void Fly() asm("FlyingBirdState_Fly");
    s32 OnWalk(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWalk");
    s32 OnIdle(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerIdle");
    s32 OnTimedWalk(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWalkWithTimer");
};
extern u32 revealSequence7[] asm("D_8009B7A4");
extern u32 revealSequence13[] asm("D_8009B7DC");
extern "C" s16 CalcEntityYFromTileHeight(Entity *e, u8 tile, s16 x, s16 y);
extern "C" void ApplyAnimationPositionOffsets(Entity *e);
extern "C" void StartAnimationSequence(Entity *e, u32 *states, s16 count);
extern "C" void CollectibleTickFinnMode(Entity *e);
extern "C" void SmallBirdState_Run(Bird *e);

s32 Bird::OnTimedWalk(u16 ev, s32 arg, Entity *from) {
    s32 result = OnWalk(ev, arg, from);
    if (ev == EVT_ANIM_END && delay && --delay == 0) ProcessQueue();
    return result;
}
void Bird::Walk() {
    ApplyAnimationPositionOffsets(this);
    u8 tile = EntityApplyMovementCallbacks(this, x, y - 7);
    if (tile && tile < 0x3C) y = CalcEntityYFromTileHeight(this, tile, x, y - 7);
    else {
        tile = EntityApplyMovementCallbacks(this, x, y + 2);
        if (tile && tile < 0x3C) y = CalcEntityYFromTileHeight(this, tile, x, y + 2);
    }
}
extern "C" void SmallBirdState_Idle(Bird *e) {
    e->SetRender(0);
    e->SetTick((TickFn)&Bird::Tick);
    e->SetEvent((EventFn)&Bird::OnIdle);
    SetEntitySpriteId(e, SPR_SMALL_BIRD_RUN_IDLE_01, 1);
}
extern "C" void SmallBirdState_RunDelay1(Bird *e) {
    e->delay = 1;
    SmallBirdState_Run(e);
}
extern "C" void SmallBirdState_RunDelay2(Bird *e) {
    e->delay = 2;
    SmallBirdState_Run(e);
}
extern "C" void SmallBirdState_RunDelay3(Bird *e) {
    e->delay = 3;
    SmallBirdState_Run(e);
}
extern "C" void SmallBirdState_Run(Bird *e) {
    e->SetRender((TickFn)&Bird::Walk);
    e->SetTick((TickFn)&Bird::Tick);
    e->SetEvent((EventFn)&Bird::OnTimedWalk);
    SetEntitySpriteId(e, SPR_SMALL_BIRD_RUN_01, 1);
}
extern "C" void StartAnimSequence7Frames(Entity *e) { StartAnimationSequence(e, revealSequence7, 7); }
extern "C" void StartAnimSequence13Frames(Entity *e) { StartAnimationSequence(e, revealSequence13, 13); }
struct BirdBase : Entity { u8 p100[0x18]; ~BirdBase() { } };
struct NoisyBird : BirdBase { s32 voice; ~NoisyBird(); }; /* 118 */
NoisyBird::~NoisyBird() { StopSPUVoice(voice); }
extern "C" void FinnModeCollectibleTickCallback(Bird *e) {
    UpdateEntitySoundPanning(e, e->voice);
    CollectibleTickFinnMode(e);
}
void Bird::Fly() {
    SetEvent((EventFn)&Bird::OnWalk);
    SetEntitySpriteId(this, SPR_SMALL_BIRD_FLY_01, 1);
}
extern "C" void FlyingBirdState_Turn(Bird *e) {
    SetEntityFacingDirection(e, 2);
    e->SetEvent((EventFn)&Bird::OnIdle);
    SetEntitySpriteId(e, SPR_SMALL_BIRD_FLY_TURN_01, 1);
    e->SetQueued((TickFn)&Bird::Fly);
}
struct BirdOne : Entity { ~BirdOne(); };
BirdOne::~BirdOne() { }
struct BirdTwo : Entity { ~BirdTwo(); };
BirdTwo::~BirdTwo() { }
extern "C" {
void NopStub_80046ce4(void) { }
void NopStub_80046cec(void) { }
}

/* EntityBase with its delete operator called, not inlined. */
struct Plain {
    u8 p00[0x18];
    void operator delete(void *p, unsigned n);
    virtual ~Plain();
};
Plain::~Plain() { }
void Plain::operator delete(void *p, unsigned n) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }
