/*
 * The Runn level: the auto-running player and its death.
 *
 * @symbol __6EntityUisssi     InitEntitySprite
 * @symbol __6EntityPUisss     InitEntityWithSprite
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @symbol __6DebrisUissiiii   InitDebrisParticleEntity
 * @symbol __11LayerSpritePUiG5PointsUc InitScrollingLayerEntity
 * @symbol __4ShotssUciUi      InitScaledEntityWithSprite
 * @symbol _vt.4Runn           D_80011DB4
 * @symbol __4RunnP3Padss      CreateRunnPlayerEntity
 * @symbol _._4Runn            EntityDestructor_WithSPUStopAndFree
 * @symbol _vt.9RunnDeath      D_80011DD4
 * @symbol __9RunnDeathss      InitScaledSpriteEntity
 * @symbol _._9RunnDeath       DestroyEntityWithFlags
 * @const RunnSetIdleState     D_800A5FFC
 * @const RunnSetActiveState   D_800A6004
 * @const RunnSetInitState     D_800A600C
 */
#include "game.hh"

/* What is left of the player: throws debris, then ends the level. */
struct RunnDeath : Entity {
    s16 ScaleX(s16 v) asm("ScaleXByEntityScale");
    s16 ScaleY(s16 v) asm("ScaleYByEntityScale");
    void Animate() asm("ApplyAnimationPositionOffsets");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("BossCollision_SpawnDebrisAndLayers");
    void SetScale(s32 s) {
        scaleX = s; x = Unscale(x, scaleX);
        scaleY = s; y = Unscale(y, scaleY);
        baseScaleX = s; baseScaleY = s;
    }
    RunnDeath(s16 x, s16 y);
};

struct Runn : Entity {
    Pad *input; s32 velY; u8 shooting; s32 voice;       /* 100, 104, 108, 10C */
    Runn(Pad *pad, s16 x, s16 y);
    ~Runn();
    void Tick() asm("EntityTick_ScaledSpriteWithSound");
    s32 OnEventIdle(u16 ev, s32 arg, Entity *from) asm("RunnEventHandler_TouchTrigger");
    s32 OnEventShoot(u16 ev, s32 arg, Entity *from) asm("RunnEventHandler_TriggerWithCallback");
    s32 OnEventDying(u16 ev, s32 arg, Entity *from) asm("RunnEventHandler_QueueProcess");
    void Move() asm("RunnVerticalMovementUpdate");
    void Steer() asm("RunnSteeringTick");
    void Idle() asm("RunnSetIdleState");
    void Shoot() asm("RunnSetInitState");
    void Die() asm("RunnSetActiveState");
    void Hide() asm("RunnAnimationEndCallback");
    void Update() asm("EntityUpdateCallback");
    void Animate() asm("ApplyAnimationPositionOffsets");
    Pad *GetInput() asm("RunnGetInput");
    void SetInput(Pad *pad) asm("RunnSetInput");
};
extern u32 runnSprites[] asm("D_8009CADC");

RunnDeath::RunnDeath(s16 px, s16 py) : Entity(0x1B301085, 0x3E8, px, py, 0) {
    SetXform((CoordFn)&RunnDeath::ScaleX);
    SetYform((CoordFn)&RunnDeath::ScaleY);
    SetScale(0xC000);
    allocSize = 0x442;
    SetEvent((EventFn)&RunnDeath::OnEvent);
    EntitySetRenderFlags(this, 0);
    SetRender((TickFn)&RunnDeath::Animate);
    ctx->SetBlend(1);
}

s32 RunnDeath::OnEvent(u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case 2:
        g_pGameState->f146 = 1;
        break;
    case 1:
        if (arg == 0x146CE002) {
            g_pGameState->f11A = 0x1D;
            for (s16 i = 0; i < 2; i++) {
                AddEntityToSortedRenderList(g_pGameState, new Debris(0xBE68D0C6, x, y - 0x1E, baseScaleX));
                AddEntityToSortedRenderList(g_pGameState, new Debris(0xB868D0C6, x, y - 0x1E, baseScaleX));
                AddEntityToSortedRenderList(g_pGameState, new Debris(0xB468D0C6, x, y - 0x1E, baseScaleX));
            }
            AddEntityToSortedRenderList(g_pGameState, new Debris(0x3D348056, x, y - 0x32, baseScaleX, 0x8000, -0xD0000, 0x400));
        } else if (arg == 0x80CA433) {
            AddEntityToSortedRenderList(g_pGameState, new Debris(0xBE68D0C6, x, y - 0x1E, baseScaleX));
            AddEntityToSortedRenderList(g_pGameState, new Debris(0xB868D0C6, x, y - 0x1E, baseScaleX));
            AddEntityToSortedRenderList(g_pGameState, new Debris(0xB468D0C6, x, y - 0x1E, baseScaleX));
            Point pos;
            pos.x = 0;
            pos.y = 0;
            AddEntityToBothLists(g_pGameState, new LayerSprite(D_8009C288, pos, 0x2710, 1));
            pos.x = x;
            pos.y = y - 0x32;
            LayerSprite *flash = new LayerSprite(D_8009C9C4, pos, 0x3D6, 0);
            flash->layer->blend = 3;
            AddEntityToBothLists(g_pGameState, flash);
        }
        break;
    }
    return 0;
}

Runn::Runn(Pad *pad, s16 px, s16 py) : Entity(runnSprites, 0x3E8, px, py) {
    voice = -1;
    allocSize = 0x3E8;
    input = pad;
    velY = 0;
    shooting = 0;
    SetTick((TickFn)&Runn::Tick);
    SetRender((TickFn)&Runn::Move);
    EntitySetState(this, (TickFn)&Runn::Idle);
}

Runn::~Runn() {
    StopSPUVoice(voice);
    voice = -1;
}

void Runn::Tick() {
    UpdateEntitySoundPanning(this, voice);
    Steer();
    EntityUpdateCallback(this);
}

s32 Runn::OnEventIdle(u16 ev, s32 arg, Entity *from) {
    if (ev == 0x1000) EntitySetState(this, (TickFn)&Runn::Die);
    return 0;
}

s32 Runn::OnEventShoot(u16 ev, s32 arg, Entity *from) {
    if (ev == 0x1000) EntitySetState(this, (TickFn)&Runn::Die);
    if (ev == 2) EntityProcessCallbackQueue(this);
    return 0;
}

s32 Runn::OnEventDying(u16 ev, s32 arg, Entity *from) {
    if (ev == 2) EntityProcessCallbackQueue(this);
    return 0;
}

/* Tiles 0xDE and 0xB6 are the soft lower and upper edges of the track. */
void Runn::Move() {
    s32 most = 0x40000, least = -0x40000;
    u8 tile = EntityApplyMovementCallbacks(this, x, y);
    if (tile == 0xDE) most = (0xF - (y & 0xF)) << 14;
    if (tile == 0xB6) least = -((y & 0xF) << 14);
    if (velY > most) velY = most;
    else if (velY < least) velY = least;
    if (velY < 0) {
        velY += 0x4000;
        if (velY > 0) velY = 0;
    } else if (velY > 0) {
        velY -= 0x4000;
        if (velY < 0) velY = 0;
    }
    if (velY) {
        if (voice == -1) voice = PlayEntityPositionSound(this, 0x421586C2);
    } else if (voice != -1) {
        StopSPUVoice(voice);
        voice = -1;
    }
    s32 ny = (y << 16) + yf;
    ny += velY;
    y = ny >> 16;
    yf = ny;
}

void Runn::Steer() {
    EntityApplyMovementCallbacks(this, x, y);
    if (input->held & 0x1000) velY += -0xC000;
    else if (input->held & 0x4000) velY += 0xC000;
    if (input->pressed & 0xF0) EntitySetState(this, (TickFn)&Runn::Shoot);
}

void Runn::Idle() {
    shooting = 0;
    SetEvent((EventFn)&Runn::OnEventIdle);
    SetEntitySpriteId(this, 0x0C01C014, 1);
}

void Runn::Shoot() {
    Point pos;
    pos.x = x + 0x30;
    pos.y = y - 10;
    AddEntityToSortedRenderList(g_pGameState, new Shot(pos.x, pos.y, flipX, baseScaleX, 0xCA1B20CB));
    shooting = 1;
    SetEvent((EventFn)&Runn::OnEventShoot);
    SetEntitySpriteId(this, 0x8C29E08C, 1);
    SetQueued((TickFn)&Runn::Idle);
}

void Runn::Die() {
    AddEntityToSortedRenderList(g_pGameState, new RunnDeath(x, y));
    shooting = 0;
    SetEvent((EventFn)&Runn::OnEventDying);
    SetEntitySpriteId(this, 0x4D09D01C, 1);
    SetRender((TickFn)&Runn::Animate);
    SetTick((TickFn)&Runn::Update);
    SetQueued((TickFn)&Runn::Hide);
}

void Runn::Hide() {
    ctx->visible = 0;
    EntitySetRenderFlags(this, 0);
}

Pad *Runn::GetInput() { return input; }
void Runn::SetInput(Pad *pad) { input = pad; }
