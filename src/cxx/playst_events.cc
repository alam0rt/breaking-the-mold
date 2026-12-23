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
 * @switch PlayerCallback_UniverseEnemaEventHandler jtbl_80011CC4
 * @symbol __11LayerSpritePUiG5PointsUc InitScrollingLayerEntity
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 * @symbol __9EnemaRingG5PointiUc InitScalableTimerEntity
 * @symbol __10EnemaShockG5Pointi InitUniverseEnemaShockEntity
 * @symbol __10EnemaTrailsssss InitMenuEntityWithChildAndParams
 * @symbol __9EnemaFade InitFadeMenuEntityWithChild
 * @symbol __6DebrisUissiiii InitDebrisParticleEntity
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"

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
        case EV_SHRINK: PlayerEnterShrinkZone(this); break;
        case EV_UNSHRINK: PlayerExitShrinkZone(this); break;
        case EV_DISAPPEAR:
            if (!dying && !levelExit) EntitySetState(this, (TickFn)&PlayerHits::LeaveLevel);
            break;
        case EV_APPEAR:
            x = from->x;
            y = from->Y() + 0x20;
            EntitySetState(this, (TickFn)&PlayerHits::EnterLevel);
            break;
        case EV_CAN_LEAVE:
            result = !dying && !levelExit;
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
            plat->Send(EV_RIDER_OFF, speed, this);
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
    case EV_HURT: {
        Rect theirs, mine;
        u8 harmful = arg == 1;
        u8 always = arg == 2;
        GetEntityScreenBounds(from, &theirs);
        GetEntityScreenBounds(p, &mine);
        if (always || (!harmful && theirs.b - mine.b >= 2)) {
            if (p->velY > 0) g_pGameState->shake = 0x14;
            if (!always || p->velY > 0) {
                from->Send(EV_STOMPED, 0, p);
                p->Bounce();
            }
        } else {
            result = p->Hurt(from);
        }
        break;
    }
    case EV_PUSHED:
        CheckPlayerHitByEnemy(p, from, arg);
        break;
    case EV_CHECKPOINT:
        if (p->velY > 0) {
            p->Bounce();
            if (p->phartHeadTimer) {
                p->headPos.x = Unscale(from->WorldX(), p->scaleX);
                p->headPos.y = Unscale(from->WorldY(), p->scaleY);
                p->headR = p->savedR; p->headG = p->savedG; p->headB = p->savedB;
                p->headMode = p->gameMode;
                p->headLeadX = p->leadX;
                p->headLeadY = p->leadY;
                p->headSmall = g_pPlayerState->small;
            }
            g_pGameState->resumeSmall = g_pPlayerState->small;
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
    if (ev == EV_ANIM_END && (!p->loops || --p->loops == 0)) EntityProcessCallbackQueue(p);
    return result;
}

extern "C" s32 PlayerEvent_ZoneTriggerHandlerV2(PlayerHits *p, u16 ev, s32 arg, Entity *from) {
    s32 result = p->OnZone(ev, arg, from);
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(p);
    return result;
}

extern "C" s32 PlayerEntityEventHandlerAlt(PlayerHits *p, u16 ev, s32 arg, Entity *from) {
    s32 result = p->OnZone(ev, arg, from);
    if (ev == EV_HURT && arg != 2 && !p->invuln) {
        g_pGameState->lookBehind = 0;
        if (p->poleFront) {
            RemoveEntityFromAllLists(g_pGameState, p->poleFront);
            p->poleFront = 0;
        }
        result = p->Hurt(from);
    }
    return result;
}

extern "C" s32 PlayerEntityEventHandler(PlayerHits *p, u16 ev, s32 arg, Entity *from) {
    s32 result = p->OnZone(ev, arg, from);
    switch (ev) {
    case EV_CARRIER_GONE:
        p->velY += arg;
        EntitySetState(p, (TickFn)&Player::Fall);
        break;
    case EV_HURT:
        if (arg != 2) result = p->Hurt(from);
        break;
    case EV_PUSHED:
        CheckPlayerHitByEnemy(p, from, arg);
        break;
    }
    return result;
}

extern "C" s32 PlayerCallback_PhoenixHandEventHandler(PlayerHits *p, u16 ev, s32 arg, Entity *from) {
    s32 result = p->OnZone(ev, arg, from);
    switch (ev) {
    case EV_CARRIER_GONE:
        p->LeavePlatform();
        p->velY += arg;
        p->SetRender((TickFn)&PlayerHits::AirMove);
        p->SetQueued((TickFn)&Player::Fall);
        break;
    case EV_ANIM_CUE:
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
    case EV_ANIM_CUE:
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
            p->headLeadX = p->leadX;
            p->headLeadY = p->leadY;
            p->headSmall = g_pPlayerState->small;
            Point pos;
            if (!p->flipX) p->x = p->x + 0x3E; else p->x = p->x - 0x3E;
            p->y -= 0x11;
            g_pPlayerState->phartHeads--;
            SetEntitySpriteId(p, SPR_KLAY_PU_FARTHEAD_SMOKE, 1);
            p->LeavePlatform();
            p->ctx->ghost = 1;
            p->SetTint(0x20, 0x60, 0x30);
            p->phartHeadTimer = 0x4B0;
            p->headBody = new PhartBody(p->headPos.x, p->headPos.y, p->flipX, p->scaleX);
            AddEntityToSortedRenderList(g_pGameState, p->headBody);
        }
        break;
    case EV_ANIM_END:
        EntityProcessCallbackQueue(p);
        break;
    }
    return result;
}

extern "C" s32 PlayerCallback_SuperWillieEventHandler(PlayerHits *p, u16 ev, s32 arg, Entity *from) {
    s32 result = p->OnZone(ev, arg, from);
    switch (ev) {
    case EV_ANIM_CUE:
        if (arg == 0x10022814) {
            Point pos;
            pos.x = p->WorldX();
            pos.y = p->ToWorldY(p->y - 0x46);
            AddEntityToSortedRenderList(g_pGameState, new WillieBlast(pos.x, pos.y, p->flipX));
            g_pPlayerState->superWillies--;
        }
        break;
    case EV_ANIM_END:
        EntityProcessCallbackQueue(p);
        break;
    }
    return result;
}

extern "C" s32 PlayerCallback_SuperWillieRecoverEventHandler(PlayerHits *p, u16 ev, s32 arg, Entity *from) {
    s32 result = p->OnZone(ev, arg, from);
    if (ev == EV_GONE) EntityProcessCallbackQueue(p);
    return result;
}


struct EnemaRing : Entity { s16 life; u8 p102[0xE]; EnemaRing(Point pos, s32 scale, u8 high); };
struct EnemaShock : Entity { u8 p100[0xC]; EnemaShock(Point pos, s32 scale); };
struct EnemaTrail : EntityBase { u8 p1C[0x10]; EnemaTrail(s16 x, s16 y, s16 r, s16 g, s16 b); };
struct EnemaFade : EntityBase { u8 p1C[0xC]; EnemaFade(); };
struct TrailTint { s16 r, g, b; };

extern "C" {
void SpawnUniverseEnemaGlow(Player *p);
extern TrailTint D_8009C37C[];
extern u32 D_8009C2C0[];
}

/* Is there room left for more effects? */
struct Heap {
    u8 p0[0xA29E], freeSlots, pA29F[0xA64C - 0xA29F]; u16 freeBlocks;
    u8 HasRoom() { return freeBlocks >= 0xA00 && freeSlots >= 0x10; }
};
#define HEAP ((Heap *)g_pBlbHeapBase)

#define FLASH(image) { \
    Point pos; \
    pos.x = 0; \
    pos.y = 0; \
    AddEntityToBothLists(g_pGameState, new LayerSprite(image, pos, 9000, 1)); \
}

/* The frames of the animation carry cues: each sets off part of the effect. */
extern "C" s32 PlayerCallback_UniverseEnemaEventHandler(PlayerHits *p, u16 ev, s32 arg, Entity *from) {
    s32 result = PlayerEvent_ZoneTriggerHandlerV2(p, ev, arg, from);
    if (ev == EV_ANIM_CUE) {
        switch ((u32)arg) {
        case 0x920E2062:
            p->SetTint(0, 0, 0);
            p->tintHold = 2;
            break;
        case 0x8C5E41E4:
            p->SetTint(0xC0, 0xC0, 0xC0);
            p->tintHold = 2;
            break;
        case 0x89038298:
            AddToZOrderList(g_pGameState, new EnemaFade);
            break;
        case 0x1023281C: {
            SpawnUniverseEnemaGlow(p);
            Point pos;
            EnemaRing *ring;
            if (!p->blastStep) {
                pos.x = 0x2A;
                if (p->flipX) pos.x = -0x2A;
                pos.x += p->x;
                pos.y = p->y - 0x1C;
                ring = new EnemaRing(pos, p->scaleX, 0);
                ring->ctx->SetBlend(1);
                ring->life = 50;
                EntitySetRenderFlags(ring, 1);
            } else {
                pos.x = 0x10;
                if (p->flipX) pos.x = -0x10;
                pos.x += p->x;
                pos.y = p->y - 0x97;
                ring = new EnemaRing(pos, p->scaleX, 1);
                ring->ctx->SetBlend(1);
                ring->life = 202;
                EntitySetRenderFlags(ring, 1);
            }
            AddEntityToSortedRenderList(g_pGameState, ring);
            p->blastStep++;
            break;
        }
        case 0x10062824:
        case 0x80062824:
        case 0x92062824:
        case 0x94062824:
        case 0x98062824:
        case 0xB0062824:
        case 0xD0062824:
            if (arg == 0x98062824) {
                p->SetTint(0, 0, 0);
                p->tintHold = 2;
            } else if (arg == 0x10062824) ChangeRenderZOrder(g_pGameState, p->ctx, 1000);
            if (HEAP->HasRoom()) {
                s16 side = 0x10;
                if (p->flipX) side = -0x10;
                AddToZOrderList(g_pGameState, new EnemaTrail(p->ToWorldX(p->x + side), p->ToWorldY(p->y - 0x97),
                    D_8009C37C[p->trailStep].r, D_8009C37C[p->trailStep].g, D_8009C37C[p->trailStep].b));
            }
            p->trailStep++;
            break;
        case 0x11232C94:
            if (HEAP->HasRoom()) {
                Point pos;
                pos.x = 0x10;
                if (p->flipX) pos.x = -0x10;
                pos.x += p->x;
                pos.y = p->y - 0x97;
                AddEntityToSortedRenderList(g_pGameState, new EnemaShock(pos, p->scaleX));
            }
            break;
        case 0x94222814:
        case 0x94422814:
            if (HEAP->HasRoom()) {
                Point pos;
                pos.x = 0x10;
                if (p->flipX) pos.x = -0x10;
                pos.x += p->x;
                pos.y = p->y - 0x97;
                Particle *puff = new Particle(SPR_FX_UNIVERSE_ENEMA_BOLT, pos, p->flipX, p->scaleX, 2000, 0);
                puff->ctx->SetBlend(1);
                puff->SetSize(0x20000);
                if (arg == 0x94422814) puff->rotation = p->flipX ? 0xE00 : 0x200;
                AddEntityToSortedRenderList(g_pGameState, puff);
            }
            FLASH(D_8009C2C0);
            break;
        case 0x080CA433:
        case 0x12820D34:
            FLASH(D_8009C288);
            break;
        case 0x0105080E:
            FLASH(D_8009C2C0);
            p->SetTint(0xFF, 0xFF, 0xFF);
            p->tintHold = 2;
            ChangeRenderZOrder(g_pGameState, p->ctx, 9002);
            break;
        case 0x1C0C66F2:
            FLASH(D_8009C288);
            ChangeRenderZOrder(g_pGameState, p->ctx, 1000);
            break;
        case 0x384D0812:
            FLASH(D_8009C2C0);
            break;
        case 0x92120854: {
            Point pos;
            pos.x = p->x;
            pos.y = p->y;
            Particle *puff = new Particle(SPR_FX_UNIVERSE_ENEMA_BURST, pos, p->flipX, p->scaleX, 2000, 0);
            puff->ctx->SetBlend(1);
            AddEntityToSortedRenderList(g_pGameState, puff);
            break;
        }
        case 0x30160814:
            if (HEAP->HasRoom()) {
                Point pos;
                pos.x = p->x;
                pos.y = p->y;
                Particle *puff = new Particle(SPR_FX_UNIVERSE_ENEMA_WIPE, pos, p->flipX, p->scaleX, 2000, 0);
                puff->ctx->SetBlend(1);
                AddEntityToSortedRenderList(g_pGameState, puff);
            }
        case 0x10022814:
        case 0x404082C4:
            SpawnUniverseEnemaGlow(p);
            break;
        }
    }
    return result;
}

/* A piece in the player's own colour. */
#define SHED(sprite, motion) \
    piece = new Debris(sprite, p->x, p->y - 0x32, p->scaleX motion); \
    piece->ctx->SetColour(p->savedR, p->savedG, p->savedB); \
    AddEntityToSortedRenderList(g_pGameState, piece)
#define COMMA ,

/* Klaymen dies: he bursts into pieces on cue. */
extern "C" s32 PlayerCallback_DeathDebrisSpawner(PlayerHits *p, u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    Debris *piece;
    switch (ev) {
    case EV_ANIM_END:
        if (--p->deathLoops == 0) g_pGameState->levelOver = 1;
        break;
    case EV_ANIM_CUE:
        if (arg == FX_KLAY_DIE_EXPLODE) {
            g_pGameState->shake = 29;
            for (s16 i = 0; i < 2; i++) {
                SHED(SPR_KLAY_EXPLODE_PIECE_01, );
                SHED(SPR_KLAY_EXPLODE_PIECE_02, );
                SHED(SPR_KLAY_EXPLODE_PIECE_03, );
            }
            SHED(SPR_KLAY_EXPLODE_HEAD, COMMA 0x8000 COMMA -0xD0000 COMMA 0x400);
        } else if (arg == 0x080CA433) {
            SHED(SPR_KLAY_EXPLODE_PIECE_01, );
            SHED(SPR_KLAY_EXPLODE_PIECE_02, );
            SHED(SPR_KLAY_EXPLODE_PIECE_03, );
            Point pos;
            pos.x = 0;
            pos.y = 0;
            AddEntityToBothLists(g_pGameState, new LayerSprite(D_8009C288, pos, 9000, 1));
            pos.x = p->WorldX();
            pos.y = p->ToWorldY(p->y - 0x32);
            LayerSprite *flash = new LayerSprite(D_8009C9C4, pos, 0x3D6, 0);
            flash->ctx->blend = 3;
            AddEntityToBothLists(g_pGameState, flash);
        }
        break;
    case EV_CAN_LEAVE:
        result = !p->dying && !p->levelExit;
        break;
    }
    return result;
}
