/*
 * Moving platforms with a sign that shows where they go.
 *
 * @switch CircularPlatformEventHandler jtbl_80011728
 * @symbol __4SignUis InitSwitchBlockEntity
 * @const ClayballState_HideIndicatorAndWait D_800A5D00
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
extern "C" {
Point SetEntitySpawnData(GameState *gs, u16 path);
void SendMessageToPlayer(GameState *gs, s32 mask, s32 ev, s32 arg, Entity *from);
}
struct Sign : Entity {
    Entity *owner; u8 p104[8]; Point off; u8 p110, look, p112[2]; /* 100, 10C, 111 */
    Sign(u32 sprite, s16 z);
    void SetOffset(Point p) { off = p; }
};
struct SignSpawn { u8 p00[0x12]; u16 type; u8 p14, channel, flags; };
struct SignPlatform : Entity {
    SignSpawn *spawn; Point off; u8 p108[0x12], look, p11B; Sign *sign; u16 path; u8 started, p123; /* 100, 104, 11A .. 120 */
    Entity *rider, *carrier;                /* 124 */
    void Move() asm("CircularPlatformUpdatePath");
    void Tick() asm("PathFollowerTickWithCollision");
    s32 OnSwitch(u16 ev, s32 arg, Entity *from) asm("ClayballSwitchEventHandler");
    s32 OnBase(u16 ev) {
        s32 result = 0;
        if (ev == EV_FIND_PLATFORM) result = (s32)this;
        return result;
    }
    s32 OnSign(u16 ev, s32 arg) {
        s32 result = 0;
        if (ev != EV_ANIM_CUE) result = OnBase(ev);
        else {
            if (!sign && !frame && arg != 0x1084280 && path) {
                Point at = SetEntitySpawnData(g_pGameState, path);
                if (at.x || at.y) {
                    at.x += off.x;
                    at.y += off.y;
                    sign = new Sign(arg, 0x3BF);
                    AddEntityToSortedRenderList(g_pGameState, sign);
                    sign->owner = this;
                    sign->SetOffset(at);
                    sign->look = look;
                }
            }
        }
        return result;
    }
    void Go() {
        SetRender((TickFn)&SignPlatform::Move);
        SetTick((TickFn)&SignPlatform::Tick);
    }
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("ShrineyGuardEventHandler");
    s32 OnRideEvent(u16 ev, s32 arg, Entity *from) asm("CircularPlatformEventHandler");
    void ShowSign() asm("ClayballSpawnSwitchBlock");
};
s32 SignPlatform::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnSign(ev, arg);
    switch (ev) {
    case EV_RIDER_ON:
        if (spawn->channel) SendMessageToPlayer(g_pGameState, 8, EV_SWITCH_ON, spawn->channel, this);
        Go();
        rider = from;
        if (spawn->type == 0x39) PlayEntityPositionSound(this, FX_SHUTTLE_CASTLE);
        break;
    case EV_RIDER_OFF:
        rider = 0;
        break;
    case EV_SWITCH_ON:
        if (arg == spawn->channel) Go();
        break;
    }
    return result;
}
void SignPlatform::ShowSign() {
    if (spawn->type == 0x5A) sign = new Sign(SPR_ELECTRO_BEAM_LARGE, 0x2EE);
    else if (spawn->type == 0x5B) sign = new Sign(SPR_ELECTRO_BEAM_MEDIUM, 0x2EE);
    else sign = new Sign(SPR_ELECTRO_BEAM_SMALL, 0x2EE);
    AddEntityToSortedRenderList(g_pGameState, sign);
    sign->owner = this;
    Point at;
    at.x = carrier->WorldX() + 4;
    at.y = carrier->WorldY() + 4;
    sign->SetOffset(at);
    sign->look = look;
    SetEvent((EventFn)&SignPlatform::OnSwitch);
    SetAnimationTargetFrameIndex(this, -1);
    EntitySetRenderFlags(this, 1);
    ctx->visible = 1;
}
s32 SignPlatform::OnRideEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnSign(ev, arg);
    switch (ev) {
    case EV_RIDER_ON:
        rider->Send(EV_RIDER_ON, 0, this);
        carrier = from;
        break;
    case EV_RIDER_OFF:
        carrier = 0;
        break;
    case EV_TAKE:
        started = 1;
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

/* One that speeds up while it is stood on. */
struct SpeedyPlatform : SignPlatform {
    void Faster() asm("PathFollowerUpdateWithSpeedUp");
    void Slower() asm("PathFollowerUpdateWithSpeedDown");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("PathFollowerEventHandler");
};
s32 SpeedyPlatform::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnSign(ev, arg);
    switch (ev) {
    case EV_RIDER_ON:
        SetRender((TickFn)&SpeedyPlatform::Faster);
        break;
    case EV_RIDER_OFF:
        SetRender((TickFn)&SpeedyPlatform::Slower);
        break;
    }
    return result;
}
/* One that waits a while after it is left. */
struct WaitingPlatform : Entity {
    SignSpawn *spawn; Point off; u8 p108[0x12], look, p11B; Sign *sign; u16 path, p122; /* 100 .. 122 */
    u16 wait; u8 ridden, p127; s32 voice;   /* 124, 126, 128 */
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("ShrineyGuardEventWithSound");
};
s32 WaitingPlatform::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = ((SignPlatform *)this)->OnSign(ev, arg);
    switch (ev) {
    case EV_RIDER_ON:
        StopSPUVoice(voice);
        voice = -1;
        wait = 0;
        ridden = 1;
        break;
    case EV_RIDER_OFF:
        wait = 300;
        p127 = 0;
        break;
    }
    return result;
}

/* One that starts when it is stood on, and remembers who by. */
struct TouchPlatform : Entity {
    SignSpawn *spawn; Point off; u8 p108[0x12], look, p11B; Sign *sign; u16 path, p122; /* 100 .. 122 */
    s32 p124; Entity *rider;                /* 128 */
    void Start() asm("ClayballState_HideIndicatorAndWait");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("ClayballIndicatorEventHandler");
};
s32 TouchPlatform::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = ((SignPlatform *)this)->OnSign(ev, arg);
    switch (ev) {
    case EV_RIDER_ON:
        rider = from;
        EntitySetState(this, (TickFn)&TouchPlatform::Start);
        break;
    case EV_RIDER_OFF:
        rider = 0;
        break;
    }
    return result;
}
