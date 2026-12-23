/*
 * Klaymen in the submarine: the simple parts.
 *
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @symbol _vt.3Sub            D_80011CF4
 * @symbol _._3Sub             FinnEntityDestroyWithSoundCleanup
 * @symbol _vt.5Plain          D_80011D14
 * @symbol _._5Plain           EntityDestructor_Simple13
 * @symbol __dl__5PlainPvUi    FreeEntityNoTeardown_80070548
 * @const FinnDeathExplosion D_800A5F8C
 */
#include "game.hh"

struct Sub : Entity {
    Pad *input; u8 p104[8];                 /* 100 */
    s16 angle; u8 heading, p10F[5];         /* 10C: 4096 = a full turn; 10E: its sixteenth */
    s32 voice;                              /* 114 */
    u8 exitTimer, p119, leaving;            /* 118 */
    void Explode() asm("FinnDeathExplosion");
    void Tick() asm("FinnMainTickHandler");
    void LeaveTick() asm("FinnTick_LevelExitCountdown");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("FinnEvent_DamageToDeathExplosion");
    ~Sub();
    /* Where in its tile, against the four slopes. */
    u8 InTileX() { u8 low = x; return low & 15; }
    u8 InTileY() { u8 low = y; return low & 15; }
};
extern "C" { extern u32 headingSprites[] asm("D_8009CA7C"); }

Sub::~Sub() {
    if (voice >= 0) {
        StopSPUVoice(voice);
        voice = -1;
    }
}
extern "C" {
u8 FinnSubtileTest_SumLt16(Sub *s) { return s->InTileX() + s->InTileY() < 16; }
u8 FinnSubtileTest_SumGe15(Sub *s) { return s->InTileX() + s->InTileY() >= 15; }
u8 FinnSubtileTest_DiffLt16(Sub *s) {
    s32 across = s->InTileX() + 15;
    return across - s->InTileY() < 16;
}
u8 FinnSubtileTest_DiffGe15(Sub *s) {
    s32 across = s->InTileX() + 15;
    return across - s->InTileY() >= 15;
}
s32 FinnEvent_DamageToDeathExplosion(Sub *s, u16 ev) {
    if (ev == 0x1000) EntitySetState(s, (TickFn)&Sub::Explode);
    return 0;
}
s32 FINNEventHandler_DeathExplosion(Sub *s, u16 ev) {
    if (ev == 0x1000) EntitySetState(s, (TickFn)&Sub::Explode);
    if (ev == 2) EntityProcessCallbackQueue(s);
    return 0;
}
s32 FinnEvent_QueueOnAnimReady(Sub *s, u16 ev) {
    if (ev == 2) EntityProcessCallbackQueue(s);
    return 0;
}
void FinnStateInit_SetSpriteByAngle(Sub *s) {
    s->SetTick((TickFn)&Sub::Tick);
    s->SetEvent((EventFn)&Sub::OnEvent);
    s16 a = s->angle;
    u8 n = ((a + 0x80) >> 8) & 15;
    s->heading = n;
    s->rotation = (s8)a;
    SetEntitySpriteId(s, headingSprites[n], 1);
}
void RunnState_SetAdvanceLevelAndHide(Entity *e) {
    g_pGameState->f146 = 1;
    EntitySetRenderFlags(e, 0);
}
void FinnStateInit_SetTimerAndTick(Sub *s) {
    s->leaving = 0;
    s->exitTimer = 92;
    s->SetTick((TickFn)&Sub::LeaveTick);
}
u8 IsTileTypeSolidOrHazard(Sub *s, u8 *tile) {
    u8 t = *tile;
    if ((u8)(t + 0x4B) < 3) return 1;
    if (t == 0xC9 || t == 0xCB || (u8)(t + 0x23) < 3) return 1;
    return 0;
}
Pad *GetFinnStateValue_800704F0(Sub *s) { return s->input; }
void SetFinnStateValue_800704FC(Sub *s, Pad *pad) { s->input = pad; }
void FinnNoopCallback_80070504(void) { }
void FinnNoopCallback_8007050C(void) { }
}
#include "plain.hh"
