/*
 * The Runn level: the auto-running player and its death.
 *
 * @symbol __6EntityUisssUc     InitEntitySprite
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
#include "vehicle.hh"
#include "asset_names.hh"
#include "events.hh"

/* What is left of the player: throws debris, then ends the level. */
struct RunnDeath : Entity {
    void Animate() asm("ApplyAnimationPositionOffsets");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("BossCollision_SpawnDebrisAndLayers");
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
u32 runnSprites[] asm("D_8009CADC") = {
    SPR_KLAYMEN_YNT_SUB_IDLE, SPR_KLAYMEN_YNT_SUB_SHOT_1, SPR_KLAYMEN_YNT_SUB_DIE, 0
};

RunnDeath::RunnDeath(s16 px, s16 py) : Entity(SPR_KLAY_DIE_EXPLODE, 0x3E8, px, py, 0) {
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
    case EV_ANIM_END:
        g_pGameState->levelOver = 1;
        break;
    case EV_ANIM_CUE:
        if (arg == FX_KLAY_DIE_EXPLODE) {
            g_pGameState->shake = 0x1D;
            for (s16 i = 0; i < 2; i++) {
                AddEntityToSortedRenderList(g_pGameState, new Debris(SPR_KLAY_EXPLODE_PIECE_01, x, y - 0x1E, baseScaleX));
                AddEntityToSortedRenderList(g_pGameState, new Debris(SPR_KLAY_EXPLODE_PIECE_02, x, y - 0x1E, baseScaleX));
                AddEntityToSortedRenderList(g_pGameState, new Debris(SPR_KLAY_EXPLODE_PIECE_03, x, y - 0x1E, baseScaleX));
            }
            AddEntityToSortedRenderList(g_pGameState, new Debris(SPR_KLAY_EXPLODE_HEAD, x, y - 0x32, baseScaleX, 0x8000, -0xD0000, 0x400));
        } else if (arg == 0x80CA433) {
            AddEntityToSortedRenderList(g_pGameState, new Debris(SPR_KLAY_EXPLODE_PIECE_01, x, y - 0x1E, baseScaleX));
            AddEntityToSortedRenderList(g_pGameState, new Debris(SPR_KLAY_EXPLODE_PIECE_02, x, y - 0x1E, baseScaleX));
            AddEntityToSortedRenderList(g_pGameState, new Debris(SPR_KLAY_EXPLODE_PIECE_03, x, y - 0x1E, baseScaleX));
            Point pos;
            pos.x = 0;
            pos.y = 0;
            AddEntityToBothLists(g_pGameState, new LayerSprite(D_8009C288, pos, 0x2710, 1));
            pos.x = x;
            pos.y = y - 0x32;
            LayerSprite *flash = new LayerSprite(D_8009C9C4, pos, 0x3D6, 0);
            flash->ctx->blend = 3;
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
    if (ev == EV_HURT) EntitySetState(this, (TickFn)&Runn::Die);
    return 0;
}

s32 Runn::OnEventShoot(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_HURT) EntitySetState(this, (TickFn)&Runn::Die);
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(this);
    return 0;
}

s32 Runn::OnEventDying(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(this);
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
        if (voice == -1) voice = PlayEntityPositionSound(this, FX_KLAY_CLIMB_POLE_DOWN);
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
    SetEntitySpriteId(this, SPR_KLAYMEN_YNT_SUB_IDLE, 1);
}

void Runn::Shoot() {
    Point pos;
    pos.x = x + 0x30;
    pos.y = y - 10;
    AddEntityToSortedRenderList(g_pGameState, new Shot(pos.x, pos.y, flipX, baseScaleX, SPR_PROJECTILE_NORMAL_BALL));
    shooting = 1;
    SetEvent((EventFn)&Runn::OnEventShoot);
    SetEntitySpriteId(this, SPR_KLAYMEN_YNT_SUB_SHOT_1, 1);
    SetQueued((TickFn)&Runn::Idle);
}

void Runn::Die() {
    AddEntityToSortedRenderList(g_pGameState, new RunnDeath(x, y));
    shooting = 0;
    SetEvent((EventFn)&Runn::OnEventDying);
    SetEntitySpriteId(this, SPR_KLAYMEN_YNT_SUB_DIE, 1);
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
