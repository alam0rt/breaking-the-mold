/*
 * Effects: bursts, afterimages, falling debris, screen fades and the parts
 * they are drawn with.
 *
 * @symbol __6EntityUisssUc        InitEntitySprite
 * @symbol __6Placeds              InitEntityStruct
 * @symbol __10EntityBases         InitMenuEntityWithVtable
 * @symbol __8ParticleUiG5PointUcisUc InitParticleEntity
 * @symbol _vt.8Particle              D_80010BA8
 * @symbol __4RingG5PointiUc       InitScalableTimerEntity
 * @symbol _vt.4Ring               D_80010930
 * @symbol __10AfterimageP6Entity  CreatePlayerParticleEntity
 * @symbol _vt.10Afterimage        D_800109F0
 * @symbol __7TileSetP7TileDefsUci InitGridLineEntity
 * @symbol _vt.7TileSet            D_80010A10
 * @symbol __9SmokeRingsssi        InitScaledMenuEntityWithChild
 * @symbol _vt.9SmokeRing          D_80010980
 * @symbol _vt.6Ripple             D_800109A0
 * @symbol __10FrameDrift          InitMenuSpriteEntity
 * @symbol _vt.10FrameDrift        D_80010B78
 * @symbol __11TurnedFrame         InitBlbOverlayEntity
 * @symbol _vt.11TurnedFrame       D_80010B98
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
 * @symbol __4Stari                InitHUDIconEntity
 * @symbol _vt.4Star               D_80010B18
 * @symbol __11VRAMOverlay         InitVRAMSlotEntity
 * @symbol _vt.11VRAMOverlay       D_80010B68
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "screen.hh"
#include "effects.hh"

extern "C" {
void UploadCLUTToVRAM(SpriteContext *c, u32 clut);
void UploadTextureToVRAM(SpriteContext *c, void *pixels);
void memset_entrypoint(void *p, s32 size, s32 value);
Point SetEntitySpawnData(GameState *gs, u16 path);
extern u32 D_8009B144[];
}

Particle::Particle(u32 sprite, Point pos, u8 flip, s32 scale, s16 z, u8 flag) : Entity(sprite, z, pos.x, pos.y, flag) {
    allocSize = 1200;
    SetTick((TickFn)&Particle::Tick);
    SetEvent((EventFn)&Particle::OnEvent);
    EntitySetRenderFlags(this, 0);
    flipX = flip;
    if (scale != 0x10000) {
        scaleX = scale;
        scaleY = scale;
        SetSize(scale);
        SetXform((CoordFn)&Placed::ScaleX);
        SetYform((CoordFn)&Placed::ScaleY);
    }
    done = 0;
    left = 0;
    owner = 0;
}
void Particle::Tick() {
    EntityUpdateCallback(this);
    if (left) {
        if (--left == 0) done = 1;
    }
    if (done) {
        if (owner) owner->Send(EV_GONE, 0, this);
        g_pGameState->Send(EV_GAME, 0, this);
    }
}

Ring::Ring(Point pos, s32 scale, u8 grow) : Particle(SPR_PREFIX_UNIVERSE_ENEMA_1, pos, 0, scale, 2000, 0) {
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
    Particle::Tick();
}

static inline s32 ParticleEvent(Particle *e, u16 ev) {
    s32 result = 0;
    if (ev == EV_ANIM_END) {
        if (!e->left) e->done = 1;
    }
    return result;
}
s32 EnemaShock::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = ParticleEvent(this, ev);
    if (ev == EV_ANIM_CUE && arg == 0x291E04) {
        ChangeRenderZOrder(g_pGameState, ctx, 0x2329);
        raiseIn = 4;
    }
    return result;
}

static inline s32 Depth(SpriteContext *c) { return c->z; }
static inline s32 Width(SpriteContext *c) { return c->width; }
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
void Afterimage::Flush() {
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

void Shade::Draw() {
    if (visible) {
        u8 page = SCREEN->buffer;
        TilePrim *t = &tile[page];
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
inline Shade::Shade(u8 red, u8 green, u8 blue, u8 how, s16 z) : PlainObject(z) { blend = how; SetColour(red, green, blue); }
FadeDown::FadeDown() : EntityBase(1100) {
    level = 0;
    shade = new Shade(level, level, level, 2, 20000);
    AddToXPositionList(g_pGameState, shade);
    SetTick((TickFn)&FadeDown::Tick);
}
EnemaFade::EnemaFade() : EntityBase(1100) {
    level = 255;
    shade = new Shade(level, level, level, 1, 9000);
    AddToXPositionList(g_pGameState, shade);
    left = 80;
    SetTick((TickFn)&EnemaFade::Tick);
    SetEvent((EventFn)&EnemaFade::OnEvent);
    done = 0;
    mask = 0x40;
}

inline Ripple::Ripple(u8 size) : PlainObject(970) { moving = 0; radius = size; speed = size; growth = size; seed = g_pGameState->frame; }
SmokeRing::SmokeRing(s16 px, s16 py, s16 unused, s32 scale) : EntityBase(1100) {
    u8 n = 4;
    if (scale == 0xC000) n = 3;
    else if (scale == 0x8000) n = 2;
    ring = new Ripple(n);
    ring->moving = 1;
    AddToXPositionList(g_pGameState, ring);
    SetTick((TickFn)&SmokeRing::Tick);
    at.x = px;
    at.y = py;
    left = 16;
    done = 0;
}
inline Beam::Beam() : PlainObject(3000) { }
EnemaTrail::EnemaTrail(s16 px, s16 py, s16 turn, s16 speed, s16 time) : EntityBase(1100) {
    beam = new Beam;
    AddToXPositionList(g_pGameState, beam);
    left = time;
    at.x = px;
    at.y = py;
    angle = turn;
    spin = speed;
    SetTick((TickFn)&EnemaTrail::Tick);
    done = 0;
    mask = 0x40;
}

TurnedFrame::TurnedFrame() : PlainObject(-30000) {
    Cover(0, 0, SCREEN->w, SCREEN->h);
    colour[0] = 20;
    colour[1] = 1;
    colour[2] = 20;
    shade = 100;
    turn = 21;
    dx = 10;
    dy = 15;
    w = 222;
    h = 222;
}
FrameDrift::FrameDrift() : EntityBase((s16)0) {
    effect = new TurnedFrame;
    SetTick((TickFn)&FrameDrift::Tick);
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

PathEntity::PathEntity(PathDef *d) : Entity(1100) {
    back = 0;
    def = d;
    SetTick((TickFn)&PathEntity::Tick);
    MakeStrip();
    x = def->at.x;
    y = def->at.y;
    SetEntitySpriteId(this, D_8009B144[def->look], 1);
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

Star::Star(s32 small) : PlainObject(999) {
    size = 2;
    seed = g_pGameState->frame;
    moving = 0;
    if ((u8)small) {
        innerW = 16;
        outerW = 4;
        innerH = 16;
        outerH = 4;
        dropY = 0;
    } else {
        innerW = 32;
        outerW = 8;
        innerH = 16;
        outerH = 4;
        dropY = 5;
    }
}
VRAM_OVERLAY_CTOR
