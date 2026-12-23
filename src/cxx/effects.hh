#ifndef EFFECTS_HH
#define EFFECTS_HH
/*
 * The effects. Many come in two parts: something on the render list that does
 * the drawing, and an EntityBase that owns it and changes it every frame.
 */
#include "game.hh"
#include "screen.hh"
#include "events.hh"

struct SignTop; struct RopeBack;

/* A one-shot sprite, gone when its animation or its timer ends. */
struct Particle : Entity {
    u16 left; u8 done; Entity *owner;       /* 100, 102, 104 */
    void Tick() asm("EntityTimerTickAndNotify");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("DecorHandleCallback");
    Particle(u32 sprite, Point pos, u8 flip, s32 scale, s16 z, u8 flag);
};
/* The last frame shown, drawn again a little turned and out of place. */
struct TurnedFrame : PlainObject {
    u8 colour[3], shade; u16 turn; u8 dx, dy, w, h; /* 10 .. 19 */
    void Draw() asm("RenderRotatedTexturedQuad");
    TurnedFrame();
};
/* Drifts the settings of one about at random, one of each group at a time:
   the moving pattern behind the title and menus. */
struct FrameDrift : EntityBase {
    TurnedFrame *effect; u8 wait, lookWait, waitLeft, lookWaitLeft, shape, look; /* 1C, 20 */
    s16 step, lookStep, goal, lookGoal; u8 channel; /* 26 .. 2E */
    void Tick() asm("RandomizedEntityBehaviorTick");
    FrameDrift();
    ~FrameDrift();
    TurnedFrame *Effect() { return effect; }
};

/* Shows a one-pixel copy of the screen in a spare corner of texture memory, so
   the game can tell what was drawn at that place. */
extern "C" void StoreImage(VramRect *r, void *p);
struct VRAMOverlay : PlainObject {
    u8 allocated, p11; u16 tpage; u8 u, v;  /* 10, 12, 14 */
    VramRect vram; u8 p1E[2];               /* 16 */
    DrArea fullArea[2], area[2]; DrOffset noOffset[2], offset[2]; /* 20, 38, 50, 68 */
    DrMode mode[2]; Sprt sprt[2]; TilePrim1 dot[2]; /* 80, 90, B8 */
    VRAMOverlay();
    ~VRAMOverlay();
    void Draw();
    u8 IsKeyColour() asm("CheckVRAMSlotPixelColor");
};

/* The password at the end of a world: five symbols, and a probe that tells
   whether the place is in sight. */
struct PasswordSign : Entity {
    SpawnDef *spawn; SignTop *parts[5]; VRAMOverlay *overlay; u8 hit, dead; /* 100, 104, 118, 11C */
    void Tick() asm("MultiPartEntityTick");
    void Place() asm("EntityRenderCallbackUpdateScreenPos");
    void Flush() asm("MultiPartEntityRenderTick");
    PasswordSign(SpawnDef *s);
    ~PasswordSign();
};
/* One symbol of a password, nearer or further than the level. */
struct SignTop : Entity {
    s32 nearness; Point at; u8 gone, spins; /* 100, 104, 108 */
    void Tick() asm("EntityTick_ParallaxScrollPosition");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("MultiPartEntityMessageHandler");
    SignTop(u32 sprite, u32 depth, s16 px, s16 py, u8 spin);
};
/* A turning star of eight points, drawn round the player and round halos. */
struct Star : PlainObject {
    PolyG3 points[2][8]; DrMode mode[2];    /* 10, 1D0 */
    u8 size, innerW, innerH, outerW, outerH, dropY, seed, moving; /* 1E0 */
    void Draw() asm("Render_RotatingStarEffect");
    Star(s32 small);
    void Start() { size = 0x20; }
    void SetMoving(u8 on) { moving = on; }
};

/* A picture made of level tiles. */
struct TileDef { u8 p00[8]; s16 x, y; u16 path; u8 p0E[8], flags; };
/* Strips of quads between two rows of points, one of which can belong to a
   different layer: backX and backY place it. */
struct Rope : SpriteContext {
    PolyGT4 *quads[2]; s16 backX, backY;    /* 3C, 44 */
    u16 *lengths; Point *back; s32 backCount; Point *front; s16 count; /* 48 .. 58 */
    u8 step, backFar, measure, lit;         /* 5A */
    Rope(u8 far, s32 frontPath, s32 backPath, s16 depthKey, s16 w, s16 h, u8 bits);
    void Draw() asm("RenderPathEntitySegments");
    virtual ~Rope();
    void SetBackX(s16 x) { backX = x; }
    void SetBackY(s16 y) { backY = y; }
    void SetLit(u8 on) { lit = on; }
};

struct Ribbon : SpriteContext {
    PolyGT4 *quads[2]; s16 backX, backY;    /* 3C, 44 */
    Point *back; s32 backCount; Point *front; s16 count; u8 step, backFar, lit; /* 48 .. 58 */
    Ribbon(u8 far, s32 frontPath, s32 backPath, s16 depthKey, s16 w, s16 h, u8 bits);
    void Draw() asm("RenderRopeSegments");
    virtual ~Ribbon();
    void SetBackX(s16 x) { backX = x; }
    void SetBackY(s16 y) { backY = y; }
    void SetLit(u8 on) { lit = on; }
};
/* Goes just behind a rope and draws everything queued up to there. */
struct RopeBack : PlainObject { RopeBack(s16 z); void Draw() asm("FlushDepthBucketsGlobal"); };
/* A rope or ribbon hung along a path; it takes the place of the usual sprite. */
struct PathEntity : Entity {
    PathDef *def; RopeBack *back; u8 isRope, gone; /* 100, 104, 108 */
    void Tick() asm("EntityTickWithSpawnBoundsCheck");
    void Place() asm("PathEntity_Place");
    void Flush() asm("EntityTick_UploadTextureWithCallback");
    u8 Outside() asm("IsEntityOutsideSpawnBounds");
    void MakeStrip() asm("SetupAlternateEntitySpriteContext");
    PathEntity(PathDef *d);
    ~PathEntity();
};

/* Covers the screen with one colour, blended. */
struct Shade : PlainObject {
    TilePrim tile[2]; DrMode mode[2]; u8 r, g, b, blend; /* 10, 30, 40 */
    void SetColour(u8 red, u8 green, u8 blue) { r = red; g = green; b = blue; }
    Shade(u8 red, u8 green, u8 blue, u8 how, s16 z);
    void Draw() asm("RenderFullScreenTileOverlay");
};
/* A sprite on a layer of its own, gone when its animation ends. */
struct LayerSprite : ScreenSprite {
    u8 done;                                /* 34 */
    LayerSprite(StripFrame *frames, Point pos, s16 z, u8 flag);
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("OverlayEntityCallback");
    void Flush() asm("LayerSprite_RemoveWhenDone");
};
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
};

/* For Debris: a motion picked at random. */
enum { RANDOM_MOTION = 0x7FFFFFFF };
/* Thrown up, it falls, growing until it nearly fills the screen and shrinking away. */
struct Debris : Entity {
    s32 vx, vy, gravity;                    /* 100, 104, 108 */
    Debris(u32 sprite, s16 x, s16 y, s32 scale, s32 vx = RANDOM_MOTION, s32 vy = RANDOM_MOTION, s32 gravity = RANDOM_MOTION);
    void Tick() asm("DebrisParticleTickCallback");
    void Move() asm("DebrisParticlePhysicsTick");
};
/* Followed by its (cols + 1) by (rows + 1) corners. */
struct Mesh { u8 cols, p01, rows, p03; s16 w, h; };
/* A sprite bent out of shape, as a mesh of quads whose corners move. */
struct WarpedGrid : SpriteContext {
    Point *corners; u16 frames, p42;        /* 3C, 40 */
    DrArea areaBack[2], area[2]; DrOffset moveBack[2], move[2]; /* 44, 5C, 74, 8C */
    DrMode mode[2]; Sprt copy[2]; TilePrim clear[2]; /* A4, B4, DC */
    PolyFT4 *quads[2]; u8 cols, rows, count, p107; /* FC, 104 */
    WarpedGrid(s16 z, void *mesh, u16 n);
    void Draw() asm("RenderGridDistortionEffect");
    virtual ~WarpedGrid();
};
struct TileSet : Placed {
    TileDef *def; u8 gone;                  /* 78, 7C */
    void MakeContext(s16 z) asm("InitGridSpriteContext");
    void Tick() asm("CheckChildEntityOffscreenDespawn");
    TileSet(TileDef *d, s16 z, u8 onPath, s32 depth);
    void Flush() asm("EntityDespawnIfFlagSet");
};
/* A still copy of someone's current frame. */
struct Afterimage : Placed {
    Entity *owner; u32 image; u8 life, solid, frame, p83; /* 78, 7C, 80 */
    void Tick() asm("EntityTimerDespawnCallback");
    void Flush() asm("UpdateAndUploadSpriteToVRAM");
    void MakeContext(s16 z, s16 w, s16 h, s32 mode) asm("CreateEntityRenderContext");
    Afterimage(Entity *of);
};

/* Fades where it is. */
struct Ghost : Afterimage {
    u8 shade;                               /* 84 */
    void Tick() asm("EntityFadeOutTickCallback");
    Ghost(Entity *of);
};
/* Drifts up, turning. */
struct Spark : Afterimage {
    u8 colour[3];                           /* 84 */
    void Tick() asm("ParticleMovementAndFadeTick");
    Spark(Entity *of);
};
/* A ring of light that spreads out; smaller things make coarser ones. */
struct Ripple : PlainObject {
    PolyG3 spokes[2][16]; DrMode mode[2];   /* 10, 390 */
    s16 radius, speed, growth; u8 seed, moving; /* 3A0, 3A6 */
    void Draw() asm("RenderRippleExpandEffect");
    Ripple(u8 size);
    void SetGrowing(u8 on) { moving = on; }
};
struct SmokeRing : EntityBase {
    s32 p1C; Ripple *ring; Point at; u8 left, done; /* 20, 24, 28 */
    void Tick() asm("CountdownTimerTickCallback");
    SmokeRing(s16 px, s16 py, s16 unused, s32 scale);
    ~SmokeRing();
    void Flush() asm("ExpiredEntityDespawnEvent");
    void Place() asm("RippleEffectRenderCallback");
};

/* A cone of light. */
struct Beam : PlainObject {
    PolyG3 halves[2][2]; DrMode mode[2]; s16 angle; /* 10, 80, 90 */
    void Draw() asm("RenderSpotlightBeamEffect");
    Beam();
    void SetAngle(s16 a) { angle = a; }
};

struct EnemaTrail : EntityBase {
    s16 spin; u8 done, p1F; Beam *beam; Point at; s16 angle, left; /* 1C, 20, 24, 28 */
    void Tick() asm("BeamEffectTickWithRotation");
    EnemaTrail(s16 px, s16 py, s16 turn, s16 speed, s16 time);
    ~EnemaTrail();
    void Flush() asm("BeamEffectDespawnEvent");
    void Place() asm("BeamEffectRenderCallback");
};
/* The ring left by a Universe Enema: it wobbles, and may keep growing. */
struct Ring : Particle {
    u8 grows, p109[3]; s32 size;            /* 108, 10C */
    void Tick() asm("OscillateScaleAndRotationTick");
    Ring(Point pos, s32 scale, u8 grow);
};

struct EnemaFade : EntityBase {
    Shade *shade; s16 left, level; u8 done; /* 1C, 20, 22, 24 */
    void Tick() asm("FadeAndExpireEntityTick");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("HandleCollisionEvent0x1018");
    EnemaFade();
    ~EnemaFade();
    void Flush() asm("FadeExpireEntityDespawnEvent");
};
/* The flash of the Universe Enema: starts at four times size. */
struct EnemaShock : Particle {
    u8 raiseIn;                             /* 108 */
    void Tick() asm("ZOrderChangeAndTimerTick");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("HandleEventAndChangeZOrder");
    EnemaShock(Point pos, s32 scale);
};
struct PathDef {
    s32 look, path; Rect area; Point at; s32 parallaxX, parallaxY; u16 z; /* 00 .. 1C */
    s32 backPath; u8 p24[8]; Point backAt; s32 backParallaxX, backParallaxY; u32 backZ; /* 20 .. 38 */
    s32 shown;                              /* 3C */
};
struct FadeDown : EntityBase {
    Shade *shade; s16 p20, level;           /* 1C, 20, 22 */
    void Tick() asm("EntityFadeInTickCallback");
    FadeDown();
    ~FadeDown();
};
#endif
