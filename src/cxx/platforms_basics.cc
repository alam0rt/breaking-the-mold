/*
 * The small birds that run and fly about, and two enemies' animation sequences.
 *
 * @symbol _._6Entity       DestroyEntityAndFreeMemory
 * @symbol _vt.10EntityBase D_80011248
 * @symbol _vt.10FlyingBird D_800111E8
 * @symbol _._10FlyingBird  SoundEntityDestroyCallback
 * @symbol _._9SmallBird    EnemyDestroyCallback_0x80011228
 * @symbol _vt.5Enemy       D_80011228
 * @symbol _._5Enemy        EntityDestroyCallback_Vt80011228
 * @symbol _vt.5Plain       D_80011248
 * @symbol _._5Plain        EntityDestroyCallback_Vt80011248
 * @symbol __dl__5PlainPvUi FreeEntityNoTeardown_80046d28
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "object.hh"

extern u32 revealSequence7[] asm("D_8009B7A4");
extern u32 revealSequence13[] asm("D_8009B7DC");
extern "C" void StartAnimationSequence(Entity *e, u32 *states, s16 count);

s32 SmallBird::OnRunEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END && delay && --delay == 0) ProcessQueue();
    return result;
}
void SmallBird::Follow() {
    MovePath();
    u8 tile = EntityApplyMovementCallbacks(this, x, y - 7);
    if (tile && tile < 0x3C) y = CalcEntityYFromTileHeight(this, tile, x, y - 7);
    else {
        tile = EntityApplyMovementCallbacks(this, x, y + 2);
        if (tile && tile < 0x3C) y = CalcEntityYFromTileHeight(this, tile, x, y + 2);
    }
}
extern "C" void SmallBirdState_Idle(SmallBird *e) {
    e->SetRender(0);
    e->SetTick((TickFn)&SmallBird::Tick);
    e->SetEvent((EventFn)&SmallBird::OnEndEvent);
    SetEntitySpriteId(e, SPR_SMALL_BIRD_RUN_IDLE_01, 1);
}
extern "C" void SmallBirdState_RunDelay1(SmallBird *e) {
    e->delay = 1;
    e->Run();
}
extern "C" void SmallBirdState_RunDelay2(SmallBird *e) {
    e->delay = 2;
    e->Run();
}
extern "C" void SmallBirdState_RunDelay3(SmallBird *e) {
    e->delay = 3;
    e->Run();
}
extern "C" void SmallBirdState_Run(SmallBird *e) {
    e->SetRender((TickFn)&SmallBird::Follow);
    e->SetTick((TickFn)&SmallBird::Tick);
    e->SetEvent((EventFn)&SmallBird::OnRunEvent);
    SetEntitySpriteId(e, SPR_SMALL_BIRD_RUN_01, 1);
}
extern "C" void StartAnimSequence7Frames(Entity *e) { StartAnimationSequence(e, revealSequence7, 7); }
extern "C" void StartAnimSequence13Frames(Entity *e) { StartAnimationSequence(e, revealSequence13, 13); }
Enemy::~Enemy() { }
FlyingBird::~FlyingBird() { StopSPUVoice(voice); }
extern "C" void FinnModeCollectibleTickCallback(FlyingBird *e) {
    UpdateEntitySoundPanning(e, e->voice);
    e->FinnTick();
}
void FlyingBird::Fly() {
    SetEvent((EventFn)&FlyingBird::OnEvent);
    SetEntitySpriteId(this, SPR_SMALL_BIRD_FLY_01, 1);
}
extern "C" void FlyingBirdState_Turn(FlyingBird *e) {
    SetEntityFacingDirection(e, 2);
    e->SetEvent((EventFn)&FlyingBird::OnEndEvent);
    SetEntitySpriteId(e, SPR_SMALL_BIRD_FLY_TURN_01, 1);
    e->SetQueued((TickFn)&FlyingBird::Fly);
}
SmallBird::~SmallBird() { }
extern "C" {
void NopStub_80046ce4(void) { }
void NopStub_80046cec(void) { }
}

#include "plain.hh"
