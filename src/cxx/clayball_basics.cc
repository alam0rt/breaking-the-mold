/*
 * Path followers: their indicator, their fall, the switch-operated kind, and
 * the kind that makes a noise as it rolls.
 *
 * @symbol __6EntityUisssUc         InitEntitySprite
 * @symbol _._6Entity               DestroyEntityAndFreeMemory
 * @symbol _vt.10EntityBase         D_80011708
 * @symbol _vt.8PathBase            D_800116E8
 * @symbol _vt.10SwitchBall         D_80011648
 * @symbol __10SwitchBallP9BallSpawnUiUc InitClayballWithSwitchBlock
 * @symbol _vt.9NoisyBall           D_80011628
 * @symbol _._9NoisyBall            ShrineyGuardDestroyWithSoundCleanup
 * @symbol _vt.5PathA               D_800116E8
 * @symbol _._5PathA                EntityDestroyCallback_Vt800116E8
 * @symbol _vt.5PathB               D_800116E8
 * @symbol _._5PathB                EntityDestroyCallback_Vt800116E8_800594a0
 * @symbol _vt.5PathC               D_800116E8
 * @symbol _._5PathC                EntityDestroyCallback_Vt800116E8_80059504
 * @symbol _vt.5PathD               D_800116E8
 * @symbol _._5PathD                EntityDestroyCallback_Vt800116E8_80059568
 * @symbol _vt.5PathE               D_800116E8
 * @symbol _._5PathE                EntityDestroyCallback_Vt800116E8_800595cc
 * @symbol _vt.5Plain               D_80011708
 * @symbol _._5Plain                EntityDestroy_SmallClayballHelper
 * @symbol __dl__5PlainPvUi         FreeEntityNoTeardown_80059674
 * @const ClayballState_DestroyWithDebris D_800A5CF0
 * @const ShrineyGuardDeactivateWithSound D_800A5CF8
 */
#include "game.hh"
#include "Game/entity_events.h"

struct BallSpawn { u8 p00[8]; s16 x, y; u16 way; u8 p0E[7], channel; }; /* 08 .. 0C, 15 */
struct PathBase : Entity {
    BallSpawn *spawn;                       /* 100 */
    u8 p104[0xD], touches, p112[2];         /* 111 */
    s32 damage;                             /* 114 */
    u8 p118[2], look, p11B[9];              /* 11A */
    void Setup(u16 way, u8 a, u8 b) asm("GenericSpriteEntityInitCallback");
    PathBase(BallSpawn *s, u32 image, u8 flags) : Entity(image, 0x3C0, s->x, s->y - 1, 0) {
        spawn = s;
        Setup(s->way, flags, 0);
    }
    ~PathBase() { }
};
struct Indicator : PathBase {
    u8 wait, p125[0xB];                     /* 124 */
    Entity *sign;                           /* 130 */
    u16 timer;                              /* 134 */
    void Burst() asm("ClayballState_DestroyWithDebris");
    void Quiet() asm("ShrineyGuardDeactivateWithSound");
    void WaitTick() asm("ClayballIndicatorWaitTick");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("ClayballIndicatorEventHandler");
};
struct Faller : PathBase { s32 p124; u16 fall; }; /* 128 */

extern "C" void GenericSpriteEntityTickCallback(Entity *e);
extern "C" void UpdateChildEntityOffset(Entity *e);

extern "C" void EntityCheckTriggerZone(PathBase *e) {
    u32 zone;
    s32 arg;
    u8 r, g, b;
    if (!e->spawn) return;
    if (!CheckTriggerZoneCollision(g_pGameState, e->spawn->x, e->spawn->y, &zone, &arg)) return;
    if (!HandleGenericTriggerZone(g_pGameState, zone, &r, &g, &b)) return;
    e->ctx->SetColour(r, g, b);
}
void Indicator::WaitTick() {
    if (wait && --wait == 0) EntitySetState(this, (TickFn)&Indicator::Burst);
    GenericSpriteEntityTickCallback(this);
    UpdateChildEntityOffset(this);
}
extern "C" void ClayballIndicatorTimerTick(Indicator *e) {
    if (e->timer && --e->timer == 0) EntitySetState(e, (TickFn)&Indicator::Quiet);
    EntityUpdateCallback(e);
}
extern "C" void ClayballState_HideIndicatorAndWait(Indicator *e) {
    e->wait = 30;
    SetAnimationTargetFrameIndex(e->sign, -1);
    e->SetTick((TickFn)&Indicator::WaitTick);
    e->SetEvent((EventFn)&Indicator::OnEvent);
}
extern "C" void ClayballIndicatorState_Wait(Indicator *e) {
    e->SetTick((TickFn)&Indicator::WaitTick);
    e->SetEvent((EventFn)&Indicator::OnEvent);
}
extern "C" void PathFollowerTickWithCollision(PathBase *e) {
    EntityUpdateCallback(e);
    if (e->touches) CollisionCheckWrapper(e, 2, EVT_ENEMY_HIT_BOUNDS, e->damage);
}
extern "C" void PathFollowerApplyFallVelocity(Faller *e) {
    e->y = e->y + e->fall;
    e->fall = e->fall + 1;
}

/* Appears when its channel is signalled. */
struct SwitchBall : PathBase {
    Entity *rider;                          /* 124 */
    Entity *carrier;                        /* 128 */
    SwitchBall(BallSpawn *s, u32 image, u8 flags);
    ~SwitchBall();
};
extern "C" {
void ClayballResetState(SwitchBall *e);
void ClayballSpawnSwitchBlock(SwitchBall *e);
}
SwitchBall::SwitchBall(BallSpawn *s, u32 image, u8 flags) : PathBase(s, image, flags) {
    look = 0;
    rider = 0;
    ClayballResetState(this);
}
extern "C" s32 ClayballSpawnOnSignalHandler(SwitchBall *e, u16 ev, s32 arg, Entity *from) {
    if (ev == EVT_SIGNAL_FIRE && arg == e->spawn->channel) {
        e->carrier = from;
        ClayballSpawnSwitchBlock(e);
    }
    return 0;
}
struct NoisyBall : PathBase { s32 p124, roll, hit; ~NoisyBall(); }; /* 128, 12C */
NoisyBall::~NoisyBall() {
    StopSPUVoice(roll);
    roll = -1;
    StopSPUVoice(hit);
    hit = -1;
}
struct PathA : Entity { ~PathA(); };
PathA::~PathA() { }
struct PathB : Entity { ~PathB(); };
PathB::~PathB() { }
struct PathC : Entity { ~PathC(); };
PathC::~PathC() { }
struct PathD : Entity { ~PathD(); };
PathD::~PathD() { }
struct PathE : Entity { ~PathE(); };
PathE::~PathE() { }
extern "C" {
void func_80059630(void) { }
void func_80059638(void) { }
}

/* EntityBase with its delete operator called, not inlined. */
struct Plain {
    u8 p00[0x18];
    void operator delete(void *p, unsigned n);
    virtual ~Plain();
};
Plain::~Plain() { }
void Plain::operator delete(void *p, unsigned n) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }
