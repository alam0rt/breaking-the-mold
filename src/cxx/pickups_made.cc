/*
 * Pickups: the things that can follow a path until the player touches them.
 *
 * @symbol __6EntityUisssUc            InitEntitySprite
 * @symbol __6EntityPUisss             InitEntityWithSprite
 * @symbol __8ParticleUiG5PointUcisUc  InitParticleEntity
 * @symbol _vt.6Pickup                 D_80010870
 * @symbol __10ClayPickupP8SpawnDef    InitClayballWithRandomColor
 * @symbol _vt.10ClayPickup            D_800107F0
 * @symbol __10HaloPickupP8SpawnDef    InitDecorEntityWithHUDIcon
 * @symbol _vt.10HaloPickup            D_80010830
 * @symbol __11PresentBallP8SpawnDef   InitInteractiveDecorEntity
 * @symbol _vt.11PresentBall           D_80010670
 * @symbol __13UniverseEnemaP8SpawnDef InitUniverseEnemaCollectible
 * @symbol _vt.13UniverseEnema         D_80010750
 * @symbol __8FiveClayss               InitEntityType0x3DE
 * @symbol _vt.8FiveClay               D_80010650
 * @symbol __4Stari                    InitHUDIconEntity
 * @symbol __13HamsterShieldUc         InitHamsterShieldEntity
 * @symbol __5SparkP6Entity            InitPlayerSparkParticle
 * @const DecorStartWithRandomTimer      D_800A59D0
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "effects.hh"
#include "shot.hh"
#include "pickup.hh"
extern "C" {
extern u32 D_8009B234[];
extern Point D_8009B240[];
u8 RemoveCheckpointEntityById(GameState *gs, Entity *e);
void AddPlayerOrbs(PlayerState *p, s32 n);
void AddUniverseEnemas(PlayerState *p, s32 n);
void AddPhartHeads(PlayerState *p, s32 n);
void Add1970Icons(PlayerState *p, s32 n);
void UpdateEntityRender(Entity *e);
}
static inline s32 CamY() { return g_pGameState->camY; }
struct Rgb { u8 r, g, b; };
static inline s32 Low(s32 v) { return v - 24; }
inline Pickup::Pickup(SpawnDef *s, u32 image, u8 flag, u8 still) : Entity(image, 0x3DE, s->x, s->y, flag) { Setup(s, still); }
inline Pickup::Pickup(SpawnDef *s, u32 *images, u8 still) : Entity(images, 0x3DE, s->x, s->y) { Setup(s, still); }
inline Pickup::Pickup(s16 px, s16 py, u32 image, u8 flag) : Entity(image, 0x3DE, px, py, flag) { Setup(0, 1); }
void Pickup::Tick() {
    EntityUpdateCallback(this);
    s32 far = (g_pGameState->frame & 3) == phase && IsEntityOffScreen(this) && (!spawn || IsEntityOffScreen_EntityLoop(g_pGameState, spawn));
    if (far) {
        FreeSpawn();
        g_pGameState->Send(EV_GAME, 0, this);
        gone = 1;
    }
}
/* Eases from one place to another in 33 steps. */
void Pickup::Fly() {
    if (step > 0x20) g_pGameState->Send(EV_GAME, 0, this);
    else {
        s16 dx = to.x - from.x;
        x = from.x + ((-D_8009B240[step].x * dx) >> 7);
        s16 dy = to.y - from.y;
        y = from.y + ((-D_8009B240[step].y * dy) >> 7);
        step++;
    }
}

ClayPickup::ClayPickup(SpawnDef *s) : Pickup(s, SPR_OBJECT_BALL_COLLECT_ONE, 1, 0) {
    allocSize = 0x458;
    SetTick((TickFn)&ClayPickup::Tick);
    ctx->SetBlend(1);
    SetAnimationFrameIndex(this, rand() & 7);
    s32 spare[3];                           /* never used; keeps c where the ROM has it */
    Rgb c;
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

HaloPickup::HaloPickup(SpawnDef *s) : Pickup(s, SPR_OBJECT_BALL_COLLECT_ONE, 1, 0) {
    SetTick((TickFn)&HaloPickup::Tick);
    SetAnimationActive(this, 0);
    ctx->visible = 0;
    ring = new Star(1);
    ring->moving = 1;
    AddToXPositionList(g_pGameState, ring);
    done = 0;
}
void HaloPickup::Place() {
    UpdateEntityRender(this);
    if (PlainScaleX() == 0x10000) {
        ring->drawX = x - g_pGameState->CamX();
        ring->drawY = y - CamY();
    } else {
        ring->drawX = ((x * PlainScaleX()) >> 16) - g_pGameState->CamX();
        ring->drawY = ((y * PlainScaleX()) >> 16) - CamY();
    }
    ring->moving = 1;
}
static inline void EndRing(HaloPickup *e) {
    e->ring->visible = 0;
    e->done = 1;
}
void HaloPickup::Tick() {
    EntityUpdateCallback(this);
    s32 far = (g_pGameState->frame & 3) == phase && IsEntityOffScreen(this) && (!spawn || IsEntityOffScreen_EntityLoop(g_pGameState, spawn));
    if (far) {
        FreeSpawn();
        EndRing(this);
    }
    if (taken || CheckEntityBoxCollision(this, 2)) {
        if (g_pPlayerState->powerups & 1) AddPlayerOrbs(g_pPlayerState, 5);
        else g_pPlayerState->powerups |= 1;
        EndRing(this);
        Sparkle();
    }
}

PresentBall::PresentBall(SpawnDef *s) : Pickup(s, D_8009B234, 1) {
    allocSize = 0x454;
    SetTick((TickFn)&PresentBall::Tick);
    SetEvent((EventFn)&PresentBall::OnEvent);
    ctx->SetBlend(1);
}
FiveClay::FiveClay(s16 px, s16 py) : Pickup(px, py, SPR_OBJECT_BALL_COLLECT_5_BALLS, 0) {
    allocSize = 0x456;
    SetEvent((EventFn)&FiveClay::OnEvent);
    ctx->SetBlend(1);
}

void Shrink::Tick() {
    Pickup::Tick();
    if (CheckEntityBoxCollision(this, 2)) {
        g_pGameState->subject->Send(EV_SHRINK, 0, this);
        g_pGameState->Send(EV_GAME, 0, this);
        Sparkle();
        PlayEntityPositionSound(this, FX_PICKUP_SHRINK);
    }
}
void Grow::Tick() {
    Pickup::Tick();
    if (CheckEntityBoxCollision(this, 2)) {
        g_pGameState->subject->Send(EV_UNSHRINK, 0, this);
        g_pGameState->Send(EV_GAME, 0, this);
        Sparkle();
        PlayEntityPositionSound(this, FX_PICKUP_GROW);
    }
}

void Hamster::Tick() {
    if (timer) {
        if (--timer == 0) EntitySetState(this, (TickFn)&Hamster::Blink);
    }
    Pickup::Tick();
    if (taken || CheckEntityBoxCollision(this, 2)) {
        AddEntityToSortedRenderList(g_pGameState, new HamsterShield(1));
        g_pGameState->Send(EV_GAME, 0, this);
        Sparkle();
        PlayEntityPositionSound(this, FX_PICKUP_OBJECT);
    }
}
void Icon1970::Tick() {
    if ((g_pGameState->frame & 7) == 0 && spriteId) {
        Spark *s = new Spark(this);
        AddToZOrderList(g_pGameState, s);
        AddToXPositionList(g_pGameState, s->ctx);
    }
    Pickup::Tick();
    if (taken || CheckEntityBoxCollision(this, 2)) {
        spawn->type = 7;
        Add1970Icons(g_pPlayerState, 1);
        FlyTo(0x60, 0x16, 1);
        PlayEntityPositionSound(this, g_pPlayerState->swirlyQs == 3 ? FX_PICKUP_1970_03 : FX_PICKUP_1970);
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
    if (taken || CheckEntityBoxCollision(this, 2)) {
        spawn->type = 7;
        AddUniverseEnemas(g_pPlayerState, 1);
        FlyTo(0x120, 0xC8, 1);
        PlayEntityPositionSound(this, FX_PICKUP_UNIVERSE_ENEMA);
    }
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
        RemoveEntityFromAllLists(g_pGameState, body);
        body = 0;
    } else if (taken || CheckEntityBoxCollision(this, 2)) {
        if (taken && g_pGameState->worldFrozen) {
            if (RemoveCheckpointEntityById(g_pGameState, body)) AddToZOrderList(g_pGameState, body);
        }
        spawn->type = 7;
        AddPhartHeads(g_pPlayerState, 1);
        FlyTo(0x18, 0x98, 1);
        body->FlyTo(0x10, 0x88, 0);
        PlayEntityPositionSound(this, FX_PICKUP_FARTHEAD);
    }
}
void Pickup::Sparkle() {
    Point at;
    at.x = x;
    at.y = y;
    Particle *p = new Particle(SPR_FX_PICKUP_SPARKLE, at, flipX, scaleX, 0x3D4, 1);
    p->ctx->SetBlend(1);
    AddEntityToSortedRenderList(g_pGameState, p);
}
