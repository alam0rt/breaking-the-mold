/*
 * The player's event handlers. Each state has its own; all start with the base
 * handler (OnZone) and pass the event on to it.
 *
 * @const PlayerState_LevelExitTeleporter D_800A5DB8
 * @const PlayerStateInit_EnterLevel D_800A5DC0
 * @const PlayerStateInit_ButtBounce D_800A5DC8
 * @const PlayerStateInit_HitKnockbackRight D_800A5D50
 * @const PlayerStateInit_HitKnockbackLeft D_800A5D58
 * @const PlayerStateInit_ReturnToPhartHeadBody D_800A5D78
 * @const PlayerState_Death D_800A5D80
 * @switch PlayerEntityCollisionHandler jtbl_80011BA4
 * @switch PlayerEvent_ZoneTriggerHandlerAlt jtbl_80011B14
 * @switch PlayerEvent_ZoneTriggerHandlerV2 jtbl_80011B44
 * @const PlayerStateInit_Fall D_800A5D30
 * @symbol __11PhoenixHandssUci InitPhoenixHandProjectile
 * @symbol __9PhartBodyssUci InitPhartHeadBodyEntity
 * @symbol __11WillieBlastssUc InitSuperWillieProjectile
 * @switch PlayerEntityEventHandler jtbl_80011B74
 * @switch PlayerCallback_PhoenixHandEventHandler jtbl_80011C04
 * @switch PlayerCallback_PhartHeadEventHandler jtbl_80011C34
 * @switch PlayerCallback_SuperWillieEventHandler jtbl_80011C64
 * @switch PlayerCallback_SuperWillieRecoverEventHandler jtbl_80011C94
 * @switch PlayerEntityEventHandlerAlt jtbl_80011BD4
 */
#include "game.hh"

extern "C" {
void PlayerEnterShrinkZone(Player *p);
void PlayerExitShrinkZone(Player *p);
void GetEntityScreenBounds(Entity *e, Rect *r);
void RemoveEntityFromAllLists(GameState *gs, Entity *e);
void CheckPlayerHitByEnemy(Player *p, Entity *enemy, s32 kind);
s32 RemoveCheckpointEntityById(GameState *gs, Entity *e);
}
struct PhoenixHand : Entity { u8 p100[0xC]; PhoenixHand(s16 x, s16 y, u8 flip, s32 scale); };
struct PhartBody : Entity { PhartBody(s16 x, s16 y, u8 flip, s32 scale); };
struct WillieBlast : Entity { u8 p100[8]; WillieBlast(s16 x, s16 y, u8 flip); };

struct PlayerHits : Player {
    void LeaveLevel() asm("PlayerState_LevelExitTeleporter");
    void EnterLevel() asm("PlayerStateInit_EnterLevel");
    void ButtBounce() asm("PlayerStateInit_ButtBounce");
    void BounceJump() asm("PlayerStateInit_BounceJumpAnimation");
    void KnockedRight() asm("PlayerStateInit_HitKnockbackRight");
    void KnockedLeft() asm("PlayerStateInit_HitKnockbackLeft");
    void BackToHead() asm("PlayerStateInit_ReturnToPhartHeadBody");
    void AirMove() asm("PlayerCallback_HorizontalWallCollision");
    void Die() asm("PlayerState_Death");

    s32 OnZone(u16 ev, s32 arg, Entity *from) {
        s32 result = 0;
        switch (ev) {
        case 0x100C: PlayerEnterShrinkZone(this); break;
        case 0x100D: PlayerExitShrinkZone(this); break;
        case 0x1010:
            if (!p178 && !levelExit) EntitySetState(this, (TickFn)&PlayerHits::LeaveLevel);
            break;
        case 0x100F:
            x = from->x;
            y = from->Y() + 0x20;
            EntitySetState(this, (TickFn)&PlayerHits::EnterLevel);
            break;
        case 0x1017:
            result = !p178 && !levelExit;
            break;
        }
        return result;
    }
    /* Loses the Halo, then the Phart Head body, then the life. */
    u8 Hurt(Entity *from) {
        if (invuln) return 0;
        if (g_pPlayerState->powerups & 1) {
            if (from->x > x) EntitySetState(this, (TickFn)&PlayerHits::KnockedLeft);
            else EntitySetState(this, (TickFn)&PlayerHits::KnockedRight);
        } else if (phartHeadTimer) EntitySetState(this, (TickFn)&PlayerHits::BackToHead);
        else EntitySetState(this, (TickFn)&PlayerHits::Die);
        return 1;
    }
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
    void Bounce() {
        if (state == (TickFn)&PlayerHits::ButtBounce || state == (TickFn)&PlayerHits::BounceJump) bounces++;
        else bounces = 0;
        EntitySetState(this, (TickFn)&PlayerHits::ButtBounce);
    }
};

extern "C" s32 PlayerEntityCollisionHandler(PlayerHits *p, u16 ev, s32 arg, Entity *from) {
    s32 result = p->OnZone(ev, arg, from);
    switch (ev) {
    case 0x1000: {
        Rect theirs, mine;
        u8 harmful = arg == 1;
        u8 always = arg == 2;
        GetEntityScreenBounds(from, &theirs);
        GetEntityScreenBounds(p, &mine);
        if (always || (!harmful && theirs.b - mine.b >= 2)) {
            if (p->velY > 0) g_pGameState->f11A = 0x14;
            if (!always || p->velY > 0) {
                from->Send(0x1001, 0, p);
                p->Bounce();
            }
        } else {
            result = p->Hurt(from);
        }
        break;
    }
    case 0x1007:
        CheckPlayerHitByEnemy(p, from, arg);
        break;
    case 0x100A:
        if (p->velY > 0) {
            p->Bounce();
            if (p->phartHeadTimer) {
                p->headPos.x = Unscale(from->WorldX(), p->scaleX);
                p->headPos.y = Unscale(from->WorldY(), p->scaleY);
                p->headR = p->savedR; p->headG = p->savedG; p->headB = p->savedB;
                p->headMode = p->gameMode;
                p->headP1A6 = p->p1A6;
                p->headP1A8 = p->p1A8;
                p->headP18 = g_pPlayerState->p18;
            }
            g_pGameState->f14B = g_pPlayerState->p18;
            g_pGameState->resumeMode = p->gameMode;
            g_pGameState->SetResumeTint(p->savedR, p->savedG, p->savedB);
            result = 1;
        }
        break;
    }
    return result;
}

/* The clip has ended; go on once it has played often enough. */
extern "C" s32 PlayerEvent_ZoneTriggerHandlerAlt(PlayerHits *p, u16 ev, s32 arg, Entity *from) {
    s32 result = p->OnZone(ev, arg, from);
    if (ev == 2 && (!p->loops || --p->loops == 0)) EntityProcessCallbackQueue(p);
    return result;
}

extern "C" s32 PlayerEvent_ZoneTriggerHandlerV2(PlayerHits *p, u16 ev, s32 arg, Entity *from) {
    s32 result = p->OnZone(ev, arg, from);
    if (ev == 2) EntityProcessCallbackQueue(p);
    return result;
}

extern "C" s32 PlayerEntityEventHandlerAlt(PlayerHits *p, u16 ev, s32 arg, Entity *from) {
    s32 result = p->OnZone(ev, arg, from);
    if (ev == 0x1000 && arg != 2 && !p->invuln) {
        g_pGameState->f62 = 0;
        if (p->p140) {
            RemoveEntityFromAllLists(g_pGameState, p->p140);
            p->p140 = 0;
        }
        result = p->Hurt(from);
    }
    return result;
}

extern "C" s32 PlayerEntityEventHandler(PlayerHits *p, u16 ev, s32 arg, Entity *from) {
    s32 result = p->OnZone(ev, arg, from);
    switch (ev) {
    case 0x1006:
        p->velY += arg;
        EntitySetState(p, (TickFn)&Player::Fall);
        break;
    case 0x1000:
        if (arg != 2) result = p->Hurt(from);
        break;
    case 0x1007:
        CheckPlayerHitByEnemy(p, from, arg);
        break;
    }
    return result;
}

extern "C" s32 PlayerCallback_PhoenixHandEventHandler(PlayerHits *p, u16 ev, s32 arg, Entity *from) {
    s32 result = p->OnZone(ev, arg, from);
    switch (ev) {
    case 0x1006:
        p->LeavePlatform();
        p->velY += arg;
        p->SetRender((TickFn)&PlayerHits::AirMove);
        p->SetQueued((TickFn)&Player::Fall);
        break;
    case 1:
        if (arg == 0x2809A510) {
            Point pos;
            pos.x = p->x + 0x2A;
            if (p->flipX) pos.x = p->x - 0x2A;
            pos.y = p->y - 0x47;
            AddEntityToSortedRenderList(g_pGameState, new PhoenixHand(pos.x, pos.y, p->flipX, p->scaleX));
            g_pPlayerState->phoenixHands--;
            p->SetInput((TickFn)&Player::PlayerCallback_IdleInputHandler);
            p->SetEvent((EventFn)&Player::PlayerCallback_EventHandlerWithQueue);
        }
        break;
    }
    return result;
}

/* The head comes off: the body stays behind and the head can walk for 0x4B0 frames. */
extern "C" s32 PlayerCallback_PhartHeadEventHandler(PlayerHits *p, u16 ev, s32 arg, Entity *from) {
    s32 result = p->OnZone(ev, arg, from);
    switch (ev) {
    case 1:
        if (arg == 0x182D840C) {
            if (p->headBody) {
                p->headBody->ctx->visible = 0;
                RemoveEntityFromAllLists(g_pGameState, p->headBody);
                RemoveCheckpointEntityById(g_pGameState, p->headBody);
                p->headBody = 0;
            }
            p->headPos.x = p->x;
            p->headPos.y = p->y;
            p->headR = p->savedR; p->headG = p->savedG; p->headB = p->savedB;
            p->headMode = p->gameMode;
            p->headP1A6 = p->p1A6;
            p->headP1A8 = p->p1A8;
            p->headP18 = g_pPlayerState->p18;
            Point pos;
            if (!p->flipX) p->x = p->x + 0x3E; else p->x = p->x - 0x3E;
            p->y -= 0x11;
            g_pPlayerState->phartHeads--;
            SetEntitySpriteId(p, 0x1D1811B3, 1);
            p->LeavePlatform();
            p->ctx->f38 = 1;
            p->SetTint(0x20, 0x60, 0x30);
            p->phartHeadTimer = 0x4B0;
            p->headBody = new PhartBody(p->headPos.x, p->headPos.y, p->flipX, p->scaleX);
            AddEntityToSortedRenderList(g_pGameState, p->headBody);
        }
        break;
    case 2:
        EntityProcessCallbackQueue(p);
        break;
    }
    return result;
}

extern "C" s32 PlayerCallback_SuperWillieEventHandler(PlayerHits *p, u16 ev, s32 arg, Entity *from) {
    s32 result = p->OnZone(ev, arg, from);
    switch (ev) {
    case 1:
        if (arg == 0x10022814) {
            Point pos;
            pos.x = p->WorldX();
            pos.y = p->ToWorldY(p->y - 0x46);
            AddEntityToSortedRenderList(g_pGameState, new WillieBlast(pos.x, pos.y, p->flipX));
            g_pPlayerState->superWillies--;
        }
        break;
    case 2:
        EntityProcessCallbackQueue(p);
        break;
    }
    return result;
}

extern "C" s32 PlayerCallback_SuperWillieRecoverEventHandler(PlayerHits *p, u16 ev, s32 arg, Entity *from) {
    s32 result = p->OnZone(ev, arg, from);
    if (ev == 0x1009) EntityProcessCallbackQueue(p);
    return result;
}
