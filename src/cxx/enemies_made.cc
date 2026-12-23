/*
 * Enemies: what they share, and how the kinds are made.
 *
 * @symbol __6EntityUisssUc              InitEntitySprite
 * @symbol __6EntityPUisss               InitEntityWithSprite
 * @symbol __10EntityBases               InitMenuEntityWithVtable
 * @symbol _vt.5Enemy                    D_80010DE4
 * @symbol __6WalkerP8SpawnDefPUiUcUc    CreateCollectibleWithFlags
 * @symbol _vt.6Walker                   D_80010DC4
 * @symbol __10HoverRobotP8SpawnDef      InitHoverRobot
 * @symbol _vt.10HoverRobot              D_80010C44
 * @symbol __9TimedMineP8SpawnDef        InitAnimatedTimedCollectible
 * @symbol _vt.9TimedMine                D_80010CA4
 * @symbol __10PokeMonkeyP8SpawnDef      InitPokeMonkey
 * @symbol _vt.10PokeMonkey              D_80010CC4
 * @symbol __9EatMonkeyP8SpawnDef        InitEatMonkey
 * @symbol _vt.9EatMonkey                D_80010C84
 * @symbol __11HeadShooterP8SpawnDef     InitHeadShooterMonkey
 * @symbol _vt.11HeadShooter             D_80010D24
 * @symbol __12EnemySpawnerP8SpawnDef    InitTimerBasedMenuEntity
 * @symbol _vt.12EnemySpawner            D_80010D04
 * @symbol __10PathHazardP8SpawnDef      InitPathFollowingHazard
 * @symbol _vt.10PathHazard              D_80010CE4
 * @switch CreateCollectibleWithFlags    jtbl_80010E24
 * @const StartAnimSequence4A            D_800A5A50
 * @const StartAnimSequence4B            D_800A5A58
 * @const StartAnimSequence4C            D_800A5A60
 * @const EnemyEnterSoundEmitterState    D_800A5A70
 * @const HeadShooterMonkeyState_ShootFirst D_800A5AB0
 * @const PokeMonkeyState_Poke           D_800A5AB8
 * @const PokeMonkeyState_Idle           D_800A5AC0
 * @const EatMonkeyState_Idle            D_800A5AC8
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
extern "C" {
extern u32 D_8009B53C[], D_8009B54C[], D_8009B524[];
u8 IsEntityOffScreen_EntityLoop(GameState *gs, SpawnDef *d);
s16 CalcEntityYFromTileHeight(Entity *e, u8 tile, s16 x, s16 y);
void InterpolateTimedPathPosition(s16 *t, Point *pos, Point *points, s16 count, u8 rate);
void GetEntitySpawnData(GameState *gs, u16 id, void *data, void *count);
void AddToEntityDefList(GameState *gs, void *d);
void SetAnimationLoopFrame(Entity *e, u32 id);
void SetAnimationSpriteCallback(Entity *e, u32 id);
}
struct Enemy : Entity {
    SpawnDef *spawn; s16 p104; u8 hit, gone; Entity *holder; u8 p10C, solid, p10E[2]; /* 100, 104 .. 10D */
    void Setup(SpawnDef *s) asm("InitCollectibleEntity");
    void Tick() asm("CollectibleTickCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWalk");
    void DropFarAway() asm("CheckCollectibleOffscreen");
    void TakeZoneColour() asm("UpdateCollectibleTriggerZone");
    void Sway() asm("ApplyAnimationPositionOffsets");
    void ThrowPart() asm("SpawnProjectileEntityDef");
    s32 Base(u16 ev, Entity *from) {
        s32 result = 0;
        switch (ev) {
        case EV_SHOT:
            hit = 1;
            if (from == holder) holder = 0;
            result = (s32)this;
            break;
        case EV_STOMPED:
            hit = 1;
            break;
        case EV_CLAIM:
            if (!holder) {
                holder = from;
                result = 1;
            }
            break;
        }
        return result;
    }
    void StandOnFloor() {
        u8 tile = EntityApplyMovementCallbacks(this, x, y + 2);
        if (tile && tile < 0x3C) y = CalcEntityYFromTileHeight(this, tile, x, y + 2);
    }
    Enemy(u32 image, SpawnDef *s) : Entity(image, 0x3CA, s->x, s->y - 1, 0) { Setup(s); }
    Enemy(u32 *images, SpawnDef *s) : Entity(images, 0x3CA, s->x, s->y - 1) { Setup(s); }
    ~Enemy();
};
void Enemy::Setup(SpawnDef *s) {
    allocSize = 900;
    spawn = s;
    hit = 0;
    gone = 0;
    p104 = 0;
    holder = 0;
    p10C = 0;
    solid = 0;
    SetTick((TickFn)&Enemy::Tick);
    SetEvent((EventFn)&Enemy::OnEvent);
    mask = 4;
    p70 = 0;
    SetupEntityScaleCallbacks(this);
    TakeZoneColour();
}
void Enemy::DropFarAway() {
    s32 far = !gone && !holder && IsEntityOffScreen(this) && (!spawn || IsEntityOffScreen_EntityLoop(g_pGameState, spawn));
    if (far) {
        if (spawn) {
            spawn->flags &= ~1;
            spawn = 0;
        }
        g_pGameState->Send(EV_GAME, 0, this);
        gone = 1;
    }
}
struct AreaDef { Rect area; s16 x, y; u32 group; u8 p10[2]; u16 type; u8 p14[2], flags; HEAP_DELETE AreaDef() { flags = 2; } };
void Enemy::ThrowPart() {
    s16 px = ToWorldX(x);
    s16 py = ToWorldY(y);
    /* The two tests leave no code; without them d is folded into k. */
    AreaDef *k = new AreaDef;
    AreaDef *d = k;
    if (px) d = k;
    if (py) d = k;
    d->area.l = px - 16;
    d->area.t = py - 16;
    d->area.r = px + 32;
    d->area.b = py + 32;
    d->group = 0;
    d->x = px;
    d->y = py;
    d->type = 7;
    AddToEntityDefList(g_pGameState, d);
}

struct Walker : Enemy {
    u8 p110, p111, p112[2]; u32 *images;    /* 110, 114 */
    u8 floats, tough, heat, hits, p11C, p11D, blue; /* 118 .. 11E */
    void WalkA() asm("StartAnimSequence4A");
    void WalkB() asm("StartAnimSequence4B");
    void WalkC() asm("StartAnimSequence4C");
    Walker(SpawnDef *s, u32 *pics, u8 hard, u8 b);
    ~Walker();
};
Walker::Walker(SpawnDef *s, u32 *pics, u8 hard, u8 b) : Enemy(pics, s) {
    tough = hard;
    blue = b;
    images = pics;
    p111 = 0;
    if (tough) {
        p11D = 1;
        heat = 0;
        hits = 3;
        p11C = 1;
        ctx->SetColour(heat + 0x40, 0x40, 0x40);
    }
    if (blue) ctx->SetColour(0x4B, 0x80, 0xFF);
    floats = spawn->type >= 0x56 && spawn->type <= 0x58;
    if (!floats) solid = 1;
    switch (spawn->type) {
    case 0: case 86: case 112: case 115:
        EntitySetState(this, (TickFn)&Walker::WalkA);
        break;
    case 3: case 87: case 113: case 116:
        EntitySetState(this, (TickFn)&Walker::WalkB);
        break;
    case 4: case 88: case 114: case 117:
        EntitySetState(this, (TickFn)&Walker::WalkC);
        break;
    }
    StandOnFloor();
}

struct HoverRobot : Enemy {
    Entity *arm; s16 p114, p116; s32 voice; /* 110, 114, 118 */
    void Tick() asm("CollectibleTickWithSoundPanning");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerSpawnMultipleProjectiles");
    HoverRobot(SpawnDef *s);
    ~HoverRobot();
};
HoverRobot::HoverRobot(SpawnDef *s) : Enemy(SPR_SKULL_ROBOT_HOVER, s) {
    SetEntityFacingDirection(this, 1);
    SetEvent((EventFn)&HoverRobot::OnEvent);
    SetRender((TickFn)&Enemy::Sway);
    SetTick((TickFn)&HoverRobot::Tick);
    p10C = 1;
    arm = new Entity(SPR_FX_ROBOT_HOVER, 0x3CB, spawn->x, spawn->y, 0);
    arm->ctx->SetBlend(1);
    arm->SetRender((TickFn)&Enemy::Sway);
    SetEntityFacingDirection(arm, 1);
    SetupEntityScaleCallbacks(arm);
    AddEntityToSortedRenderList(g_pGameState, arm);
    p114 = 0;
    p116 = 0;
    voice = PlayEntityPositionSound(this, FX_SKULL_ROBOT_HOVER);
}

struct TimedMine : Enemy {
    u8 delay;                               /* 110 */
    void Tick() asm("CollectibleFrameConditionalTick");
    TimedMine(SpawnDef *s);
    ~TimedMine();
};
TimedMine::TimedMine(SpawnDef *s) : Enemy(0x52186E1C, s) {
    SetEntityFacingDirection(this, 1);
    solid = 0;
    p10C = 1;
    delay = (u32)spawn->group % 152;
    if ((u16)(g_pGameState->frame % 76 - delay) >= 2) {
        SetTick((TickFn)&TimedMine::Tick);
        SetAnimationLoopFrame(this, 0x84100084);
        SetAnimationSpriteCallback(this, 0x84100084);
    }
    StandOnFloor();
}
struct PokeMonkey : Enemy {
    u8 delay;                               /* 110 */
    void Poke() asm("PokeMonkeyState_Poke");
    void Idle() asm("PokeMonkeyState_Idle");
    PokeMonkey(SpawnDef *s);
    ~PokeMonkey();
};
PokeMonkey::PokeMonkey(SpawnDef *s) : Enemy(D_8009B53C, s) {
    solid = 1;
    p10C = 1;
    delay = spawn->group & 0x7F;
    if ((g_pGameState->frame & 0x7F) - delay < 2) EntitySetState(this, (TickFn)&PokeMonkey::Poke);
    else EntitySetState(this, (TickFn)&PokeMonkey::Idle);
    StandOnFloor();
}
struct EatMonkey : Enemy {
    u8 kind;                                /* 110 */
    void Idle() asm("EatMonkeyState_Idle");
    EatMonkey(SpawnDef *s);
    ~EatMonkey();
};
EatMonkey::EatMonkey(SpawnDef *s) : Enemy(D_8009B54C, s) {
    solid = 1;
    p10C = 0;
    kind = 0;
    if (spawn->type == 0x6A) kind = 1;
    else if (spawn->type == 0x6B) kind = 2;
    StandOnFloor();
    EntitySetState(this, (TickFn)&EatMonkey::Idle);
}
struct HeadShooter : Enemy {
    u8 p110, loops;                         /* 110, 111 */
    s32 OnThrow(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerSpawnWalkingEnemy");
    s32 OnCount(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerTimerCountdown");
    s32 OnCue(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerAnimationSwitch");
    s32 OnRest(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerCountdownToWalkWithSprite");
    void Shoot() asm("HeadShooterMonkeyState_ShootFirst");
    HeadShooter(SpawnDef *s);
    ~HeadShooter();
};
HeadShooter::HeadShooter(SpawnDef *s) : Enemy(D_8009B524, s) {
    solid = 1;
    SetEvent((EventFn)&HeadShooter::OnThrow);
    StandOnFloor();
    p110 = 0;
    loops = 1;
    EntitySetState(this, (TickFn)&HeadShooter::Shoot);
}
s32 HeadShooter::OnCount(u16 ev, s32 arg, Entity *from) {
    s32 result = Base(ev, from);
    if (ev == EV_ANIM_END && loops) {
        if (--loops == 0) EntityProcessCallbackQueue(this);
    }
    return result;
}
s32 HeadShooter::OnCue(u16 ev, s32 arg, Entity *from) {
    s32 result = Base(ev, from);
    switch (ev) {
    case EV_ANIM_END:
        if (loops) {
            if (--loops == 0) SetAnimationTargetFrameIndex(this, -1);
        } else EntityProcessCallbackQueue(this);
        break;
    case EV_ANIM_CUE:
        if (arg == 0x01084280) SetRender((TickFn)&Enemy::Sway);
        break;
    }
    return result;
}
s32 HeadShooter::OnRest(u16 ev, s32 arg, Entity *from) {
    s32 result = Base(ev, from);
    if (ev == EV_ANIM_END) {
        if (!loops) {
            SetEvent((EventFn)&Enemy::OnEvent);
            SetEntitySpriteId(this, SPR_SKULL_NORM_POKE_IDLE_1, 1);
        } else if (--loops == 0) SetAnimationTargetFrameIndex(this, -1);
    }
    return result;
}

struct EnemySpawner : EntityBase {
    Point at; s16 wait, p22; SpawnDef *spawn; u8 on; /* 1C, 20, 24, 28 */
    void Tick() asm("EnemySpawnerTickCallback");
    EnemySpawner(SpawnDef *s);
    ~EnemySpawner();
};
EnemySpawner::EnemySpawner(SpawnDef *s) : EntityBase(900) {
    spawn = s;
    at.x = s->x;
    at.y = s->y;
    SetTick((TickFn)&EnemySpawner::Tick);
    on = 1;
    wait = 120;
}
struct PathHazard : Entity {
    Point home; Point *points; s16 count, along; u8 p10C, p10D[3]; s32 voice; /* 100, 104, 108, 10A, 10C, 110 */
    void Tick() asm("SoundEmitterIdleTickCallback");
    PathHazard(SpawnDef *s);
    ~PathHazard();
};
PathHazard::PathHazard(SpawnDef *s) : Entity(SPR_SKULL_DRIVEY_RUN_BOMBER, 0x3CA, s->x, s->y, 0) {
    SetTick((TickFn)&PathHazard::Tick);
    allocSize = 900;
    home.x = x;
    home.y = y;
    u16 path = s->group;
    if (path) {
        GetEntitySpawnData(g_pGameState, path, &points, &count);
        if (count) {
            Point at;
            along = 0;
            InterpolateTimedPathPosition(&along, &at, points, count, 8);
            x = home.x + at.x;
            y = home.y + at.y;
        } else path = 0;
    }
    if (!path) {
        points = 0;
        x = home.x;
        y = home.y;
    }
    p10C = 0;
    voice = PlayEntityPositionSound(this, FX_SKULL_BOMBER_FLY);
}

/* Follows a path; may turn round, or go round only once. */
struct PathWalker : Enemy {
    Point home; Point *points; s16 count, along; u8 p11C[4]; u32 *images; u8 p124[4]; s32 voice; u8 closed, turns; /* 110 .. 12D */
    void Follow() asm("EntityFollowPathWithWrapping");
    void Turn() asm("EnemyEnterSoundEmitterState");
    void Start() asm("EnemyStartMovingWithSound");
    void Tick() asm("SoundEmitterStunnedTickCallback");
    s32 OnPlain(u16 ev, s32 arg, Entity *from) asm("EntitySimpleEventPassthrough");
    void Arrived() asm("EntityInitSoundEmitterState");
};
void PathWalker::Follow() {
    s16 was = x;
    Point at;
    along++;
    InterpolateTimedPathPosition(&along, &at, points, count, 8);
    x = home.x + at.x;
    y = home.y + at.y;
    if (turns) {
        if (x < was ? flipX == 1 : (x > was && !flipX)) EntitySetState(this, (TickFn)&PathWalker::Turn);
    }
    if (closed) {
        if (at.x == points[count - 1].x && at.y == points[count - 1].y) along = 0;
    }
}
void PathWalker::Start() {
    if (spawn->type == 0x1B) voice = PlayEntityPositionSound(this, FX_SKULL_FLAP);
    hit = 0;
    ctx->visible = 1;
    if (points) SetRender((TickFn)&PathWalker::Follow);
    SetEvent((EventFn)&PathWalker::OnPlain);
    SetTick((TickFn)&PathWalker::Tick);
    SetEntitySpriteId(this, images[2], 1);
    SetQueued((TickFn)&PathWalker::Arrived);
}
