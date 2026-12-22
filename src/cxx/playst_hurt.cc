/*
 * Losing the Halo, losing a life, and going back from the Phart Head to the body.
 *
 * @const PlayerState_ClearBounceFlag D_800A5F14
 * @const PlayerState_TransitionToLevelExit D_800A5F24
 */
#include "game.hh"
extern "C" {
void EntitySetCallback(Entity *e, TickFn f);
void CleanupRespawnEntities(GameState *gs);
void RemoveEntityFromAllLists(GameState *gs, Entity *e);
void EntitySetRenderFlags(Entity *e, s32 flags);
void SetGameMode(u8 mode);
void SetCameraPositionDirect(GameState *gs, s16 x, s16 y);
}
struct HurtPlayer : Player {
    void Scale(s32 s) { scaleX = s; scaleY = s; baseScaleX = s; baseScaleY = s; }
    s32 OnHit(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_CollisionHandlerWithQueue");
    s32 OnClipEnd(u16 ev, s32 arg, Entity *from) asm("PlayerEvent_ZoneTriggerHandlerV2");
    void ToExit() asm("PlayerState_TransitionToLevelExit");
    void Exit() asm("PlayerState_LevelExitComplete");
    void WaitTick() asm("PlayerState_QueuedCallbackTimer");
    void WakeUp() asm("PlayerStateInit_WakeUp");
    void LeavePlatform() {
        if (plat) {
            s16 speed = velY;
            if (scaleX == 0x8000) speed = speed >> 1;
            plat->Send(0x1005, speed, this);
            plat = 0;
        }
    }
    void SetTint(u8 r, u8 g, u8 b) {
        rgb[0] = r;
        rgb[1] = g;
        rgb[2] = b;
        ctx->SetColour(rgb[0], rgb[1], rgb[2]);
    }
    void Hurt() asm("PlayerStateInit_Hurt");
    void BackToBody() asm("PlayerStateInit_ReturnToPhartHeadBody");
};
void HurtPlayer::Hurt() {
    invuln = 0x78;
    carryX = 0;
    g_pGameState->f60 = 1;
    maxVel = 0x28000;
    velX = 0;
    cushion = 0;
    timer13C = 0;
    LeavePlatform();
    if (g_pPlayerState->powerups & 1) {
        g_pPlayerState->powerups &= ~1;
        SetHandlers((TickFn)&Player::PlayerState_CooldownTick, (EventFn)&HurtPlayer::OnHit, (TickFn)&Player::PlayerCallback_JumpInputAndCounters, (TickFn)&Player::PlayerCallback_FallingPhysicsMain);
        SetEntitySpriteId(this, 0x393C80C2, 1);
        SetQueued((TickFn)&Player::PlayerStateInit_BounceActive);
        EntitySetCallback(this, (TickFn)&Player::ClearBounceFlag);
    } else {
        p178 = 1;
        SetHandlers((TickFn)&Player::PlayerState_CooldownTick, (EventFn)&HurtPlayer::OnClipEnd, 0, (TickFn)&Player::PlayerCallback_FallingPhysicsMain);
        SetEntitySpriteId(this, 0x393C80C2, 1);
        EntitySetCallback(this, (TickFn)&HurtPlayer::ToExit);
        SetQueued((TickFn)&HurtPlayer::Exit);
    }
}
void HurtPlayer::BackToBody() {
    CleanupRespawnEntities(g_pGameState);
    RemoveEntityFromAllLists(g_pGameState, headBody);
    x = headPos.x;
    y = headPos.y;
    invuln = 0x78;
    headBody = 0;
    if (!p1AE) {
        savedR = headR;
        savedG = headG;
        savedB = headB;
    }
    g_pPlayerState->p18 = headP18;
    if (g_pPlayerState->p18) Scale(0x8000);
    else Scale(g_pGameState->worldScale);
    SetGameMode(gameMode = headMode);
    SetSpawnOffsetGroup1(g_pGameState, (u8)headP1A6);
    SetSpawnOffsetGroup2(g_pGameState, (u8)headP1A8);
    p1A6 = headP1A6;
    p1A8 = headP1A8;
    SetCameraPositionDirect(g_pGameState, 0, 0);
    ctx->f38 = 0;
    SetTint(savedR, savedG, savedB);
    phartHeadTimer = 0;
    LeavePlatform();
    velY = 0;
    carryX = 0;
    wakeTimer = 60;
    SetHandlers((TickFn)&HurtPlayer::WaitTick, (EventFn)&Player::OnZoneTrigger, 0, 0);
    SetEntitySpriteId(this, 0x1E1000B3, 1);
    SetAnimationFrameIndex(this, -1);
    EntitySetRenderFlags(this, 0);
    SetQueued((TickFn)&HurtPlayer::WakeUp);
}
