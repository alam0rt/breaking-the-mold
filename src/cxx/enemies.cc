/*
 * The enemies.
 */
#include "asset_names.hh"
#include "shot.hh"
#include "cues.hh"

extern "C" {
u8 CheckEntityBehindCamera(Entity *e);
}

/* Play the start once, then loop between two marked frames. */
#define LOOP_BETWEEN_MARKS(e, last) \
    e->SetLoopByCue(CUE_LOOP_START); \
    e->SetLastByCue(last); \
    e->SetFrame(0)
struct AreaDef : SpawnDef { HEAP_DELETE AreaDef() { flags = 2; } };

#define PIECE(sprite) g_pGameState->Add(new Debris(sprite, pos.x, pos.y, baseScaleX))

u32 jumpMonkeySprites[] asm("D_8009B4DC") = {
    SPR_SKULL_NORM_JUMP_01, SPR_SKULL_NORM_JUMP_IDLE_1, SPR_SKULL_NORM_JUMP_IDLE_LOOK_1, 0
};
u32 jumpMonkey2Sprites[] asm("D_8009B4EC") = {
    SPR_SKULL_NORM_JUMP_IDLE_2, SPR_SKULL_NORM_JUMP_2_A, SPR_SKULL_NORM_JUMP_2_B,
    SPR_SKULL_NORM_JUMP_IDLE_2_B, SPR_SKULL_NORM_JUMP_2_A_2, SPR_SKULL_NORM_JUMP_2_B_2, 0
};
u32 snoBloSprites[] asm("D_8009B508") = {
    SPR_SKULL_NORM_SHOOT_HIGH_1, SPR_SKULL_NORM_SHOOT_HIGH_IDLE_1, SPR_SKULL_NORM_SHOOT_HIGH_LOWER,
    SPR_SKULL_NORM_SHOOT_LOW_1, SPR_SKULL_NORM_SHOOT_LOW_IDLE_1, SPR_SKULL_NORM_SHOOT_LOW_RAISE, 0
};
u32 headShooterSprites[] asm("D_8009B524") = {
    SPR_SKULL_NORM_SHOOT_HEAD_1, SPR_SKULL_NORM_SHOOT_HEAD_REGROW_1, 0, 0x1a828448u, 0x886cc58u, 0
};
u32 pokeMonkeySprites[] asm("D_8009B53C") = {
    SPR_SKULL_NORM_POKE, SPR_SKULL_NORM_POKE_IDLE_1, SPR_SKULL_NORM_POKE_IDLE_2, 0
};
u32 eatMonkeySprites[] asm("D_8009B54C") = {
    SPR_SKULL_NORM_IDLE_03, SPR_SKULL_NORM_IDLE_EAT_03, SPR_SKULL_NORM_RUN_3, 0
};
TickFn walkSequenceA[] asm("D_8009B55C") = {
    (TickFn)&Walker::IdleLong, (TickFn)&Walker::Run1, (TickFn)&Walker::Turn,
    (TickFn)&Walker::WalkA
};
TickFn walkSequenceB[] asm("D_8009B57C") = {
    (TickFn)&Walker::IdleLong, (TickFn)&Walker::Run2, (TickFn)&Walker::Turn,
    (TickFn)&Walker::WalkB
};
TickFn walkSequenceC[] asm("D_8009B59C") = {
    (TickFn)&Walker::IdleLong, (TickFn)&Walker::Run3, (TickFn)&Walker::Turn,
    (TickFn)&Walker::WalkC
};
TickFn shootSequenceA[] asm("D_8009B5BC") = {
    (TickFn)&SnoBlo::WaitLow60, (TickFn)&SnoBlo::ShootLow, (TickFn)&SnoBlo::ShootA
};
TickFn shootSequenceB[] asm("D_8009B5D4") = {
    (TickFn)&SnoBlo::WaitHigh60, (TickFn)&SnoBlo::ShootHigh, (TickFn)&SnoBlo::ShootB
};
TickFn shootSequenceC[] asm("D_8009B5EC") = {
    (TickFn)&SnoBlo::WaitHigh30, (TickFn)&SnoBlo::ShootHigh, (TickFn)&SnoBlo::WaitHigh30,
    (TickFn)&SnoBlo::Lower, (TickFn)&SnoBlo::WaitLow30, (TickFn)&SnoBlo::ShootLow,
    (TickFn)&SnoBlo::WaitLow30, (TickFn)&SnoBlo::Raise, (TickFn)&SnoBlo::ShootC
};
Point thrownBallSteps[] asm("D_8009B634") = {
    {0, -1}, {0, 0}, {0, -1}, {0, -2}, {0, -4}, {0, -4}, {0, -4}, {0, -4}, {1, -2}, {0, -1},
    {1, 0}, {1, -1}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 2}, {0, 2}, {0, 1}, {0, 0}
};

extern "C" u8 LineSegmentIntersectsRect(Point a, Point b, Point from, Point to) {
    if (a.x > b.x) {
        Point t = a;
        a = b;
        b = t;
    }
    if (to.x < a.x || b.x < from.x) return 0;
    if (a.x < from.x) {
        a.y += (b.y - a.y) * (from.x - a.x) / (b.x - a.x);
        a.x = from.x;
    }
    if (to.x < b.x) {
        b.y -= (b.y - a.y) * (b.x - to.x) / (b.x - a.x);
        b.x = to.x;
    }
    if (a.y > b.y) {
        Point t = a;
        a = b;
        b = t;
    }
    if (a.y > to.y || b.y < from.y) return 0;
    return 1;
}

Enemy::Enemy(SpawnDef *s, u32 image) : Entity(image, 0x3CA, s->x, s->y - 1, 0) { Setup(s); }
Enemy::Enemy(SpawnDef *s, u32 *images) : Entity(images, 0x3CA, s->x, s->y - 1) { Setup(s); }
Enemy::Enemy(u32 image, s16 px, s16 py) : Entity(image, 0x3CA, px, py, 0) { Setup(0); }
Enemy::Enemy(u32 *images, s16 px, s16 py) : Entity(images, 0x3CA, px, py) { Setup(0); }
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
    goesWithHead = 0;
    UseWorldScale();
    TakeZoneColour();
}

/* The ground under a point: its tile's slope, in this entity's own scale. */
extern "C" s16 CalcEntityYFromTileHeight(Entity *e, u8 tile, s16 px, s16 py) {
    s16 wy = e->TransformY(py);
    s16 gy = (wy | 0xF) - g_pGameState->SlopeHeight(tile, e->TransformX(px));
    gy = Unscale(gy, e->scaleY);
    if (e->scaleX == 0xC000 && ((gy & 3) == 1 || (gy & 3) == 2)) gy++;
    return gy;
}
static inline void TakeZoneTint(Entity *e) {
    u32 zone;
    s32 value;
    u8 r, g, b;
    if (g_pGameState->FindZone(e->WorldX(), e->WorldY(), &zone, &value)) {
        if (g_pGameState->ZoneTint(zone, &r, &g, &b)) e->ctx->SetColour(r, g, b);
    }
}
extern "C" void Enemy_TakeZoneColour(Entity *e) { TakeZoneTint(e); }
void Enemy::DropFarAway() {
    s32 far = !gone && !attacker && IsOffScreen() && (!spawn || g_pGameState->IsOffScreen(spawn));
    if (far) {
        if (spawn) {
            spawn->flags &= ~1;
            spawn = 0;
        }
        g_pGameState->Send(EV_REMOVE, 0, this);
        gone = 1;
    }
}
void Enemy::Tick() {
    Update();
    if (harm != 2) HitBox(2, EV_HURT, harm);
    if (hit) {
        LetGo();
        FreeSpawn();
        Remove();
        gone = 1;
        Explode(0, -0x14);
    }
    DropFarAway();
}

void Enemy::TimerTick() {
    if (timer && --timer == 0) ProcessQueue();
    Tick();
}
void Enemy::FinnTick() {
    u8 small = g_pGameState->subject->scaleX == 0x8000;
    if (small) mask = 4;
    else mask = 0;
    Update();
    if (small) HitBox(2, EV_HURT, 0);
    else if (Touches(2)) hit = 1;
    if (hit) {
        if (attacker) attacker->Send(EV_GONE, 0, this);
        if (spawn && (spawn->once & 1)) {
            spawn->flags &= ~1;
            spawn = 0;
        }
        g_pGameState->Send(EV_REMOVE, 0, this);
        Point pos;
        pos.x = x;
        pos.y = y - 10;
        g_pGameState->Add(new Particle(SPR_SMALL_EXPLODE_01, pos, flipX, baseScaleX, 0x3D4, 0));
    }
    DropFarAway();
}
s32 Enemy::OnEvent(u16 ev, s32 arg, Entity *from) { return TakeEvent(ev, from); }
s32 Enemy::OnEndEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
void Enemy::Explode(s16 dx, s16 dy) {
    Point pos;
    pos.x = x + dx;
    pos.y = y + dy;
    Particle *burst = new Particle(SPR_FX_EXPLODE_NORMAL, pos, flipX, baseScaleX, 0x3D4, 0);
    burst->ctx->SetBlend(1);
    g_pGameState->Add(burst);
    g_pGameState->AddTicking(new SmokeRing(TransformX(pos.x), TransformY(pos.y), 0x3D3, baseScaleX));
    if (hasDebris) {
        PIECE(SPR_SKULL_EXPLODE_PIECE_02);
        PIECE(SPR_SKULL_EXPLODE_PIECE_03);
        PIECE(SPR_SKULL_EXPLODE_PIECE_04);
    }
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
        SetState((TickFn)&Walker::WalkA);
        break;
    case 3: case 87: case 113: case 116:
        SetState((TickFn)&Walker::WalkB);
        break;
    case 4: case 88: case 114: case 117:
        SetState((TickFn)&Walker::WalkC);
        break;
    }
    StandOnFloor();
}

/* phase: 0 fade in, 1 lit, 2 fade out, 3 dark */
void Walker::SparkleTick() {
    Tick();
    if (hot) {
        if (phase == 1) {
            if (--sparkWait == 0) {
                Point pos; s32 r = rand() & 0x1F; s16 px = x - 0x10; pos.x = px + r; pos.y = y - (rand() & 0x1F);
                Particle *q = new Particle(SPR_OBJECT_SPARKS, pos, flipX, baseScaleX, 0x3D4, 0);
                q->ctx->SetBlend(1);
                g_pGameState->Add(q);
                sparkWait = (rand() & 7) + 4;
            }
        }
        if (phase == 0) heat += 0xC; else if (phase == 2) heat -= 0xC; else if (phase == 1) heat = 0xBF; else heat = 0;
        ctx->SetColour(heat + 0x40, 0x40, 0x40);
        if (--phaseLeft == 0) {
            if (phase == 0) { harm = 1; phase = 1; phaseLeft = 0x3C; }
            else if (phase == 1) { phase = 2; harm = 0; phaseLeft = 0xA; }
            else if (phase == 2) { phase = 3; phaseLeft = 0x1E; }
            else { phase = 0; phaseLeft = 0xA; }
        }
    }
}

void Walker::SparkleTimerTick() {
    if (timer && --timer == 0) ProcessQueue();
    SparkleTick();
}
void Walker::IdleTick() {
    if (wait && --wait == 0) {
        if (canLook && (rand() & 1)) Look();
        else if (rand() & 1) Blink();
        else Bob();
    }
    if (timer && --timer == 0) ProcessQueue();
    SparkleTick();
}
s32 Walker::OnRunEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev, from);
    if (ev == EV_ANIM_END && steps) {
        if (--steps == 0) ProcessQueue();
        else if (steps == 1) SetLastFrame(-1);
    }
    return result;
}
s32 Walker::OnTurnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
s32 Walker::OnBlinkEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev, from);
    if (ev == EV_ANIM_END) {
        wait = (rand() & 0xF) + 8;
        Idle();
    }
    return result;
}
s32 Walker::OnLookEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev, from);
    if (ev == EV_ANIM_END) {
        if (steps) {
            if (--steps == 0) SetLastFrame(-1);
        } else {
            wait = (rand() & 0xF) + 8;
            Idle();
        }
    }
    return result;
}
/* Moves with the animation and keeps the feet on sloping ground. */
void Walker::Follow() {
    if (frame == 0) {
        if (waitOneLoop) {
            MovePath();
            waitOneLoop = 0;
        }
    } else MovePath();
    u8 tile = TileAt(x, y - 7);
    if (tile && tile < 0x3C) y = CalcEntityYFromTileHeight(this, tile, x, y - 7);
    else {
        tile = TileAt(x, y + 2);
        if (tile && tile < 0x3C) y = CalcEntityYFromTileHeight(this, tile, x, y + 2);
    }
}
void Walker::IdleLong() {
    wait = (rand() & 0xF) + 4;
    timer = 45;
    Idle();
}
void Walker::IdleShort() {
    wait = (rand() & 0xF) + 4;
    timer = 10;
    Idle();
}
void Walker::Idle() {
    SetRender(0);
    SetTick((TickFn)&Walker::IdleTick);
    SetEvent((EventFn)&Walker::OnEvent);
    SetSprite(images[1], 1);
}
void Walker::Blink() {
    SetRender(0);
    SetTick((TickFn)&Walker::SparkleTimerTick);
    SetEvent((EventFn)&Walker::OnBlinkEvent);
    SetSprite(images[3], 1);
}

void Walker::Bob() {
    if (rand() & 1) SetEvent((EventFn)&Walker::OnBlinkEvent);
    else SetEvent((EventFn)&Walker::OnEvent);
    SetRender(0);
    SetTick((TickFn)&Walker::SparkleTimerTick);
    SetSprite(images[4], 1);
}
void Walker::Look() {
    steps = 3;
    SetRender(0);
    SetTick((TickFn)&Walker::SparkleTimerTick);
    SetEvent((EventFn)&Walker::OnLookEvent);
    SetSprite(images[5], 1);
    LOOP_BETWEEN_MARKS(this, CUE_LOOP_END);
}
void Walker::Turn() {
    SetFlipX(2);
    SetRender((TickFn)&Walker::MovePath);
    SetTick((TickFn)&Walker::SparkleTick);
    SetEvent((EventFn)&Walker::OnTurnEvent);
    SetSprite(images[2], 1);
    SetFrame(2);
}
void Walker::Run3() { steps = 3; Run(); }
void Walker::Run2() { steps = 2; Run(); }
void Walker::Run1() { steps = 1; Run(); }
void Walker::Run() {
    waitOneLoop = 1;
    SetRender((TickFn)&Walker::Follow);
    SetTick((TickFn)&Walker::SparkleTick);
    SetEvent((EventFn)&Walker::OnRunEvent);
    SetSprite(images[0], 1);
    LOOP_BETWEEN_MARKS(this, CUE_LOOP_END);
}
void Walker::WalkA() { StartSequence(walkSequenceA, 4); }
void Walker::WalkB() { StartSequence(walkSequenceB, 4); }
void Walker::WalkC() { StartSequence(walkSequenceC, 4); }
PathEnemy::PathEnemy(SpawnDef *s, u32 *pics, u8 hurts, u8 stun, u8 turn) : Enemy(s, pics) {
    closed = 0;
    turns = turn;
    u16 type = spawn->type;
    if (type == 10) {
        voice = Play(FX_SKULL_FLY_01);
        hasDebris = 1;
    } else if (type == 0x1B) {
        voice = Play(FX_SKULL_FLAP);
        hasDebris = 1;
    } else if (type == 0x1A) {
        voice = Play(FX_SKULL_FLY_02);
        hasDebris = 1;
    } else if (type == 0x54) voice = Play(FX_YNT_SWARM_01);
    else if (type == 0x60) voice = Play(FX_YNT_FLY_01);
    else voice = -1;
    SetTick((TickFn)&PathEnemy::Tick);
    images = pics;
    touchHarm = hurts;
    stuns = stun;
    home.x = x;
    home.y = y;
    ctx->SetBlend(1);
    stunned = 0;
    u16 path = spawn->group;
    if (path) {
        SetRender((TickFn)&PathEnemy::Follow);
        g_pGameState->SwitchMap(path, &points, &count);
        if (count) {
            along = g_pGameState->frame % (count << 3);
            Point at;
            InterpolateTimedPathPosition(&along, &at, points, count, 8);
            x = home.x + at.x;
            y = home.y + at.y;
        } else path = 0;
        if (points[count - 1].x == points[0].x && points[count - 1].y == points[0].y) {
            closed = 1;
            count--;
        }
    }
    if (path == 0) {
        x = home.x;
        y = home.y;
        points = 0;
    }
}

PathEnemy::~PathEnemy() { StopSPUVoice(voice); }
void PathEnemy::Tick() {
    PanVoice(voice);
    Update();
    HitBox(2, EV_HURT, touchHarm);
    if (hit) {
        if (!stuns) {
            if (attacker) attacker->Send(EV_GONE, 0, this);
            if (spawn && (spawn->once & 1)) {
                spawn->flags &= ~1;
                spawn = 0;
            }
            g_pGameState->Send(EV_REMOVE, 0, this);
        } else {
            StopSPUVoice(voice);
            voice = -1;
            if (points) SetRender(0);
            stunned = 300;
            SetEvent(0);
            SetTick((TickFn)&PathEnemy::StunnedTick);
            ctx->visible = 0;
        }
        Explode(0, -0x14);
    }
    DropFarAway();
}
void PathEnemy::StunnedTick() {
    if (stunned && --stunned == 0) SetState((TickFn)&PathEnemy::Recover);
    Update();
    DropFarAway();
}
s32 PathEnemy::OnRecoverEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) ProcessQueue();
    return 0;
}

void PathEnemy::Follow() {
    s16 was = x;
    Point at;
    along++;
    InterpolateTimedPathPosition(&along, &at, points, count, 8);
    x = home.x + at.x;
    y = home.y + at.y;
    if (turns) {
        if (x < was ? flipX == 1 : (x > was && !flipX)) SetState((TickFn)&PathEnemy::Turn);
    }
    if (closed) {
        if (at.x == points[count - 1].x && at.y == points[count - 1].y) along = 0;
    }
}
void PathEnemy::Recover() {
    if (spawn->type == 0x1B) voice = Play(FX_SKULL_FLAP);
    hit = 0;
    ctx->visible = 1;
    if (points) SetRender((TickFn)&PathEnemy::Follow);
    SetEvent((EventFn)&PathEnemy::OnRecoverEvent);
    SetTick((TickFn)&PathEnemy::StunnedTick);
    SetSprite(images[2], 1);
    QueueState((TickFn)&PathEnemy::Fly);
}
void PathEnemy::Fly() {
    SetEvent((EventFn)&PathEnemy::OnEvent);
    SetTick((TickFn)&PathEnemy::Tick);
    SetSprite(images[0], 1);
}
void PathEnemy::Turn() {
    SetFlipX(2);
    SetEvent((EventFn)&PathEnemy::OnEndEvent);
    SetTick((TickFn)&PathEnemy::Tick);
    SetSprite(images[1], 1);
    QueueState((TickFn)&PathEnemy::Fly);
}

JumpMonkey::JumpMonkey(SpawnDef *s) : Enemy(s, jumpMonkeySprites) {
    bursts = 0;
    if (spawn->type == 118) {
        bursts = 1;
        ctx->SetColour(64, 200, 100);
    }
    hasDebris = 1;
    SetRender((TickFn)&JumpMonkey::MovePath);
    phase = spawn->group & 0x7F;
    if ((g_pGameState->frame & 0x7F) - phase < 2) SetState((TickFn)&JumpMonkey::Jump);
    else SetState((TickFn)&JumpMonkey::Idle);
    StandOnFloor();
}
void JumpMonkey::JumpTick() {
    Tick();
    if (gone && hit && bursts) {
        Point at;
        at.y = y;
        at.x = x;
        g_pGameState->Add(new TimedShot(at.x, at.y, 0xA0, baseScaleX));
        g_pGameState->Add(new TimedShot(at.x, at.y, 0xC0, baseScaleX));
        g_pGameState->Add(new TimedShot(at.x, at.y, 0xE0, baseScaleX));
    }
}
void JumpMonkey::WaitTick() {
    if ((g_pGameState->frame & 0x7F) == phase) ProcessQueue();
    JumpTick();
}
s32 JumpMonkey::OnLookEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev, from);
    if (ev == EV_ANIM_END && --looks == 0) {
        SetFrameByCue(CUE_END_WAIT);
        SetEvent((EventFn)&JumpMonkey::OnEvent);
    }
    return result;
}
void JumpMonkey::Idle() {
    SetTick((TickFn)&JumpMonkey::WaitTick);
    SetEvent((EventFn)&JumpMonkey::OnEvent);
    SetSprite(SPR_SKULL_NORM_JUMP_IDLE_1, 1);
    QueueState((TickFn)&JumpMonkey::Jump);
}
void JumpMonkey::Look() {
    SetTick((TickFn)&JumpMonkey::WaitTick);
    looks = 3;
    SetEvent((EventFn)&JumpMonkey::OnLookEvent);
    SetSprite(SPR_SKULL_NORM_JUMP_IDLE_LOOK_1, 1);
    QueueState((TickFn)&JumpMonkey::Jump);
}
void JumpMonkey::Jump() {
    SetTick((TickFn)&JumpMonkey::JumpTick);
    SetEvent((EventFn)&JumpMonkey::OnEndEvent);
    SetSprite(SPR_SKULL_NORM_JUMP_01, 1);
    if (rand() & 1) QueueState((TickFn)&JumpMonkey::Look);
    else QueueState((TickFn)&JumpMonkey::Idle);
}

HoleMonkey::HoleMonkey(SpawnDef *s) : Enemy(s, jumpMonkey2Sprites) {
    hasDebris = 1;
    other = 0;
    SetState((TickFn)&HoleMonkey::Idle);
    StandOnFloor();
    fell = 0;
}
void HoleMonkey::FallTick() {
    Update();
    HitBox(2, EV_HURT, 0);
    if (!attacker && CheckEntityBehindCamera(this)) {
        hit = 1;
        fell = 1;
    }
    if (hit) {
        if (attacker) attacker->Send(EV_GONE, 0, this);
        if (spawn && (spawn->once & 1)) {
            spawn->flags &= ~1;
            spawn = 0;
        }
        g_pGameState->Send(EV_REMOVE, 0, this);
        if (!fell) Explode(0, -20);
    }
}
void HoleMonkey::WaitTick() {
    if (timer && --timer == 0) ProcessQueue();
    FallTick();
}
s32 HoleMonkey::OnJumpEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_SHOT:
        hit = 1;
        if (from == attacker) attacker = 0;
        result = (s32)this;
        break;
    case EV_STOMPED:
        hit = 1;
        break;
    case EV_CLAIM:
        if (!attacker) {
            attacker = from;
            result = 1;
        }
        break;
    }
    if (ev == EV_ANIM_END) ProcessQueue();
    if (ev == EV_ANIM_CUE && arg == CUE_SMOKE) {
        Point pos;
        pos.x = x;
        pos.y = y + 31;
        g_pGameState->Add(new Particle(SPR_SKULL_GUTS, pos, flipX, baseScaleX, 0x3D4, 0));
    }
    return result;
}
void HoleMonkey::Fall() {
    s16 before = y;
    MovePath();
    if (frame >= 20) {
        y = before;
        s32 at = (y << 16) + yPart + vy;
        y = at >> 16;
        yPart = at;
        vy += 0x8000;
        if (vy > 0x80000) vy = 0x80000;
    }
    u8 landed = 0;
    if (y > before) {
        u8 tile = TileAt(x, y);
        if (tile == 0x65) {
            y = ((TransformY(y) & ~0xF) << 16) / scaleY - 1;
            landed = 1;
        } else if (tile && tile < 0x3C) {
            y = CalcEntityYFromTileHeight(this, tile, x, y);
            landed = 1;
        } else if (y > Unscale(g_pGameState->levelBottom, scaleY)) {
            hit = 1;
            fell = 1;
        }
        if (landed) SetState((TickFn)&HoleMonkey::Land);
    }
}
void HoleMonkey::Idle() {
    timer = 10;
    SetRender(0);
    SetTick((TickFn)&HoleMonkey::WaitTick);
    SetEvent((EventFn)&HoleMonkey::OnEvent);
    if (other) SetSprite(SPR_SKULL_NORM_JUMP_IDLE_2_B, 1);
    else SetSprite(SPR_SKULL_NORM_JUMP_IDLE_2, 1);
    QueueState((TickFn)&HoleMonkey::Jump);
}
void HoleMonkey::Jump() {
    yPart = 0;
    vy = 0;
    other = !other;
    SetRender((TickFn)&HoleMonkey::Fall);
    SetTick((TickFn)&HoleMonkey::FallTick);
    SetEvent((EventFn)&HoleMonkey::OnJumpEvent);
    if (other) SetSprite(SPR_SKULL_NORM_JUMP_2_A, 1);
    else SetSprite(SPR_SKULL_NORM_JUMP_2_A_2, 1);
    SetLoopFrame(0x17);
    SetLastFrame(0x18);
    SetFrame(0);
}
void HoleMonkey::Land() {
    SetRender(0);
    SetTick((TickFn)&HoleMonkey::FallTick);
    SetEvent((EventFn)&HoleMonkey::OnEndEvent);
    if (other) SetSprite(SPR_SKULL_NORM_JUMP_2_B, 1);
    else SetSprite(SPR_SKULL_NORM_JUMP_2_B_2, 1);
    QueueState((TickFn)&HoleMonkey::Idle);
}

extern "C" u8 CheckEntityBehindCamera(Entity *e) {
    Rect r;
    e->GetDrawnBox(&r);
    s16 cam;
    if (e->parallax == 0x10000) cam = g_pGameState->camX;
    else cam = (u32)(g_pGameState->camX * e->parallax) >> 16;
    return e->TransformX(r.r) - cam < -0x140;
}
SnoBlo::SnoBlo(SpawnDef *s) : Enemy(s, snoBloSprites) {
    hasDebris = 1;
    frozen = 0;
    switch (spawn->type) {
    case 0x2A:
        SetState((TickFn)&SnoBlo::ShootA);
        break;
    case 0x2B:
        SetState((TickFn)&SnoBlo::ShootB);
        break;
    case 0x2C:
        SetState((TickFn)&SnoBlo::ShootC);
        break;
    case 0x35:
        frozen = 1;
        SetState((TickFn)&SnoBlo::ShootA);
        break;
    case 0x36:
        frozen = 1;
        SetState((TickFn)&SnoBlo::ShootB);
        break;
    case 0x3C:
        SetFlipX(1);
        /* and then the same */
    case 0x37:
        frozen = 1;
        SetState((TickFn)&SnoBlo::ShootC);
        break;
    }
    if (frozen) {
        ctx->SetColour(0x4B, 0x80, 0xFF);
        TakeZoneColour();
    }
    StandOnFloor();
}
s32 SnoBlo::OnShootEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_SHOT:
        hit = 1;
        if (from == attacker) attacker = 0;
        result = (s32)this;
        break;
    case EV_STOMPED:
        hit = 1;
        break;
    case EV_CLAIM:
        if (!attacker) {
            attacker = from;
            result = 1;
        }
        break;
    }
    if (ev == EV_ANIM_END) ProcessQueue();
    if (ev == EV_ANIM_CUE && arg == FX_SKULL_FIRE_01) {
        Point pos;
        pos.y = y - height;
        if (flipX == 1) pos.x = x + 0x23;
        else pos.x = x - 0x23;
        g_pGameState->Add(new Particle(SPR_GUN_SMOKE_01, pos, flipX, baseScaleX, 0x3D4, 0));
        if (frozen) {
            if (flipX == 1) pos.x = x + 0x37;
            else pos.x = x - 0x37;
            g_pGameState->Add(new Snowball(pos.x, pos.y, !flipX, baseScaleX));
        } else g_pGameState->Add(new DartShot(pos.x, pos.y, !flipX, baseScaleX));
    }
    return result;
}

void SnoBlo::WaitHigh30() {
    timer = 30;
    SetTick((TickFn)&SnoBlo::TimerTick);
    SetEvent((EventFn)&SnoBlo::OnEvent);
    SetSprite(SPR_SKULL_NORM_SHOOT_HIGH_IDLE_1, 1);
}
void SnoBlo::WaitLow30() {
    timer = 30;
    SetTick((TickFn)&SnoBlo::TimerTick);
    SetEvent((EventFn)&SnoBlo::OnEvent);
    SetSprite(SPR_SKULL_NORM_SHOOT_LOW_IDLE_1, 1);
}
void SnoBlo::WaitHigh60() {
    timer = 60;
    SetTick((TickFn)&SnoBlo::TimerTick);
    SetEvent((EventFn)&SnoBlo::OnEvent);
    SetSprite(SPR_SKULL_NORM_SHOOT_HIGH_IDLE_1, 1);
}
void SnoBlo::WaitLow60() {
    timer = 60;
    SetTick((TickFn)&SnoBlo::TimerTick);
    SetEvent((EventFn)&SnoBlo::OnEvent);
    SetSprite(SPR_SKULL_NORM_SHOOT_LOW_IDLE_1, 1);
}
void SnoBlo::ShootHigh() {
    height = 47;
    SetTick((TickFn)&SnoBlo::Tick);
    SetEvent((EventFn)&SnoBlo::OnShootEvent);
    SetSprite(SPR_SKULL_NORM_SHOOT_HIGH_1, 1);
}
void SnoBlo::ShootLow() {
    height = 20;
    SetTick((TickFn)&SnoBlo::Tick);
    SetEvent((EventFn)&SnoBlo::OnShootEvent);
    SetSprite(SPR_SKULL_NORM_SHOOT_LOW_1, 1);
}
void SnoBlo::Raise() {
    SetTick((TickFn)&SnoBlo::Tick);
    SetEvent((EventFn)&SnoBlo::OnEndEvent);
    SetSprite(SPR_SKULL_NORM_SHOOT_LOW_RAISE, 1);
}
void SnoBlo::Lower() {
    SetTick((TickFn)&SnoBlo::Tick);
    SetEvent((EventFn)&SnoBlo::OnEndEvent);
    SetSprite(SPR_SKULL_NORM_SHOOT_HIGH_LOWER, 1);
}

void SnoBlo::ShootA() { StartSequence(shootSequenceA, 3); }
void SnoBlo::ShootB() { StartSequence(shootSequenceB, 3); }
void SnoBlo::ShootC() { StartSequence(shootSequenceC, 9); }
HeadShooter::HeadShooter(SpawnDef *s) : Enemy(s, headShooterSprites) {
    hasDebris = 1;
    SetEvent((EventFn)&HeadShooter::OnThrowEvent);
    StandOnFloor();
    shots = 0;
    which = 1;
    SetState((TickFn)&HeadShooter::ShootFirst);
}
s32 HeadShooter::OnThrowEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev, from);
    switch (ev) {
    case EV_ANIM_END:
        if (shots) {
            if (--shots == 0) SetLastFrame(-1);
        } else ProcessQueue();
        break;
    case EV_ANIM_CUE:
        if (arg == CUE_THROW_DOG) {
            Point pos;
            pos.x = x - 0x23;
            pos.y = y - 0x14;
            g_pGameState->Add(new BadDog(TransformX(pos.x), TransformY(pos.y), !flipX, which, baseScaleX));
            if (++which >= 3) which = 0;
        }
        break;
    }
    return result;
}

void HeadShooter::Regrow() {
    if (spawn->type == 0x2F) shots = 8;
    else shots = 3;
    SetSprite(SPR_SKULL_NORM_SHOOT_HEAD_REGROW_1, 1);
    LOOP_BETWEEN_MARKS(this, CUE_LOOP_END);
    QueueState((TickFn)&HeadShooter::Shoot);
}
void HeadShooter::Shoot() {
    if (spawn->type == 0x2F) shots = 8;
    else shots = 3;
    SetSprite(SPR_SKULL_NORM_SHOOT_HEAD_1, 1);
    LOOP_BETWEEN_MARKS(this, CUE_LOOP_END);
    QueueState((TickFn)&HeadShooter::Regrow);
}
void HeadShooter::ShootFirst() {
    shots = 1;
    SetSprite(SPR_SKULL_NORM_SHOOT_HEAD_1, 1);
    LOOP_BETWEEN_MARKS(this, CUE_LOOP_END);
    QueueState((TickFn)&HeadShooter::Regrow);
}

EnemySpawner::EnemySpawner(SpawnDef *s) : EntityBase(900) {
    spawn = s;
    at.x = s->x;
    at.y = s->y;
    SetTick((TickFn)&EnemySpawner::Tick);
    kind = 1;
    wait = 120;
}
void EnemySpawner::Tick() {
    if (--wait == 0) {
        PlaySoundEffect(FX_SKULL_FIRE_02, at.x - g_pGameState->CameraX(), 0);
        Point pos;
        pos.x = at.x - 0x23;
        pos.y = at.y - 0x14;
        g_pGameState->Add(new BadDog(pos.x, pos.y, 1, kind, 0x10000));
        if (++kind >= 3) kind = 0;
        wait = 120;
    }
    if (spawn && g_pGameState->IsOffScreen(spawn)) {
        spawn->flags &= ~1;
        spawn = 0;
        g_pGameState->Send(EV_REMOVE, 1, (Entity *)this);
    }
}
PathHazard::PathHazard(SpawnDef *s) : Entity(SPR_SKULL_DRIVEY_RUN_BOMBER, 0x3CA, s->x, s->y, 0) {
    SetTick((TickFn)&PathHazard::Tick);
    allocSize = 900;
    home.x = x;
    home.y = y;
    u16 path = s->group;
    if (path) {
        g_pGameState->SwitchMap(path, &points, &count);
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
    dropped = 0;
    voice = Play(FX_SKULL_BOMBER_FLY);
}

PathHazard::~PathHazard() { StopSPUVoice(voice); }
void PathHazard::Tick() {
    PanVoice(voice);
    if (points && !render && g_pGameState->frame >= 170) SetRender((TickFn)&PathHazard::Follow);
    Update();
    HitBox(2, EV_HURT, 1);
}
void PathHazard::Follow() {
    home.x = home.x + 5;
    along = along + 1;
    Point at;
    InterpolateTimedPathPosition(&along, &at, points, count, 8);
    x = home.x + at.x;
    y = home.y + at.y;
    if (along >> 3 == count - 1) g_pGameState->Send(EV_REMOVE, 0, this);
    u32 zone; s32 arg;
    if (g_pGameState->FindZone(WorldX(), WorldY(), &zone, &arg) && zone == 0x2B) {
        if (!dropped) {
            Play(FX_SKULL_BOMBER_DROP);
            g_pGameState->Add(new FallShot(x, y, 5));
            dropped = 1;
        }
    } else dropped = 0;
}
PokeMonkey::PokeMonkey(SpawnDef *s) : Enemy(s, pokeMonkeySprites) {
    hasDebris = 1;
    harm = 1;
    phase = spawn->group & 0x7F;
    if ((g_pGameState->frame & 0x7F) - phase < 2) SetState((TickFn)&PokeMonkey::Poke);
    else SetState((TickFn)&PokeMonkey::Idle);
    StandOnFloor();
}

void PokeMonkey::WaitTick() {
    if ((g_pGameState->frame & 0x7F) == phase) ProcessQueue();
    Tick();
}
s32 PokeMonkey::OnLookEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev, from);
    if (ev == EV_ANIM_END) {
        if (!looks) {
            SetEvent((EventFn)&Enemy::OnEvent);
            SetSprite(SPR_SKULL_NORM_POKE_IDLE_1, 1);
        } else if (--looks == 0) SetLastFrame(-1);
    }
    return result;
}
void PokeMonkey::Idle() {
    SetTick((TickFn)&PokeMonkey::WaitTick);
    SetEvent((EventFn)&PokeMonkey::OnEvent);
    SetSprite(SPR_SKULL_NORM_POKE_IDLE_1, 1);
    QueueState((TickFn)&PokeMonkey::Poke);
}
void PokeMonkey::Look() {
    SetTick((TickFn)&PokeMonkey::WaitTick);
    looks = 3;
    SetEvent((EventFn)&PokeMonkey::OnLookEvent);
    SetSprite(SPR_SKULL_NORM_POKE_IDLE_2, 1);
    LOOP_BETWEEN_MARKS(this, CUE_LOOP_END);
    QueueState((TickFn)&PokeMonkey::Poke);
}
void PokeMonkey::Poke() {
    SetTick((TickFn)&PokeMonkey::Tick);
    SetEvent((EventFn)&PokeMonkey::OnEndEvent);
    SetSprite(SPR_SKULL_NORM_POKE, 1);
    if (rand() & 1) QueueState((TickFn)&PokeMonkey::Look);
    else QueueState((TickFn)&PokeMonkey::Idle);
}

TimedMine::TimedMine(SpawnDef *s) : Enemy(s, SPR_UNNAMED_TIMED_MINE) {
    SetFlipX(1);
    hasDebris = 0;
    harm = 1;
    phase = (u32)spawn->group % 152;
    if ((u16)(g_pGameState->frame % 76 - phase) >= 2) {
        SetTick((TickFn)&TimedMine::WaitTick);
        SetLoopByCue(CUE_MINE_WAIT);
        SetLastByCue(CUE_MINE_WAIT);
    }
    StandOnFloor();
}
void PokeMonkey::StartTick() {
    if (g_pGameState->frame % 152 == phase) {
        SetLastFrame(-1);
        SetLoopFrame(0);
        SetFrame(0);
        SetTick((TickFn)&PokeMonkey::Tick);
    }
    Tick();
}
EatMonkey::EatMonkey(SpawnDef *s) : Enemy(s, eatMonkeySprites) {
    hasDebris = 1;
    harm = 0;
    laps = 0;
    if (spawn->type == 0x6A) laps = 1;
    else if (spawn->type == 0x6B) laps = 2;
    StandOnFloor();
    SetState((TickFn)&EatMonkey::Idle);
}
void EatMonkey::EatTick() {
    Enemy::Tick();
    if (hit && gone) g_pGameState->Add(new ThrownBall(TransformX(x - 8), TransformY(y - 28)));
}

void EatMonkey::WaitTick() {
    if (wait && --wait == 0) ProcessQueue();
    EatTick();
}
s32 EatMonkey::OnRunEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev, from);
    switch (ev) {
    case EV_ANIM_END:
        if (left) {
            if (--left == 0) SetLastFrame(-1);
        } else ProcessQueue();
        break;
    case EV_ANIM_CUE:
        if (arg == CUE_LOOP_START) SetRender((TickFn)&Enemy::MovePath);
        break;
    }
    return result;
}
s32 EatMonkey::OnEatEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev, from);
    if (ev == EV_ANIM_END && left) {
        if (--left == 0) ProcessQueue();
    }
    return result;
}
void EatMonkey::Pick() {
    if (rand() & 1) Eat();
    else Idle();
}
void EatMonkey::Idle() {
    wait = 60;
    SetTick((TickFn)&EatMonkey::WaitTick);
    SetEvent((EventFn)&EatMonkey::OnEvent);
    SetSprite(SPR_SKULL_NORM_IDLE_03, 1);
    SetRender(0);
    if (laps) QueueState((TickFn)&EatMonkey::Run);
    else QueueState((TickFn)&EatMonkey::Pick);
}
void EatMonkey::Run() {
    left = laps;
    SetTick((TickFn)&EatMonkey::EatTick);
    SetEvent((EventFn)&EatMonkey::OnRunEvent);
    SetSprite(SPR_SKULL_NORM_RUN_3, 1);
    SetRender(0);
    LOOP_BETWEEN_MARKS(this, FX_KLAY_FOOTSTEP_QUIET);
    QueueState((TickFn)&EatMonkey::Pick);
    SetOnExit((TickFn)&EatMonkey::Turn);
}
void EatMonkey::Turn() { SetFlipX(2); }
void EatMonkey::Eat() {
    left = (rand() & 3) + 2;
    SetTick((TickFn)&EatMonkey::EatTick);
    SetEvent((EventFn)&EatMonkey::OnEatEvent);
    SetSprite(SPR_SKULL_NORM_IDLE_EAT_03, 1);
    SetRender(0);
    LOOP_BETWEEN_MARKS(this, CUE_LOOP_END);
    if (laps) QueueState((TickFn)&EatMonkey::Run);
    else QueueState((TickFn)&EatMonkey::Pick);
}

ThrownBall::ThrownBall(s16 px, s16 py) : Entity(SPR_OBJECT_BALL_COLLECT_ONE, 0x3DE, px, py, 1) {
    SetRender((TickFn)&ThrownBall::Follow);
    step = 0;
    UseWorldScale();
}

void ThrownBall::Follow() {
    x += thrownBallSteps[step].x;
    y += thrownBallSteps[step].y;
    if (++step >= 20) {
        ((Enemy *)this)->ThrowPart();
        g_pGameState->Send(EV_REMOVE, 0, this);
    }
}
void Enemy::ThrowPart() {
    s16 px = TransformX(x);
    s16 py = TransformY(y);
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
    g_pGameState->AddDef(d);
}

HoverRobot::HoverRobot(SpawnDef *s) : Enemy(s, SPR_SKULL_ROBOT_HOVER) {
    SetFlipX(1);
    SetEvent((EventFn)&HoverRobot::OnShootEvent);
    SetRender((TickFn)&Enemy::MovePath);
    SetTick((TickFn)&HoverRobot::Tick);
    harm = 1;
    part = new Entity(SPR_FX_ROBOT_HOVER, 0x3CB, spawn->x, spawn->y, 0);
    part->ctx->SetBlend(1);
    part->SetRender((TickFn)&Enemy::MovePath);
    part->SetFlipX(1);
    part->UseWorldScale();
    g_pGameState->Add(part);
    dropped.x = 0;
    dropped.y = 0;
    voice = Play(FX_SKULL_ROBOT_HOVER);
}

HoverRobot::~HoverRobot() {
    StopSPUVoice(voice);
    g_pGameState->Remove(part);
    part = 0;
}
void HoverRobot::Tick() {
    PanVoice(voice);
    Enemy::Tick();
}
s32 HoverRobot::OnShootEvent(u16 ev, s32 arg, Entity *from) {
    Point pos;
    if (ev == EV_SHOT) {
        if (g_pGameState->freezeWorld) {
            hit = 1;
            if (from == attacker) attacker = 0;
        } else {
            pos.x = from->x;
            pos.y = from->y;
            Particle *puff = new Particle(SPR_OBJECT_RICOCHET_1, pos, flipX, baseScaleX, 0x3D4, 0);
            puff->ctx->SetBlend(1);
            g_pGameState->Add(puff);
        }
        return (s32)this;
    }
    if (ev == EV_ANIM_CUE) {
        if (arg == CUE_LET_GO) {
            pos.x = x;
            pos.y = y;
            Particle *puff = new Particle(SPR_FX_ROBOT_SHOOT, pos, flipX, baseScaleX, 0x3D4, 0);
            puff->ctx->SetBlend(1);
            puff->SetFlipX(1);
            g_pGameState->Add(puff);
            dropped.x = x;
            dropped.y = y;
        } else if (arg == CUE_DROP_BALLS) {
            g_pGameState->Add(new SoftBall(dropped.x, dropped.y, 1));
            g_pGameState->Add(new SoftBall(dropped.x, dropped.y, 0));
        }
    }
    return 0;
}
