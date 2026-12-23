/*
 * Effects: bursts, afterimages, falling debris, screen fades and the parts
 * they are drawn with.
 *
 * @symbol __6EntityUisssUc        InitEntitySprite
 * @symbol __6Placeds              InitEntityStruct
 * @symbol __10EntityBases         InitMenuEntityWithVtable
 * @symbol __5BurstUiG5PointUcisUc InitParticleEntity
 * @symbol _vt.5Burst              D_80010BA8
 * @symbol __4RingG5PointiUc       InitScalableTimerEntity
 * @symbol _vt.4Ring               D_80010930
 * @symbol __10AfterimageP6Entity  CreatePlayerParticleEntity
 * @symbol _vt.10Afterimage        D_800109F0
 * @symbol __7TileSetP7TileDefsUci InitGridLineEntity
 * @symbol _vt.7TileSet            D_80010A10
 * @symbol __9SmokeRingsssi        InitScaledMenuEntityWithChild
 * @symbol _vt.9SmokeRing          D_80010980
 * @symbol _vt.6Ripple             D_800109A0
 * @symbol __10MenuSprite          InitMenuSpriteEntity
 * @symbol _vt.10MenuSprite        D_80010B78
 * @symbol __6Wobble               InitBlbOverlayEntity
 * @symbol _vt.6Wobble             D_80010B98
 * @symbol __7SignTopUiUissUc      InitPasswordSymbolEntity
 * @symbol _vt.7SignTop            D_80010B28
 * @symbol __10PathEntityP7PathDef InitAlternateEntity
 * @symbol _vt.10PathEntity        D_80010AB8
 * @symbol __9EnemaFade            InitFadeMenuEntityWithChild
 * @symbol _vt.9EnemaFade          D_80010910
 * @symbol _vt.5Shade              D_80010AA8
 * @symbol __10EnemaTrailsssss     InitMenuEntityWithChildAndParams
 * @symbol _vt.10EnemaTrail        D_80010950
 * @symbol _vt.4Beam               D_80010970
 * @symbol __8Shrapnelissii        InitShrapnel
 * @symbol _vt.8Shrapnel           D_80010A68
 * @symbol __8FadeDown             CreateFadeOverlayEntity
 * @symbol _vt.8FadeDown           D_800108D0
 * @symbol __7HUDIconi             InitHUDIconEntity
 * @symbol _vt.7HUDIcon            D_80010B18
 * @symbol __11VRAMOverlay         InitVRAMSlotEntity
 * @symbol _vt.11VRAMOverlay       D_80010B68
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"

struct Screen { s16 w, h; u8 p04[0xA080]; struct { u8 p00[0x70]; u32 *layers; } *lists; u8 buffer; };
#define SCREEN ((Screen *)g_pBlbHeapBase)
#define ADD(p) AddPrim(SCREEN->lists->layers, p)
struct Tile { u32 tag; u8 r0, g0, b0, code; s16 x0, y0, w, h; };
struct DrMode { u32 p[2]; };
extern "C" {
void SetTile(void *p);
void SetSemiTrans(void *p, s32 on);
void AddPrim(void *list, void *p);
void SetDrawTPage(void *p, s32 dfe, s32 dtd, s32 tpage);
s32 DrawSync(s32 mode);
void AddToXPositionList(GameState *gs, Drawable *d);
u8 AllocateVRAMSlot(void *heap, VramRect *r, s32 depth, s32 w, s32 h);
void UploadCLUTToVRAM(SpriteContext *c, u32 clut);
void UploadTextureToVRAM(SpriteContext *c, void *pixels);
void memset_entrypoint(void *p, s32 size, s32 value);
struct TileDef; struct PathEntity;
u8 IsEntityOffScreen_EntityLoop(GameState *gs, TileDef *d);
Point SetEntitySpawnData(GameState *gs, u16 path);
void SetupAlternateEntitySpriteContext(PathEntity *e);
extern u32 D_8009B144[];
}
struct PlainObject : Drawable { PlainObject(s16 z) asm("InitBasicEntityWithVtable"); };

/* A one-shot sprite, gone when its animation or its timer ends. */
struct Burst : Entity {
    u16 left; u8 done; Entity *owner;       /* 100, 102, 104 */
    void Tick() asm("EntityTimerTickAndNotify");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("DecorHandleCallback");
    void Rescale(s32 s) {
        if (s != 0x10000) {
            scaleX = s;
            scaleY = s;
            SetSize(s);
            SetXform((CoordFn)&Placed::ScaleX);
            SetYform((CoordFn)&Placed::ScaleY);
        }
    }
    Burst(u32 sprite, Point pos, u8 flip, s32 scale, s16 z, u8 flag);
    ~Burst();
};
Burst::Burst(u32 sprite, Point pos, u8 flip, s32 scale, s16 z, u8 flag) : Entity(sprite, z, pos.x, pos.y, flag) {
    allocSize = 1200;
    SetTick((TickFn)&Burst::Tick);
    SetEvent((EventFn)&Burst::OnEvent);
    EntitySetRenderFlags(this, 0);
    flipX = flip;
    Rescale(scale);
    done = 0;
    left = 0;
    owner = 0;
}
void Burst::Tick() {
    EntityUpdateCallback(this);
    if (left) {
        if (--left == 0) done = 1;
    }
    if (done) {
        if (owner) owner->Send(EV_GONE, 0, this);
        g_pGameState->Send(EV_GAME, 0, this);
    }
}

/* The ring left by a Universe Enema: it wobbles, and may keep growing. */
struct Ring : Burst {
    u8 grows, p109[3]; s32 size;            /* 108, 10C */
    void Tick() asm("OscillateScaleAndRotationTick");
    Ring(Point pos, s32 scale, u8 grow);
    ~Ring();
};
Ring::Ring(Point pos, s32 scale, u8 grow) : Burst(SPR_PREFIX_UNIVERSE_ENEMA_1, pos, 0, scale, 2000, 0) {
    size = scale;
    grows = grow;
    if (!grow) size >>= 1;
    SetTick((TickFn)&Ring::Tick);
}
void Ring::Tick() {
    u32 f = g_pGameState->frame;
    s16 turn = (f << 2) & 0xFFC;
    u16 t = f;
    u32 a = (t << 9) & 0x3FFF;
    rotation = turn;
    if (a > 0x2000) a = 0x4000 - a;
    baseScaleX = size + a;
    u32 b = (t << 8) & 0x3FFF;
    if (b > 0x2000) b = 0x4000 - b;
    baseScaleY = size + b;
    if (grows) size += 0x147;
    Burst::Tick();
}

struct CueBurst : Burst {
    u8 cue;                                 /* 108 */
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("HandleEventAndChangeZOrder");
};
static inline s32 BurstEvent(Burst *e, u16 ev) {
    s32 result = 0;
    if (ev == EV_ANIM_END) {
        if (!e->left) e->done = 1;
    }
    return result;
}
s32 CueBurst::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = BurstEvent(this, ev);
    if (ev == EV_ANIM_CUE && arg == 0x291E04) {
        ChangeRenderZOrder(g_pGameState, ctx, 0x2329);
        cue = 4;
    }
    return result;
}

static inline s32 Depth(SpriteContext *c) { return c->z; }
static inline s32 Width(SpriteContext *c) { return c->width; }
/* A still copy of someone's current frame. */
struct Afterimage : Placed {
    Entity *owner; u32 image; u8 life, solid, frame, p83, colour[3], p87; /* 78, 7C, 80 .. 84 */
    void Forms(CoordFn a, CoordFn b) { xform = a; yform = b; }
    void Tick() asm("EntityTimerDespawnCallback");
    void SetScales(s32 s) { scaleX = s; scaleY = s; }
    void Upload() asm("UpdateAndUploadSpriteToVRAM");
    void MakeContext(s16 z, s16 w, s16 h, s32 mode) asm("CreateEntityRenderContext");
    void Age() {
        if (life) {
            if (--life == 0) g_pGameState->Send(EV_GAME, 0, (Entity *)this);
        }
    }
    Afterimage(Entity *of);
    ~Afterimage();
};
Afterimage::Afterimage(Entity *of) : Placed(1200) {
    owner = of;
    SetTick((TickFn)&Afterimage::Tick);
    {
        Rect b = owner->Box();
        MakeContext(Depth(owner->ctx) - 1, b.r, b.b, 1);
        box = b;
    }
    solid = 1;
    x = owner->x;
    y = owner->y;
    SetSize(owner->baseScaleX);
    s32 s = owner->PlainScaleX();
    scaleX = s;
    scaleY = s;
    if (PlainScaleX() != 0x10000) {
        CoordFn f;
        SetXform((CoordFn)&Placed::ScaleX);
        SetYform((CoordFn)&Placed::ScaleY);
    }
    flipX = owner->flipX;
    flipY = owner->flipY;
    image = owner->spriteId;
    frame = owner->frame;
    life = 24;
    p76 = 1;
}
struct FrameSource : SpriteRef { FrameSource(u32 id) asm("InitSpriteContextWrapper"); void Draw(u8 n, void *to, s16 pitch, u8 fx, u8 fy) asm("RenderSprite"); u8 Blend() { return blend; } };
void Afterimage::Upload() {
    if (p76) {
        FrameSource s(image);
        UploadCLUTToVRAM(ctx, *(u32 *)s.p04);
        DrawSync(0);
        u8 *k = (u8 *)AllocateFromHeap(g_pBlbHeapBase, 1, ctx->width * ctx->height, 0);
        s32 full = Width(ctx);
        s16 w = full;
        u8 *pixels = k;
        s16 skip;
        if (flipX) skip = full - box.r;
        else skip = 0;
        memset_entrypoint(pixels, (u16)(w * box.b), 0);
        s.Draw(frame, pixels + skip, w, flipX, flipY);
        if (solid) ctx->SetSeeThrough(s.Blend());
        UploadTextureToVRAM(ctx, pixels);
        FreeFromHeap(g_pBlbHeapBase, pixels, 0, 0);
        DrawSync(0);
        p76 = 0;
    }
}
struct Spark : Afterimage { void Tick() asm("ParticleMovementAndFadeTick"); };
void Spark::Tick() {
    y--;
    if (!(g_pGameState->frame & 1)) x++;
    rotation += 0x10;
    Age();
    if (colour[0]) colour[0] -= 2;
    if (colour[1]) colour[1] -= 2;
    if (colour[2]) colour[2] -= 2;
    ctx->SetColour(colour[0], colour[1], colour[2]);
}

/* A picture made of level tiles. */
struct TileDef { u8 p00[8]; s16 x, y; u16 path; u8 p0E[8], flags; };
struct TileSet : Placed {
    TileDef *def; u8 gone;                  /* 78, 7C */
    s16 PlainX(s16 v) asm("GetWorldPositionX");
    s16 PlainY(s16 v) asm("GetWorldPositionY");
    void MakeContext(s16 z) asm("InitGridSpriteContext");
    void Tick() asm("CheckChildEntityOffscreenDespawn");
    TileSet(TileDef *d, s16 z, u8 onPath, s32 depth);
    ~TileSet();
};
TileSet::TileSet(TileDef *d, s16 z, u8 onPath, s32 depth) : Placed(1100) {
    parallax = depth;
    p64 = depth;
    SetTick((TickFn)&TileSet::Tick);
    def = d;
    MakeContext(z);
    x = def->x;
    y = def->y;
    if (onPath) {
        Point at = SetEntitySpawnData(g_pGameState, def->path);
        x = at.x;
        y = at.y;
        SetXform((CoordFn)&TileSet::PlainX);
        SetYform((CoordFn)&TileSet::PlainY);
        ctx->SetColour(0x40, 0x40, 0x40);
    }
    gone = 0;
}
void TileSet::Tick() {
    s32 off = 0;
    if (IsEntityOffScreen(this)) off = IsEntityOffScreen_EntityLoop(g_pGameState, def) != 0;
    if (off) {
        if (def) {
            def->flags &= ~1;
            def = 0;
        }
        ctx->visible = 0;
        gone = 1;
    }
}

/* Debris falls, growing until it nearly fills the screen and shrinking away. */
struct Chunk : Entity {
    s32 vx, vy, growth;                     /* 100, 104, 108 */
    void Tick() asm("DebrisParticlePhysicsTick");
};
void Chunk::Tick() {
    vy += 0x5000;
    if (vy > 0xA0000) vy = 0xA0000;
    s32 fx = (x << 16) + xf;
    s32 fy = (y << 16) + yf;
    fx += vx;
    fy += vy;
    baseScaleX += growth;
    baseScaleY += growth;
    x = fx >> 16;
    y = fy >> 16;
    xf = fx;
    yf = fy;
    if (baseScaleX > 0x40000) {
        SetSize(0x40000);
        growth = -growth;
    }
    if (baseScaleX <= 0x2000) g_pGameState->Send(EV_GAME, 0, this);
}

static inline s32 CamY() { return g_pGameState->camY; }
static inline s16 Project(s16 v, s16 cam, s32 near, s32 half) { return cam + ((u32)((v - half - cam) * near) >> 16) + half; }
static inline s32 Scaled(s16 d, s32 near, s32 half) { return ((d * near) >> 16) + half; }
/* A sprite nearer or further than the level, moving with the camera. */
struct SignTop : Entity {
    s32 nearness; Point at; u8 gone, spins; /* 100, 104, 108 */
    void Tick() asm("EntityTick_ParallaxScrollPosition");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("MultiPartEntityMessageHandler");
    SignTop(u32 sprite, u32 depth, s16 px, s16 py, u8 spin);
    ~SignTop();
};
SignTop::SignTop(u32 sprite, u32 depth, s16 px, s16 py, u8 spin) : Entity(sprite, 2000, px, py, 0) {
    allocSize = 2300;
    SetTick((TickFn)&SignTop::Tick);
    SetEvent((EventFn)&SignTop::OnEvent);
    ctx->SetBlend(1);
    nearness = depth;
    at.x = px;
    at.y = py;
    gone = 0;
    ctx->visible = 0;
    spins = spin;
}
void SignTop::Tick() {
    s16 dx = at.x - 160;
    dx -= g_pGameState->CamX();
    s16 dy;
    x = g_pGameState->CamX() + Scaled(dx, nearness, 160);
    if (spins) rotation = (dx << 2) & 0xFFC;
    dy = at.y - 120;
    dy -= CamY();
    y = CamY() + Scaled(dy, nearness, 120);
    EntityUpdateCallback(this);
    if (gone) g_pGameState->Send(EV_GAME, 0, this);
}

/* A piece that rushes out of the screen towards the player. */
struct Shrapnel : Entity {
    u16 left, p102; s32 vx, vy; Point at; s32 nearness; /* 100, 104, 108, 10C, 110 */
    void Tick() asm("EntityTick_FrictionAndParallaxScale");
    void Slow(s32 *v) {
        if (*v < 0) {
            *v += 0x200;
            if (*v > 0) *v = 0;
        } else if (*v > 0) {
            *v -= 0x200;
            if (*v < 0) *v = 0;
        }
    }
    Shrapnel(s32 depth, s16 px, s16 py, s32 dx, s32 dy);
    ~Shrapnel();
};
Shrapnel::Shrapnel(s32 depth, s16 px, s16 py, s32 dx, s32 dy) : Entity(SPR_LEVEL_FLAG2_EXTRA, 959, px, py, 1) {
    vx = dx;
    vy = dy;
    SetTick((TickFn)&Shrapnel::Tick);
    left = (rand() & 0x3F) + 0x40;
    nearness = depth;
    at.x = px;
    at.y = py;
}
void Shrapnel::Tick() {
    Slow(&vx);
    Slow(&vy);
    s32 fx = (at.x << 16) + xf;
    s32 fy = (at.y << 16) + yf;
    fx += vx;
    fy += vy;
    at.x = fx >> 16;
    at.y = fy >> 16;
    xf = fx;
    yf = fy;
    x = Project(at.x, g_pGameState->camX, nearness, 160);
    y = Project(at.y, g_pGameState->camY, nearness, 120);
    nearness += 0x200;
    SetSize((u32)nearness >> 1);
    ChangeRenderZOrder(g_pGameState, ctx, (s16)(nearness >> 6));
    if (--left == 0) g_pGameState->Send(EV_GAME, 0, this);
    EntityUpdateCallback(this);
}

/* Covers the screen with one colour, blended. */
struct Shade : PlainObject {
    Tile tile[2]; DrMode mode[2]; u8 r, g, b, blend; /* 10, 30, 40 */
    HEAP_DELETE
    Shade(u8 red, u8 green, u8 blue, u8 how, s16 z) : PlainObject(z) { blend = how; r = red; g = green; b = blue; }
    virtual void Draw() asm("RenderFullScreenTileOverlay");
    ~Shade();
};
void Shade::Draw() {
    if (visible) {
        u8 page = SCREEN->buffer;
        Tile *t = &tile[page];
        SetTile(t);
        SetSemiTrans(t, 1);
        t->x0 = 0;
        t->y0 = 0;
        t->w = SCREEN->w;
        t->h = SCREEN->h;
        t->r0 = r;
        t->g0 = g;
        t->b0 = b;
        ADD(t);
        DrMode *m = &mode[page];
        SetDrawTPage(m, 0, 0, (u16)GetTPage(0, blend, 0, 0));
        ADD(m);
    }
}
struct FadeDown : EntityBase {
    Shade *shade; s16 p20, level;           /* 1C, 20, 22 */
    void Tick() asm("EntityFadeInTickCallback");
    FadeDown();
    ~FadeDown();
};
FadeDown::FadeDown() : EntityBase(1100) {
    level = 0;
    shade = new Shade(level, level, level, 2, 20000);
    AddToXPositionList(g_pGameState, shade);
    SetTick((TickFn)&FadeDown::Tick);
}
struct EnemaFade : EntityBase {
    Shade *shade; s16 left, level; u8 gone; /* 1C, 20, 22, 24 */
    void Tick() asm("FadeAndExpireEntityTick");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("HandleCollisionEvent0x1018");
    EnemaFade();
    ~EnemaFade();
};
EnemaFade::EnemaFade() : EntityBase(1100) {
    level = 255;
    shade = new Shade(level, level, level, 1, 9000);
    AddToXPositionList(g_pGameState, shade);
    left = 80;
    SetTick((TickFn)&EnemaFade::Tick);
    SetEvent((EventFn)&EnemaFade::OnEvent);
    gone = 0;
    mask = 0x40;
}

/* A ring that spreads out; smaller things make coarser ones. */
struct Ripple : PlainObject {
    u8 p10[0x390]; s16 a, b, c; u8 phase, ready; /* 3A0 .. 3A7 */
    HEAP_DELETE
    void Draw();
    Ripple(u8 n) : PlainObject(970) { ready = 0; a = n; b = n; c = n; phase = g_pGameState->frame; }
    ~Ripple();
};
struct SmokeRing : EntityBase {
    u8 p1C[4]; Ripple *ripple; Point at; u8 left, gone; /* 20, 24, 28 */
    void Tick() asm("CountdownTimerTickCallback");
    SmokeRing(s16 px, s16 py, s16 unused, s32 scale);
    ~SmokeRing();
};
SmokeRing::SmokeRing(s16 px, s16 py, s16 unused, s32 scale) : EntityBase(1100) {
    u8 n = 4;
    if (scale == 0xC000) n = 3;
    else if (scale == 0x8000) n = 2;
    ripple = new Ripple(n);
    ripple->ready = 1;
    AddToXPositionList(g_pGameState, ripple);
    SetTick((TickFn)&SmokeRing::Tick);
    at.x = px;
    at.y = py;
    left = 16;
    gone = 0;
}
struct Beam : PlainObject {
    u8 p10[0x84];
    HEAP_DELETE
    void Draw();
    Beam(s16 z) : PlainObject(z) { }
    ~Beam();
};
struct EnemaTrail : EntityBase {
    s16 life; u8 gone, p1F; Beam *beam; s16 a, b, c, d; /* 1C, 20, 24 .. 2A */
    void Tick() asm("BeamEffectTickWithRotation");
    EnemaTrail(s16 px, s16 py, s16 turn, s16 time, s16 width);
    ~EnemaTrail();
};
EnemaTrail::EnemaTrail(s16 px, s16 py, s16 turn, s16 time, s16 width) : EntityBase(1100) {
    beam = new Beam(3000);
    AddToXPositionList(g_pGameState, beam);
    d = width;
    a = px;
    b = py;
    c = turn;
    life = time;
    SetTick((TickFn)&EnemaTrail::Tick);
    gone = 0;
    mask = 0x40;
}

/* The moving pattern behind the title and menus. */
struct Wobble : PlainObject {
    u8 colour[3], shade; u16 turn; u8 patternW, patternH, stretchX, stretchY; /* 10 .. 19 */
    HEAP_DELETE
    void Draw();
    void Cover(s16 l, s16 t, s16 w, s16 h) { drawX = l; drawY = t; width = w; height = h; }
    Wobble();
    ~Wobble();
};
Wobble::Wobble() : PlainObject(-30000) {
    Cover(0, 0, SCREEN->w, SCREEN->h);
    colour[0] = 20;
    colour[1] = 1;
    colour[2] = 20;
    shade = 100;
    turn = 21;
    patternW = 10;
    patternH = 15;
    stretchX = 222;
    stretchY = 222;
}
struct MenuSprite : EntityBase {
    Wobble *effect; u8 wait, lookWait, waitLeft, lookWaitLeft, shape, look; s16 step, lookStep, goal, lookGoal; u8 channel;
    void Tick() asm("RandomizedEntityBehaviorTick");
    MenuSprite();
    ~MenuSprite();
};
MenuSprite::MenuSprite() : EntityBase((s16)0) {
    effect = new Wobble;
    SetTick((TickFn)&MenuSprite::Tick);
    wait = 10;
    lookWait = 10;
    waitLeft = wait;
    lookWaitLeft = lookWait;
    shape = 0;
    look = 0;
    step = 0;
    lookStep = 0;
    goal = 222;
    lookGoal = 15;
}

/* A sprite bent along a path. */
struct PathDef { s32 look, path; Rect area; Point at; s32 parallaxX, parallaxY; };
struct AnimBase : Placed { u8 p78[0x88]; AnimBase(s16 z) asm("InitFullEntityWithAnimation"); ~AnimBase(); };
struct PathEntity : AnimBase {
    PathDef *def; void *back; u8 hasBack, gone; /* 100, 104, 108 */
    void Tick() asm("EntityTickWithSpawnBoundsCheck");
    PathEntity(PathDef *d);
    u8 Outside() asm("IsEntityOutsideSpawnBounds");
    ~PathEntity();
};
PathEntity::PathEntity(PathDef *d) : AnimBase(1100) {
    back = 0;
    def = d;
    SetTick((TickFn)&PathEntity::Tick);
    SetupAlternateEntitySpriteContext(this);
    x = def->at.x;
    y = def->at.y;
    SetEntitySpriteId((Entity *)this, D_8009B144[def->look], 1);
    if (ctx) {
        ctx->SetColour(g_pGameState->tint[0], g_pGameState->tint[1], g_pGameState->tint[2]);
        ctx->shaded = 1;
    }
    parallax = def->parallaxX;
    p64 = def->parallaxY;
    gone = 0;
}
u8 PathEntity::Outside() {
    s32 cx = g_pGameState->camX;
    s16 sx = cx;
    if (parallax != 0x10000) sx = (cx * parallax) >> 16;
    s32 cy = g_pGameState->camY;
    s16 sy = cy;
    if (p64 != 0x10000) sy = (cy * p64) >> 16;
    u8 out = 0;
    if (def->area.r < sx - 16 || sx + SCREEN->w + 16 < def->area.l || def->area.b < sy - 16 || sy + SCREEN->h + 16 < def->area.t) out = 1;
    return out;
}

/* The dotted ring drawn round the player. */
struct HUDIcon : PlainObject {
    u8 p10[0x1D0]; u8 blend, inner, a, b, c, d, phase, done; /* 1E0 .. 1E7 */
    void Draw();
    HUDIcon(s32 kind);
    ~HUDIcon();
};
HUDIcon::HUDIcon(s32 kind) : PlainObject(999) {
    blend = 2;
    phase = g_pGameState->frame;
    done = 0;
    if ((u8)kind) {
        inner = 16;
        b = 4;
        a = 16;
        c = 4;
        d = 0;
    } else {
        inner = 32;
        b = 8;
        a = 16;
        c = 4;
        d = 5;
    }
}
struct VRAMOverlay : PlainObject {
    u8 allocated, p11; u16 tpage; u8 u, v; VramRect vram; /* 10, 12, 14, 16 */
    void Draw();
    s32 VramX() { return vram.x; }
    s32 VramY() { return vram.y; }
    VRAMOverlay();
    ~VRAMOverlay();
};
VRAMOverlay::VRAMOverlay() : PlainObject(1999) {
    allocated = AllocateVRAMSlot(g_pBlbHeapBase, &vram, 2, 8, 16);
    if (allocated) {
        tpage = GetTPage(2, 0, VramX() & ~0x3F, VramY() & ~0xFF);
        u = vram.x & 0x3F;
        v = vram.y;
    }
}
