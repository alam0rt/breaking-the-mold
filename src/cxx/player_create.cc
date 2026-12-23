/*
 * The player's constructor.
 *
 * @symbol __6EntityPUisss InitEntityWithSprite
 * @symbol _._6Entity DestroyEntityAndFreeMemory
 * @symbol _vt.6Player g_PlayerCallbackTable
 * @symbol __6PlayerP3PadssUc CreatePlayerEntity
 * @symbol __10PlayerHaloP6Entity CreateHaloEntity
 * @const PlayerStateInit_Idle D_800A5D20
 * @const PlayerState_HideAndClearBounce D_800A5D28
 * @const PlayerStateInit_Fall D_800A5D30
 */
#include "game.hh"
extern "C" { extern u32 D_8009C174[]; void InitPlayerSpriteAvailability(void *p); void SetGameMode(u8 m); s32 AddToXPositionList(GameState *gs, void *d); }
/* The same object as Halo in playst.cc. */
struct PlayerHalo : EntityBase { Entity *owner; s16 x, y; void *icon; s32 p28; u8 done; PlayerHalo(Entity *o); };
/* Names for the callbacks the constructor installs. */
struct NewPlayer : Entity {
    void Draw() asm("ApplyEntityPositionUpdate");
    void Tick() asm("PlayerTickCallback");
    void Idle() asm("PlayerStateInit_Idle");
    void Hide() asm("PlayerState_HideAndClearBounce");
    void Fall() asm("PlayerStateInit_Fall");
};
Player::Player(Pad *p, s16 px, s16 py, u8 hidden) : Entity(D_8009C174, 0x3E8, px, py) {
    allocSize = 0x3E8;
    pInput = p;
    soundHandle = -1;
    SetRender((TickFn)&NewPlayer::Draw);
    SetTick((TickFn)&NewPlayer::Tick);
    SetXform(&Entity::ScaleX);
    SetYform(&Entity::ScaleY);
    if (g_pPlayerState->small) scaleX = 0x8000; else scaleX = g_pGameState->worldScale;
    x = Unscale(x, scaleX);
    scaleY = scaleX;
    s16 ny = Unscale(y, scaleY);
    y = ny;
    s32 b1 = scaleX, b0 = scaleX;
    baseScaleX = b0; baseScaleY = b1;
    if (scaleX == 0xC000 && ((ny & 3) == 1 || (ny & 3) == 2)) y = ny + 1;
    InitPlayerSpriteAvailability(this);
    gameMode = 0xFF; keepTint = 0; afterimages = 0; tiny = 0; fireHeads = 0; dying = 0; levelExit = 0;
    invuln = 0; timer13C = 0; shotQueued = 0; isShooting = 0;
    leadX = 0; leadY = 0; carryX = 0; velY = 0; velX = 0; cushion = 0;
    push = 0; driftY = 0; plat = 0; shotY = 0; stepX = 0; stepY = 0;
    savedR = g_pGameState->tint[0]; savedG = g_pGameState->tint[1]; savedB = g_pGameState->tint[2];
    tintHold = 0; poleFront = 0; mustDie = 0; bounces = 0; phartHeadTimer = 0; headBody = 0; runTicks = 0;
    if (g_pGameState->resumed) {
        gameMode = g_pGameState->resumeMode;
        SetGameMode(gameMode);
        GameState *gs = g_pGameState;
        savedR = gs->resumeTint[0]; savedG = gs->resumeTint[1]; savedB = gs->resumeTint[2];
        EntitySetState(this, (TickFn)&NewPlayer::Idle);
    } else if (hidden) EntitySetState(this, (TickFn)&NewPlayer::Hide);
    else EntitySetState(this, (TickFn)&NewPlayer::Fall);
    halo = 0;
    if (g_pPlayerState->powerups & 1) {
        PlayerHalo *h = new PlayerHalo(this);
        halo = (Halo *)h;
        AddToZOrderList(g_pGameState, h);
        AddToXPositionList(g_pGameState, ((PlayerHalo *)halo)->icon);
    }
    bird = 0; drifting = 0; attached = 0;
}
