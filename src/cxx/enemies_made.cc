/*
 * Enemies: what they share, and how the kinds are made.
 *
 * @symbol __6EntityUisssUc           InitEntitySprite
 * @symbol __6EntityPUisss            InitEntityWithSprite
 * @symbol __10EntityBases            InitMenuEntityWithVtable
 * @symbol _vt.5Enemy                 D_80010DE4
 * @symbol __6WalkerP8SpawnDefPUiUcUc CreateCollectibleWithFlags
 * @symbol _vt.6Walker                D_80010DC4
 * @symbol __10HoverRobotP8SpawnDef   InitHoverRobot
 * @symbol _vt.10HoverRobot           D_80010C44
 * @symbol __9TimedMineP8SpawnDef     InitAnimatedTimedCollectible
 * @symbol _vt.9TimedMine             D_80010CA4
 * @symbol __10PokeMonkeyP8SpawnDef   InitPokeMonkey
 * @symbol _vt.10PokeMonkey           D_80010CC4
 * @symbol __9EatMonkeyP8SpawnDef     InitEatMonkey
 * @symbol _vt.9EatMonkey             D_80010C84
 * @symbol __11HeadShooterP8SpawnDef  InitHeadShooterMonkey
 * @symbol _vt.11HeadShooter          D_80010D24
 * @symbol __12EnemySpawnerP8SpawnDef InitTimerBasedMenuEntity
 * @symbol _vt.12EnemySpawner         D_80010D04
 * @symbol __10PathHazardP8SpawnDef   InitPathFollowingHazard
 * @symbol _vt.10PathHazard           D_80010CE4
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
#include "enemy.hh"
extern "C" {
extern u32 D_8009B53C[], D_8009B54C[], D_8009B524[];
void AddToEntityDefList(GameState *gs, void *d);
}
inline Enemy::Enemy(SpawnDef *s, u32 image) : Entity(image, 0x3CA, s->x, s->y - 1, 0) { Setup(s); }
inline Enemy::Enemy(SpawnDef *s, u32 *images) : Entity(images, 0x3CA, s->x, s->y - 1) { Setup(s); }
void Enemy::Setup(SpawnDef *s) {
    allocSize = 900;
    spawn = s;
    hit = 0;
    gone = 0;
    timer = 0;
    attacker = 0;
    harm = 0;
    hasDebris = 0;
    SetTick((TickFn)&Enemy::Tick);
    SetEvent((EventFn)&Enemy::OnEvent);
    mask = 4;
    p70 = 0;
    SetupEntityScaleCallbacks(this);
    TakeZoneColour();
}
void Enemy::DropFarAway() {
    s32 far = !gone && !attacker && IsEntityOffScreen(this) && (!spawn || IsEntityOffScreen_EntityLoop(g_pGameState, spawn));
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

Walker::Walker(SpawnDef *s, u32 *pics, u8 hard, u8 b) : Enemy(s, pics) {
    hot = hard;
    blue = b;
    images = pics;
    waitOneLoop = 0;
    if (hot) {
        sparkWait = 1;
        heat = 0;
        phase = 3;
        phaseLeft = 1;
        ctx->SetColour(heat + 0x40, 0x40, 0x40);
    }
    if (blue) ctx->SetColour(0x4B, 0x80, 0xFF);
    canLook = spawn->type >= 0x56 && spawn->type <= 0x58;
    if (!canLook) hasDebris = 1;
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

HoverRobot::HoverRobot(SpawnDef *s) : Enemy(s, SPR_SKULL_ROBOT_HOVER) {
    SetEntityFacingDirection(this, 1);
    SetEvent((EventFn)&HoverRobot::OnShootEvent);
    SetRender((TickFn)&Enemy::MovePath);
    SetTick((TickFn)&HoverRobot::Tick);
    harm = 1;
    part = new Entity(SPR_FX_ROBOT_HOVER, 0x3CB, spawn->x, spawn->y, 0);
    part->ctx->SetBlend(1);
    part->SetRender((TickFn)&Enemy::MovePath);
    SetEntityFacingDirection(part, 1);
    SetupEntityScaleCallbacks(part);
    AddEntityToSortedRenderList(g_pGameState, part);
    dropped.x = 0;
    dropped.y = 0;
    voice = PlayEntityPositionSound(this, FX_SKULL_ROBOT_HOVER);
}

TimedMine::TimedMine(SpawnDef *s) : Enemy(s, 0x52186E1C) {
    SetEntityFacingDirection(this, 1);
    hasDebris = 0;
    harm = 1;
    phase = (u32)spawn->group % 152;
    if ((u16)(g_pGameState->frame % 76 - phase) >= 2) {
        SetTick((TickFn)&TimedMine::WaitTick);
        SetAnimationLoopFrame(this, 0x84100084);
        SetAnimationSpriteCallback(this, 0x84100084);
    }
    StandOnFloor();
}
PokeMonkey::PokeMonkey(SpawnDef *s) : Enemy(s, D_8009B53C) {
    hasDebris = 1;
    harm = 1;
    phase = spawn->group & 0x7F;
    if ((g_pGameState->frame & 0x7F) - phase < 2) EntitySetState(this, (TickFn)&PokeMonkey::Poke);
    else EntitySetState(this, (TickFn)&PokeMonkey::Idle);
    StandOnFloor();
}
EatMonkey::EatMonkey(SpawnDef *s) : Enemy(s, D_8009B54C) {
    hasDebris = 1;
    harm = 0;
    laps = 0;
    if (spawn->type == 0x6A) laps = 1;
    else if (spawn->type == 0x6B) laps = 2;
    StandOnFloor();
    EntitySetState(this, (TickFn)&EatMonkey::Idle);
}
HeadShooter::HeadShooter(SpawnDef *s) : Enemy(s, D_8009B524) {
    hasDebris = 1;
    SetEvent((EventFn)&HeadShooter::OnThrowEvent);
    StandOnFloor();
    shots = 0;
    which = 1;
    EntitySetState(this, (TickFn)&HeadShooter::ShootFirst);
}
s32 EatMonkey::OnEatEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev, from);
    if (ev == EV_ANIM_END && left) {
        if (--left == 0) EntityProcessCallbackQueue(this);
    }
    return result;
}
s32 EatMonkey::OnRunEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev, from);
    switch (ev) {
    case EV_ANIM_END:
        if (left) {
            if (--left == 0) SetAnimationTargetFrameIndex(this, -1);
        } else EntityProcessCallbackQueue(this);
        break;
    case EV_ANIM_CUE:
        if (arg == 0x01084280) SetRender((TickFn)&Enemy::MovePath);
        break;
    }
    return result;
}
s32 PokeMonkey::OnLookEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev, from);
    if (ev == EV_ANIM_END) {
        if (!looks) {
            SetEvent((EventFn)&Enemy::OnEvent);
            SetEntitySpriteId(this, SPR_SKULL_NORM_POKE_IDLE_1, 1);
        } else if (--looks == 0) SetAnimationTargetFrameIndex(this, -1);
    }
    return result;
}

EnemySpawner::EnemySpawner(SpawnDef *s) : EntityBase(900) {
    spawn = s;
    at.x = s->x;
    at.y = s->y;
    SetTick((TickFn)&EnemySpawner::Tick);
    kind = 1;
    wait = 120;
}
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

void PathEnemy::Follow() {
    s16 was = x;
    Point at;
    along++;
    InterpolateTimedPathPosition(&along, &at, points, count, 8);
    x = home.x + at.x;
    y = home.y + at.y;
    if (turns) {
        if (x < was ? flipX == 1 : (x > was && !flipX)) EntitySetState(this, (TickFn)&PathEnemy::Turn);
    }
    if (closed) {
        if (at.x == points[count - 1].x && at.y == points[count - 1].y) along = 0;
    }
}
void PathEnemy::Recover() {
    if (spawn->type == 0x1B) voice = PlayEntityPositionSound(this, FX_SKULL_FLAP);
    hit = 0;
    ctx->visible = 1;
    if (points) SetRender((TickFn)&PathEnemy::Follow);
    SetEvent((EventFn)&PathEnemy::OnRecoverEvent);
    SetTick((TickFn)&PathEnemy::StunnedTick);
    SetEntitySpriteId(this, images[2], 1);
    SetQueued((TickFn)&PathEnemy::Fly);
}
