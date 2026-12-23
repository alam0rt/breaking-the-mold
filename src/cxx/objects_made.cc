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
#include "cues.hh"
extern "C" {
extern u32 flyingBirdSprites[] asm("D_8009B854"), smallBirdSprites[] asm("D_8009B844"), bubbleSprites[] asm("D_8009B6BC"), decorationSprites[] asm("D_8009B430");
extern s32 shrinkSizes[] asm("D_8009B6E4");
s32 PlayGameSoundById(u16 id, s32 x);
}
FlyingBird::FlyingBird(SpawnDef *s) : Enemy(s, flyingBirdSprites) {
    SetTick((TickFn)&FlyingBird::Tick);
    home.x = x;
    home.y = y;
    u16 path = spawn->group;
    if (path) {
        SetRender((TickFn)&FlyingBird::Follow);
        g_pGameState->SwitchMap(path, &points, &count);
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
    goesWithHead = 0;
    voice = Play(FX_BIRD_FLY_01);
    SetState((TickFn)&FlyingBird::Fly);
}
void FlyingBird::Follow() {
    s16 was = x;
    Point at;
    along++;
    InterpolateTimedPathPosition(&along, &at, points, count, 8);
    x = home.x + at.x;
    y = home.y + at.y;
    if (x < was ? flipX : (x > was && !flipX)) SetState((TickFn)&FlyingBird::Turn);
}
SmallBird::SmallBird(SpawnDef *s) : Enemy(s, smallBirdSprites) {
    if (spawn->type == 0x34) SetState((TickFn)&SmallBird::WalkA);
    else SetState((TickFn)&SmallBird::WalkB);
    mask = 0;
    goesWithHead = 0;
    StandOnFloor();
}
void SmallBird::Turn() {
    SetFlipX(2);
    SetRender(0);
    SetTick((TickFn)&SmallBird::Tick);
    SetEvent((EventFn)&SmallBird::OnEndEvent);
    SetSprite(SPR_SMALL_BIRD_RUN_TURN_01, 1);
    SetQueued((TickFn)&SmallBird::Idle);
}

Bubble::Bubble(SpawnDef *s) : Entity(bubbleSprites, 0x3CA, s->x, s->y) {
    allocSize = 900;
    spawn = s;
    UseWorldScale();
    timer = 0;
    home.x = x;
    home.y = y;
    u16 path = spawn->group;
    if (path) {
        SetRender((TickFn)&Bubble::Follow);
        g_pGameState->SwitchMap(path, &points, &count);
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
    SetState((TickFn)&Bubble::Idle);
    mask = 0;
    goesWithHead = 0;
}
void Bubble::Grow() {
    SetTick((TickFn)&Bubble::Tick);
    SetEvent((EventFn)&Bubble::OnGrowEvent);
    SetSprite(SPR_OBJECT_BUBBLE_BOUNCE_REGENERATE, 1);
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
    SetSprite(images[1], 1);
    SetLoopByCue(CUE_LOOP_START);
    SetLastByCue(CUE_LOOP_END);
    SetFrame(0);
    SetQueued((TickFn)&FireVent::GoOut);
}
void FireVent::Smoke() {
    x += off.x;
    y += off.y;
    ctx->visible = 1;
    SetTick((TickFn)&FireVent::SmokeTick);
    SetEvent((EventFn)&FireVent::OnEndEvent);
    SetSprite(images[0], 1);
    SetQueued((TickFn)&FireVent::Burn);
}
void FireWall::Burn() {
    timer = 30;
    g_pGameState->shake = 29;
    ctx->visible = 1;
    SetTick((TickFn)&FireWall::BurnTick);
    SetEvent((EventFn)&FireWall::OnBurnEvent);
    SetSprite(SPR_OBJECT_FIRE_WALL, 1);
    SetLoopByCue(CUE_LOOP_START);
    SetLastByCue(CUE_LOOP_END);
    SetFrame(0);
    SetQueued((TickFn)&FireWall::Move);
}
void SideBlast::Burn() {
    ctx->visible = 1;
    SetTick((TickFn)&SideBlast::BurnTick);
    SetEvent((EventFn)&SideBlast::OnEvent);
    SetSprite(SPR_UNNAMED_SIDE_BLAST, 1);
    SetQueued((TickFn)&SideBlast::Hide);
}
s32 SideBlast::OnEvent(u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case EV_ANIM_END:
        if (second) done = 1;
        ProcessQueue();
        break;
    case EV_ANIM_CUE:
        switch ((u32)arg) {
        case CUE_SIDE_BLAST:
        case CUE_SIDE_BLAST_2: {
            Point at;
            at.x = x;
            at.y = y;
            Particle *p = new Particle(SPR_UNNAMED_SIDE_BLAST, at, flipX, baseScaleX, 0x3D4, 0);
            g_pGameState->Add(p);
            p->ctx->SetBlend(1);
            break;
        }
        case CUE_SECOND_BLAST:
            if (!second) g_pGameState->Add(new SideBlast(spawn, 1));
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
    if ((u32)spawn->group < 15) SetFrame(spawn->group);
    SetAnimating(0);
    back = new Entity(SPR_OBJECT_TEXT_BOX, 0x3DD, spawn->x - 30, spawn->y + 2, 0);
    g_pGameState->Add(back);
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
    if (g_pGameState->worldScale == 0xC000 && !g_pGameState->level.FullSizeObjects()) UseWorldScale();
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
Decoration::Decoration(SpawnDef *s) : Entity(decorationSprites[s->group], 0x3C5, s->x, s->y - 1, 0) {
    ctx->SetBlend(1);
    spawn = s;
    SetTick((TickFn)&Decoration::Tick);
}

void TeleporterOut::Tick() {
    if (left) {
        left--;
        if (left < 32) SetSize((shrinkSizes[left & 7] * size) >> 8);
        else if (left >= 60) SetSize(size - (left - 60) * (size / 30));
    } else SetState((TickFn)&TeleporterOut::Burst);
    if (glow) glow->SetSize(baseScaleX);
    Entity::Update();
}
void TeleporterIn::Leave() {
    left = 108;
    SetSprite(SPR_OBJECT_LEVEL_EXIT_BALL_IDLE, 1);
    SetTick((TickFn)&TeleporterIn::LeaveTick);
    if (sign) {
        if (spawn->type == 0x68) sign->SetSprite(SPR_OBJECT_CURLY_BONUS_EXIT, 1);
        else if (spawn->type == 0x69) sign->SetSprite(SPR_OBJECT_LEVEL_EXIT_1970_TACK_ON_1, 1);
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
