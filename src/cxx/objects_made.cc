/*
 * Setting up birds, bubbles, fire, text boxes, electric beams, teleporters and
 * the hidden things that make sounds or let something drift past.
 *
 * @symbol __6EntityUisssUc           InitEntitySprite
 * @symbol __6EntityPUisss            InitEntityWithSprite
 * @symbol __10EntityBases            InitMenuEntityWithVtable
 * @symbol __8ParticleUiG5PointUcisUc InitParticleEntity
 * @symbol __5EnemyP8SpawnDefPUi      CreateCollectibleFromSpawn
 * @symbol __10FlyingBirdP8SpawnDef   InitFlyingBird
 * @symbol _vt.10FlyingBird           D_800111E8
 * @symbol __9SmallBirdP8SpawnDef     InitFloatingPlatformEntity
 * @symbol _vt.9SmallBird             D_80011208
 * @symbol __6BubbleP8SpawnDef        InitBounceableClayEntity
 * @symbol _vt.6Bubble                D_80011128
 * @symbol __7TextBoxP8SpawnDef       InitTextBoxEntity
 * @symbol _vt.7TextBox               D_800111A8
 * @symbol __11ElectroBeamUis         InitSwitchBlockEntity
 * @symbol _vt.11ElectroBeam          D_800110E8
 * @symbol __10DecorationP8SpawnDef   InitIndexedSpriteEntity
 * @symbol _vt.10Decoration           D_80011068
 * @symbol __11DriftSourceP8SpawnDef  InitEnemySpawnerEntity
 * @symbol _vt.11DriftSource          D_800110C8
 * @symbol __9SoundSpotP8SpawnDef     InitCameraTrackingEntity
 * @symbol _vt.9SoundSpot             D_80011048
 * @symbol __9SideBlastP8SpawnDefUc   InitDirectionalScaledEntity
 * @const FlyingBirdState_Fly D_800A5B48
 * @const FlyingBirdState_Turn D_800A5B50
 * @const StartAnimSequence13Frames D_800A5B38
 * @const StartAnimSequence7Frames D_800A5B40
 * @const BounceClay_IdleState D_800A5B00
 * @const TeleporterExitState D_800A5B28
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "object.hh"
extern "C" {
extern u32 D_8009B854[], D_8009B844[], D_8009B6BC[], D_8009B430[];
extern s32 D_8009B6E4[];
s32 PlayGameSoundById(u16 id, s32 x);
}
FlyingBird::FlyingBird(SpawnDef *s) : Enemy(s, D_8009B854) {
    SetTick((TickFn)&FlyingBird::Tick);
    home.x = x;
    home.y = y;
    u16 path = spawn->group;
    if (path) {
        SetRender((TickFn)&FlyingBird::Follow);
        GetEntitySpawnData(g_pGameState, path, &points, &count);
        if (count) {
            Point at;
            along = g_pGameState->frame % (count * 8);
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
    mask = 0;
    p70 = 0;
    voice = PlayEntityPositionSound(this, FX_BIRD_FLY_01);
    EntitySetState(this, (TickFn)&FlyingBird::Fly);
}
void FlyingBird::Follow() {
    s16 was = x;
    Point at;
    along++;
    InterpolateTimedPathPosition(&along, &at, points, count, 8);
    x = home.x + at.x;
    y = home.y + at.y;
    if (x < was ? flipX : (x > was && !flipX)) EntitySetState(this, (TickFn)&FlyingBird::Turn);
}
SmallBird::SmallBird(SpawnDef *s) : Enemy(s, D_8009B844) {
    if (spawn->type == 0x34) EntitySetState(this, (TickFn)&SmallBird::WalkA);
    else EntitySetState(this, (TickFn)&SmallBird::WalkB);
    mask = 0;
    p70 = 0;
    StandOnFloor();
}
void SmallBird::Turn() {
    SetEntityFacingDirection(this, 2);
    SetRender(0);
    SetTick((TickFn)&SmallBird::Tick);
    SetEvent((EventFn)&SmallBird::OnEndEvent);
    SetEntitySpriteId(this, SPR_SMALL_BIRD_RUN_TURN_01, 1);
    SetQueued((TickFn)&SmallBird::Idle);
}

Bubble::Bubble(SpawnDef *s) : Entity(D_8009B6BC, 0x3CA, s->x, s->y) {
    allocSize = 900;
    spawn = s;
    SetupEntityScaleCallbacks(this);
    timer = 0;
    home.x = x;
    home.y = y;
    u16 path = spawn->group;
    if (path) {
        SetRender((TickFn)&Bubble::Follow);
        GetEntitySpawnData(g_pGameState, path, &points, &count);
        if (count) {
            Point at;
            along = g_pGameState->frame % (count * 8);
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
    EntitySetState(this, (TickFn)&Bubble::Idle);
    mask = 0;
    p70 = 0;
}
void Bubble::Grow() {
    SetTick((TickFn)&Bubble::Tick);
    SetEvent((EventFn)&Bubble::OnGrowEvent);
    SetEntitySpriteId(this, SPR_OBJECT_BUBBLE_BOUNCE_REGENERATE, 1);
    ctx->visible = 1;
    SetQueued((TickFn)&Bubble::Idle);
}

void FireVent::Burn() {
    x -= off.x;
    y -= off.y;
    if (spawn->type == 0x22 || spawn->type == 0x23 || spawn->type == 0x24) g_pGameState->shake = 29;
    if (spawn->type == 0x21) {
        odd = (odd + 1) & 1;
        if (!odd) loops = 2;
        else loops = 4;
    } else if (spawn->type == 0x24) {
        odd = (odd + 1) & 1;
        if (!odd) loops = 2;
        else loops = 3;
    } else if (spawn->type == 0x20 || spawn->type == 0x23) loops = 3;
    else loops = 1;
    ctx->visible = 1;
    SetTick((TickFn)&FireVent::BurnTick);
    SetEvent((EventFn)&FireVent::OnBurnEvent);
    SetEntitySpriteId(this, images[1], 1);
    SetAnimationLoopFrame(this, 0x01084280);
    SetAnimationSpriteCallback(this, 0x02421405);
    SetAnimationFrameIndex(this, 0);
    SetQueued((TickFn)&FireVent::GoOut);
}
void FireVent::Smoke() {
    x += off.x;
    y += off.y;
    ctx->visible = 1;
    SetTick((TickFn)&FireVent::SmokeTick);
    SetEvent((EventFn)&FireVent::OnEndEvent);
    SetEntitySpriteId(this, images[0], 1);
    SetQueued((TickFn)&FireVent::Burn);
}
void FireWall::Burn() {
    timer = 30;
    g_pGameState->shake = 29;
    ctx->visible = 1;
    SetTick((TickFn)&FireWall::BurnTick);
    SetEvent((EventFn)&FireWall::OnBurnEvent);
    SetEntitySpriteId(this, SPR_OBJECT_FIRE_WALL, 1);
    SetAnimationLoopFrame(this, 0x01084280);
    SetAnimationSpriteCallback(this, 0x02421405);
    SetAnimationFrameIndex(this, 0);
    SetQueued((TickFn)&FireWall::Move);
}
void SideBlast::Burn() {
    ctx->visible = 1;
    SetTick((TickFn)&SideBlast::BurnTick);
    SetEvent((EventFn)&SideBlast::OnEvent);
    SetEntitySpriteId(this, 0xFC209480, 1);
    SetQueued((TickFn)&SideBlast::Hide);
}
s32 SideBlast::OnEvent(u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case EV_ANIM_END:
        if (second) done = 1;
        EntityProcessCallbackQueue(this);
        break;
    case EV_ANIM_CUE:
        switch ((u32)arg) {
        case 0x070E0185:
        case 0x870E0184: {
            Point at;
            at.x = x;
            at.y = y;
            Particle *p = new Particle(0xFC209480, at, flipX, baseScaleX, 0x3D4, 0);
            AddEntityToSortedRenderList(g_pGameState, p);
            p->ctx->SetBlend(1);
            break;
        }
        case 0x6C1951CD:
            if (!second) AddEntityToSortedRenderList(g_pGameState, new SideBlast(spawn, 1));
            break;
        }
        break;
    }
    return 0;
}

TextBox::TextBox(SpawnDef *s) : Entity(SPR_OBJECT_TEXT_BOX_MESSAGES, 0x3DE, s->x - 30, s->y + 2, 0) {
    allocSize = 900;
    spawn = s;
    SetTick((TickFn)&TextBox::Tick);
    SetEvent((EventFn)&TextBox::OnEvent);
    phase = g_pGameState->frame & 3;
    if ((u32)spawn->group < 15) SetAnimationFrameIndex(this, spawn->group);
    SetAnimationActive(this, 0);
    back = new Entity(SPR_OBJECT_TEXT_BOX, 0x3DD, spawn->x - 30, spawn->y + 2, 0);
    AddEntityToSortedRenderList(g_pGameState, back);
    read = 0;
    step = 0;
}

ElectroBeam::ElectroBeam(u32 sprite, s16 z) : Entity(sprite, z, 160, 120, 0) {
    allocSize = 901;
    gone = 0;
    from = 0;
    to = 0;
    fromOff.x = 0;
    fromOff.y = 0;
    toOff.x = 0;
    toOff.y = 0;
    if (g_pGameState->worldScale == 0xC000 && !((GetLevelFlags(&g_pGameState->level) >> 11) & 1)) SetupEntityScaleCallbacks(this);
    SetTick((TickFn)&ElectroBeam::Tick);
    SetEvent((EventFn)&ElectroBeam::OnEvent);
    squash = 1;
    drawAlways = 1;
    ctx->SetBlend(1);
}
s32 ElectroBeam::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_GONE) gone = 1;
    return 0;
}
Decoration::Decoration(SpawnDef *s) : Entity(D_8009B430[s->group], 0x3C5, s->x, s->y - 1, 0) {
    ctx->SetBlend(1);
    spawn = s;
    SetTick((TickFn)&Decoration::Tick);
}

void TeleporterOut::Tick() {
    if (left) {
        left--;
        if (left < 32) SetSize((D_8009B6E4[left & 7] * size) >> 8);
        else if (left >= 60) SetSize(size - (left - 60) * (size / 30));
    } else EntitySetState(this, (TickFn)&TeleporterOut::Burst);
    if (glow) glow->SetSize(baseScaleX);
    EntityUpdateCallback(this);
}
void TeleporterIn::Leave() {
    left = 108;
    SetEntitySpriteId(this, SPR_OBJECT_LEVEL_EXIT_BALL_IDLE, 1);
    SetTick((TickFn)&TeleporterIn::LeaveTick);
    if (sign) {
        if (spawn->type == 0x68) SetEntitySpriteId(sign, SPR_OBJECT_CURLY_BONUS_EXIT, 1);
        else if (spawn->type == 0x69) SetEntitySpriteId(sign, SPR_OBJECT_LEVEL_EXIT_1970_TACK_ON_1, 1);
    }
}

DriftSource::DriftSource(SpawnDef *s) : EntityBase(100) {
    parallaxX = 0x8000;
    parallaxY = 0x8000;
    spawn = s;
    at.x = s->x;
    at.y = s->y;
    SetTick((TickFn)&DriftSource::Tick);
    wait = (rand() & 0x7F) + 8;
}
SoundSpot::SoundSpot(SpawnDef *s) : EntityBase(1100) {
    spawn = s;
    x = s->x;
    voice = PlayGameSoundById(spawn->group, x - g_pGameState->camX);
    SetTick((TickFn)&SoundSpot::Tick);
}
