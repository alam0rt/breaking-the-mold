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

extern "C" {
void SetVoicePanning(s32 voice, s32 pan);

void TeleporterExitState(TeleporterOut *e) {
    if (e->glow) e->glow->ctx->visible = 0;
    e->baseScaleX = e->size;
    e->baseScaleY = e->size;
    e->SetTick((TickFn)&TeleporterOut::PlainTick);
    e->SetEvent((EventFn)&TeleporterOut::OnBurstEvent);
    SetEntitySpriteId(e, SPR_OBJECT_LEVEL_EXIT_BALL_BURST, 1);
    EntitySetRenderFlags(e, 0);
}

void PlatformTimerTickCallback(SideBlast *e) {
    if (e->second) {
        if (e->done) g_pGameState->Send(EV_GAME, 0, e);
    } else if ((u8)g_pGameState->frame == e->spawn->group) EntitySetState(e, (TickFn)&SideBlast::Burn);
    EntityUpdateCallback(e);
    e->DropFarAway();
}

void SoundEmitterWithPanningTick(SoundSpot *e) {
    s32 x = e->x;
    x -= g_pGameState->camX;
    SetVoicePanning(e->voice, x);
    if (e->spawn && IsEntityOffScreen_EntityLoop(g_pGameState, e->spawn)) {
        e->spawn->flags &= 0xFE;
        e->spawn = 0;
        g_pGameState->Send(EV_GAME, 1, (Entity *)e);
    }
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

extern "C" void TeleporterTickCallback(TeleporterIn *e) {
    u8 n = 3;
    if (e->spawn->type == 0x68) n = g_pPlayerState->swirlyQs;
    else if (e->spawn->type == 0x69) n = g_pPlayerState->icons1970;
    if (n >= 3) {
        e->ctx->visible = 1;
        if (e->sign) e->sign->ctx->visible = 1;
    } else {
        e->ctx->visible = 0;
        if (e->sign) e->sign->ctx->visible = 0;
    }
    Entity *p = g_pGameState->subject;
    e->size = p->baseScaleX;
    if (e->size == 0x8000) {
        e->bx0 = -0x10; e->by0 = -0x10; e->bx1 = 0x20; e->by1 = 0x20;
    } else if (e->size == 0x10000) {
        e->bx0 = -0x20; e->by0 = -0x20; e->bx1 = 0x40; e->by1 = 0x40;
    }
    s16 d = Unscale(p->WorldX(), e->scaleX) - e->x;
    if (d < 0) d = -d;
    if (d < 0x20) e->baseScaleX = e->size;
    else {
        e->baseScaleX = e->size - (d - 0x20) * (e->size / 160);
        if (e->baseScaleX < 0) e->baseScaleX = 0;
    }
    e->baseScaleY = e->baseScaleX;
    if (e->sign) e->sign->baseScaleY = e->sign->baseScaleX = e->baseScaleX;
    if (CheckEntityBoxCollision(e, 2)) {
        if (e->spawn->type == 0x55 || (e->spawn->type == 0x68 && g_pPlayerState->swirlyQs >= 3) || (e->spawn->type == 0x69 && g_pPlayerState->icons1970 >= 3)) {
            if (g_pGameState->subject->Send(EV_CAN_LEAVE, 0, e)) EntitySetState(e, (TickFn)&TeleporterIn::Swallow);
        }
    } else {
        s32 off = 0;
        if (e->spawn && IsEntityOffScreen(e)) off = IsEntityOffScreen_EntityLoop(g_pGameState, e->spawn) != 0;
        if (off) {
            e->spawn->flags &= 0xFE;
            e->spawn = 0;
            g_pGameState->Send(EV_GAME, 0, e);
            if (e->sign) {
                RemoveEntityFromAllLists(g_pGameState, e->sign);
                e->sign = 0;
            }
        }
    }
    EntityUpdateCallback(e);
}

extern "C" void TeleporterActivate(TeleporterIn *e) {
    Entity *p = g_pGameState->subject;
    if (e->x < Unscale(p->WorldX(), e->scaleX)) SetEntityFacingDirection(e, 1);
    p->Send(EV_DISAPPEAR, 0, e);
    e->baseScaleX = e->size;
    e->baseScaleY = e->size;
    e->SetTick((TickFn)&TeleporterIn::PlainTick);
    e->SetEvent((EventFn)&TeleporterIn::OnEndEvent);
    SetEntitySpriteId(e, SPR_OBJECT_LEVEL_EXIT_BALL_SPLOOSH, 1);
    if (e->sign) {
        if (e->spawn->type == 0x68) SetEntitySpriteId(e->sign, SPR_OBJECT_LEVEL_EXIT_CURLY_TACK_ON, 1);
        else if (e->spawn->type == 0x69) SetEntitySpriteId(e->sign, SPR_OBJECT_LEVEL_EXIT_1970_TACK_ON_2, 1);
        else e->sign->ctx->visible = 0;
    }
    e->SetQueued((TickFn)&TeleporterIn::Leave);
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

extern "C" void TrackerEntityTickCallback(ElectroBeam *e) {
    s16 tx, ty;
    EntityUpdateCallback(e);
    if (e->from) {
        e->x = Unscale(e->from->WorldX(), e->scaleX);
        e->y = Unscale(e->from->WorldY(), e->scaleY);
    } else {
        e->x = 0;
        e->y = 0;
    }
    e->x += e->fromOff.x;
    e->y += e->fromOff.y;
    if (e->to) {
        tx = Unscale(e->to->WorldX(), e->scaleX);
        ty = Unscale(e->to->WorldY(), e->scaleY);
    } else {
        tx = 0;
        ty = 0;
    }
    tx += e->toOff.x;
    ty += e->toOff.y;
    s16 dx = tx - e->x, dy = ty - e->y;
    s32 a;
    s32 ay = __builtin_abs(dy);
    if (ay) a = catan((dx << 12) / ay);
    else if (dx < 0) a = 0xC00;
    else a = 0x400;
    if (a < 0) a += 0x1000;
    if (dy > 0) a = 0x800 - a;
    e->rotation = a;
    dx = tx - e->x;
    dy = ty - e->y;
    s32 len;
    if (dx >= 0x200 || dy >= 0x200 || dx < -0x1FF || dy < -0x1FF) len = 0x200;
    else len = (s16)CalculateVectorMagnitude(dx, dy);
    if (len == 0) len = 1;
    e->baseScaleY = (len << 16) / e->box.b;
    if (e->squash) e->baseScaleX = (e->box.b << 14) / len;
    else e->baseScaleX = 0x10000;
    if (e->gone) g_pGameState->Send(EV_GAME, 0, e);
}
