/*
 * The Finn level: the car, its driver sprite and its death.
 *
 * @symbol __6EntityUisssi     InitEntitySprite
 * @symbol __6EntityPUisss     InitEntityWithSprite
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @symbol __6DebrisUissiiii   InitDebrisParticleEntity
 * @symbol __11LayerSpritePUiG5PointsUc InitScrollingLayerEntity
 * @symbol __11FallingDropss   InitNegativeVelocityEntity
 * @symbol _vt.4Finn           D_80011E14
 * @symbol __4FinnP3Padss      CreateFinnPlayerEntity
 * @symbol _._4Finn            FinnDestroyWithSoundCleanup
 * @const FinnState_Spawn      D_800A601C
 * @const FinnSetActiveState   D_800A6024
 * @const FinnSetTurnState     D_800A602C
 * @const FinnSetInitState     D_800A6034
 */
#include "game.hh"

extern "C" void SendMessageToPlayer(GameState *gs, s32 a, s32 ev, s32 arg, Entity *from);
extern "C" void CalculateEntityScreenBounds(Entity *e);

struct FallingDrop : Entity { s32 p100; FallingDrop(s16 x, s16 y); };

struct Finn : Entity {
    Pad *input; Entity *driver; s32 velX; u8 hurt; s32 voice; /* 100, 104, 108, 10C, 110 */
    Finn(Pad *pad, s16 x, s16 y);
    ~Finn();
    void Tick() asm("FinnMainTickCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("FINN_CollisionHandler");
    s32 OnEventHurt(u16 ev, s32 arg, Entity *from) asm("FinnCollisionEventHandler");
    s32 OnEventJump(u16 ev, s32 arg, Entity *from) asm("FinnCollisionEventHandler_Alt");
    s32 OnEventDying(u16 ev, s32 arg, Entity *from) asm("FinnDamageEventHandler");
    void Move() asm("FINN_ApplyHorizontalVelocity");
    void Steer() asm("FinnStateIdle");
    void Drive() asm("FinnState_Spawn");
    void Hurt() asm("FinnSetTurnState");
    void Jump() asm("FinnSetInitState");
    void Die() asm("FinnSetActiveState");
    void EndLevel() asm("FinnAnimationEndCallback");
    void Update() asm("EntityUpdateCallback");
    Pad *GetInput() asm("FinnGetInput");
    void SetInput(Pad *pad) asm("FinnSetInput");

    /* Arg 1 kills outright; anything else hurts only when it comes from above. */
    s32 HandleHit(u16 ev, s32 arg, Entity *from) {
        s32 result = 0;
        if (ev == 0x1000) {
            if (arg == 1) {
                EntitySetState(this, (TickFn)&Finn::Die);
                result = 1;
            } else if (!hurt) {
                Rect r;
                GetEntityScreenBounds(from, &r);
                CalculateEntityScreenBounds(this);
                if (r.b - screen.t < 8) {
                    EntitySetState(this, (TickFn)&Finn::Hurt);
                    result = 1;
                }
            }
        }
        return result;
    }
    s32 HandleHitThenQueue(u16 ev, s32 arg, Entity *from) {
        s32 result = HandleHit(ev, arg, from);
        if (ev == 2) EntityProcessCallbackQueue(this);
        return result;
    }
};
extern u32 finnSprites[] asm("D_8009CAEC");

Finn::Finn(Pad *pad, s16 px, s16 py) : Entity(finnSprites, 0x3E8, px, py) {
    driver = new Entity(0x3DA80D13, 0x3E9, px, py, 0);
    driver->ctx->visible = 0;
    AddEntityToSortedRenderList(g_pGameState, driver);
    allocSize = 0x3E8;
    input = pad;
    velX = 0;
    hurt = 0;
    SetTick((TickFn)&Finn::Tick);
    SetRender((TickFn)&Finn::Move);
    voice = PlayEntityPositionSound(this, 0xCC6C8070);
    EntitySetState(this, (TickFn)&Finn::Drive);
}

Finn::~Finn() {
    StopSPUVoice(voice);
}

void Finn::Tick() {
    UpdateEntitySoundPanning(this, voice);
    Steer();
    EntityUpdateCallback(this);
    driver->x = x;
    driver->y = y;
}

s32 Finn::OnEvent(u16 ev, s32 arg, Entity *from) {
    return HandleHit(ev, arg, from);
}

s32 Finn::OnEventHurt(u16 ev, s32 arg, Entity *from) {
    return HandleHitThenQueue(ev, arg, from);
}

s32 Finn::OnEventJump(u16 ev, s32 arg, Entity *from) {
    s32 result = HandleHitThenQueue(ev, arg, from);
    if (ev == 1 && arg == 0x2809A510 && hurt) {
        AddEntityToSortedRenderList(g_pGameState, new FallingDrop(x, y - 0x30));
        hurt = 0;
    }
    return result;
}

s32 Finn::OnEventDying(u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case 2:
        EntityProcessCallbackQueue(this);
        break;
    case 1:
        if (arg == 0x146CE002) {
            g_pGameState->f11A = 0x1D;
            for (s16 i = 0; i < 2; i++) {
                AddEntityToSortedRenderList(g_pGameState, new Debris(0x2E811804, x, y - 0x1E, baseScaleX));
                AddEntityToSortedRenderList(g_pGameState, new Debris(0x2E809804, x, y - 0x1E, baseScaleX));
                AddEntityToSortedRenderList(g_pGameState, new Debris(0x2E839804, x, y - 0x1E, baseScaleX));
            }
            AddEntityToSortedRenderList(g_pGameState, new Debris(0x3D348056, x, y - 0x32, baseScaleX, 0x8000, -0xD0000, 0x400));
        } else if (arg == 0x80CA433) {
            AddEntityToSortedRenderList(g_pGameState, new Debris(0x2E811804, x, y - 0x1E, baseScaleX));
            AddEntityToSortedRenderList(g_pGameState, new Debris(0x2E809804, x, y - 0x1E, baseScaleX));
            AddEntityToSortedRenderList(g_pGameState, new Debris(0x2E839804, x, y - 0x1E, baseScaleX));
            Point pos;
            pos.x = 0;
            pos.y = 0;
            AddEntityToBothLists(g_pGameState, new LayerSprite(D_8009C288, pos, 0x2710, 1));
            pos.x = x;
            pos.y = y - 0x32;
            LayerSprite *flash = new LayerSprite(D_8009C9C4, pos, 0x3D6, 0);
            flash->layer->blend = 3;
            AddEntityToBothLists(g_pGameState, flash);
            SendMessageToPlayer(g_pGameState, 4, 0x1019, 1, this);
        }
        break;
    }
    return 0;
}

/* Tiles 0xCB and 0xC9 are the soft right and left edges of the road. */
void Finn::Move() {
    s32 most = 0x40000, least = -0x40000;
    u8 tile = EntityApplyMovementCallbacks(this, x, y);
    if (tile == 0xCB) most = (0xF - (x & 0xF)) << 14;
    if (tile == 0xC9) least = -((x & 0xF) << 14);
    if (velX > most) velX = most;
    else if (velX < least) velX = least;
    if (velX < 0) {
        velX += 0x8000;
        if (velX > 0) velX = 0;
    } else if (velX > 0) {
        velX -= 0x8000;
        if (velX < 0) velX = 0;
    }
    s32 nx = (x << 16) + xf;
    nx += velX;
    x = nx >> 16;
    xf = nx;
}

void Finn::Steer() {
    EntityApplyMovementCallbacks(this, x, y);
    if (input->held & 0x8000) velX += -0x20000;
    else if (input->held & 0x2000) velX += 0x20000;
    if (input->pressed & 0xF0) EntitySetState(this, (TickFn)&Finn::Jump);
}

void Finn::Drive() {
    SetEvent((EventFn)&Finn::OnEvent);
    SetEntitySpriteId(this, 0x1B280C33, 1);
    if (hurt) {
        driver->ctx->visible = 1;
        SetEntitySpriteId(driver, 0x3DA80D13, 1);
    }
}

void Finn::Hurt() {
    hurt = 1;
    SetEvent((EventFn)&Finn::OnEventHurt);
    SetEntitySpriteId(this, 0x1B280858, 1);
    SetQueued((TickFn)&Finn::Drive);
}

void Finn::Jump() {
    driver->ctx->visible = 0;
    SetEvent((EventFn)&Finn::OnEventJump);
    SetEntitySpriteId(this, 0x5A088840, 1);
    SetQueued((TickFn)&Finn::Drive);
}

void Finn::Die() {
    ctx->SetBlend(1);
    driver->ctx->visible = 0;
    SetRender(0);
    SetEvent((EventFn)&Finn::OnEventDying);
    SetTick((TickFn)&Finn::Update);
    SetEntitySpriteId(this, 0x0AA18900, 1);
    SetQueued((TickFn)&Finn::EndLevel);
}

void Finn::EndLevel() {
    g_pGameState->f146 = 1;
    SetTick(0);
    SetRender(0);
}

Pad *Finn::GetInput() { return input; }
void Finn::SetInput(Pad *pad) { input = pad; }
