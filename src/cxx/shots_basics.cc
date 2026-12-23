/*
 * Sine and cosine for shots, the simpler states of the Phoenix Hand, the bad
 * dog and Joe-Head-Joe's balls, and the destructors of all their classes.
 *
 * @const JoeHeadJoeState_HideAndNotifyGameState D_800A5CB8
 * @const JoeHeadJoeState_IdleAfterCollision D_800A5CD8
 * @symbol _._6Entity               DestroyEntityAndFreeMemory
 * @symbol __6EntityPUisss          InitEntityWithSprite
 * @symbol _vt.9TimedShot           D_80011568
 * @symbol __9TimedShotssUci        InitProjectileWithTimer
 * @symbol _._9TimedShot            EntityDestroyCallback_Vt80011568
 * @symbol _vt.11PhoenixHand        D_800115A8
 * @symbol _._11PhoenixHand         GenericEntityDestroyCallback
 * @symbol _vt.11RollingBall        D_80011468
 * @symbol _._11RollingBall         DestroySoundEntity
 * @symbol _vt.9SpikyBall           D_80011448
 * @symbol _._9SpikyBall            JoeHeadJoeDestroyCallback
 * @symbol _vt.6Shot01              D_800113C8
 * @symbol _._6Shot01               EntityDestroyCallback_Vt800113C8
 * @symbol _vt.6Shot02              D_800113E8
 * @symbol _._6Shot02               EntityDestroyCallback_Vt800113E8
 * @symbol _vt.6Shot03              D_80011408
 * @symbol _._6Shot03               EntityDestroyCallback_Vt80011408
 * @symbol _vt.6Shot04              D_80011428
 * @symbol _._6Shot04               EntityDestroyCallback_Vt80011428
 * @symbol _vt.6Shot05              D_80011488
 * @symbol _._6Shot05               EntityDestroyCallback_Vt80011488
 * @symbol _vt.6Shot06              D_800114A8
 * @symbol _._6Shot06               EntityDestroyCallback_Vt800114A8
 * @symbol _vt.6Shot07              D_800114C8
 * @symbol _._6Shot07               EntityDestroyCallback_Vt800114C8
 * @symbol _vt.6Shot08              D_800114E8
 * @symbol _._6Shot08               EntityDestroyCallback_Vt800114E8
 * @symbol _vt.6Shot09              D_80011508
 * @symbol _._6Shot09               EntityDestroyCallback_Vt80011508
 * @symbol _vt.6Shot10              D_800115E8
 * @symbol _._6Shot10               EntityDestroyCallback_Vt800115E8
 * @symbol _vt.6Shot11              D_80011548
 * @symbol _._6Shot11               EntityDestroyCallback_Vt80011548
 * @symbol _vt.6Shot13              D_80011588
 * @symbol _._6Shot13               EntityDestroyCallback_Vt80011588
 * @symbol _vt.6Shot14              D_800115C8
 * @symbol _._6Shot14               EntityDestroyCallback_Vt800115C8
 * @symbol _vt.6Shot15              D_800115E8
 * @symbol _._6Shot15               EntityDestroyCallback_Vt800115E8_800556b8
 * @symbol _vt.5Plain               D_80011608
 * @symbol _._5Plain                EntityDestroyCallback_Vt80011608
 * @symbol __dl__5PlainPvUi         FreeEntityNoTeardown_80055760
 */
#include "game.hh"
#include "Game/entity_events.h"
#include "asset_names.hh"

extern "C" {
extern u8 quarterSine[] asm("D_8009C09C");
extern u32 timedShotSprites[] asm("D_8009BBFC");
s32 csqrt(s32 x);

/* A full turn is 256; the result is in 1/256. */
s16 func_8004F098(u8 a) {
    u8 neg = 0;
    if (a >= 0x80) { a -= 0x80; neg = 1; }
    s16 r;
    if (a == 0x40) r = 0x100;
    else if (a < 0x40) r = quarterSine[a];
    else r = quarterSine[0x80 - a];
    if (neg) r = -r;
    return r;
}
s16 func_8004F114(u8 a) { return func_8004F098(a + 0x40); }
s32 CalculateVectorMagnitude(s16 x, s16 y) { return (csqrt((x * x + y * y) << 12) << 4) >> 16; }
void EntityMoveHorizontalByFacing(Entity *e) { if (e->flipX) e->x -= 10; else e->x += 10; }
}

/* A bird that flies at an enemy. */
struct PhoenixHand : Entity {
    u8 p100[8]; Entity *target;             /* 108 */
    ~PhoenixHand();
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEvent_ClearTargetOnDestroy");
    s32 OnTurnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandler_TokenReleaseAndQueueTick");
    void Fly() asm("PhoenixHandState_Fly");
};
PhoenixHand::~PhoenixHand() { }
s32 PhoenixHand::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EVT_TOKEN_RELEASE && from == target) target = 0;
    return 0;
}
s32 PhoenixHand::OnTurnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EVT_TOKEN_RELEASE && from == target) target = 0;
    if (ev == EVT_ANIM_END) ProcessQueue();
    return 0;
}
void PhoenixHand::Fly() {
    SetEntitySpriteId(this, SPR_PROJECTILE_PHOENIX_FLY, 1);
    SetEvent((EventFn)&PhoenixHand::OnEvent);
}
extern "C" void PhoenixHandState_Turn(PhoenixHand *e) {
    SetEntityFacingDirection(e, 2);
    SetEntitySpriteId(e, SPR_PROJECTILE_PHOENIX_TURN, 1);
    e->SetEvent((EventFn)&PhoenixHand::OnTurnEvent);
    e->SetQueued((TickFn)&PhoenixHand::Fly);
}
extern "C" void MoveEntityForward5px(Entity *e) { if (e->flipX) e->x -= 5; else e->x += 5; }

struct TimedShot : Entity {
    u8 angle, p101; s16 speed; u8 turns, p105; u16 life; u8 gone; /* 100 .. 108 */
    TimedShot(s16 px, s16 py, u8 a, s32 scale);
    ~TimedShot();
    void Move() asm("HomingProjectileTick");
    void Tick() asm("EntityTick_CollisionWithTimerTransition");
    s32 OnEnd(u16 ev, s32 arg, Entity *from) asm("EntityCollision_ProcessQueueOnly");
    void Vanish() asm("ProjectileDeactivate");
};
TimedShot::TimedShot(s16 px, s16 py, u8 a, s32 s) : Entity(timedShotSprites, 0x3C8, px, py) {
    SetRender((TickFn)&TimedShot::Move);
    SetTick((TickFn)&TimedShot::Tick);
    if (s != 0x10000) {
        baseScaleX = s; baseScaleY = s;
        scaleX = s; scaleY = s;
        SetXform(&Entity::ScaleX);
        SetYform(&Entity::ScaleY);
    }
    ctx->SetBlend(1);
    speed = 2;
    angle = a;
    turns = 20;
    life = (rand() & 7) + 300;
    gone = 0;
}
extern "C" s32 EntityCollision_ProcessQueueOnly(Entity *e, u16 ev) {
    if (ev == EVT_ANIM_END) EntityProcessCallbackQueue(e);
    return 0;
}
extern "C" void ProjectileEnterActiveState(TimedShot *e) {
    e->turns = 0xFF;
    SetEntitySpriteId(e, 0x9C6584D2, 1);
    e->SetEvent((EventFn)&TimedShot::OnEnd);
    e->SetQueued((TickFn)&TimedShot::Vanish);
}
void TimedShot::Vanish() {
    ctx->visible = 0;
    pF1 = 0;
    gone = 1;
}
extern "C" void ProjectileMoveHorizontal(Entity *e) { if (e->flipX) e->x -= 5; else e->x += 5; }

struct BadDog : Entity {
    void Step() asm("ApplyAnimationPositionOffsets");
    void Chase() asm("HomingMissileTrackTarget");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerIdle");
    void Idle() asm("BadDogState_Idle");
};
extern "C" {
void BadDogState_Shot3(BadDog *e) {
    e->SetRender((TickFn)&BadDog::Step);
    e->SetEvent((EventFn)&BadDog::OnEvent);
    SetEntitySpriteId(e, SPR_BAD_DOG_SHOT_3, 1);
    e->SetQueued((TickFn)&BadDog::Idle);
}
void BadDogState_Shot1(BadDog *e) {
    e->SetRender((TickFn)&BadDog::Step);
    e->SetEvent((EventFn)&BadDog::OnEvent);
    SetEntitySpriteId(e, SPR_BAD_DOG_SHOT, 1);
    e->SetQueued((TickFn)&BadDog::Idle);
}
void BadDogState_Shot2(BadDog *e) {
    e->SetRender((TickFn)&BadDog::Step);
    e->SetEvent((EventFn)&BadDog::OnEvent);
    SetEntitySpriteId(e, SPR_BAD_DOG_SHOT_2, 1);
    e->SetQueued((TickFn)&BadDog::Idle);
}
void BadDogState_Bite(BadDog *e) {
    e->SetRender((TickFn)&BadDog::Chase);
    e->SetEvent((EventFn)&BadDog::OnEvent);
    SetEntitySpriteId(e, SPR_BAD_DOG_BITE, 1);
    e->SetQueued((TickFn)&BadDog::Idle);
}
}

/* Joe-Head-Joe's plain ball; the sound plays while it rolls. */
struct RollingBall : Entity {
    s32 sound;                              /* 100 */
    ~RollingBall();
    void Tick() asm("EntityCollisionStateChange");
    s32 OnEnd(u16 ev, s32 arg, Entity *from) asm("JoeHeadJoeEventHandler");
    void Roll() asm("JoeHeadJoeBallStartRolling");
    void Hide() asm("JoeHeadJoeState_HideAndNotifyGameState");
};
RollingBall::~RollingBall() { StopSPUVoice(sound); sound = -1; }
void RollingBall::Tick() {
    Update();
    if (CollisionCheckWrapper(this, 2, EVT_DAMAGE, 1)) EntitySetState(this, (TickFn)&RollingBall::Hide);
}
extern "C" s32 JoeHeadJoeEventHandler(Entity *e, u16 ev) {
    if (ev == EVT_ANIM_END) EntityProcessCallbackQueue(e);
    return 0;
}
extern "C" void JoeHeadJoeBallRegularInitState(RollingBall *e) {
    SetEntitySpriteId(e, SPR_BOSS_JOEHEAD_EYEBALLS, 1);
    e->SetEvent((EventFn)&RollingBall::OnEnd);
    e->SetTick((TickFn)&RollingBall::Tick);
    e->SetQueued((TickFn)&RollingBall::Roll);
}
extern "C" void JoeHeadJoeBallStopSound(RollingBall *e) {
    StopSPUVoice(e->sound);
    e->sound = -1;
}
extern "C" void JoeHeadJoeState_EnterCollisionState(RollingBall *e) {
    SetEntitySpriteId(e, SPR_BOSS_JOEHEAD_EYEBALLS_FALL, 1);
    e->SetEvent((EventFn)&RollingBall::OnEnd);
    e->SetTick((TickFn)&RollingBall::Tick);
    e->SetQueued((TickFn)&RollingBall::Hide);
}

struct SpikyBall : Entity { u8 speed, p101[3]; s32 sound; ~SpikyBall(); }; /* 100, 104 */
SpikyBall::~SpikyBall() { StopSPUVoice(sound); sound = -1; }

struct BubbleBall : Entity {
    void Tick() asm("JoeHeadJoeTickWithCollision");
    void Update() asm("EntityUpdateCallback");
    s32 OnHit(u16 ev, s32 arg, Entity *from) asm("JoeHeadJoeEventWithStateTransition");
    s32 OnEnd(u16 ev, s32 arg, Entity *from) asm("JoeHeadJoeEventHandler2");
    void Burst() asm("JoeHeadJoeState_IdleAfterCollision");
    void Gone() asm("JoeHeadJoeClearChildFlag");
};
struct Falling : Entity { s32 vy; };        /* 100 */
extern "C" void JoeHeadJoeUpdatePosition(SpikyBall *e) { if (e->flipX) e->x += e->speed; else e->x -= e->speed; }
extern "C" void JoeHeadJoeTickWithCollision(Entity *e) {
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EVT_DAMAGE, 2);
}
extern "C" s32 JoeHeadJoeEventHandler2(Entity *e, u16 ev) {
    if (ev == EVT_ANIM_END) EntityProcessCallbackQueue(e);
    return 0;
}
s32 BubbleBall::OnHit(u16 ev, s32 arg, Entity *from) {
    if (ev == EVT_ANIM_END) ProcessQueue();
    if (ev == EVT_SET_READY) EntitySetState(this, (TickFn)&BubbleBall::Burst);
    return 0;
}
extern "C" void JoeHeadJoeState_CollisionTick(BubbleBall *e) {
    e->SetTick((TickFn)&BubbleBall::Tick);
    e->SetEvent((EventFn)&BubbleBall::OnHit);
    SetEntitySpriteId(e, SPR_OBJECT_BUBBLE_BOUNCE_RISE, 1);
    e->SetQueued((TickFn)&BubbleBall::Burst);
}
void BubbleBall::Burst() {
    SetTick((TickFn)&BubbleBall::Update);
    SetEvent((EventFn)&BubbleBall::OnEnd);
    SetEntitySpriteId(this, SPR_OBJECT_BUBBLE_BOUNCE_BURST, 1);
    SetQueued((TickFn)&BubbleBall::Gone);
}
extern "C" void JoeHeadJoeApplyGravity(Falling *e) {
    e->vy += 0x2000;
    if (e->vy > 0x40000) e->vy = 0x40000;
    s32 at = (e->y << 16) + e->yf + e->vy;
    e->y = at >> 16;
    e->yf = at;
}
extern "C" void JoeHeadJoeApplyGravitySlow(Falling *e) {
    s32 at = (e->y << 16) + e->yf;
    e->vy += 0x1000;
    at += e->vy;
    e->y = at >> 16;
    e->yf = at;
}

/* One class per vtable; which is which is not known for all of them. */
struct Shot01 : Entity { ~Shot01(); };
struct Shot02 : Entity { ~Shot02(); };
struct Shot03 : Entity { ~Shot03(); };
struct Shot04 : Entity { ~Shot04(); };
struct Shot05 : Entity { ~Shot05(); };
struct Shot06 : Entity { ~Shot06(); };
struct Shot07 : Entity { ~Shot07(); };
struct Shot08 : Entity { ~Shot08(); };
struct Shot09 : Entity { ~Shot09(); };
struct Shot10 : Entity { ~Shot10(); };
struct Shot11 : Entity { ~Shot11(); };
struct Shot13 : Entity { ~Shot13(); };
struct Shot14 : Entity { ~Shot14(); };
struct Shot15 : Entity { ~Shot15(); };
Shot01::~Shot01() { }
Shot02::~Shot02() { }
Shot03::~Shot03() { }
Shot04::~Shot04() { }
Shot05::~Shot05() { }
Shot06::~Shot06() { }
Shot07::~Shot07() { }
Shot08::~Shot08() { }
Shot09::~Shot09() { }
Shot10::~Shot10() { }
Shot11::~Shot11() { }
TimedShot::~TimedShot() { }
Shot13::~Shot13() { }
Shot14::~Shot14() { }
Shot15::~Shot15() { }
extern "C" void NopStub_8005571c(void) { }
extern "C" void NopStub_80055724(void) { }

/* EntityBase with its delete operator called, not inlined. */
struct Plain {
    u8 p00[0x18];
    void operator delete(void *p, unsigned n);
    virtual ~Plain();
};
Plain::~Plain() { }
void Plain::operator delete(void *p, unsigned n) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }
