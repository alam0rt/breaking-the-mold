/*
 * Sine and cosine for shots, the simpler states of the Phoenix Hand, the bad
 * dog and Joe-Head-Joe's balls, and the destructors of all their classes.
 *
 * @const JoeHeadJoeState_HideAndNotifyGameState D_800A5CB8
 * @const JoeHeadJoeState_IdleAfterCollision D_800A5CD8
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @symbol __6EntityPUisss     InitEntityWithSprite
 * @symbol _vt.9TimedShot      D_80011568
 * @symbol __9TimedShotssUci   InitProjectileWithTimer
 * @symbol _._9TimedShot       EntityDestroyCallback_Vt80011568
 * @symbol _vt.7Phoenix        D_800115A8
 * @symbol _._7Phoenix         GenericEntityDestroyCallback
 * @symbol _vt.9RoundBall      D_80011468
 * @symbol _._9RoundBall       DestroySoundEntity
 * @symbol _vt.9SpikyBall      D_80011448
 * @symbol _._9SpikyBall       JoeHeadJoeDestroyCallback
 * @symbol _vt.8SoftBall       D_800113C8
 * @symbol _._8SoftBall        EntityDestroyCallback_Vt800113C8
 * @symbol _vt.11FallingDrop   D_800113E8
 * @symbol _._11FallingDrop    EntityDestroyCallback_Vt800113E8
 * @symbol _vt.9SplitBall      D_80011408
 * @symbol _._9SplitBall       EntityDestroyCallback_Vt80011408
 * @symbol _vt.11SpecialBall   D_80011428
 * @symbol _._11SpecialBall    EntityDestroyCallback_Vt80011428
 * @symbol _vt.9SlideShot      D_80011488
 * @symbol _._9SlideShot       EntityDestroyCallback_Vt80011488
 * @symbol _vt.10WillieShot    D_800114A8
 * @symbol _._10WillieShot     EntityDestroyCallback_Vt800114A8
 * @symbol _vt.8FallShot       D_800114C8
 * @symbol _._8FallShot        EntityDestroyCallback_Vt800114C8
 * @symbol _vt.13HamsterShield D_800114E8
 * @symbol _._13HamsterShield  EntityDestroyCallback_Vt800114E8
 * @symbol _vt.9AimedShot      D_80011508
 * @symbol _._9AimedShot       EntityDestroyCallback_Vt80011508
 * @symbol _._6BadDog          EntityDestroyCallback_Vt800115E8
 * @symbol _vt.8Snowball       D_80011548
 * @symbol _._8Snowball        EntityDestroyCallback_Vt80011548
 * @symbol _vt.8DartShot       D_80011588
 * @symbol _._8DartShot        EntityDestroyCallback_Vt80011588
 * @symbol _vt.9PlainShot      D_800115C8
 * @symbol _._9PlainShot       EntityDestroyCallback_Vt800115C8
 * @symbol _vt.5Enemy          D_800115E8
 * @symbol _._5Enemy           EntityDestroyCallback_Vt800115E8_800556b8
 * @symbol _vt.5Plain          D_80011608
 * @symbol _._5Plain           EntityDestroyCallback_Vt80011608
 * @symbol __dl__5PlainPvUi    FreeEntityNoTeardown_80055760
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "shot.hh"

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

Phoenix::~Phoenix() { }
s32 Phoenix::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_GONE && from == target) target = 0;
    return 0;
}
s32 Phoenix::OnTurnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_GONE && from == target) target = 0;
    if (ev == EV_ANIM_END) ProcessQueue();
    return 0;
}
void Phoenix::Fly() {
    SetEntitySpriteId(this, SPR_PROJECTILE_PHOENIX_FLY, 1);
    SetEvent((EventFn)&Phoenix::OnEvent);
}
extern "C" void PhoenixHandState_Turn(Phoenix *e) {
    SetEntityFacingDirection(e, 2);
    SetEntitySpriteId(e, SPR_PROJECTILE_PHOENIX_TURN, 1);
    e->SetEvent((EventFn)&Phoenix::OnTurnEvent);
    e->SetQueued((TickFn)&Phoenix::Fly);
}
extern "C" void MoveEntityForward5px(Entity *e) { if (e->flipX) e->x -= 5; else e->x += 5; }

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
    straight = 20;
    life = (rand() & 7) + 300;
    gone = 0;
}
extern "C" s32 EntityCollision_ProcessQueueOnly(Entity *e, u16 ev) {
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(e);
    return 0;
}
extern "C" void ProjectileEnterActiveState(TimedShot *e) {
    e->straight = 0xFF;
    SetEntitySpriteId(e, 0x9C6584D2, 1);
    e->SetEvent((EventFn)&TimedShot::OnEndEvent);
    e->SetQueued((TickFn)&TimedShot::Vanish);
}
void TimedShot::Vanish() {
    ctx->visible = 0;
    pF1 = 0;
    gone = 1;
}
extern "C" void ProjectileMoveHorizontal(Entity *e) { if (e->flipX) e->x -= 5; else e->x += 5; }

extern "C" {
void BadDogState_Shot3(BadDog *e) {
    e->SetRender((TickFn)&BadDog::MovePath);
    e->SetEvent((EventFn)&BadDog::OnEndEvent);
    SetEntitySpriteId(e, SPR_BAD_DOG_SHOT_3, 1);
    e->SetQueued((TickFn)&BadDog::Idle);
}
void BadDogState_Shot1(BadDog *e) {
    e->SetRender((TickFn)&BadDog::MovePath);
    e->SetEvent((EventFn)&BadDog::OnEndEvent);
    SetEntitySpriteId(e, SPR_BAD_DOG_SHOT, 1);
    e->SetQueued((TickFn)&BadDog::Idle);
}
void BadDogState_Shot2(BadDog *e) {
    e->SetRender((TickFn)&BadDog::MovePath);
    e->SetEvent((EventFn)&BadDog::OnEndEvent);
    SetEntitySpriteId(e, SPR_BAD_DOG_SHOT_2, 1);
    e->SetQueued((TickFn)&BadDog::Idle);
}
void BadDogState_Bite(BadDog *e) {
    e->SetRender((TickFn)&BadDog::Chase);
    e->SetEvent((EventFn)&BadDog::OnEndEvent);
    SetEntitySpriteId(e, SPR_BAD_DOG_BITE, 1);
    e->SetQueued((TickFn)&BadDog::Idle);
}
}

RoundBall::~RoundBall() { StopSPUVoice(voice); voice = -1; }
void RoundBall::Tick() {
    Update();
    if (CollisionCheckWrapper(this, 2, EV_HURT, 1)) EntitySetState(this, (TickFn)&RoundBall::Hide);
}
extern "C" s32 JoeHeadJoeEventHandler(Entity *e, u16 ev) {
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(e);
    return 0;
}
extern "C" void JoeHeadJoeBallRegularInitState(RoundBall *e) {
    SetEntitySpriteId(e, SPR_BOSS_JOEHEAD_EYEBALLS, 1);
    e->SetEvent((EventFn)&RoundBall::OnEndEvent);
    e->SetTick((TickFn)&RoundBall::Tick);
    e->SetQueued((TickFn)&RoundBall::Roll);
}
extern "C" void JoeHeadJoeBallStopSound(RoundBall *e) {
    StopSPUVoice(e->voice);
    e->voice = -1;
}
extern "C" void JoeHeadJoeState_EnterCollisionState(RoundBall *e) {
    SetEntitySpriteId(e, SPR_BOSS_JOEHEAD_EYEBALLS_FALL, 1);
    e->SetEvent((EventFn)&RoundBall::OnEndEvent);
    e->SetTick((TickFn)&RoundBall::Tick);
    e->SetQueued((TickFn)&RoundBall::Hide);
}

SpikyBall::~SpikyBall() { StopSPUVoice(voice); voice = -1; }

extern "C" void JoeHeadJoeUpdatePosition(SpikyBall *e) { if (e->flipX) e->x += e->speed; else e->x -= e->speed; }
extern "C" void JoeHeadJoeTickWithCollision(Entity *e) {
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EV_HURT, 2);
}
extern "C" s32 JoeHeadJoeEventHandler2(Entity *e, u16 ev) {
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(e);
    return 0;
}
s32 SpecialBall::OnHitEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) ProcessQueue();
    if (ev == EV_STOMPED) EntitySetState(this, (TickFn)&SpecialBall::Burst);
    return 0;
}
extern "C" void JoeHeadJoeState_CollisionTick(SpecialBall *e) {
    e->SetTick((TickFn)&SpecialBall::Tick);
    e->SetEvent((EventFn)&SpecialBall::OnHitEvent);
    SetEntitySpriteId(e, SPR_OBJECT_BUBBLE_BOUNCE_RISE, 1);
    e->SetQueued((TickFn)&SpecialBall::Burst);
}
void SpecialBall::Burst() {
    SetTick((TickFn)&SpecialBall::PlainTick);
    SetEvent((EventFn)&SpecialBall::OnEndEvent);
    SetEntitySpriteId(this, SPR_OBJECT_BUBBLE_BOUNCE_BURST, 1);
    SetQueued((TickFn)&SpecialBall::Gone);
}
extern "C" void JoeHeadJoeApplyGravity(SplitBall *e) {
    e->vy += 0x2000;
    if (e->vy > 0x40000) e->vy = 0x40000;
    s32 at = (e->y << 16) + e->yf + e->vy;
    e->y = at >> 16;
    e->yf = at;
}
extern "C" void JoeHeadJoeApplyGravitySlow(SplitBall *e) {
    s32 at = (e->y << 16) + e->yf;
    e->vy += 0x1000;
    at += e->vy;
    e->y = at >> 16;
    e->yf = at;
}

Enemy::~Enemy() { }
SoftBall::~SoftBall() { }
FallingDrop::~FallingDrop() { }
SplitBall::~SplitBall() { }
SpecialBall::~SpecialBall() { }
SlideShot::~SlideShot() { }
WillieShot::~WillieShot() { }
FallShot::~FallShot() { }
HamsterShield::~HamsterShield() { }
AimedShot::~AimedShot() { }
BadDog::~BadDog() { }
Snowball::~Snowball() { }
TimedShot::~TimedShot() { }
DartShot::~DartShot() { }
PlainShot::~PlainShot() { }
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
