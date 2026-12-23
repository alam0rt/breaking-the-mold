/*
 * What platforms do when stood on or switched. Each can show an electric beam
 * to where it goes.
 *
 * @switch CircularPlatformEventHandler jtbl_80011728
 * @symbol __11ElectroBeamUis InitSwitchBlockEntity
 * @const ClayballState_HideIndicatorAndWait D_800A5D00
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "platform.hh"
extern "C" {
Point SetEntitySpawnData(GameState *gs, u16 path);
}
static inline s32 PlainEvent(Platform *e, u16 ev) {
    s32 result = 0;
    if (ev == EV_FIND_PLATFORM) result = (s32)e;
    return result;
}
static inline s32 PlatformEvent(Platform *e, u16 ev, s32 arg) {
    s32 result = 0;
    if (ev != EV_ANIM_CUE) result = PlainEvent(e, ev);
    else {
        if (!e->beam && !e->frame && arg != 0x1084280 && e->path) {
            Point at = SetEntitySpawnData(g_pGameState, e->path);
            if (at.x || at.y) {
                at.x += e->home.x;
                at.y += e->home.y;
                e->beam = new ElectroBeam(arg, 0x3BF);
                AddEntityToSortedRenderList(g_pGameState, e->beam);
                e->beam->from = e;
                e->beam->SetEnd(at);
                e->beam->squash = e->squash;
            }
        }
    }
    return result;
}
s32 StepPlatform::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = PlatformEvent(this, ev, arg);
    switch (ev) {
    case EV_RIDER_ON:
        if (spawn->channel) SendMessageToPlayer(g_pGameState, 8, EV_SWITCH_ON, spawn->channel, this);
        SetRender((TickFn)&StepPlatform::Move);
        SetTick((TickFn)&StepPlatform::MoveTick);
        rider = from;
        if (spawn->type == 0x39) PlayEntityPositionSound(this, FX_SHUTTLE_CASTLE);
        break;
    case EV_RIDER_OFF:
        rider = 0;
        break;
    case EV_SWITCH_ON:
        if (arg == spawn->channel) {
            SetRender((TickFn)&StepPlatform::Move);
            SetTick((TickFn)&StepPlatform::MoveTick);
        }
        break;
    }
    return result;
}
void SwitchedPlatform::Show() {
    if (spawn->type == 0x5A) beam = new ElectroBeam(SPR_ELECTRO_BEAM_LARGE, 0x2EE);
    else if (spawn->type == 0x5B) beam = new ElectroBeam(SPR_ELECTRO_BEAM_MEDIUM, 0x2EE);
    else beam = new ElectroBeam(SPR_ELECTRO_BEAM_SMALL, 0x2EE);
    AddEntityToSortedRenderList(g_pGameState, beam);
    beam->from = this;
    Point at;
    at.x = source->WorldX() + 4;
    at.y = source->WorldY() + 4;
    beam->SetEnd(at);
    beam->squash = squash;
    SetEvent((EventFn)&SwitchedPlatform::OnEvent);
    SetAnimationTargetFrameIndex(this, -1);
    EntitySetRenderFlags(this, 1);
    ctx->visible = 1;
}
s32 RingPlatform::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = PlatformEvent(this, ev, arg);
    switch (ev) {
    case EV_RIDER_ON:
        centre->Send(EV_RIDER_ON, 0, this);
        rider = from;
        break;
    case EV_RIDER_OFF:
        rider = 0;
        break;
    case EV_TAKE:
        done = 1;
        break;
    case EV_CLAIM:
        ctx->SetColour(0x20, 0x80, 0x20);
        break;
    case EV_LIGHT:
        ctx->SetColour(0x40, 0xA0, 0);
        break;
    }
    return result;
}

s32 PathPlatform::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = PlatformEvent(this, ev, arg);
    switch (ev) {
    case EV_RIDER_ON:
        SetRender((TickFn)&PathPlatform::SpeedUp);
        break;
    case EV_RIDER_OFF:
        SetRender((TickFn)&PathPlatform::SlowDown);
        break;
    }
    return result;
}
s32 TimedSwitch::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = PlatformEvent(this, ev, arg);
    switch (ev) {
    case EV_RIDER_ON:
        StopSPUVoice(tickVoice);
        tickVoice = -1;
        left = 0;
        pressed = 1;
        break;
    case EV_RIDER_OFF:
        left = 300;
        hurry = 0;
        break;
    }
    return result;
}

s32 ClockPlatform::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = PlatformEvent(this, ev, arg);
    switch (ev) {
    case EV_RIDER_ON:
        rider = from;
        EntitySetState(this, (TickFn)&ClockPlatform::Start);
        break;
    case EV_RIDER_OFF:
        rider = 0;
        break;
    }
    return result;
}
