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
 * @symbol __8ParticleUiG5PointUcisUc InitParticleEntity
 * @symbol __4ShotssUciUi             InitScaledEntityWithSprite
 */
/*
 * @symbol __10EntityBases            InitMenuEntityWithVtable
 * @symbol __4Stari                   InitHUDIconEntity
 * @symbol _vt.4Halo                  D_800117A4
 * @symbol __4HaloP6Entity            CreateHaloEntity
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "effects.hh"
#include "player_parts.hh"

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

void Player::PlayerCallback_WalkingOnPlatform() {
    u8 t0, t1, t2, t3, t4;
    s16 dx, dy, step;
    s16 oldX = x;
    s32 fx = (x << 16) + xf;
    s32 fy = (y << 16) + yf;
    if (flipX) fx -= stepX; else fx += stepX;
    if (flipY) fy -= stepY; else fy += stepY;
    x = fx >> 16;
    xf = fx;
    y = fy >> 16;
    yf = fy;
    if (scaleX != 0xC000) {
        dx = Unscale(plat->ToWorldX(plat->x), scaleX) + offX - x;
        dy = Unscale(plat->ToWorldY(plat->y), scaleY) + offY - y;
    } else {
        s16 ax = plat->WorldX();
        s16 px = Unscale(ax + ToWorldX(offX), scaleX);
        if ((px & 3) == 1 || (px & 3) == 2) px++;
        s16 ay = plat->WorldY();
        s16 py = Unscale(ay + ToWorldY(offY), scaleY);
        if ((py & 3) == 1 || (py & 3) == 2) py++;
        dx = px - x;
        dy = py - y;
    }
    velY = dy << 16;
    offX += x - oldX;
    x += dx;
    if (flipX) carryX = (dx << 16) - stepX; else carryX = stepX + (dx << 16);
    step = 1;
    if (flipX) step = -1;
    t0 = EntityApplyMovementCallbacks(this, x + step, y);
    if (Lethal(&t0)) { PlayerProcessBounceCollision(this, t0); return; }
    t1 = EntityApplyMovementCallbacks(this, x + step, y - 0x10);
    if (Lethal(&t1)) { PlayerProcessBounceCollision(this, t1); return; }
    t2 = EntityApplyMovementCallbacks(this, x + step, y - 0x20);
    if (Lethal(&t2)) { PlayerProcessBounceCollision(this, t2); return; }
    t3 = EntityApplyMovementCallbacks(this, x + step, y - 0x30);
    if (Lethal(&t3)) { PlayerProcessBounceCollision(this, t3); return; }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (flipX) {
            x = TransformXCoordWithScaleSnapped(this, x + step);
            xf = 0;
            offX = x - (plat->ToWorldX(plat->x) << 16) / scaleX;
            if (dx < 0) {
                if (!isShooting && state != (TickFn)&Player::PushWall) EntitySetState(this, (TickFn)&Player::PushWall);
            }
            carryX = 0;
        } else {
            x = SnapLeft(this, x + step) - 1;
            xf = 0;
            offX = x - (plat->ToWorldX(plat->x) << 16) / scaleX;
            if (dx > 0) {
                if (!isShooting && state != (TickFn)&Player::PushWall) EntitySetState(this, (TickFn)&Player::PushWall);
            }
            carryX = 0;
        }
    }
    y += dy;
    if (dy < 0) {
        t4 = EntityApplyMovementCallbacks(this, x, y - 0x40);
        if (Lethal(&t4)) {
            y += 0xE;
            PlayerProcessBounceCollision(this, t4);
            return;
        }
    }
    Rect rc;
    GetEntityScreenBounds(plat, &rc);
    rc.l = (rc.l << 16) / scaleX;
    rc.r = (rc.r << 16) / scaleX;
    rc.t = (rc.t << 16) / scaleY;
    rc.b = (rc.b << 16) / scaleY;
    if (x < rc.l || x > rc.r) {
        y += 0xE;
        EntitySetState(this, (TickFn)&Player::Fall);
    }
}

void Player::PlayerCallback_IdleOnPlatform() {
    u8 t0, t1, t2, t3, t4;
    s16 dx, dy;
    s16 oldX = x;
    s32 fx = (x << 16) + xf + carryX;
    x = fx >> 16;
    xf = fx;
    if (scaleX != 0xC000) {
        dx = Unscale(plat->ToWorldX(plat->x), scaleX) + offX - x;
        dy = Unscale(plat->ToWorldY(plat->y), scaleY) + offY - y;
    } else {
        s16 ax = plat->WorldX();
        s16 px = Unscale(ax + ToWorldX(offX), scaleX);
        if ((px & 3) == 1 || (px & 3) == 2) px++;
        s16 ay = plat->WorldY();
        s16 py = Unscale(ay + ToWorldY(offY), scaleY);
        if ((py & 3) == 1 || (py & 3) == 2) py++;
        dx = px - x;
        dy = py - y;
    }
    velY = dy << 16;
    offX += x - oldX;
    x += dx;
    t0 = EntityApplyMovementCallbacks(this, x, y);
    if (Lethal(&t0)) { PlayerProcessBounceCollision(this, t0); return; }
    t1 = EntityApplyMovementCallbacks(this, x, y - 0x10);
    if (Lethal(&t1)) { PlayerProcessBounceCollision(this, t1); return; }
    if (by1 < 0x18) {
        t2 = 0;
        t3 = 0;
    } else {
        t2 = EntityApplyMovementCallbacks(this, x, y - 0x20);
        if (Lethal(&t2)) { PlayerProcessBounceCollision(this, t2); return; }
        t3 = EntityApplyMovementCallbacks(this, x, y - 0x30);
        if (Lethal(&t3)) { PlayerProcessBounceCollision(this, t3); return; }
    }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (dx > 0) {
            x = SnapLeft(this, x) - 1;
            xf = 0;
            offX = x - (plat->ToWorldX(plat->x) << 16) / scaleX;
        } else if (dx < 0) {
            x = TransformXCoordWithScaleSnapped(this, x);
            xf = 0;
            offX = x - (plat->ToWorldX(plat->x) << 16) / scaleX;
        }
    }
    y += dy;
    if (dy < 0) {
        if (by1 < 0x18) t4 = EntityApplyMovementCallbacks(this, x, y + 0x18);
        else t4 = EntityApplyMovementCallbacks(this, x, y - 0x40);
        if (Lethal(&t4)) {
            y += 0xE;
            PlayerProcessBounceCollision(this, t4);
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
    for (SolidNode *n = g_pGameState->solids;; n = n->next) {
        if (!n) break;
        if (n->item->mask & 4) n->item->Send(EV_SHOT, 0, p);
    }
    g_pPlayerState->universeEnemas--;
    g_pGameState->freezeWorld = 0;
    if (!p->invuln) p->invuln = 1;
}
}


extern "C" {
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
    if ((GetLevelFlags(&g_pGameState->level) >> 14) & 1) {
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

Halo::Halo(Entity *o) : EntityBase(1001) {
    owner = o;
    SetTick((TickFn)&Halo::Follow);
    star = new Star(0);
    star->moving = 1;
    x = owner->x;
    Rect box = owner->Box();
    s32 top = owner->y;
    top += (u16)box.t;
    y = top;
    done = 0;
}

extern "C" {
s32 PlayerEntityEventHandler(Player *p, u16 ev, s32 arg, Entity *from);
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
