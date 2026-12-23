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
 * @symbol __7PhoenixssUci              InitPhoenixHandProjectile
 * @symbol __9PhartBodyssUci            InitPhartHeadBodyEntity
 * @symbol __11WillieBlastssUc          InitSuperWillieProjectile
 * @switch PlayerEntityEventHandler jtbl_80011B74
 * @switch PlayerCallback_PhoenixHandEventHandler jtbl_80011C04
 * @switch PlayerCallback_PhartHeadEventHandler jtbl_80011C34
 * @switch PlayerCallback_SuperWillieEventHandler jtbl_80011C64
 * @switch PlayerCallback_SuperWillieRecoverEventHandler jtbl_80011C94
 * @switch PlayerEntityEventHandlerAlt jtbl_80011BD4
 * @switch PlayerCallback_UniverseEnemaEventHandler jtbl_80011CC4
 * @symbol __11LayerSpritePUiG5PointsUc InitScrollingLayerEntity
 * @symbol __8ParticleUiG5PointUcisUc   InitParticleEntity
 * @symbol __9EnemaRingG5PointiUc       InitScalableTimerEntity
 * @symbol __10EnemaShockG5Pointi       InitUniverseEnemaShockEntity
 * @symbol __10EnemaTrailsssss          InitMenuEntityWithChildAndParams
 * @symbol __9EnemaFade                 InitFadeMenuEntityWithChild
 * @symbol __6DebrisUissiiii            InitDebrisParticleEntity
 */
#include "player.hh"
#include "asset_names.hh"
#include "events.hh"
#include "screen.hh"
#include "effects.hh"
#include "shot.hh"
#include "player_states.hh"
#include "cues.hh"

struct PhartBody : Entity { PhartBody(s16 x, s16 y, u8 flip, s32 scale); };
struct WillieBlast : Entity { u8 p100[8]; WillieBlast(s16 x, s16 y, u8 flip); };


s32 Player::OnAirEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnZone(ev, arg, from);
    switch (ev) {
    case EV_HURT: {
        Rect theirs, mine;
        u8 harmful = arg == 1;
        u8 always = arg == 2;
        from->GetScreenBox(&theirs);
        GetScreenBox(&mine);
        if (always || (!harmful && theirs.b - mine.b >= 2)) {
            if (velY > 0) g_pGameState->shake = 0x14;
            if (!always || velY > 0) {
                from->Send(EV_STOMPED, 0, this);
                BounceAgain();
            }
        } else {
            result = TakeHit(from);
        }
        break;
    }
    case EV_PUSHED:
        PushedBy(from, arg);
        break;
    case EV_CHECKPOINT:
        if (velY > 0) {
            BounceAgain();
            if (phartHeadTimer) {
                headPos.x = Unscale(from->WorldX(), scaleX);
                headPos.y = Unscale(from->WorldY(), scaleY);
                headR = savedR; headG = savedG; headB = savedB;
                headMode = gameMode;
                headLeadX = leadX;
                headLeadY = leadY;
                headSmall = g_pPlayerState->small;
            }
            g_pGameState->resumeSmall = g_pPlayerState->small;
            g_pGameState->resumeMode = gameMode;
            g_pGameState->SetResumeTint(savedR, savedG, savedB);
            result = 1;
        }
        break;
    }
    return result;
}

/* The clip has ended; go on once it has played often enough. */
s32 Player::OnStunned(u16 ev, s32 arg, Entity *from) {
    s32 result = OnZone(ev, arg, from);
    if (ev == EV_ANIM_END && (!loops || --loops == 0)) ProcessQueue();
    return result;
}

s32 Player::OnClipEnd(u16 ev, s32 arg, Entity *from) {
    s32 result = OnZone(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}

s32 Player::OnPoleEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnZone(ev, arg, from);
    if (ev == EV_HURT && arg != 2 && !invuln) {
        g_pGameState->lookBehind = 0;
        if (poleFront) {
            g_pGameState->Remove(poleFront);
            poleFront = 0;
        }
        result = TakeHit(from);
    }
    return result;
}

s32 Player::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnZone(ev, arg, from);
    switch (ev) {
    case EV_CARRIER_GONE:
        velY += arg;
        SetState((TickFn)&Player::Fall);
        break;
    case EV_HURT:
        if (arg != 2) result = TakeHit(from);
        break;
    case EV_PUSHED:
        PushedBy(from, arg);
        break;
    }
    return result;
}

s32 Player::OnPhoenix(u16 ev, s32 arg, Entity *from) {
    s32 result = OnZone(ev, arg, from);
    switch (ev) {
    case EV_CARRIER_GONE:
        LeavePlatform();
        velY += arg;
        SetRender((TickFn)&Player::WallMove);
        SetQueued((TickFn)&Player::Fall);
        break;
    case EV_ANIM_CUE:
        if (arg == CUE_SHOOT) {
            Point pos;
            pos.x = x + 0x2A;
            if (flipX) pos.x = x - 0x2A;
            pos.y = y - 0x47;
            g_pGameState->Add(new Phoenix(pos.x, pos.y, flipX, scaleX));
            g_pPlayerState->phoenixHands--;
            SetInput((TickFn)&Player::IdleInput);
            SetEvent((EventFn)&Player::OnEventClip);
        }
        break;
    }
    return result;
}

/* The head comes off: the body stays behind and the head can walk for 0x4B0 frames. */
s32 Player::OnHead(u16 ev, s32 arg, Entity *from) {
    s32 result = OnZone(ev, arg, from);
    switch (ev) {
    case EV_ANIM_CUE:
        if (arg == CUE_HEAD_BACK) {
            if (headBody) {
                headBody->ctx->visible = 0;
                g_pGameState->Remove(headBody);
                g_pGameState->KeepTicking(headBody);
                headBody = 0;
            }
            headPos.x = x;
            headPos.y = y;
            headR = savedR; headG = savedG; headB = savedB;
            headMode = gameMode;
            headLeadX = leadX;
            headLeadY = leadY;
            headSmall = g_pPlayerState->small;
            Point pos;
            if (!flipX) x = x + 0x3E; else x = x - 0x3E;
            y -= 0x11;
            g_pPlayerState->phartHeads--;
            SetSprite(SPR_KLAY_PU_FARTHEAD_SMOKE, 1);
            LeavePlatform();
            ctx->ghost = 1;
            SetTint(0x20, 0x60, 0x30);
            phartHeadTimer = 0x4B0;
            headBody = new PhartBody(headPos.x, headPos.y, flipX, scaleX);
            g_pGameState->Add(headBody);
        }
        break;
    case EV_ANIM_END:
        ProcessQueue();
        break;
    }
    return result;
}

s32 Player::OnWillie(u16 ev, s32 arg, Entity *from) {
    s32 result = OnZone(ev, arg, from);
    switch (ev) {
    case EV_ANIM_CUE:
        if (arg == CUE_LET_GO) {
            Point pos;
            pos.x = WorldX();
            pos.y = ToWorldY(y - 0x46);
            g_pGameState->Add(new WillieBlast(pos.x, pos.y, flipX));
            g_pPlayerState->superWillies--;
        }
        break;
    case EV_ANIM_END:
        ProcessQueue();
        break;
    }
    return result;
}

s32 Player::OnWillieRecover(u16 ev, s32 arg, Entity *from) {
    s32 result = OnZone(ev, arg, from);
    if (ev == EV_GONE) ProcessQueue();
    return result;
}


struct EnemaRing : Entity { s16 life; u8 p102[0xE]; EnemaRing(Point pos, s32 scale, u8 high); };
struct TrailTint { s16 r, g, b; };

extern "C" {
extern TrailTint trailTints[] asm("D_8009C37C");
extern u32 enemaFlash[] asm("D_8009C2C0");
}


#define FLASH(image) { \
    Point pos; \
    pos.x = 0; \
    pos.y = 0; \
    g_pGameState->AddSprite(new LayerSprite(image, pos, 9000, 1)); \
}

/* The frames of the animation carry cues: each sets off part of the effect. */
s32 Player::OnEnema(u16 ev, s32 arg, Entity *from) {
    s32 result = OnClipEnd(ev, arg, from);
    if (ev == EV_ANIM_CUE) {
        switch ((u32)arg) {
        case CUE_ENEMA_BLACK:
            SetTint(0, 0, 0);
            tintHold = 2;
            break;
        case CUE_ENEMA_GREY:
            SetTint(0xC0, 0xC0, 0xC0);
            tintHold = 2;
            break;
        case CUE_ENEMA_FADE:
            g_pGameState->AddTicking(new EnemaFade);
            break;
        case CUE_ENEMA_RING: {
            ShowGlow();
            Point pos;
            EnemaRing *ring;
            if (!blastStep) {
                pos.x = 0x2A;
                if (flipX) pos.x = -0x2A;
                pos.x += x;
                pos.y = y - 0x1C;
                ring = new EnemaRing(pos, scaleX, 0);
                ring->ctx->SetBlend(1);
                ring->life = 50;
                ring->SetLoops(1);
            } else {
                pos.x = 0x10;
                if (flipX) pos.x = -0x10;
                pos.x += x;
                pos.y = y - 0x97;
                ring = new EnemaRing(pos, scaleX, 1);
                ring->ctx->SetBlend(1);
                ring->life = 202;
                ring->SetLoops(1);
            }
            g_pGameState->Add(ring);
            blastStep++;
            break;
        }
        case CUE_ENEMA_TRAIL_FRONT:
        case CUE_ENEMA_TRAIL_1:
        case CUE_ENEMA_TRAIL_2:
        case CUE_ENEMA_TRAIL_3:
        case CUE_ENEMA_TRAIL_BLACK:
        case CUE_ENEMA_TRAIL_4:
        case CUE_ENEMA_TRAIL_5:
            if (arg == CUE_ENEMA_TRAIL_BLACK) {
                SetTint(0, 0, 0);
                tintHold = 2;
            } else if (arg == CUE_ENEMA_TRAIL_FRONT) g_pGameState->ChangeDepth(ctx, 1000);
            if (SCREEN->HasRoom()) {
                s16 side = 0x10;
                if (flipX) side = -0x10;
                g_pGameState->AddTicking(new EnemaTrail(ToWorldX(x + side), ToWorldY(y - 0x97),
                    trailTints[trailStep].r, trailTints[trailStep].g, trailTints[trailStep].b));
            }
            trailStep++;
            break;
        case CUE_ENEMA_SHOCK:
            if (SCREEN->HasRoom()) {
                Point pos;
                pos.x = 0x10;
                if (flipX) pos.x = -0x10;
                pos.x += x;
                pos.y = y - 0x97;
                g_pGameState->Add(new EnemaShock(pos, scaleX));
            }
            break;
        case CUE_ENEMA_BOLT_UP:
        case CUE_ENEMA_BOLT_DOWN:
            if (SCREEN->HasRoom()) {
                Point pos;
                pos.x = 0x10;
                if (flipX) pos.x = -0x10;
                pos.x += x;
                pos.y = y - 0x97;
                Particle *puff = new Particle(SPR_FX_UNIVERSE_ENEMA_BOLT, pos, flipX, scaleX, 2000, 0);
                puff->ctx->SetBlend(1);
                puff->SetSize(0x20000);
                if (arg == CUE_ENEMA_BOLT_DOWN) puff->rotation = flipX ? 0xE00 : 0x200;
                g_pGameState->Add(puff);
            }
            FLASH(enemaFlash);
            break;
        case CUE_EXPLODE:
        case CUE_ENEMA_FLASH:
            FLASH(whiteFlash);
            break;
        case CUE_ENEMA_WHITE:
            FLASH(enemaFlash);
            SetTint(0xFF, 0xFF, 0xFF);
            tintHold = 2;
            g_pGameState->ChangeDepth(ctx, 9002);
            break;
        case CUE_ENEMA_FLASH_FRONT:
            FLASH(whiteFlash);
            g_pGameState->ChangeDepth(ctx, 1000);
            break;
        case CUE_ENEMA_FLASH_2:
            FLASH(enemaFlash);
            break;
        case CUE_ENEMA_BURST: {
            Point pos;
            pos.x = x;
            pos.y = y;
            Particle *puff = new Particle(SPR_FX_UNIVERSE_ENEMA_BURST, pos, flipX, scaleX, 2000, 0);
            puff->ctx->SetBlend(1);
            g_pGameState->Add(puff);
            break;
        }
        case CUE_ENEMA_WIPE:
            if (SCREEN->HasRoom()) {
                Point pos;
                pos.x = x;
                pos.y = y;
                Particle *puff = new Particle(SPR_FX_UNIVERSE_ENEMA_WIPE, pos, flipX, scaleX, 2000, 0);
                puff->ctx->SetBlend(1);
                g_pGameState->Add(puff);
            }
        case CUE_LET_GO:
        case CUE_ENEMA_GLOW:
            ShowGlow();
            break;
        }
    }
    return result;
}

/* A piece in the player's own colour. */
/* Throws off a piece of the body. */
#define SHED(debris) \
    piece = new debris; \
    piece->ctx->SetColour(savedR, savedG, savedB); \
    g_pGameState->Add(piece)

/* Klaymen dies: he bursts into pieces on cue. */
s32 Player::OnDead(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    Debris *piece;
    switch (ev) {
    case EV_ANIM_END:
        if (--deathLoops == 0) g_pGameState->levelOver = 1;
        break;
    case EV_ANIM_CUE:
        if (arg == FX_KLAY_DIE_EXPLODE) {
            g_pGameState->shake = 29;
            for (s16 i = 0; i < 2; i++) {
                SHED(Debris(SPR_KLAY_EXPLODE_PIECE_01, x, y - 0x32, scaleX));
                SHED(Debris(SPR_KLAY_EXPLODE_PIECE_02, x, y - 0x32, scaleX));
                SHED(Debris(SPR_KLAY_EXPLODE_PIECE_03, x, y - 0x32, scaleX));
            }
            SHED(Debris(SPR_KLAY_EXPLODE_HEAD, x, y - 0x32, scaleX, 0x8000, -0xD0000, 0x400));
        } else if (arg == CUE_EXPLODE) {
            SHED(Debris(SPR_KLAY_EXPLODE_PIECE_01, x, y - 0x32, scaleX));
            SHED(Debris(SPR_KLAY_EXPLODE_PIECE_02, x, y - 0x32, scaleX));
            SHED(Debris(SPR_KLAY_EXPLODE_PIECE_03, x, y - 0x32, scaleX));
            Point pos;
            pos.x = 0;
            pos.y = 0;
            g_pGameState->AddSprite(new LayerSprite(whiteFlash, pos, 9000, 1));
            pos.x = WorldX();
            pos.y = ToWorldY(y - 0x32);
            LayerSprite *flash = new LayerSprite(blastFlash, pos, 0x3D6, 0);
            flash->ctx->blend = 3;
            g_pGameState->AddSprite(flash);
        }
        break;
    case EV_CAN_LEAVE:
        result = !dying && !levelExit;
        break;
    }
    return result;
}
