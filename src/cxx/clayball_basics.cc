/*
 * What the kinds of platform do each frame, and how they are destroyed.
 *
 * @symbol __6EntityUisssUc                   InitEntitySprite
 * @symbol _._6Entity                         DestroyEntityAndFreeMemory
 * @symbol _vt.10EntityBase                   D_80011708
 * @symbol _vt.16SwitchedPlatform             D_80011648
 * @symbol __16SwitchedPlatformP8SpawnDefUiUc InitClayballWithSwitchBlock
 * @symbol _vt.11TimedSwitch                  D_80011628
 * @symbol _._11TimedSwitch                   ShrineyGuardDestroyWithSoundCleanup
 * @symbol _._16SwitchedPlatform              EntityDestroyCallback_Vt800116E8
 * @symbol _._12RingPlatform                  EntityDestroyCallback_Vt800116E8_800594a0
 * @symbol _._12StepPlatform                  EntityDestroyCallback_Vt800116E8_80059504
 * @symbol _._12PathPlatform                  EntityDestroyCallback_Vt800116E8_80059568
 * @symbol _vt.8Platform                      D_800116E8
 * @symbol _._8Platform                       EntityDestroyCallback_Vt800116E8_800595cc
 * @symbol _vt.5Plain                         D_80011708
 * @symbol _._5Plain                          EntityDestroy_SmallClayballHelper
 * @symbol __dl__5PlainPvUi                   FreeEntityNoTeardown_80059674
 * @const ClayballState_DestroyWithDebris D_800A5CF0
 * @const ShrineyGuardDeactivateWithSound D_800A5CF8
 */
#include "game.hh"
#include "events.hh"
#include "platform.hh"

extern "C" void EntityCheckTriggerZone(Platform *e) {
    u32 zone;
    s32 arg;
    u8 r, g, b;
    if (!e->spawn) return;
    if (!CheckTriggerZoneCollision(g_pGameState, e->spawn->x, e->spawn->y, &zone, &arg)) return;
    if (!HandleGenericTriggerZone(g_pGameState, zone, &r, &g, &b)) return;
    e->ctx->SetColour(r, g, b);
}
void ClockPlatform::Tick() {
    if (wait && --wait == 0) EntitySetState(this, (TickFn)&ClockPlatform::Shatter);
    Platform::Tick();
    PlaceHand();
}
extern "C" void ClayballIndicatorTimerTick(ClockPlatform *e) {
    if (e->timer && --e->timer == 0) EntitySetState(e, (TickFn)&ClockPlatform::Grow);
    EntityUpdateCallback(e);
}
extern "C" void ClayballState_HideIndicatorAndWait(ClockPlatform *e) {
    e->wait = 30;
    SetAnimationTargetFrameIndex(e->hand, -1);
    e->SetTick((TickFn)&ClockPlatform::Tick);
    e->SetEvent((EventFn)&ClockPlatform::OnEvent);
}
extern "C" void ClayballIndicatorState_Wait(ClockPlatform *e) {
    e->SetTick((TickFn)&ClockPlatform::Tick);
    e->SetEvent((EventFn)&ClockPlatform::OnEvent);
}
extern "C" void PathFollowerTickWithCollision(StepPlatform *e) {
    EntityUpdateCallback(e);
    if (e->pushes) CollisionCheckWrapper(e, 2, EV_PUSHED, e->riseY);
}
extern "C" void PathFollowerApplyFallVelocity(StepPlatform *e) {
    e->y = e->y + e->fall;
    e->fall = e->fall + 1;
}

inline Platform::Platform(SpawnDef *s, u32 image, u8 push, u8 hurt) : Entity(image, 0x3C0, s->x, s->y - 1, 0) {
    spawn = s;
    Setup(s->group, push, hurt);
}
SwitchedPlatform::SwitchedPlatform(SpawnDef *s, u32 image, u8 push) : Platform(s, image, push, 0) {
    squash = 0;
    rider = 0;
    Hide();
}
extern "C" s32 ClayballSpawnOnSignalHandler(SwitchedPlatform *e, u16 ev, s32 arg, Entity *from) {
    if (ev == EV_SWITCH_ON && arg == e->spawn->channel) {
        e->source = from;
        e->Show();
    }
    return 0;
}
Platform::~Platform() { }
TimedSwitch::~TimedSwitch() {
    StopSPUVoice(tickVoice);
    tickVoice = -1;
    StopSPUVoice(hum);
    hum = -1;
}
SwitchedPlatform::~SwitchedPlatform() { }
RingPlatform::~RingPlatform() { }
StepPlatform::~StepPlatform() { }
PathPlatform::~PathPlatform() { }
extern "C" {
void func_80059630(void) { }
void func_80059638(void) { }
}

#include "plain.hh"
