/*
 * @const PlatformShowAndActivate D_800A5AF0
 * @const PlatformHideAndDisable D_800A5AF8
 * @const EntityHideAndDisable D_800A5AE0
 * @const EntityHideWithTimer D_800A5B18
 * @const TeleporterActivate D_800A5B20
 * @symbol __6EntityUisssUc     InitEntitySprite
 * @symbol __6EntityPUisss     InitEntityWithSprite
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @symbol _vt.8FireWall       D_80011108
 * @symbol __8FireWallP8SpawnDef InitFireWall
 * @symbol _vt.14ScaledPlatform D_80011168
 * @symbol __14ScaledPlatformP8SpawnDefPUi InitScaledPlatformEntity
 * @symbol _vt.13TimedPlatform D_80011148
 * @symbol __13TimedPlatformP8SpawnDefUc InitDirectionalScaledEntity
 * @symbol _vt.10Teleporter    D_80011088
 * @symbol __10Teleporterssi   CreateCameraEntity
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"

/* The way out of a bonus room; fades in, then carries the player along. */
struct Teleporter : Entity {
    u8 life, p101[3];                       /* 100 */
    s32 savedScale;                         /* 104 */
    Entity *child;                          /* 108 */
    Teleporter(s16 px, s16 py, s32 scale);
    void Tick() asm("TeleporterTransitionTickCallback");
    void Update() asm("EntityUpdateCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("TeleporterPortalEventHandler");
};
/* A gate placed in the level. Types 0x68 and 0x69 lead to bonus rooms and only
   open once three Swirly Qs or three 1970 icons have been collected. */
struct TeleporterGate : Entity {
    SpawnDef *def; Entity *sign; s32 savedScale;
    void Update() asm("EntityUpdateCallback");
    s32 OnEvent2(u16 ev, s32 arg, Entity *from) asm("TeleporterEventPassthrough_Event2");
    void Activate() asm("TeleporterActivate");
    void Activating() asm("InitTeleporterActivatingState");
};
struct TimedPlatform : Entity {
    u8 shown, expired, p102[2]; SpawnDef *def;
    TimedPlatform(SpawnDef *d, u8 on);
    void Tick() asm("PlatformTimerTickCallback");
    void Show() asm("PlatformShowAndActivate");
    void Hide() asm("PlatformHideAndDisable");
};
struct FireWall : Entity {
    SpawnDef *def;
    FireWall(SpawnDef *d);
    void Hide() asm("EntityHideWithTimer");
};
struct ScaledPlatform : Entity {
    u32 *sprites; u8 p104, p105, p106[2]; SpawnDef *def; s16 left, top;
    ScaledPlatform(SpawnDef *d, u32 *s);
    void Hide() asm("EntityHideAndDisable");
};
struct Tracker : Entity {
    Entity *from, *to; Point fromOff, toOff; u8 once, squash;
};
struct SoundInfo { u8 p00[0x16], flags; };
struct SoundEmitter : EntityBase { SoundInfo *info; s32 voice; s16 x; }; /* 1C, 20, 24 */

extern "C" {
void CheckAndDisableSpawnRefOffscreen(Entity *e);
void SetVoicePanning(s32 voice, s32 pan);
u8 IsEntityOffScreen_EntityLoop(GameState *gs, void *info);

void TeleporterExitState(Teleporter *e) {
    if (e->child) e->child->ctx->visible = 0;
    e->baseScaleX = e->savedScale;
    e->baseScaleY = e->savedScale;
    e->SetTick((TickFn)&Teleporter::Update);
    e->SetEvent((EventFn)&Teleporter::OnEvent);
    SetEntitySpriteId(e, SPR_OBJECT_LEVEL_EXIT_BALL_BURST, 1);
    EntitySetRenderFlags(e, 0);
}

void PlatformTimerTickCallback(TimedPlatform *e) {
    if (e->shown) {
        if (e->expired) g_pGameState->Send(EV_GAME, 0, e);
    } else if (g_pGameState->level[0x88] == e->def->group) EntitySetState(e, (TickFn)&TimedPlatform::Show);
    EntityUpdateCallback(e);
    CheckAndDisableSpawnRefOffscreen(e);
}

void SoundEmitterWithPanningTick(SoundEmitter *e) {
    s32 x = e->x;
    x -= g_pGameState->camX;
    SetVoicePanning(e->voice, x);
    if (e->info && IsEntityOffScreen_EntityLoop(g_pGameState, e->info)) {
        e->info->flags &= 0xFE;
        e->info = 0;
        g_pGameState->Send(EV_GAME, 1, (Entity *)e);
    }
}
}

extern "C" { s32 catan(s32 v); s32 CalculateVectorMagnitude(s16 x, s16 y); }

TimedPlatform::TimedPlatform(SpawnDef *d, u8 on) : Entity(0xFC209480, 0x3CA, d->x, d->y - 1, 0) {
    shown = on;
    expired = 0;
    def = d;
    SetTick((TickFn)&TimedPlatform::Tick);
    if (def->type == 0x25) SetEntityFacingDirection(this, 1);
    if (shown) {
        if (flipX) x -= 0x40;
        else x += 0x40;
        EntitySetState(this, (TickFn)&TimedPlatform::Show);
        allocSize = 0x38E;
    } else {
        EntitySetState(this, (TickFn)&TimedPlatform::Hide);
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
    def = d;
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

struct Heap { s16 w, h; };
ScaledPlatform::ScaledPlatform(SpawnDef *d, u32 *s) : Entity(s, 0x3CA, d->x, d->y - 1) {
    sprites = s;
    allocSize = 0x384;
    def = d;
    if (d->type == 0x22 || d->type == 0x23 || d->type == 0x24) {
        scaleX = baseScaleX = g_pGameState->worldScale * 2;
        if (((Heap *)g_pBlbHeapBase)->h == 0xF0) scaleY = baseScaleY = 0x20000;
        else scaleY = baseScaleY = 0x21800;
        x = Unscale(x, scaleX);
        y = 0;
        SetXform(&Entity::ScaleX);
        SetYform(&Entity::ParallaxY);
        left = 0xE;
        top = ((Heap *)g_pBlbHeapBase)->h - 0x7C;
    } else {
        left = 0;
        top = 0;
        SetupEntityScaleCallbacks(this);
    }
    p104 = 0;
    p105 = 0;
    ctx->SetBlend(1);
    EntitySetState(this, (TickFn)&ScaledPlatform::Hide);
    mask = 0;
    p70 = 0;
}

extern "C" { void RemoveEntityFromAllLists(GameState *gs, Entity *e); }
extern "C" void TeleporterTickCallback(TeleporterGate *e) {
    u8 n = 3;
    if (e->def->type == 0x68) n = g_pPlayerState->swirlyQs;
    else if (e->def->type == 0x69) n = g_pPlayerState->icons1970;
    if (n >= 3) {
        e->ctx->visible = 1;
        if (e->sign) e->sign->ctx->visible = 1;
    } else {
        e->ctx->visible = 0;
        if (e->sign) e->sign->ctx->visible = 0;
    }
    Entity *p = g_pGameState->subject;
    e->savedScale = p->baseScaleX;
    if (e->savedScale == 0x8000) {
        e->bx0 = -0x10; e->by0 = -0x10; e->bx1 = 0x20; e->by1 = 0x20;
    } else if (e->savedScale == 0x10000) {
        e->bx0 = -0x20; e->by0 = -0x20; e->bx1 = 0x40; e->by1 = 0x40;
    }
    s16 d = Unscale(p->WorldX(), e->scaleX) - e->x;
    if (d < 0) d = -d;
    if (d < 0x20) e->baseScaleX = e->savedScale;
    else {
        e->baseScaleX = e->savedScale - (d - 0x20) * (e->savedScale / 160);
        if (e->baseScaleX < 0) e->baseScaleX = 0;
    }
    e->baseScaleY = e->baseScaleX;
    if (e->sign) e->sign->baseScaleY = e->sign->baseScaleX = e->baseScaleX;
    if (CheckEntityBoxCollision(e, 2)) {
        if (e->def->type == 0x55 || (e->def->type == 0x68 && g_pPlayerState->swirlyQs >= 3) || (e->def->type == 0x69 && g_pPlayerState->icons1970 >= 3)) {
            if (g_pGameState->subject->Send(EV_CAN_LEAVE, 0, e)) EntitySetState(e, (TickFn)&TeleporterGate::Activate);
        }
    } else {
        s32 off = 0;
        if (e->def && IsEntityOffScreen(e)) off = IsEntityOffScreen_EntityLoop(g_pGameState, e->def) != 0;
        if (off) {
            e->def->flags &= 0xFE;
            e->def = 0;
            g_pGameState->Send(EV_GAME, 0, e);
            if (e->sign) {
                RemoveEntityFromAllLists(g_pGameState, e->sign);
                e->sign = 0;
            }
        }
    }
    EntityUpdateCallback(e);
}

extern "C" void TeleporterActivate(TeleporterGate *e) {
    Entity *p = g_pGameState->subject;
    if (e->x < Unscale(p->WorldX(), e->scaleX)) SetEntityFacingDirection(e, 1);
    p->Send(EV_DISAPPEAR, 0, e);
    e->baseScaleX = e->savedScale;
    e->baseScaleY = e->savedScale;
    e->SetTick((TickFn)&TeleporterGate::Update);
    e->SetEvent((EventFn)&TeleporterGate::OnEvent2);
    SetEntitySpriteId(e, SPR_OBJECT_LEVEL_EXIT_BALL_SPLOOSH, 1);
    if (e->sign) {
        if (e->def->type == 0x68) SetEntitySpriteId(e->sign, SPR_OBJECT_LEVEL_EXIT_CURLY_TACK_ON, 1);
        else if (e->def->type == 0x69) SetEntitySpriteId(e->sign, SPR_OBJECT_LEVEL_EXIT_1970_TACK_ON_2, 1);
        else e->sign->ctx->visible = 0;
    }
    e->SetQueued((TickFn)&TeleporterGate::Activating);
}

extern "C" u32 teleporterSprites[] asm("D_8009B6B0");
Teleporter::Teleporter(s16 px, s16 py, s32 s) : Entity(teleporterSprites, 0x3CA, px, py) {
    allocSize = 0x384;
    SetTick((TickFn)&Teleporter::Tick);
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
    savedScale = baseScaleX;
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
    child = 0;
    if (pink) ctx->SetColour(0x74, 0x24, 0x38);
    else if (blue) ctx->SetColour(0x38, 0x38, 0x60);
    life = 0x5A;
}

extern "C" void TrackerEntityTickCallback(Tracker *e) {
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
    if (e->once) g_pGameState->Send(EV_GAME, 0, e);
}
