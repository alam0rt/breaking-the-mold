/*
 * Setting up fire walls, vents and side blasts, and how teleporters and
 * electric beams work.
 *
 * @const PlatformShowAndActivate D_800A5AF0
 * @const PlatformHideAndDisable D_800A5AF8
 * @const EntityHideAndDisable D_800A5AE0
 * @const EntityHideWithTimer D_800A5B18
 * @const TeleporterActivate D_800A5B20
 * @symbol __6EntityUisssUc         InitEntitySprite
 * @symbol __6EntityPUisss          InitEntityWithSprite
 * @symbol _._6Entity               DestroyEntityAndFreeMemory
 * @symbol _vt.8FireWall            D_80011108
 * @symbol __8FireWallP8SpawnDef    InitFireWall
 * @symbol _vt.8FireVent            D_80011168
 * @symbol __8FireVentP8SpawnDefPUi InitScaledPlatformEntity
 * @symbol _vt.9SideBlast           D_80011148
 * @symbol __9SideBlastP8SpawnDefUc InitDirectionalScaledEntity
 * @symbol _vt.13TeleporterOut      D_80011088
 * @symbol __13TeleporterOutssi     CreateCameraEntity
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "screen.hh"
#include "object.hh"

extern "C" void SetVoicePanning(s32 voice, s32 pan);

void TeleporterOut::Burst() {
    if (glow) glow->ctx->visible = 0;
    baseScaleX = size;
    baseScaleY = size;
    SetTick((TickFn)&TeleporterOut::PlainTick);
    SetEvent((EventFn)&TeleporterOut::OnBurstEvent);
    SetEntitySpriteId(this, SPR_OBJECT_LEVEL_EXIT_BALL_BURST, 1);
    EntitySetRenderFlags(this, 0);
}

void SideBlast::WaitTick() {
    if (second) {
        if (done) g_pGameState->Send(EV_GAME, 0, this);
    } else if ((u8)g_pGameState->frame == spawn->group) EntitySetState(this, (TickFn)&SideBlast::Burn);
    Update();
    DropFarAway();
}

void SoundSpot::Tick() {
    s32 x = this->x;
    x -= g_pGameState->camX;
    SetVoicePanning(voice, x);
    if (spawn && IsEntityOffScreen_EntityLoop(g_pGameState, spawn)) {
        spawn->flags &= 0xFE;
        spawn = 0;
        g_pGameState->Send(EV_GAME, 1, (Entity *)this);
    }
}

extern "C" { s32 catan(s32 v); s32 CalculateVectorMagnitude(s16 x, s16 y); }

SideBlast::SideBlast(SpawnDef *d, u8 on) : Entity(0xFC209480, 0x3CA, d->x, d->y - 1, 0) {
    second = on;
    done = 0;
    spawn = d;
    SetTick((TickFn)&SideBlast::WaitTick);
    if (spawn->type == 0x25) SetEntityFacingDirection(this, 1);
    if (second) {
        if (flipX) x -= 0x40;
        else x += 0x40;
        EntitySetState(this, (TickFn)&SideBlast::Burn);
        allocSize = 0x38E;
    } else {
        EntitySetState(this, (TickFn)&SideBlast::Hide);
        allocSize = 0x384;
    }
    ctx->SetBlend(1);
    SetScale(g_pGameState->worldScale * 2);
    SetXform(&Entity::ScaleX);
    SetYform(&Entity::ScaleY);
    mask = 0;
    p70 = 0;
}

FireWall::FireWall(SpawnDef *d) : Entity(SPR_OBJECT_FIRE_WALL, 0x3CA, d->x, d->y - 1, 0) {
    allocSize = 0x384;
    spawn = d;
    s32 s = g_pGameState->worldScale * 2;
    RescaleX(s);
    y = 0;
    baseScaleX = s;
    baseScaleY = 0x20000;
    scaleY = 0x20000;
    SetXform(&Entity::ScaleX);
    SetYform(&Entity::ParallaxY);
    ctx->SetBlend(1);
    EntitySetState(this, (TickFn)&FireWall::Hide);
    mask = 0;
    p70 = 0;
}

FireVent::FireVent(SpawnDef *d, u32 *s) : Entity(s, 0x3CA, d->x, d->y - 1) {
    images = s;
    allocSize = 0x384;
    spawn = d;
    if (d->type == 0x22 || d->type == 0x23 || d->type == 0x24) {
        scaleX = baseScaleX = g_pGameState->worldScale * 2;
        if (SCREEN->h == 0xF0) scaleY = baseScaleY = 0x20000;
        else scaleY = baseScaleY = 0x21800;
        x = Unscale(x, scaleX);
        y = 0;
        SetXform(&Entity::ScaleX);
        SetYform(&Entity::ParallaxY);
        off.x = 0xE;
        off.y = SCREEN->h - 0x7C;
    } else {
        off.x = 0;
        off.y = 0;
        SetupEntityScaleCallbacks(this);
    }
    loops = 0;
    odd = 0;
    ctx->SetBlend(1);
    EntitySetState(this, (TickFn)&FireVent::Hide);
    mask = 0;
    p70 = 0;
}

void TeleporterIn::Tick() {
    u8 n = 3;
    if (spawn->type == 0x68) n = g_pPlayerState->swirlyQs;
    else if (spawn->type == 0x69) n = g_pPlayerState->icons1970;
    if (n >= 3) {
        ctx->visible = 1;
        if (sign) sign->ctx->visible = 1;
    } else {
        ctx->visible = 0;
        if (sign) sign->ctx->visible = 0;
    }
    Entity *p = g_pGameState->subject;
    size = p->baseScaleX;
    if (size == 0x8000) {
        bx0 = -0x10; by0 = -0x10; bx1 = 0x20; by1 = 0x20;
    } else if (size == 0x10000) {
        bx0 = -0x20; by0 = -0x20; bx1 = 0x40; by1 = 0x40;
    }
    s16 d = Unscale(p->WorldX(), scaleX) - x;
    if (d < 0) d = -d;
    if (d < 0x20) baseScaleX = size;
    else {
        baseScaleX = size - (d - 0x20) * (size / 160);
        if (baseScaleX < 0) baseScaleX = 0;
    }
    baseScaleY = baseScaleX;
    if (sign) sign->baseScaleY = sign->baseScaleX = baseScaleX;
    if (CheckEntityBoxCollision(this, 2)) {
        if (spawn->type == 0x55 || (spawn->type == 0x68 && g_pPlayerState->swirlyQs >= 3) || (spawn->type == 0x69 && g_pPlayerState->icons1970 >= 3)) {
            if (g_pGameState->subject->Send(EV_CAN_LEAVE, 0, this)) EntitySetState(this, (TickFn)&TeleporterIn::Swallow);
        }
    } else {
        s32 off = 0;
        if (spawn && IsEntityOffScreen(this)) off = IsEntityOffScreen_EntityLoop(g_pGameState, spawn) != 0;
        if (off) {
            spawn->flags &= 0xFE;
            spawn = 0;
            g_pGameState->Send(EV_GAME, 0, this);
            if (sign) {
                RemoveEntityFromAllLists(g_pGameState, sign);
                sign = 0;
            }
        }
    }
    Update();
}

void TeleporterIn::Swallow() {
    Entity *p = g_pGameState->subject;
    if (x < Unscale(p->WorldX(), scaleX)) SetEntityFacingDirection(this, 1);
    p->Send(EV_DISAPPEAR, 0, this);
    baseScaleX = size;
    baseScaleY = size;
    SetTick((TickFn)&TeleporterIn::PlainTick);
    SetEvent((EventFn)&TeleporterIn::OnEndEvent);
    SetEntitySpriteId(this, SPR_OBJECT_LEVEL_EXIT_BALL_SPLOOSH, 1);
    if (sign) {
        if (spawn->type == 0x68) SetEntitySpriteId(sign, SPR_OBJECT_LEVEL_EXIT_CURLY_TACK_ON, 1);
        else if (spawn->type == 0x69) SetEntitySpriteId(sign, SPR_OBJECT_LEVEL_EXIT_1970_TACK_ON_2, 1);
        else sign->ctx->visible = 0;
    }
    SetQueued((TickFn)&TeleporterIn::Leave);
}

extern "C" u32 teleporterImages[] asm("D_8009B6B0");
TeleporterOut::TeleporterOut(s16 px, s16 py, s32 s) : Entity(teleporterImages, 0x3CA, px, py) {
    allocSize = 0x384;
    SetTick((TickFn)&TeleporterOut::Tick);
    if (s) {
        if (s != 0x10000) {
            baseScaleX = s; baseScaleY = s;
            scaleX = s; scaleY = s;
            SetXform(&Entity::ScaleX);
            SetYform(&Entity::ScaleY);
            s16 nx = Unscale(x, scaleX);
            s16 ny = Unscale(y, scaleY);
            x = nx;
            y = ny;
        }
    } else SetupEntityScaleCallbacks(this);
    size = baseScaleX;
    u8 blue = 0, pink = 0;
    u32 zone; s32 arg;
    s32 wx = WorldX();
    if (CheckTriggerZoneCollision(g_pGameState, wx, WorldY(), &zone, &arg)) {
        switch (zone) {
        case 0x2C: blue = 1; break;
        case 0x2E: pink = 1; break;
        }
    }
    if (((u8 *)g_pGameState)[0x19C]) blue = 1;
    glow = 0;
    if (pink) ctx->SetColour(0x74, 0x24, 0x38);
    else if (blue) ctx->SetColour(0x38, 0x38, 0x60);
    left = 0x5A;
}

void ElectroBeam::Tick() {
    s16 tx, ty;
    Update();
    if (from) {
        x = Unscale(from->WorldX(), scaleX);
        y = Unscale(from->WorldY(), scaleY);
    } else {
        x = 0;
        y = 0;
    }
    x += fromOff.x;
    y += fromOff.y;
    if (to) {
        tx = Unscale(to->WorldX(), scaleX);
        ty = Unscale(to->WorldY(), scaleY);
    } else {
        tx = 0;
        ty = 0;
    }
    tx += toOff.x;
    ty += toOff.y;
    s16 dx = tx - x, dy = ty - y;
    s32 a;
    s32 ay = __builtin_abs(dy);
    if (ay) a = catan((dx << 12) / ay);
    else if (dx < 0) a = 0xC00;
    else a = 0x400;
    if (a < 0) a += 0x1000;
    if (dy > 0) a = 0x800 - a;
    rotation = a;
    dx = tx - x;
    dy = ty - y;
    s32 len;
    if (dx >= 0x200 || dy >= 0x200 || dx < -0x1FF || dy < -0x1FF) len = 0x200;
    else len = (s16)CalculateVectorMagnitude(dx, dy);
    if (len == 0) len = 1;
    baseScaleY = (len << 16) / box.b;
    if (squash) baseScaleX = (box.b << 14) / len;
    else baseScaleX = 0x10000;
    if (gone) g_pGameState->Send(EV_GAME, 0, this);
}
