/*
 * Per-frame functions, event handlers and destructors of the placed objects:
 * fire balls, fire walls, timed and scaled platforms, bubbles, teleporters.
 *
 * @const EntityShowAndActivate D_800A5AE8
 * @const HazardActiveState D_800A5B08
 * @const BounceClay_DestroyingState D_800A5B10
 * @symbol __6EntityUisssUc         InitEntitySprite
 * @symbol _._6Entity               DestroyEntityAndFreeMemory
 * @symbol _vt.10EntityBase         D_800111C8
 * @symbol __8FireBallP8SpawnDef    InitFireBall
 * @symbol _vt.7Indexed             D_80011068
 * @symbol _._7Indexed              EntityDestroyCallback_Vt80011068
 * @symbol _vt.13TeleporterOut      D_80011088
 * @symbol _._13TeleporterOut       EntityDestroyCallback_Vt80011088
 * @symbol _vt.12TeleporterIn       D_800110A8
 * @symbol _._12TeleporterIn        EntityDestroyCallback_Vt800110A8
 * @symbol _vt.11SwitchBlock        D_800110E8
 * @symbol _._11SwitchBlock         EntityDestroyCallback_Vt800110E8
 * @symbol _vt.8FireWall            D_80011108
 * @symbol _._8FireWall             EntityDestroyCallback_Vt80011108
 * @symbol _vt.6Bubble              D_80011128
 * @symbol _._6Bubble               EntityDestroyCallback_Vt80011128
 * @symbol _vt.13TimedPlatform      D_80011148
 * @symbol _._13TimedPlatform       EntityDestroyCallback_Vt80011148
 * @symbol _vt.14ScaledPlatform     D_80011168
 * @symbol _._14ScaledPlatform      EntityDestroyCallback_Vt80011168
 * @symbol _vt.8FireBall            D_80011188
 * @symbol _._8FireBall             EntityDestroyCallback_Vt80011188
 * @symbol _vt.10Checkpoint         D_800111A8
 * @symbol _._10Checkpoint          DestroyEntityWithChildRemoval
 * @symbol _vt.12SoundEmitter       D_80011048
 * @symbol _._12SoundEmitter        SoundEmitterDestroyCallback
 * @symbol _vt.8FreeOnly            D_800110C8
 * @symbol _._8FreeOnly             EntityDestroyCallback_Vt800111C8
 * @symbol _vt.5Plain               D_800111C8
 * @symbol _._5Plain                EntityDestroyCallback_Vt800111C8_80045e80
 * @symbol __dl__5PlainPvUi         FreeEntityNoTeardown_80045eb4
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"

extern "C" {
u8 IsEntityOffScreen_EntityLoop(GameState *gs, void *def);
void RemoveEntityFromAllLists(GameState *gs, Entity *e);
void SetAnimationLoopFrame(Entity *e, s32 event);
void InterpolateTimedPathPosition(u16 *time, Point *out, u8 *path, s16 duration, s32 unused);
}

/* Once the object and its place in the level are both off the screen, let the
   level spawn it again and ask the game to remove it. */
#define REMOVE_OFFSCREEN(e) { \
    s32 off = 0; \
    if ((e)->def && IsEntityOffScreen(e)) off = IsEntityOffScreen_EntityLoop(g_pGameState, (e)->def) != 0; \
    if (off) { \
        (e)->def->flags &= 0xFE; \
        (e)->def = 0; \
        g_pGameState->Send(EV_GAME, 0, e); \
    } \
}

struct FireBall : Entity {
    SpawnDef *def;                          /* 100 */
    FireBall(SpawnDef *d);
    ~FireBall();
    void Wait() asm("EntityTimedStateSwitchTick");
    void Burn() asm("EntityUpdateWithCollisionOffscreen");
};
struct ScaledPlatform : Entity {
    u32 *sprites; u8 loops, p105[3]; SpawnDef *def; /* 100, 104, 108 */
    ~ScaledPlatform();
    void WaitTick() asm("EntityConditionalActivateTick");
    void HurtTick() asm("EntityUpdateWithCollisionSpawnCheck");
    s32 OnEnd(u16 ev, s32 arg, Entity *from) asm("EntitySimpleEventPassthrough_V2");
    void Hide() asm("EntityHideAndDisable");
    void Show() asm("EntityShowAndActivate");
};
struct TimedPlatform : Entity {
    u8 shown, expired, p102[2]; SpawnDef *def; /* 100, 104 */
    ~TimedPlatform();
    void Tick() asm("PlatformTimerTickCallback");
};
struct Bubble : Entity {
    SpawnDef *def; Point origin; u8 *path; s16 duration; u16 time, timer; /* 100 .. 110 */
    ~Bubble();
    void Tick() asm("EntityTick_CollisionWithCleanup");
    void TimerTick() asm("HazardTimerTickCallback");
    s32 OnHit(u16 ev, s32 arg, Entity *from) asm("HazardEventHandler_0x1001");
    s32 OnEnd(u16 ev, s32 arg, Entity *from) asm("EntityEventPassthrough_Event2");
    void Burst() asm("BounceClay_DestroyingState");
    void Hide() asm("BounceClay_HiddenState");
    void Rise() asm("HazardActiveState");
};
struct FireWall : Entity {
    SpawnDef *def; u8 timer;                /* 100, 104 */
    ~FireWall();
    void Tick() asm("TimedEntityTickCallback");
    void Show() asm("InitSwitchActivatedState");
    void HurtTick() asm("EntityUpdateWithCollisionWrapper");
    void Drift() asm("EntityIncrementWorldX");
};
struct Checkpoint : Entity { SpawnDef *def; Entity *child; ~Checkpoint(); };
Checkpoint::~Checkpoint() {
    RemoveEntityFromAllLists(g_pGameState, child);
    child = 0;
}

FireBall::FireBall(SpawnDef *d) : Entity(SPR_OBJECT_FIRE_BALL, 0x3CA, d->x, d->y - 1, 0) {
    allocSize = 0x384;
    def = d;
    SetTick((TickFn)&FireBall::Wait);
    SetEntitySpriteId(this, SPR_OBJECT_FIRE_BALL, 1);
    SetAnimationTargetFrameIndex(this, 0);
    EntitySetRenderFlags(this, 0);
    ctx->visible = 0;
    ctx->SetBlend(1);
    SetupEntityScaleCallbacks(this);
    mask = 0;
    p70 = 0;
}

extern "C" {
void CheckAndDisableChildEntityOffscreen(FireBall *e);
void CheckAndDisableSpawnDataOffscreen(ScaledPlatform *e);
void CheckAndDisableSpawnRefOffscreen(TimedPlatform *e);
void EntityOffScreenChildCleanup(Bubble *e);
void EntityUpdateWithCollisionWrapper(Entity *e);

/* Flares up every 80 frames. */
void EntityTimedStateSwitchTick(FireBall *e) {
    EntityUpdateCallback(e);
    if ((g_pGameState->frame + e->def->group) % 80 < 2) {
        e->ctx->visible = 1;
        e->SetTick((TickFn)&FireBall::Burn);
        SetEntitySpriteId(e, SPR_OBJECT_FIRE_BALL, 1);
    }
    CheckAndDisableChildEntityOffscreen(e);
}
void EntityUpdateWithCollisionOffscreen(FireBall *e) {
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EV_HURT, 1);
    CheckAndDisableChildEntityOffscreen(e);
}
void CheckAndDisableChildEntityOffscreen(FireBall *e) REMOVE_OFFSCREEN(e)

void EntityConditionalActivateTick(ScaledPlatform *e) {
    if ((g_pGameState->frame & 0x7F) == e->def->group) EntitySetState(e, (TickFn)&ScaledPlatform::Show);
    EntityUpdateCallback(e);
    CheckAndDisableSpawnDataOffscreen(e);
}
void EntityUpdateWithSpawnDataCheck(ScaledPlatform *e) {
    EntityUpdateCallback(e);
    CheckAndDisableSpawnDataOffscreen(e);
}
void EntityUpdateWithCollisionSpawnCheck(ScaledPlatform *e) {
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EV_HURT, 1);
    CheckAndDisableSpawnDataOffscreen(e);
}
void CheckAndDisableSpawnDataOffscreen(ScaledPlatform *e) REMOVE_OFFSCREEN(e)

s32 EntitySimpleEventPassthrough_V2(Entity *e, u16 ev) {
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(e);
    return 0;
}
s32 EntityEventTimerCountdownWithGameState(ScaledPlatform *e, u16 ev) {
    if (ev == EV_ANIM_END) {
        if (--e->loops == 0) EntityProcessCallbackQueue(e);
        else if (e->def->type == 0x22 || e->def->type == 0x23 || e->def->type == 0x24) g_pGameState->shake = 0x14;
    }
    return 0;
}
void EntityHideAndDisable(ScaledPlatform *e) {
    e->ctx->visible = 0;
    EntitySetRenderFlags(e, 0);
    e->SetTick((TickFn)&ScaledPlatform::WaitTick);
    e->SetEvent(0);
}
void InitPlatformEntityState(ScaledPlatform *e) {
    e->SetTick((TickFn)&ScaledPlatform::HurtTick);
    e->SetEvent((EventFn)&ScaledPlatform::OnEnd);
    SetEntitySpriteId(e, e->sprites[1], 1);
    SetAnimationLoopFrame(e, 0x20140828);
    e->SetQueued((TickFn)&ScaledPlatform::Hide);
}

void PlatformCollisionTickCallback(TimedPlatform *e) {
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EV_HURT, 1);
    CheckAndDisableSpawnRefOffscreen(e);
}
void CheckAndDisableSpawnRefOffscreen(TimedPlatform *e) REMOVE_OFFSCREEN(e)
void PlatformHideAndDisable(TimedPlatform *e) {
    e->ctx->visible = 0;
    EntitySetRenderFlags(e, 0);
    e->SetTick((TickFn)&TimedPlatform::Tick);
    e->SetEvent(0);
}

void EntityOffScreenChildCleanup(Bubble *e);
void EntityTick_CollisionWithCleanup(Bubble *e) {
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EV_HURT, 2);
    EntityOffScreenChildCleanup(e);
}
void HazardTimerTickCallback(Bubble *e) {
    EntityUpdateCallback(e);
    EntityOffScreenChildCleanup(e);
    if (e->timer && --e->timer == 0) EntitySetState(e, (TickFn)&Bubble::Rise);
}
void EntityOffScreenChildCleanup(Bubble *e) REMOVE_OFFSCREEN(e)
s32 HazardEventHandler_0x1001(Bubble *e, u16 ev) {
    if (ev == EV_STOMPED) EntitySetState(e, (TickFn)&Bubble::Burst);
    return 0;
}
s32 HazardEventHandler_0x1001_V2(Bubble *e, u16 ev) {
    if (ev == EV_STOMPED) EntitySetState(e, (TickFn)&Bubble::Burst);
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(e);
    return 0;
}
s32 EntityEventPassthrough_Event2(Entity *e, u16 ev) {
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(e);
    return 0;
}
void EntityPathMovementUpdate(Bubble *e) {
    Point at;
    e->time++;
    InterpolateTimedPathPosition(&e->time, &at, e->path, e->duration, 8);
    e->x = e->origin.x + at.x;
    e->y = e->origin.y + at.y;
}
void BounceClay_IdleState(Bubble *e) {
    e->SetTick((TickFn)&Bubble::Tick);
    e->SetEvent((EventFn)&Bubble::OnHit);
    SetEntitySpriteId(e, SPR_OBJECT_BUBBLE_BOUNCE_IDLE, 1);
}
void BounceClay_DestroyingState(Bubble *e) {
    e->timer = 300;
    e->SetTick((TickFn)&Bubble::TimerTick);
    e->SetEvent((EventFn)&Bubble::OnEnd);
    SetEntitySpriteId(e, SPR_OBJECT_BUBBLE_BOUNCE_BURST, 1);
    e->SetQueued((TickFn)&Bubble::Hide);
}
void BounceClay_HiddenState(Bubble *e) {
    e->SetEvent(0);
    e->SetTick((TickFn)&Bubble::TimerTick);
    SetEntitySpriteId(e, SPR_OBJECT_BUBBLE_BOUNCE_REGENERATE, 1);
    SetAnimationTargetFrameIndex(e, 0);
    EntitySetRenderFlags(e, 0);
    e->ctx->visible = 0;
}

void TimedEntityTickCallback(FireWall *e) {
    if (e->timer && --e->timer == 0) EntityProcessCallbackQueue(e);
    EntityUpdateCallback(e);
}
void TimedEntityTickCallbackWithCollision(FireWall *e) {
    if (e->timer && --e->timer == 0) EntityProcessCallbackQueue(e);
    EntityUpdateWithCollisionWrapper(e);
}
void EntityUpdateWithCollisionWrapper(Entity *e) {
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EV_HURT, 1);
}
s32 SwitchEventHandler_SetGameFlag(FireWall *e, u16 ev) {
    if (ev == EV_ANIM_END && (e->def->type == 0x22 || e->def->type == 0x23 || e->def->type == 0x24)) g_pGameState->shake = 0x14;
    return 0;
}
void EntityIncrementWorldX(Entity *e) { e->x++; }
void EntityHideWithTimer(FireWall *e) {
    e->timer = 30;
    e->ctx->visible = 0;
    EntitySetRenderFlags(e, 0);
    e->SetTick((TickFn)&FireWall::Tick);
    e->SetEvent(0);
    e->SetQueued((TickFn)&FireWall::Show);
}
void InitSwitchMovingState(FireWall *e) {
    e->SetTick((TickFn)&FireWall::HurtTick);
    e->SetRender((TickFn)&FireWall::Drift);
}
s32 TeleporterEventPassthrough_Event2(Entity *e, u16 ev) {
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(e);
    return 0;
}
void EntityOffscreenParentCleanupTick(FireBall *e) {
    REMOVE_OFFSCREEN(e)
    EntityUpdateCallback(e);
}
}

/* The destructors, in the order the original compiler wrote them. */
struct SoundEmitter : EntityBase { void *def; s32 voice; ~SoundEmitter(); }; /* 1C, 20 */
SoundEmitter::~SoundEmitter() { StopSPUVoice(voice); }
struct Indexed : Entity { ~Indexed(); };
struct TeleporterOut : Entity { ~TeleporterOut(); };
struct TeleporterIn : Entity { ~TeleporterIn(); };
struct FreeOnly : EntityBase { ~FreeOnly(); };
struct SwitchBlock : Entity { ~SwitchBlock(); };
Indexed::~Indexed() { }
TeleporterOut::~TeleporterOut() { }
TeleporterIn::~TeleporterIn() { }
FreeOnly::~FreeOnly() { }
SwitchBlock::~SwitchBlock() { }
FireWall::~FireWall() { }
Bubble::~Bubble() { }
TimedPlatform::~TimedPlatform() { }
ScaledPlatform::~ScaledPlatform() { }
FireBall::~FireBall() { }
extern "C" void NopStub_80045e70(void) { }
extern "C" void NopStub_80045e78(void) { }

/* EntityBase with its delete operator called, not inlined. */
struct Plain {
    u8 p00[0x18];
    void operator delete(void *p, unsigned n);
    virtual ~Plain();
};
Plain::~Plain() { }
void Plain::operator delete(void *p, unsigned n) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }
