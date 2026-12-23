/*
 * Player states and per-frame callbacks included into playst.c.
 *
 * The constants below are the compiler's pooled &Player::X literals, which
 * still live in the .sdata of player.c / playst.c:
 * @const PlayerStateInit_Fall     D_800A5D30
 * @const PlayerStateInit_PushWall D_800A5E20
 * @const PlayerState_PlayRandomIdleAnimation D_800A5DA0
 * @const PlayerState_IdleLookAround D_800A5DA8
 * @const PlayerState_ClearBounceFlag D_800A5F14
 */
/*
 * @const PlayerState_ClearBounceAndShooting D_800A5F1C
 * @symbol __8ParticleUiG5PointUciii  InitParticleEntity
 * @symbol __4ShotssUciUi             InitScaledEntityWithSprite
 */
/*
 * @symbol __10MenuEntityi   InitMenuEntityWithVtable
 * @symbol __7HUDIconi       InitHUDIconEntity
 * @symbol _vt.4Halo         D_800117A4
 * @symbol __4HaloP6Entity   CreateHaloEntity
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"

extern "C" void PlayerCallback_RidingPlatformPhysics(Player *e) {
    u8 t0, t1, t2, t3, t4;
    s16 dx, dy;
    if (e->scaleX != 0xC000) {
        dx = Unscale(e->plat->ToWorldX(e->plat->x), e->scaleX) + e->offX - e->x;
        dy = Unscale(e->plat->ToWorldY(e->plat->y), e->scaleY) + e->offY - e->y;
    } else {
        s16 ax = e->plat->WorldX();
        s16 px = Unscale(ax + e->ToWorldX(e->offX), e->scaleX);
        if ((px & 3) == 1 || (px & 3) == 2) px++;
        s16 ay = e->plat->WorldY();
        s16 py = Unscale(ay + e->ToWorldY(e->offY), e->scaleY);
        if ((py & 3) == 1 || (py & 3) == 2) py++;
        dx = px - e->x;
        dy = py - e->y;
    }
    e->velY = dy << 16;
    e->carryX = dx << 16;
    e->x += dx;
    t0 = EntityApplyMovementCallbacks(e, e->x, e->y);
    if (e->Lethal(&t0)) { PlayerProcessBounceCollision(e, t0); return; }
    t1 = EntityApplyMovementCallbacks(e, e->x, e->y - 0x10);
    if (e->Lethal(&t1)) { PlayerProcessBounceCollision(e, t1); return; }
    if (e->by1 < 0x18) {
        t2 = 0;
        t3 = 0;
    } else {
        t2 = EntityApplyMovementCallbacks(e, e->x, e->y - 0x20);
        if (e->Lethal(&t2)) { PlayerProcessBounceCollision(e, t2); return; }
        t3 = EntityApplyMovementCallbacks(e, e->x, e->y - 0x30);
        if (e->Lethal(&t3)) { PlayerProcessBounceCollision(e, t3); return; }
    }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (dx > 0) {
            e->x = SnapLeft(e, e->x) - 1;
            e->xf = 0;
            e->offX = e->x - (e->plat->ToWorldX(e->plat->x) << 16) / e->scaleX;
        } else if (dx < 0) {
            e->x = TransformXCoordWithScaleSnapped(e, e->x);
            e->xf = 0;
            e->offX = e->x - (e->plat->ToWorldX(e->plat->x) << 16) / e->scaleX;
        }
    }
    e->y += dy;
    if (dy < 0) {
        if (e->by1 < 0x18) t4 = EntityApplyMovementCallbacks(e, e->x, e->y + 0x18);
        else t4 = EntityApplyMovementCallbacks(e, e->x, e->y - 0x40);
        if (e->Lethal(&t4)) {
            e->y += 0xE;
            PlayerProcessBounceCollision(e, t4);
            return;
        }
    }
    Rect rc;
    GetEntityScreenBounds(e->plat, &rc);
    rc.l = (rc.l << 16) / e->scaleX;
    rc.r = (rc.r << 16) / e->scaleX;
    rc.t = (rc.t << 16) / e->scaleY;
    rc.b = (rc.b << 16) / e->scaleY;
    if (e->x < rc.l || e->x > rc.r) {
        s16 d = 0xC;
        if (e->flipX) d = -0xC;
        if (e->x + d < rc.l || e->x + d > rc.r) EntitySetState(e, (TickFn)&Player::Fall);
    }
}

extern "C" void PlayerCallback_WalkingOnPlatform(Player *e) {
    u8 t0, t1, t2, t3, t4;
    s16 dx, dy, step;
    s16 oldX = e->x;
    s32 fx = (e->x << 16) + e->xf;
    s32 fy = (e->y << 16) + e->yf;
    if (e->flipX) fx -= e->stepX; else fx += e->stepX;
    if (e->flipY) fy -= e->stepY; else fy += e->stepY;
    e->x = fx >> 16;
    e->xf = fx;
    e->y = fy >> 16;
    e->yf = fy;
    if (e->scaleX != 0xC000) {
        dx = Unscale(e->plat->ToWorldX(e->plat->x), e->scaleX) + e->offX - e->x;
        dy = Unscale(e->plat->ToWorldY(e->plat->y), e->scaleY) + e->offY - e->y;
    } else {
        s16 ax = e->plat->WorldX();
        s16 px = Unscale(ax + e->ToWorldX(e->offX), e->scaleX);
        if ((px & 3) == 1 || (px & 3) == 2) px++;
        s16 ay = e->plat->WorldY();
        s16 py = Unscale(ay + e->ToWorldY(e->offY), e->scaleY);
        if ((py & 3) == 1 || (py & 3) == 2) py++;
        dx = px - e->x;
        dy = py - e->y;
    }
    e->velY = dy << 16;
    e->offX += e->x - oldX;
    e->x += dx;
    if (e->flipX) e->carryX = (dx << 16) - e->stepX; else e->carryX = e->stepX + (dx << 16);
    step = 1;
    if (e->flipX) step = -1;
    t0 = EntityApplyMovementCallbacks(e, e->x + step, e->y);
    if (e->Lethal(&t0)) { PlayerProcessBounceCollision(e, t0); return; }
    t1 = EntityApplyMovementCallbacks(e, e->x + step, e->y - 0x10);
    if (e->Lethal(&t1)) { PlayerProcessBounceCollision(e, t1); return; }
    t2 = EntityApplyMovementCallbacks(e, e->x + step, e->y - 0x20);
    if (e->Lethal(&t2)) { PlayerProcessBounceCollision(e, t2); return; }
    t3 = EntityApplyMovementCallbacks(e, e->x + step, e->y - 0x30);
    if (e->Lethal(&t3)) { PlayerProcessBounceCollision(e, t3); return; }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (e->flipX) {
            e->x = TransformXCoordWithScaleSnapped(e, e->x + step);
            e->xf = 0;
            e->offX = e->x - (e->plat->ToWorldX(e->plat->x) << 16) / e->scaleX;
            if (dx < 0) {
                if (!e->isShooting && e->state != (TickFn)&Player::PushWall) EntitySetState(e, (TickFn)&Player::PushWall);
            }
            e->carryX = 0;
        } else {
            e->x = SnapLeft(e, e->x + step) - 1;
            e->xf = 0;
            e->offX = e->x - (e->plat->ToWorldX(e->plat->x) << 16) / e->scaleX;
            if (dx > 0) {
                if (!e->isShooting && e->state != (TickFn)&Player::PushWall) EntitySetState(e, (TickFn)&Player::PushWall);
            }
            e->carryX = 0;
        }
    }
    e->y += dy;
    if (dy < 0) {
        t4 = EntityApplyMovementCallbacks(e, e->x, e->y - 0x40);
        if (e->Lethal(&t4)) {
            e->y += 0xE;
            PlayerProcessBounceCollision(e, t4);
            return;
        }
    }
    Rect rc;
    GetEntityScreenBounds(e->plat, &rc);
    rc.l = (rc.l << 16) / e->scaleX;
    rc.r = (rc.r << 16) / e->scaleX;
    rc.t = (rc.t << 16) / e->scaleY;
    rc.b = (rc.b << 16) / e->scaleY;
    if (e->x < rc.l || e->x > rc.r) {
        e->y += 0xE;
        EntitySetState(e, (TickFn)&Player::Fall);
    }
}

extern "C" void PlayerCallback_IdleOnPlatform(Player *e) {
    u8 t0, t1, t2, t3, t4;
    s16 dx, dy;
    s16 oldX = e->x;
    s32 fx = (e->x << 16) + e->xf + e->carryX;
    e->x = fx >> 16;
    e->xf = fx;
    if (e->scaleX != 0xC000) {
        dx = Unscale(e->plat->ToWorldX(e->plat->x), e->scaleX) + e->offX - e->x;
        dy = Unscale(e->plat->ToWorldY(e->plat->y), e->scaleY) + e->offY - e->y;
    } else {
        s16 ax = e->plat->WorldX();
        s16 px = Unscale(ax + e->ToWorldX(e->offX), e->scaleX);
        if ((px & 3) == 1 || (px & 3) == 2) px++;
        s16 ay = e->plat->WorldY();
        s16 py = Unscale(ay + e->ToWorldY(e->offY), e->scaleY);
        if ((py & 3) == 1 || (py & 3) == 2) py++;
        dx = px - e->x;
        dy = py - e->y;
    }
    e->velY = dy << 16;
    e->offX += e->x - oldX;
    e->x += dx;
    t0 = EntityApplyMovementCallbacks(e, e->x, e->y);
    if (e->Lethal(&t0)) { PlayerProcessBounceCollision(e, t0); return; }
    t1 = EntityApplyMovementCallbacks(e, e->x, e->y - 0x10);
    if (e->Lethal(&t1)) { PlayerProcessBounceCollision(e, t1); return; }
    if (e->by1 < 0x18) {
        t2 = 0;
        t3 = 0;
    } else {
        t2 = EntityApplyMovementCallbacks(e, e->x, e->y - 0x20);
        if (e->Lethal(&t2)) { PlayerProcessBounceCollision(e, t2); return; }
        t3 = EntityApplyMovementCallbacks(e, e->x, e->y - 0x30);
        if (e->Lethal(&t3)) { PlayerProcessBounceCollision(e, t3); return; }
    }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (dx > 0) {
            e->x = SnapLeft(e, e->x) - 1;
            e->xf = 0;
            e->offX = e->x - (e->plat->ToWorldX(e->plat->x) << 16) / e->scaleX;
        } else if (dx < 0) {
            e->x = TransformXCoordWithScaleSnapped(e, e->x);
            e->xf = 0;
            e->offX = e->x - (e->plat->ToWorldX(e->plat->x) << 16) / e->scaleX;
        }
    }
    e->y += dy;
    if (dy < 0) {
        if (e->by1 < 0x18) t4 = EntityApplyMovementCallbacks(e, e->x, e->y + 0x18);
        else t4 = EntityApplyMovementCallbacks(e, e->x, e->y - 0x40);
        if (e->Lethal(&t4)) {
            e->y += 0xE;
            PlayerProcessBounceCollision(e, t4);
        }
    }
}

extern "C" {
void PlayerTickCallback(Player *p);
void StopCDStreaming();
s16 PlayerApplyPositionWithCollision(Player *p, u8 tile, s16 x, s16 y);

void PlayerState_IdleRandom(Player *p) {
    if (--p->fidgetLong == 0) {
        p->fidgetLong = (rand() & 0x100) + 0x200;
        EntitySetState(p, (TickFn)&Player::RandomIdle);
    } else if (--p->fidgetShort == 0) {
        p->fidgetShort = (rand() & 0x7F) + 0x30;
        EntitySetState(p, (TickFn)&Player::IdleLookAround);
    }
    PlayerTickCallback(p);
}

void PlayerState_HideAndClearBounce(Player *p) {
    g_pGameState->bouncing = 1;
    p->SetTick((TickFn)&Player::Update);
    p->SetEvent((EventFn)&Player::OnZoneTrigger);
    p->SetInput(0);
    p->SetRender(0);
    SetAnimationTargetFrameIndex(p, p->frame);
    EntitySetRenderFlags(p, 0);
    p->ctx->visible = 0;
    EntitySetCallback(p, (TickFn)&Player::ClearBounceFlag);
}

void PlayerState_LevelExitTeleporter(Player *p) {
    p->levelExit = 1;
    StopCDStreaming();
    if (p->halo) {
        p->halo->done = 1;
        p->halo = 0;
    }
    p->invuln = 0;
    p->carryX = 0;
    p->velY = 0;
    p->SetTick((TickFn)&Player::Update);
    p->SetEvent(0);
    p->SetInput(0);
    p->SetRender(0);
    SetAnimationTargetFrameIndex(p, p->frame);
    EntitySetRenderFlags(p, 0);
    p->ctx->visible = 0;
}

void PlayerCallback_VerticalCollisionCheck(Player *p) {
    u8 tile = EntityApplyMovementCallbacks(p, p->x, p->y - 7);
    if (IsSolid(tile)) {
        p->y = PlayerApplyPositionWithCollision(p, tile, p->x, p->y - 7);
    } else {
        tile = EntityApplyMovementCallbacks(p, p->x, p->y + 2);
        if (IsSolid(tile)) p->y = PlayerApplyPositionWithCollision(p, tile, p->x, p->y + 2);
    }
}

void UniverseEnemaKillAllEnemies(Player *p) {
    for (ListNode *n = g_pGameState->updateList;; n = n->next) {
        if (!n) break;
        if (n->entity->mask & 4) n->entity->Send(EV_SHOT, 0, p);
    }
    g_pPlayerState->universeEnemas--;
    g_pGameState->freezeWorld = 0;
    if (!p->invuln) p->invuln = 1;
}
}


extern "C" {
u32 GetLevelFlags(void *level);
void SetAnimationLoopFrame(Entity *e, u32 id);
void SetAnimationSpriteCallback(Entity *e, u32 id);
extern u16 g_JumpButtonMask asm("D_800A5970");

void PlayerFireProjectile(Player *p) {
    Point pos;
    pos.x = p->x + 0x14;
    if (p->flipX) pos.x = p->x - 0x14;
    pos.y = p->y + p->shotY;
    if (p->fireHeads) AddEntityToSortedRenderList(g_pGameState, new Shot(pos.x, pos.y, p->flipX, p->scaleX, SPR_KLAY_EXPLODE_HEAD));
    else AddEntityToSortedRenderList(g_pGameState, new Shot(pos.x, pos.y, p->flipX, p->scaleX, SPR_PROJECTILE_NORMAL_BALL));
    g_pPlayerState->bullets--;
}

void SpawnPlayerDeathEffect(Player *p, u8 sound) {
    if (sound) PlayEntityPositionSound(p, FX_KLAY_LAND);
    if ((GetLevelFlags(g_pGameState->level) >> 14) & 1) {
        Point pos; pos.x = p->x; pos.y = p->y;
        Particle *q = new Particle(SPR_FX_CLOUD_PUFF, pos, p->flipX, p->scaleX, 0x3D4, 0);
        q->ctx->SetBlend(1);
        AddEntityToSortedRenderList(g_pGameState, q);
    }
}

void SpawnPlayerColoredParticle(Player *p, u32 sprite) {
    Point pos; pos.x = p->x; pos.y = p->y + p->attachedYOff;
    p->attached = new Particle(sprite, pos, p->flipX, p->scaleX, 0x3E9, 0);
    ((Particle *)p->attached)->owner = p;
    p->attached->ctx->SetColour(p->rgb[0], p->rgb[1], p->rgb[2]);
    if (p->phartHeadTimer) p->attached->ctx->ghost = 1; else p->attached->ctx->ghost = 0;
    AddEntityToSortedRenderList(g_pGameState, p->attached);
}

void PlayerStateInit_BounceJumpAnimation(Player *p) {
    g_pGameState->bouncing = 1;
    p->SetHandlers((TickFn)&Player::PlayerState_CooldownTick, (EventFn)&Player::PlayerEntityCollisionHandler, (TickFn)&Player::PlayerCallback_JumpInputAndCounters, (TickFn)&Player::PlayerCallback_FallingPhysicsMain);
    SetEntitySpriteId(p, SPR_KLAY_JUMP_NORMAL, 1); EntitySetRenderFlags(p, 1);
    SetAnimationLoopFrame(p, 0x1084280); SetAnimationSpriteCallback(p, 0x2421405);
    EntitySetCallback(p, (TickFn)&Player::ClearBounceFlag);
}

void PlayerStateInit_ShootJumping(Player *p) {
    g_pGameState->bouncing = 1; p->shotY = -0x27; p->isShooting = 1; p->shotQueued = 0;
    p->SetHandlers((TickFn)&Player::PlayerState_CooldownTick, (EventFn)&Player::PlayerCallback_ShootJumpingEventHandler, (TickFn)&Player::PlayerCallback_JumpInputAndCounters, (TickFn)&Player::PlayerCallback_FallingPhysicsMain);
    SetEntitySpriteId(p, SPR_KLAY_SHOOT_JUMPING, 1);
    p->SetQueued((TickFn)&Player::PlayerStateInit_BounceActive);
    EntitySetCallback(p, (TickFn)&Player::PlayerState_ClearBounceAndShooting);
}

void PlayerStateInit_Jump(Player *p) {
    g_pGameState->bouncing = 1;
    if (*(u16 *)p->pInput & g_JumpButtonMask) p->maxVel = 0x38000; else p->maxVel = 0x28000;
    p->landingTimer = 0; p->bounceLock = 0; p->jumpHold = 0; p->altSpeed = 0; p->velX = 0; p->cushion = 0; p->timer13C = 0;
    p->SetHandlers((TickFn)&Player::PlayerState_CooldownTick, (EventFn)&Player::PlayerBounceCallback, (TickFn)&Player::PlayerCallback_JumpInputAndCounters, (TickFn)(p->plat ? &Player::PlayerCallback_IdleOnPlatform : &Player::PlayerCallback_WalkingCollisionHandler));
    SetEntitySpriteId(p, SPR_KLAY_JUMP_NORMAL, 1);
    if (p->spriteId == SPR_KLAY_LAND_FROM_FALL || p->spriteId == SPR_KLAY_LAND_NORMAL) SetAnimationFrameIndex(p, 1);
    p->SetQueued((TickFn)&Player::PlayerStateInit_BounceActive);
    EntitySetCallback(p, (TickFn)&Player::ClearBounceFlag);
}
}

struct HUDIcon : Entity { u8 p100[0xE7], isHalo; HUDIcon(s32 kind); };
struct MenuEntity : EntityBase { MenuEntity(s32 z); };

/* Callbacks are typed as Entity members, but Halo is only an EntityBase. */
struct HaloCallbacks : Entity { void Follow() asm("FinnSubentityUpdatePositionFromParent"); };

/* The halo that follows its owner; the constructor places it at the top of the owner's box. */
struct Halo : MenuEntity {
    Entity *owner;                          /* 1C */
    s16 x, y;                               /* 20, 22 */
    HUDIcon *icon;                          /* 24 */
    s32 p28;
    u8 done;                                /* 2C */
    void SetTick(TickFn f) { tick = f; }
    void Place() asm("FinnRenderCallback_ProjectToScreen");
    void Flush() asm("FinnDispatchGsEventOnFlag");
    Halo(Entity *o);
};

Halo::Halo(Entity *o) : MenuEntity(0x3E9) {
    owner = o;
    SetTick((TickFn)&HaloCallbacks::Follow);
    icon = new HUDIcon(0);
    icon->isHalo = 1;
    x = owner->x;
    Rect box = owner->Box();
    s32 top = owner->y;
    top += (u16)box.t;
    y = top;
    done = 0;
}

extern "C" {
s32 PlayerEntityEventHandler(Player *p, u16 ev, s32 arg, Entity *from);
void SetAnimationFrameCallback(Entity *e, u32 id);
}

inline void MuzzleFlash(Player *p) {
    Point pos;
    pos.x = p->x + 0x14;
    if (p->flipX) pos.x = p->x - 0x14;
    pos.y = p->y + p->shotY;
    AddEntityToSortedRenderList(g_pGameState, new Particle(SPR_FX_SHOOT_NORMAL, pos, p->flipX, p->scaleX, 0x3D4, 0));
}

extern "C" {
void PlayerSpawnMuzzleFlash(Player *p) {
    MuzzleFlash(p);
}

s32 PlayerCallback_ShootEventHandler(Player *p, u16 ev, s32 arg, Entity *from) {
    s32 r = PlayerEntityEventHandler(p, ev, arg, from);
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(p);
    if (ev == EV_ANIM_CUE) switch ((u32)arg) {
        case 0x2809A510:
            PlayerFireProjectile(p);
            break;
        case 0x382C92C1:
            MuzzleFlash(p);
            break;
        case 0x221017CA:
            if (p->shotQueued) {
            SetAnimationFrameCallback(p, 0x2809A510);
            p->shotQueued = 0;
        } else p->isShooting = 0;
            break;
    }
    return r;
}

void PlayerStateInit_RunStop(Player *p) {
    p->SetHandlers((TickFn)&Player::PlayerTickCallback, (EventFn)&Player::PlayerCallback_EventHandlerWithQueue, (TickFn)&Player::PlayerCallback_IdleInputHandler, (TickFn)(p->plat ? &Player::PlayerCallback_WalkingOnPlatform : &Player::PlayerCallback_HandleMovementAndCollision));
    SetEntitySpriteId(p, SPR_KLAY_RUN_STOP, 1);
    p->SetQueued((TickFn)&Player::PlayerStateInit_Idle);
}
}

extern "C" {
void PlayerEnterShrinkZone(Player *p) {
    p->x = p->WorldX();
    p->y = p->WorldY();
    p->RescaleX(0x8000);
    p->RescaleY(0x8000);
    g_pPlayerState->small = 1;
}
void PlayerExitShrinkZone(Player *p) {
    p->x = p->WorldX();
    p->y = p->WorldY();
    p->RescaleX(0x10000);
    p->RescaleY(0x10000);
    g_pPlayerState->small = 0;
}
}
