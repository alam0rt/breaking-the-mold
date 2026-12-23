/*
 * Things to collect and the scenery that moves along paths.
 */
#include "pickup.hh"
#include "asset_names.hh"
#include "shot.hh"

#define FRAMES (((u32 *)g_pGameState)[0x10C / 4])

u8 presentTypes[] asm("D_8009B1F8") = {
    7, 7, 2, 74, 7, 7, 7, 22, 11, 9, 75, 61, 25, 72, 7, 23, 7, 7, 7, 7, 7, 7, 7, 69, 70, 81, 0, 0
};
u32 flagSprites[] asm("D_8009B214") = {
    SPR_OBJECT_FLAG_CHECK_AGAIN, SPR_OBJECT_FLAG_CHECKED, SPR_OBJECT_FLAG_CHECK_ONCE,
    SPR_OBJECT_FLAG_UNCHECKED, 0
};
u32 hamsterSprites[] asm("D_8009B228") = { SPR_PREFIX_HAMSTER, SPR_OBJECT_HAMSTER_BLINK, 0 };
u32 presentSprites[] asm("D_8009B234") = { SPR_OBJECT_BALL_COLLECT_FIVE, SPR_OBJECT_BALL_COLLECT_BURST, 0 };
Point flyToHud[] asm("D_8009B240") = {
    {0, 0}, {2, -1}, {6, -1}, {10, 0}, {15, 2}, {21, 6}, {25, 13}, {27, 24}, {23, 36}, {15, 45},
    {3, 50}, {-10, 51}, {-24, 48}, {-37, 43}, {-48, 36}, {-61, 27}, {-70, 17}, {-80, 5}, {-89, -6},
    {-99, -22}, {-106, -36}, {-113, -53}, {-119, -69}, {-123, -85}, {-126, -101}, {-127, -108},
    {-127, -115}, {-128, -119}, {-128, -122}, {-128, -124}, {-128, -126}, {-128, -127},
    {-128, -128}
};
Point fiveClayPlaces[] asm("D_8009B2C4") = { {-6, -2}, {2, 6}, {7, -6}, {23, -3}, {25, 7} };

Pickup::Pickup(SpawnDef *d, u32 image, u8 flag, u8 fixed) : Entity(image, 0x3DE, d->x, d->y, flag) { Setup(d, fixed); }
Pickup::Pickup(SpawnDef *d, u32 *images, u8 fixed) : Entity(images, 0x3DE, d->x, d->y) { Setup(d, fixed); }
Pickup::Pickup(s16 px, s16 py, u32 image, u8 flag) : Entity(image, 0x3DE, px, py, flag) { Setup(0, 1); }
Pickup::Pickup(s16 px, s16 py, u32 *images) : Entity(images, 0x3DE, px, py) { Setup(0, 1); }
void Pickup::Setup(SpawnDef *s, u8 still) {
    gone = 0;
    UseWorldScale();
    spawn = s;
    SetTick((TickFn)&Pickup::Tick);
    SetEvent((EventFn)&Pickup::OnEvent);
    taken = 0;
    mask = 0x20;
    phase = FRAMES & 3;
    home.x = x;
    home.y = y;
    u16 path = 0;
    if (!still && spawn) path = spawn->group;
    if (path) {
        SetRender((TickFn)&Pickup::FollowPath);
        g_pGameState->SwitchMap(path, &points, &count);
        if (count) {
            Point at;
            along = FRAMES % (count * 8);
            InterpolateTimedPathPosition(&along, &at, points, count, 8);
            x = home.x + at.x;
            y = home.y + at.y;
        } else path = 0;
    }
    if (!path) {
        x = home.x;
        y = home.y;
        points = 0;
    }
    TakeZoneColour();
}
static inline void TakeZoneTint(Entity *e) {
    u32 zone;
    s32 value;
    u8 r, g, b;
    if (g_pGameState->FindZone(e->WorldX(), e->WorldY(), &zone, &value)) {
        if (g_pGameState->ZoneTint(zone, &r, &g, &b)) e->ctx->SetColour(r, g, b);
    }
}
extern "C" void UpdateDecorEntityTriggerColors(Entity *e) { TakeZoneTint(e); }
void Pickup::Tick() {
    Entity::Update();
    s32 far = (g_pGameState->frame & 3) == phase && IsOffScreen() && (!spawn || g_pGameState->IsOffScreen(spawn));
    if (far) {
        FreeSpawn();
        g_pGameState->Send(EV_REMOVE, 0, this);
        gone = 1;
    }
}

s32 Pickup::OnEvent(u16 ev, s32 arg, Entity *from) { return TakeEvent(ev); }
s32 Pickup::OnEndEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
void Pickup::FollowPath() {
    Point at;
    along++;
    InterpolateTimedPathPosition(&along, &at, points, count, 8);
    x = home.x + at.x;
    y = home.y + at.y;
}
/* Eases from one place to another in 33 steps. */
void Pickup::Fly() {
    if (step > 0x20) g_pGameState->Send(EV_REMOVE, 0, this);
    else {
        s16 dx = to.x - from.x;
        x = from.x + ((-flyToHud[step].x * dx) >> 7);
        s16 dy = to.y - from.y;
        y = from.y + ((-flyToHud[step].y * dy) >> 7);
        step++;
    }
}
void Pickup::FlyTo(s16 tx, s16 ty, u8 burst) {
    if (burst) Sparkle();
    mask = 0x10;
    g_pGameState->ChangeDepth(ctx, 0x2706);
    to.x = tx;
    to.y = ty;
    x = WorldX() - g_pGameState->CameraX();
    y = WorldY() - g_pGameState->CameraY();
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
    from.x = x;
    from.y = y;
    if (to.x > x) right = 0;
    else right = 1;
    if (to.y > y) down = 0;
    else down = 1;
    step = 0;
    SetRender((TickFn)&Pickup::Fly);
    SetTick((TickFn)&Entity::Update);
}
void Pickup::Sparkle() {
    Point at;
    at.x = x;
    at.y = y;
    Particle *p = new Particle(SPR_FX_PICKUP_SPARKLE, at, flipX, scaleX, 0x3D4, 1);
    p->ctx->SetBlend(1);
    g_pGameState->Add(p);
}

GreenBullet::GreenBullet(SpawnDef *d) : Pickup(d, SPR_OBJECT_BALL_SHOOT, 1, 0) {
    SetTick((TickFn)&GreenBullet::Tick);
    ctx->SetBlend(1);
}
void GreenBullet::Tick() {
    Pickup::Tick();
    if (taken || Touches(2)) {
        g_pPlayerState->AddBullets(1);
        FlyTo(0x98, 0x16, 1);
        Play(FX_PICKUP_BULLET);
    }
}

HaloPickup::HaloPickup(SpawnDef *s) : Pickup(s, SPR_OBJECT_BALL_COLLECT_ONE, 1, 0) {
    SetTick((TickFn)&HaloPickup::Tick);
    SetAnimating(0);
    ctx->visible = 0;
    ring = new Star(1);
    ring->moving = 1;
    g_pGameState->AddDrawing(ring);
    done = 0;
}

HaloPickup::~HaloPickup() {
    g_pGameState->RemoveDrawing(ring);
    FreeFromHeap(g_pBlbHeapBase, ring, 0, 0);
}
static inline void EndRing(HaloPickup *e) {
    e->ring->visible = 0;
    e->done = 1;
}
void HaloPickup::Tick() {
    Entity::Update();
    s32 far = (g_pGameState->frame & 3) == phase && IsOffScreen() && (!spawn || g_pGameState->IsOffScreen(spawn));
    if (far) {
        FreeSpawn();
        EndRing(this);
    }
    if (taken || Touches(2)) {
        if (g_pPlayerState->powerups & HAS_HALO) g_pPlayerState->AddOrbs(5);
        else g_pPlayerState->powerups |= HAS_HALO;
        EndRing(this);
        Sparkle();
    }
}
void HaloPickup::Place() {
    Entity::Place();
    if (PlainScaleX(this) == 0x10000) {
        ring->drawX = x - g_pGameState->CameraX();
        ring->drawY = y - g_pGameState->CameraY();
    } else {
        ring->drawX = ((x * PlainScaleX(this)) >> 16) - g_pGameState->CameraX();
        ring->drawY = ((y * PlainScaleX(this)) >> 16) - g_pGameState->CameraY();
    }
    ring->moving = 1;
}
void HaloPickup::Flush() { if (done) g_pGameState->Send(EV_REMOVE, 0, this); }

YellowBird::YellowBird(SpawnDef *d) : Pickup(d, SPR_OBJECT_FLIGHTY_BIRD_FLY, 0, 0) {
    SetTick((TickFn)&YellowBird::Tick);
}

void YellowBird::Tick() {
    Pickup::Tick();
    if (taken || Touches(2)) {
        g_pPlayerState->powerups |= HAS_BIRD;
        g_pGameState->Send(EV_REMOVE, 0, this);
        Sparkle();
        Play(FX_PICKUP_GLIDEY);
    }
}
static inline s32 Low(s32 v) { return v - 24; }

ClayPickup::ClayPickup(SpawnDef *s) : Pickup(s, SPR_OBJECT_BALL_COLLECT_ONE, 1, 0) {
    allocSize = 0x458;
    SetTick((TickFn)&ClayPickup::Tick);
    ctx->SetBlend(1);
    SetFrame(rand() & 7);
    s32 spare[3];                           /* never used; keeps c where the ROM has it */
    Color c;
    SpriteContext *k = ctx;
    c.r = k->r;
    c.g = k->g;
    c.b = k->b;
    s16 v;
    v = rand() % 48;
    v = v + Low(c.r);
    if (v < 0) v = 0;
    else if (v > 255) v = 255;
    c.r = v;
    v = rand() % 48;
    v = v + Low(c.g);
    if (v < 0) v = 0;
    else if (v > 255) v = 255;
    c.g = v;
    v = rand() % 48;
    v = v + Low(c.b);
    if (v < 0) v = 0;
    else if (v > 255) v = 255;
    SpriteContext *q = ctx;
    c.b = v;
    q->SetColour(c.r, c.g, c.b);
}

void ClayPickup::Tick() {
    Pickup::Tick();
    if (taken || Touches(2)) {
        g_pPlayerState->AddOrbs(1);
        FlyTo(0x18, 0x16, 1);
        Play(FX_PICKUP_OBJECT);
    }
}

CheckpointFlag::CheckpointFlag(SpawnDef *i) : Pickup(i, flagSprites, 0) {
    mask = 0;
    x = Unscale(spawn->x + 8, scaleX);
    y = Unscale(spawn->y + 0x10, scaleY);
    SetTick((TickFn)&CheckpointFlag::Tick);
    u8 t = TileAt(x, y + 2);
    if (t != 0 && t < 0x3C) {
        s16 wy = TransformY(y + 2);
        y = Unscale((wy | 0xF) - g_pGameState->SlopeHeight(t, WorldX()), scaleY);
        if (scaleX == 0xC000 && ((y & 3) == 1 || (y & 3) == 2)) y++;
    }
    Point at = g_pGameState->spawnPoint;
    reached = at.x == TransformX(x) && at.y == TransformY(y);
    armed = 1;
    if (reached) SetState((TickFn)&CheckpointFlag::Checked);
    else SetState((TickFn)&CheckpointFlag::Unchecked);
}
static inline void Remember(GameState *gs, Point at) { gs->spawnPoint = at; }
void CheckpointFlag::Tick() {
    if (Touches(2)) {
        if (armed && HitBox(2, EV_CHECKPOINT, 0)) {
            if (reached) SetState((TickFn)&CheckpointFlag::CheckAgain);
            else SetState((TickFn)&CheckpointFlag::CheckFirst);
            Point at;
            at.x = WorldX();
            at.y = WorldY();
            Remember(g_pGameState, at);
            g_pGameState->resumed = 1;
            reached = 1;
            armed = 0;
        }
    } else armed = 1;
    Pickup::Tick();
}

void CheckpointFlag::Unchecked() {
    SetTick((TickFn)&CheckpointFlag::Tick);
    SetEvent(0);
    SetSprite(SPR_OBJECT_FLAG_UNCHECKED, 1);
}
void CheckpointFlag::Checked() {
    SetTick((TickFn)&CheckpointFlag::Tick);
    SetSprite(SPR_OBJECT_FLAG_CHECKED, 1);
}
void CheckpointFlag::CheckFirst() {
    SetTick((TickFn)&Pickup::Tick);
    SetEvent((EventFn)&CheckpointFlag::OnEndEvent);
    SetSprite(SPR_OBJECT_FLAG_CHECK_ONCE, 1);
    QueueState((TickFn)&CheckpointFlag::Checked);
}
void CheckpointFlag::CheckAgain() {
    SetTick((TickFn)&Pickup::Tick);
    SetEvent((EventFn)&CheckpointFlag::OnEndEvent);
    SetSprite(SPR_OBJECT_FLAG_CHECK_AGAIN, 1);
    QueueState((TickFn)&CheckpointFlag::Checked);
}

ExtraLife::ExtraLife(SpawnDef *d) : Pickup(d, SPR_PREFIX_ONE_UP, 1, 0) {
    SetTick((TickFn)&ExtraLife::Tick);
    useBlend = 0;
    ctx->seeThrough = 0;
}
void ExtraLife::Tick() {
    Pickup::Tick();
    if (taken || Touches(2)) {
        spawn->type = 7;
        g_pPlayerState->AddLives(1);
        FlyTo(0x118, 0xF, 1);
        Play(FX_PICKUP_ONE_UP);
    }
}

PhoenixHand::PhoenixHand(SpawnDef *d) : Pickup(d, SPR_PROJECTILE_PHOENIX_FLY, 1, 0) {
    SetBaseScale(0x8000);
    SetTick((TickFn)&PhoenixHand::Tick);
}
void PhoenixHand::Tick() {
    Pickup::Tick();
    if (taken || Touches(2)) {
        spawn->type = 7;
        g_pPlayerState->AddPhoenixHands(1);
        FlyTo(0x18, 0xC8, 1);
        Play(FX_PICKUP_PHOENIX);
    }
}

PhartHead::PhartHead(SpawnDef *i) : Pickup(i, SPR_PREFIX_FARTHEAD, 0, 0) {
    SetTick((TickFn)&PhartHead::Tick);
    ctx->SetColour(0x20, 0x60, 0x30);
    ctx->SetBlend(3);
    body = new Pickup(spawn, SPR_PREFIX_ONE_UP, 0, 0);
    body->x = x - 8;
    body->y = y - 0x10;
    body->useBlend = 0;
    body->SetTick((TickFn)&Pickup::PlainTick);
    SetStyle(body->ctx, 0, 0x20, 0x60, 0x30, 0x3E0);
    g_pGameState->Add(body);
}
void PhartHead::Tick() {
    u32 f = g_pGameState->frame;
    s16 turn = (f << 4) & 0xFF0;
    u16 t = f;
    u32 a = (t << 9) & 0x3FFF;
    rotation = turn;
    if (a > 0x2000) a = 0x4000 - a;
    baseScaleX = a + 0x10000;
    u32 b = (t << 8) & 0x3FFF;
    if (b > 0x2000) b = 0x4000 - b;
    baseScaleY = b + 0x10000;
    Pickup::Tick();
    if (gone) {
        g_pGameState->Remove(body);
        body = 0;
    } else if (taken || Touches(2)) {
        if (taken && g_pGameState->worldFrozen) {
            if (g_pGameState->KeepTicking(body)) g_pGameState->AddTicking(body);
        }
        spawn->type = 7;
        g_pPlayerState->AddPhartHeads(1);
        FlyTo(0x18, 0x98, 1);
        body->FlyTo(0x10, 0x88, 0);
        Play(FX_PICKUP_FARTHEAD);
    }
}

UniverseEnema::UniverseEnema(SpawnDef *s) : Pickup(s, SPR_PREFIX_UNIVERSE_ENEMA_1, 0, 0) {
    SetTick((TickFn)&UniverseEnema::Tick);
    ctx->z = 0x3E0;
    ctx->SetBlend(1);
}
void UniverseEnema::Tick() {
    u32 f = g_pGameState->frame;
    s16 turn = (f << 2) & 0xFFC;
    u16 t = f;
    u32 a = (t << 9) & 0x3FFF;
    rotation = turn;
    if (a > 0x2000) a = 0x4000 - a;
    baseScaleX = a + 0x10000;
    u32 b = (t << 8) & 0x3FFF;
    if (b > 0x2000) b = 0x4000 - b;
    baseScaleY = b + 0x10000;
    Pickup::Tick();
    if (taken || Touches(2)) {
        spawn->type = 7;
        g_pPlayerState->AddUniverseEnemas(1);
        FlyTo(0x120, 0xC8, 1);
        Play(FX_PICKUP_UNIVERSE_ENEMA);
    }
}

Shrink::Shrink(SpawnDef *d) : Pickup(d, SPR_PREFIX_SHRINK, 0, 0) {
    goesWithHead = 1;
    SetTick((TickFn)&Shrink::Tick);
}

void Shrink::Tick() {
    Pickup::Tick();
    if (Touches(2)) {
        g_pGameState->subject->Send(EV_SHRINK, 0, this);
        g_pGameState->Send(EV_REMOVE, 0, this);
        Sparkle();
        Play(FX_PICKUP_SHRINK);
    }
}

Grow::Grow(SpawnDef *d) : Pickup(d, SPR_PREFIX_GROW, 0, 0) {
    goesWithHead = 1;
    SetTick((TickFn)&Grow::Tick);
}
void Grow::Tick() {
    Pickup::Tick();
    if (Touches(2)) {
        g_pGameState->subject->Send(EV_UNSHRINK, 0, this);
        g_pGameState->Send(EV_REMOVE, 0, this);
        Sparkle();
        Play(FX_PICKUP_GROW);
    }
}

Icon1970::Icon1970(SpawnDef *d) : Pickup(d, SPR_OBJECT_1970S_LEVEL, 1, 0) {
    SetTick((TickFn)&Icon1970::Tick);
    useBlend = 0;
    ctx->seeThrough = 0;
}
void Icon1970::Tick() {
    if ((g_pGameState->frame & 7) == 0 && spriteId) {
        Spark *s = new Spark(this);
        g_pGameState->AddTicking(s);
        g_pGameState->AddDrawing(s->ctx);
    }
    Pickup::Tick();
    if (taken || Touches(2)) {
        spawn->type = 7;
        g_pPlayerState->Add1970Icons(1);
        FlyTo(0x60, 0x16, 1);
        Play(g_pPlayerState->swirlyQs == 3 ? FX_PICKUP_1970_03 : FX_PICKUP_1970);
    }
}

SwirlyQ::SwirlyQ(SpawnDef *d) : Pickup(d, SPR_OBJECT_CURLY_BONUS_EXIT, 1, 0) {
    SetTick((TickFn)&SwirlyQ::Tick);
    useBlend = 0;
    ctx->seeThrough = 0;
}
void SwirlyQ::Tick() {
    Pickup::Tick();
    if (taken || Touches(2)) {
        spawn->type = 7;
        g_pPlayerState->AddSwirlyQs(1);
        FlyTo(0xD0, 0x1C, 1);
        Play(g_pPlayerState->swirlyQs == 3 ? FX_PICKUP_CURLY_03 : FX_PICKUP_CURLY);
    }
}

SuperWillie::SuperWillie(SpawnDef *d) : Pickup(d, SPR_PREFIX_WILLIE, 1, 0) {
    SetTick((TickFn)&SuperWillie::Tick);
}
void SuperWillie::Tick() {
    Pickup::Tick();
    if (taken || Touches(2)) {
        spawn->type = 7;
        g_pPlayerState->AddSuperWillies(1);
        FlyTo(0x118, 0x88, 1);
        Play(FX_PICKUP_SUPER_WILLIE);
    }
}
Hamster::Hamster(SpawnDef *i) : Pickup(i, hamsterSprites, 0) {
    SetTick((TickFn)&Hamster::Tick);
    SetState((TickFn)&Hamster::Wait);
    timer = (rand() & 0x3F) + 8;
}

void Hamster::Tick() {
    if (timer) {
        if (--timer == 0) SetState((TickFn)&Hamster::Blink);
    }
    Pickup::Tick();
    if (taken || Touches(2)) {
        g_pGameState->Add(new HamsterShield(1));
        g_pGameState->Send(EV_REMOVE, 0, this);
        Sparkle();
        Play(FX_PICKUP_OBJECT);
    }
}

void Hamster::Wait() {
    timer = (rand() & 0x7F) + 0x30;
    SetSprite(SPR_PREFIX_HAMSTER, 1);
    SetEvent((EventFn)&Hamster::OnEvent);
}
void Hamster::Blink() {
    SetSprite(SPR_OBJECT_HAMSTER_BLINK, 1);
    SetEvent((EventFn)&Hamster::OnEndEvent);
    QueueState((TickFn)&Hamster::Wait);
}

PresentBall::PresentBall(SpawnDef *s) : Pickup(s, presentSprites, 1) {
    allocSize = 0x454;
    SetTick((TickFn)&PresentBall::Tick);
    SetEvent((EventFn)&PresentBall::OnEvent);
    ctx->SetBlend(1);
}
void PresentBall::Tick() {
    HitBox(2, EV_HURT, 2);
    Pickup::Tick();
    if (taken) SetState((TickFn)&PresentBall::Burst);
}
s32 PresentBall::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev);
    switch (ev) {
    case EV_STOMPED:
        SetState((TickFn)&PresentBall::Burst);
        break;
    case EV_ANIM_CUE:
        if (arg == CUE_LET_GO) Open();
        break;
    }
    return result;
}
s32 PresentBall::OnEndEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
void PresentBall::Burst() {
    Play(FX_PICKUP_PRESENT_BALL);
    SetTick((TickFn)&Pickup::Tick);
    SetEvent((EventFn)&PresentBall::OnEndEvent);
    SetSprite(SPR_OBJECT_BALL_COLLECT_BURST, 1);
    QueueState((TickFn)&PresentBall::Vanish);
}
void PresentBall::Vanish() {
    g_pGameState->Send(EV_REMOVE, 0, this);
    Sparkle();
}
void PresentBall::Open() {
    spawn->flags |= 2;
    s16 wx = TransformX(x);
    s16 wy = TransformY(y);
    if (spawn->group == 0) g_pGameState->Add(new FiveClay(wx, wy));
    else {
        SpawnDef *d = (SpawnDef *)AllocateFromHeap(g_pBlbHeapBase, 0x18, 1, 0);
        d->x = wx + 0x10;
        d->y = wy + 0x10;
        Rect *r = (Rect *)d;
        d->group = 0;
        r->l = wx;
        r->t = wy;
        r->r = wx + 0x20;
        r->b = wy + 0x20;
        d->flags = 0;
        if ((u32)spawn->group >= 0x1A) spawn->group = 7;
        d->type = presentTypes[spawn->group];
        g_pGameState->AddDef(d);
    }
}
FiveClay::FiveClay(s16 px, s16 py) : Pickup(px, py, SPR_OBJECT_BALL_COLLECT_5_BALLS, 0) {
    allocSize = 0x456;
    SetEvent((EventFn)&FiveClay::OnEvent);
    ctx->SetBlend(1);
}
/* When hit it stops being solid; when its clip ends it leaves five clayballs. */
s32 FiveClay::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev);
    if (ev == EV_ANIM_END) {
        for (s16 i = 0; i < 5; i++) {
            SpawnDef *d = (SpawnDef *)AllocateFromHeap(g_pBlbHeapBase, 0x18, 1, 0);
            d->group = 0;
            d->x = fiveClayPlaces[i].x + WorldX();
            d->y = fiveClayPlaces[i].y + WorldY();
            d->flags = 1;
            d->type = 7;
            Rect *r = (Rect *)d;
            r->l = d->x - 16;
            r->r = d->x + 16;
            r->t = d->y - 16;
            r->b = d->y + 16;
            Entity *e = new ClayPickup(d);
            g_pGameState->Add(e);
            g_pGameState->AddSolid(e);
            g_pGameState->AddDef(d);
        }
        g_pGameState->Send(EV_REMOVE, 0, this);
    }
    return result;
}
