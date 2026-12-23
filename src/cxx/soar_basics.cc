/*
 * Klaymen flying, and driving a car: the simple parts.
 *
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @symbol _vt.5Flyer          D_80011D34
 * @symbol _._5Flyer           EntityDestructor_WithSPUVoiceStopAt10c
 * @symbol _vt.6Driver         D_80011D54
 * @symbol _._6Driver          RunnDestroyCallback_Vtable0x80011d54
 * @symbol _vt.5Plain          D_80011D94
 * @symbol _._5Plain           RunnDestroyCallback_Simple
 * @symbol __dl__5PlainPvUi    FreeEntityNoTeardown_80073308
 */
#include "game.hh"

struct Flyer : Entity {
    Pad *input;                             /* 100; a down-counter in the level intro */
    s32 velX, velY;                         /* 104 */
    s32 voice;                              /* 10C */
    u8 p110[0xD], landed;                   /* 11D */
    void Leave() asm("FinnExitMoveRightTickCallback");
    ~Flyer();
};
struct Intro : Entity { u8 wait; };         /* 100 */
extern "C" {
void ApplyAnimationPositionOffsets(Entity *e);
s32 PlatformEntityOnCollision(Flyer *e, u16 ev, s32 arg, Entity *from);
void SendMessageToPlayer(GameState *gs, s32 mask, s32 ev, s32 arg, Entity *from);

void FinnSpawnCountdownTickCallback(Intro *e) {
    g_pGameState->player = e;
    if (e->wait && --e->wait == 0) e->SetRender((TickFn)&Flyer::Leave);
    EntityUpdateCallback(e);
}
void FinnExitMoveRightTickCallback(Entity *e) {
    e->x += 5;
    if (e->x >= g_pGameState->levelRight - 160) e->SetRender(0);
}
void RunnRender_AnimOffsetWithSlide(Entity *e) {
    ApplyAnimationPositionOffsets(e);
    if (e->frame < 17) e->x += 5;
}
}
Flyer::~Flyer() { StopSPUVoice(voice); }
extern "C" {
s32 PlatformEvent_CollisionAndQueue(Flyer *e, u16 ev, s32 arg, Entity *from) {
    s32 result = PlatformEntityOnCollision(e, ev, arg, from);
    if (ev == 2) EntityProcessCallbackQueue(e);
    return result;
}
s32 PlatformEvent_QueueOnAnimReady(Flyer *e, u16 ev) {
    if (ev == 2) EntityProcessCallbackQueue(e);
    return 0;
}
void FinnAdvanceXByVelocity(Flyer *e) {
    s32 fx = (e->x << 16) + e->xf + e->velX;
    e->x = fx >> 16;
    e->xf = fx;
}
void RunnRender_ApplyGravityAndVelocity(Flyer *e) {
    s32 fx = (e->x << 16) + e->xf;
    s32 fy = (e->y << 16) + e->yf;
    e->velY += 0x5000;
    if (e->velY > 0x80000) e->velY = 0x80000;
    fx += e->velX;
    fy += e->velY;
    e->y = fy >> 16;
    e->x = fx >> 16;
    e->yf = fy;
    e->xf = fx;
}
void PlatformState_StopSound(Flyer *e) {
    StopSPUVoice(e->voice);
    e->voice = -1;
}
void PlatformState_EnablePlayerInput(Flyer *e) {
    e->landed = 1;
    SendMessageToPlayer(g_pGameState, 4, 0x100F, 0, 0);
}
Pad *SoarGetInput(Flyer *e) { return e->input; }
void SoarSetInput(Flyer *e, Pad *pad) { e->input = pad; }
u8 SoarIsSolidTile(Flyer *e, u8 tile) { return IsSolid(tile); }
}
struct Driver : Entity { ~Driver(); };
Driver::~Driver() { }
extern "C" {
void NopStub_800732c4(void) { }
void NopStub_800732cc(void) { }
}
#include "plain.hh"
