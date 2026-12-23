/*
 * Pickups: the things that can follow a path until the player touches them.
 *
 * @symbol __6EntityUisssUc              InitEntitySprite
 * @symbol __6EntityPUisss               InitEntityWithSprite
 * @symbol __8ParticleUiG5PointUciii     InitParticleEntity
 * @symbol _vt.6Pickup                   D_80010870
 * @symbol __10ClayPickupP8SpawnDef      InitClayballWithRandomColor
 * @symbol _vt.10ClayPickup              D_800107F0
 * @symbol __10HaloPickupP8SpawnDef      InitDecorEntityWithHUDIcon
 * @symbol _vt.10HaloPickup              D_80010830
 * @symbol __9TouchDecoP8SpawnDef        InitInteractiveDecorEntity
 * @symbol _vt.9TouchDeco                D_80010670
 * @symbol __11EnemaPickupP8SpawnDef     InitUniverseEnemaCollectible
 * @symbol _vt.11EnemaPickup             D_80010750
 * @symbol __10BurstDecorss              InitEntityType0x3DE
 * @symbol _vt.10BurstDecor              D_80010650
 * @symbol __7HUDIconi                   InitHUDIconEntity
 * @symbol __13HamsterShieldUc           InitHamsterShieldEntity
 * @symbol __5SparkP6Entity              InitPlayerSparkParticle
 * @const DecorStartWithRandomTimer      D_800A59D0
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
struct HUDIcon : Drawable { u8 p10[0x1D7], done; HEAP_DELETE HUDIcon(s32 kind); }; /* 1E7 */
struct HamsterShield : Entity { u8 p100[0xC]; HamsterShield(u8 first); };
struct Spark : Placed { u8 p78[0x10]; Spark(Entity *of); };
extern "C" {
extern u32 D_8009B234[];
extern Point D_8009B240[];
u8 IsEntityOffScreen_EntityLoop(GameState *gs, SpawnDef *d);
void SetAnimationActive(Entity *e, u8 on);
void AddToXPositionList(GameState *gs, Drawable *d);
void RemoveEntityFromAllLists(GameState *gs, Entity *e);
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
static inline s32 Rnd(s32 n) { return rand() % n; }
static inline s16 Sum(s32 a, s32 b) { return a + b; }
static inline s32 Around(s32 mid, s32 w) { return rand() % (w * 2) + (mid - w); }
static inline s32 Range(s32 lo, s32 n) { return rand() % n + lo; }
struct Pickup : Entity {
    SpawnDef *spawn; Point home; Point *points; s16 count, along; /* 100, 104, 108, 10C, 10E */
    Point to, from; u8 p118[2]; u16 step;   /* 110, 114, 11A */
    u8 phase, taken, gone, p11F;            /* 11C .. 11E */
    void Setup(SpawnDef *s, u8 still) asm("InitPathFollowingDecorEntity");
    void Tick() asm("DecorEntityTickWithOffscreenCheck");
    void Fly() asm("EntityTick_EasedMovementInterpolation");
    s16 Ease(s16 a, s16 b, s16 e) { return a + (((s16)(b - a) * -e) >> 7); }
    s16 Ease2(s16 a, s16 b, s32 e) { return a + ((-e * (s16)(b - a)) >> 7); }
    s32 Part(s16 d, s16 e) { return (d * -e) >> 7; }
    s32 Part2(s16 d, s16 e) { return (-e * d) >> 7; }
    void FlyTo(s16 tx, s16 ty, u8 burst) asm("InitDecorEntityWithScreenOffset");
    void Sparkle() asm("SpawnDecorParticleEffect");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("DecorEntityCollisionHandler");
    void Forget() {
        if (spawn) {
            spawn->flags &= ~1;
            spawn = 0;
        }
    }
    u8 Touched() { return taken || CheckEntityBoxCollision(this, 2); }
    Pickup(u32 image, SpawnDef *s, u8 flag, u8 still) : Entity(image, 0x3DE, s->x, s->y, flag) { Setup(s, still); }
    Pickup(u32 *images, SpawnDef *s, u8 still) : Entity(images, 0x3DE, s->x, s->y) { Setup(s, still); }
    Pickup(u32 image, s16 px, s16 py) : Entity(image, 0x3DE, px, py, 0) { Setup(0, 1); }
    ~Pickup();
};
void Pickup::Tick() {
    EntityUpdateCallback(this);
    s32 far = (g_pGameState->frame & 3) == phase && IsEntityOffScreen(this) && (!spawn || IsEntityOffScreen_EntityLoop(g_pGameState, spawn));
    if (far) {
        Forget();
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

struct ClayPickup : Pickup {
    void Tick() asm("CollectibleClaySingleTickCallback");
    ClayPickup(SpawnDef *s);
    ~ClayPickup();
};
ClayPickup::ClayPickup(SpawnDef *s) : Pickup(SPR_OBJECT_BALL_COLLECT_ONE, s, 1, 0) {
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

/* Drawn as a ring instead of a sprite. */
struct HaloPickup : Pickup {
    HUDIcon *ring; u8 done;                 /* 120, 124 */
    void Tick() asm("CollectibleOrbTickCallback");
    void Draw() asm("EntityRenderWithScaledPosition");
    void Finish() { ring->visible = 0; done = 1; }
    HaloPickup(SpawnDef *s);
    ~HaloPickup();
};
HaloPickup::HaloPickup(SpawnDef *s) : Pickup(SPR_OBJECT_BALL_COLLECT_ONE, s, 1, 0) {
    SetTick((TickFn)&HaloPickup::Tick);
    SetAnimationActive(this, 0);
    ctx->visible = 0;
    ring = new HUDIcon(1);
    ring->done = 1;
    AddToXPositionList(g_pGameState, ring);
    done = 0;
}
void HaloPickup::Draw() {
    UpdateEntityRender(this);
    if (PlainScaleX() == 0x10000) {
        ring->drawX = x - g_pGameState->CamX();
        ring->drawY = y - CamY();
    } else {
        ring->drawX = ((x * PlainScaleX()) >> 16) - g_pGameState->CamX();
        ring->drawY = ((y * PlainScaleX()) >> 16) - CamY();
    }
    ring->done = 1;
}
void HaloPickup::Tick() {
    EntityUpdateCallback(this);
    s32 far = (g_pGameState->frame & 3) == phase && IsEntityOffScreen(this) && (!spawn || IsEntityOffScreen_EntityLoop(g_pGameState, spawn));
    if (far) {
        Forget();
        Finish();
    }
    if (taken || CheckEntityBoxCollision(this, 2)) {
        if (g_pPlayerState->powerups & 1) AddPlayerOrbs(g_pPlayerState, 5);
        else g_pPlayerState->powerups |= 1;
        Finish();
        Sparkle();
    }
}

struct TouchDeco : Pickup {
    void Tick() asm("DecorEntityTickWithCollision");
    TouchDeco(SpawnDef *s);
    ~TouchDeco();
};
TouchDeco::TouchDeco(SpawnDef *s) : Pickup(D_8009B234, s, 1) {
    allocSize = 0x454;
    SetTick((TickFn)&TouchDeco::Tick);
    SetEvent((EventFn)&Pickup::OnEvent);
    ctx->SetBlend(1);
}
struct BurstDecor : Pickup {
    s32 OnBurst(u16 ev, s32 arg, Entity *from) asm("DecorEntitySpawnExplosionPieces");
    BurstDecor(s16 px, s16 py);
    ~BurstDecor();
};
BurstDecor::BurstDecor(s16 px, s16 py) : Pickup(SPR_OBJECT_BALL_COLLECT_5_BALLS, px, py) {
    allocSize = 0x456;
    SetEvent((EventFn)&BurstDecor::OnBurst);
    ctx->SetBlend(1);
}

struct ScalePickup : Pickup {
    void Shrink() asm("CollectibleShrinkTickCallback");
    void Grow() asm("CollectibleGrowTickCallback");
};
void ScalePickup::Shrink() {
    Pickup::Tick();
    if (CheckEntityBoxCollision(this, 2)) {
        g_pGameState->subject->Send(EV_SHRINK, 0, this);
        g_pGameState->Send(EV_GAME, 0, this);
        Sparkle();
        PlayEntityPositionSound(this, FX_PICKUP_SHRINK);
    }
}
void ScalePickup::Grow() {
    Pickup::Tick();
    if (CheckEntityBoxCollision(this, 2)) {
        g_pGameState->subject->Send(EV_UNSHRINK, 0, this);
        g_pGameState->Send(EV_GAME, 0, this);
        Sparkle();
        PlayEntityPositionSound(this, FX_PICKUP_GROW);
    }
}

struct Hamster : Pickup {
    u8 timer;                               /* 120 */
    void Tick() asm("CollectibleHamsterTickCallback");
    void Start() asm("DecorStartWithRandomTimer");
};
void Hamster::Tick() {
    if (timer) {
        if (--timer == 0) EntitySetState(this, (TickFn)&Hamster::Start);
    }
    Pickup::Tick();
    if (taken || CheckEntityBoxCollision(this, 2)) {
        AddEntityToSortedRenderList(g_pGameState, new HamsterShield(1));
        g_pGameState->Send(EV_GAME, 0, this);
        Sparkle();
        PlayEntityPositionSound(this, FX_PICKUP_OBJECT);
    }
}
struct Icon1970 : Pickup { void Tick() asm("Collectible1970IconTickCallback"); };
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

struct EnemaPickup : Pickup {
    void Tick() asm("CollectibleUniverseEnemaTickCallback");
    EnemaPickup(SpawnDef *s);
    ~EnemaPickup();
};
EnemaPickup::EnemaPickup(SpawnDef *s) : Pickup(SPR_PREFIX_UNIVERSE_ENEMA_1, s, 0, 0) {
    SetTick((TickFn)&EnemaPickup::Tick);
    ctx->z = 0x3E0;
    ctx->SetBlend(1);
}
void EnemaPickup::Tick() {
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
struct HeadPickup : Pickup {
    Pickup *body;                           /* 120 */
    void Tick() asm("CollectiblePhartHeadTickCallback");
};
void HeadPickup::Tick() {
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
