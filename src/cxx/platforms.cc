/*
 * The small birds: some hop about on the ground until something scares them,
 * some fly along a path.
 */
#include "asset_names.hh"
#include "object.hh"
#include "effects.hh"

TickFn shortWalk[] asm("D_8009B7A4") = {
    (TickFn)&SmallBird::Run1, (TickFn)&SmallBird::Turn, (TickFn)&SmallBird::Run2,
    (TickFn)&SmallBird::Turn, (TickFn)&SmallBird::Run3, (TickFn)&SmallBird::Turn,
    (TickFn)&SmallBird::WalkB
};
TickFn longWalk[] asm("D_8009B7DC") = {
    (TickFn)&SmallBird::Run1, (TickFn)&SmallBird::Turn, (TickFn)&SmallBird::Run2,
    (TickFn)&SmallBird::Turn, (TickFn)&SmallBird::Run1, (TickFn)&SmallBird::Turn,
    (TickFn)&SmallBird::Run1, (TickFn)&SmallBird::Turn, (TickFn)&SmallBird::Run2,
    (TickFn)&SmallBird::Turn, (TickFn)&SmallBird::Run1, (TickFn)&SmallBird::Turn,
    (TickFn)&SmallBird::WalkA
};
u32 smallBirdSprites[] asm("D_8009B844") = {
    SPR_SMALL_BIRD_RUN_IDLE_01, SPR_SMALL_BIRD_RUN_01, SPR_SMALL_BIRD_RUN_TURN_01, 0
};
u32 flyingBirdSprites[] asm("D_8009B854") = { SPR_SMALL_BIRD_FLY_01, SPR_SMALL_BIRD_FLY_TURN_01, 0 };

SmallBird::SmallBird(SpawnDef *s) : Enemy(s, smallBirdSprites) {
    if (spawn->type == 0x34) SetState((TickFn)&SmallBird::WalkA);
    else SetState((TickFn)&SmallBird::WalkB);
    mask = 0;
    goesWithHead = 0;
    StandOnFloor();
}

/* Harmless to touch at full size, dangerous to a shrunken player. */
void SmallBird::Tick() {
    u8 small = g_pGameState->subject->scaleX == 0x8000;
    if (small) mask = 4;
    else mask = 0;
    Update();
    if (small) {
        HitBox(2, EV_HURT, 0);
    } else if (Touches(2)) {
        LetGo();
        FreeSpawn();
        Remove();
        Point pos;
        pos.x = x;
        pos.y = y;
        g_pGameState->Add(new Particle(SPR_SMALL_BIRD_SQUISH_01, pos, flipX, baseScaleX, 0x3D4, 0));
    }
    if (hit) {
        LetGo();
        FreeSpawn();
        Remove();
        Point pos;
        pos.x = x;
        pos.y = y - 10;
        g_pGameState->Add(new Particle(SPR_SMALL_EXPLODE_01, pos, flipX, baseScaleX, 0x3D4, 0));
    }
    DropFarAway();
}

s32 SmallBird::OnRunEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END && delay && --delay == 0) ProcessQueue();
    return result;
}
void SmallBird::Follow() {
    MovePath();
    u8 tile = TileAt(x, y - 7);
    if (tile && tile < 0x3C) y = CalcEntityYFromTileHeight(this, tile, x, y - 7);
    else {
        tile = TileAt(x, y + 2);
        if (tile && tile < 0x3C) y = CalcEntityYFromTileHeight(this, tile, x, y + 2);
    }
}
void SmallBird::Idle() {
    SetRender(0);
    SetTick((TickFn)&SmallBird::Tick);
    SetEvent((EventFn)&SmallBird::OnEndEvent);
    SetSprite(SPR_SMALL_BIRD_RUN_IDLE_01, 1);
}
void SmallBird::Turn() {
    SetFlipX(2);
    SetRender(0);
    SetTick((TickFn)&SmallBird::Tick);
    SetEvent((EventFn)&SmallBird::OnEndEvent);
    SetSprite(SPR_SMALL_BIRD_RUN_TURN_01, 1);
    QueueState((TickFn)&SmallBird::Idle);
}
void SmallBird::Run1() {
    delay = 1;
    Run();
}
void SmallBird::Run2() {
    delay = 2;
    Run();
}
void SmallBird::Run3() {
    delay = 3;
    Run();
}
void SmallBird::Run() {
    SetRender((TickFn)&SmallBird::Follow);
    SetTick((TickFn)&SmallBird::Tick);
    SetEvent((EventFn)&SmallBird::OnRunEvent);
    SetSprite(SPR_SMALL_BIRD_RUN_01, 1);
}
void SmallBird::WalkB() { StartSequence(shortWalk, 7); }
void SmallBird::WalkA() { StartSequence(longWalk, 13); }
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
FlyingBird::~FlyingBird() { StopSPUVoice(voice); }
void FlyingBird::Tick() {
    PanVoice(voice);
    FinnTick();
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
void FlyingBird::Fly() {
    SetEvent((EventFn)&FlyingBird::OnEvent);
    SetSprite(SPR_SMALL_BIRD_FLY_01, 1);
}
void FlyingBird::Turn() {
    SetFlipX(2);
    SetEvent((EventFn)&FlyingBird::OnEndEvent);
    SetSprite(SPR_SMALL_BIRD_FLY_TURN_01, 1);
    QueueState((TickFn)&FlyingBird::Fly);
}
