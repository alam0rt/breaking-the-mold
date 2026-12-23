/*
 * How the player moves through the level: walls, slopes, lifts, falling.
 *
 * @const PlayerState_UpdateTPageAndHideHalo D_800A5EFC
 * @const PlayerStateInit_Fall     D_800A5D30
 * @const PlayerStateInit_PushWall D_800A5E20
 * @const PlayerStateInit_Elevator D_800A5ECC
 * @const PlayerStateInit_HitKnockbackRight D_800A5D50
 * @const PlayerStateInit_HitKnockbackLeft D_800A5D58
 * @const PlayerStateInit_ReturnToPhartHeadBody D_800A5D78
 * @const PlayerState_Death D_800A5D80
 * @const PlayerState_LevelExitTeleporter D_800A5DB8
 * @const PlayerStateInit_EnterLevel D_800A5DC0
 * @const PlayerStateInit_ButtBounce D_800A5DC8
 * @const PlayerStateInit_Idle D_800A5D20
 * @const PlayerState_DeathStart D_800A5D98
 * @const PlayerStateInit_ContinueShootJumping D_800A5E00
 * @const PlayerStateInit_ContinueShootRunning D_800A5E08
 * @const PlayerStateInit_Run D_800A5E58
 * @const PlayerStateInit_ClimbPoleLand D_800A5ED4
 * @const PlayerState_LandingFromRide D_800A5EDC
 * @const PlayerStateInit_ContinueShootStandingFromAir D_800A5EE4
 * @const PlayerStateInit_Land D_800A5EEC
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"

extern "C" {
s16 PlayerApplyPositionWithCollision(Player *p, u8 tile, s16 x, s16 y);
s32 CheckWallCollision(Player *p, u8 left);
s32 CheckPlayerHitByEnemy(Player *p, Entity *from, s32 arg);
void PlayerEnterShrinkZone(Player *p); void PlayerExitShrinkZone(Player *p);
void SetCameraPositionDirect(GameState *gs, s32 x, s32 y);
char *GetCurrentLevelDisplayName(void *level);
void FntPrint(char *fmt, ...);
extern char fmtS[] asm("g_FntFmt_PercentS"), fmtPos[] asm("g_FntFmt_StagePos");
extern u16 runButton asm("D_800A5970");
}
extern "C" {
u8 IsEntityNearSoundTrigger(Entity *e, u8 tile, s16 px, s16 py, s16 at);
s16 TransformYCoordWithScaleSnapped(Entity *e, s16 y);
void SpawnPlayerDeathEffect(Player *p, s32 big);
Entity *CheckEntityPointCollisionWithOffsets(Entity *e, s32 mask, s32 ev, s32 arg);
Entity *CheckPointCollisionAndNotify(GameState *gs, s16 x, s16 y, s32 mask, s32 ev, s32 arg, Entity *from);
}

/* Something that can be stood on. */
struct Lift : Entity { u8 p100[0x14]; s32 speed; };
struct PlayerMoves : Player {
    void Elevator() asm("PlayerStateInit_Elevator");
    void HitRight() asm("PlayerStateInit_HitKnockbackRight");
    void HitLeft() asm("PlayerStateInit_HitKnockbackLeft");
    void LoseHead() asm("PlayerStateInit_ReturnToPhartHeadBody");
    void Die() asm("PlayerState_Death");
    void Exit() asm("PlayerState_LevelExitTeleporter");
    void EnterLevel() asm("PlayerStateInit_EnterLevel");
    void Bounce() asm("PlayerStateInit_ButtBounce");
    void BounceJump() asm("PlayerStateInit_BounceJumpAnimation");
    void PushRelease() asm("PlayerStateInit_PushWallRelease");
    void DeathStart() asm("PlayerState_DeathStart");
    void ShootJump() asm("PlayerStateInit_ContinueShootJumping");
    void ShootRun() asm("PlayerStateInit_ContinueShootRunning");
    void ShootStand() asm("PlayerStateInit_ContinueShootStandingFromAir");
    void Run() asm("PlayerStateInit_Run");
    void GrabPole() asm("PlayerStateInit_ClimbPoleLand");
    void Ride() asm("PlayerState_LandingFromRide");
    void Land() asm("PlayerStateInit_Land");
    void Attached() asm("PlayerState_UpdateAttachedEntity");
    s32 OnFrame(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_AnimFrameParticleHandler");
    void Walls() asm("PlayerCallback_HorizontalWallCollision");
    void OnLift() asm("PlayerCallback_RidingPlatformPhysics");
    void Next() asm("PlayerCallback_SetIdleStateCallbacks");
    void Leave() asm("PlayerState_UpdateTPageAndHideHalo");
};

extern "C" void PlayerState_PlayRandomIdleAnimation(PlayerMoves *p) {
    u32 id = SPR_KLAYMEN_IDLEBLINK_ANIM;
    if (p->idleCount) {
        u8 n = rand() % p->idleCount;
        if (n == p->lastIdle) {
            n++;
            if (n >= p->idleCount) n = 0;
        }
        id = p->idleSprites[n];
        p->lastIdle = n;
    }
    if (id == SPR_KLAY_IDLE_EXPLODE_BODY) p->ctx->SetBlend(1);
    p->SetHandlers((TickFn)&PlayerMoves::Attached, (EventFn)&PlayerMoves::OnFrame, (TickFn)&Player::PlayerCallback_IdleInputHandler, (TickFn)(p->plat ? &PlayerMoves::OnLift : &PlayerMoves::Walls));
    SetEntitySpriteId(p, id, 1);
    p->SetQueued((TickFn)&PlayerMoves::Next);
    EntitySetCallback(p, (TickFn)&PlayerMoves::Leave);
}

extern "C" {
void PlayerCallback_DebugCameraInput(Player *p) {
    s32 step = 4;
    if (p->pInput->held & runButton) step = 0x10;
    else if (p->pInput->held & jumpButton) step = 1;
    if (p->pInput->held & 0x8000) p->x -= Unscale(step, p->PlainScaleX());
    else if (p->pInput->held & 0x2000) p->x += Unscale(step, p->PlainScaleX());
    if (p->pInput->held & 0x1000) p->y -= Unscale(step, p->PlainScaleY());
    else if (p->pInput->held & 0x4000) p->y += Unscale(step, p->PlainScaleY());
    SetCameraPositionDirect(g_pGameState, 0, 0);
    FntPrint(fmtS, GetCurrentLevelDisplayName(&g_pGameState->level));
    FntPrint(fmtPos, g_pGameState->StageIndex(), p->WorldX() >> 4, p->WorldY() >> 4);
}
void PlayerCallback_PlatformFollowUpdate(Player *e) {
    s16 dx, dy;
    if (e->scaleX != 0xC000) {
        dx = Unscale(e->plat->WorldX(), e->scaleX) + e->offX - e->x;
        dy = Unscale(e->plat->WorldY(), e->scaleY) + e->offY - e->y;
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
    e->y += dy;
}
void PlayerCallback_WalkingCollisionHandler(Player *e) {
    u8 t0, t1, t2, t3, t4;
    s16 step = 1;
    s32 fx = (e->x << 16) + e->xf + e->carryX;
    e->x = fx >> 16;
    e->xf = fx;
    if (e->carryX < 0) step = -1;
    t0 = EntityApplyMovementCallbacks(e, e->x + step, e->y - 0xF);
    t1 = EntityApplyMovementCallbacks(e, e->x + step, e->y - 0x10);
    t2 = EntityApplyMovementCallbacks(e, e->x + step, e->y - 0x20);
    t3 = EntityApplyMovementCallbacks(e, e->x + step, e->y - 0x30);
    if (e->Lethal(&t0)) { PlayerProcessBounceCollision(e, t0); return; }
    if (e->Lethal(&t1)) { PlayerProcessBounceCollision(e, t1); return; }
    if (e->Lethal(&t2)) { PlayerProcessBounceCollision(e, t2); return; }
    if (e->Lethal(&t3)) { PlayerProcessBounceCollision(e, t3); return; }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (e->carryX < 0) e->x = TransformXCoordWithScaleSnapped(e, e->x + step);
        else e->x = SnapLeft(e, e->x + step) - 1;
        e->xf = 0;
        return;
    }
    t4 = EntityApplyMovementCallbacks(e, e->x, e->y - 7);
    if (IsSolid(t4)) { e->y = PlayerApplyPositionWithCollision(e, t4, e->x, e->y - 7); return; }
    t4 = EntityApplyMovementCallbacks(e, e->x, e->y + 2);
    if (e->Lethal(&t4)) { PlayerProcessBounceCollision(e, t4); return; }
    if (IsSolid(t4)) e->y = PlayerApplyPositionWithCollision(e, t4, e->x, e->y + 2);
}
void PlayerCallback_HorizontalWallCollision(Player *e) {
    u8 t0, t1, t2, t3, t4;
    s16 step = 1;
    e->x += e->push;
    if (e->push < 0) step = -1;
    t0 = EntityApplyMovementCallbacks(e, e->x + step, e->y - 0xF);
    t1 = EntityApplyMovementCallbacks(e, e->x + step, e->y - 0x10);
    t2 = EntityApplyMovementCallbacks(e, e->x + step, e->y - 0x20);
    t3 = EntityApplyMovementCallbacks(e, e->x + step, e->y - 0x30);
    if (e->Lethal(&t0)) { PlayerProcessBounceCollision(e, t0); return; }
    if (e->Lethal(&t1)) { PlayerProcessBounceCollision(e, t1); return; }
    if (e->Lethal(&t2)) { PlayerProcessBounceCollision(e, t2); return; }
    if (e->Lethal(&t3)) { PlayerProcessBounceCollision(e, t3); return; }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (e->push < 0) e->x = TransformXCoordWithScaleSnapped(e, e->x + step);
        else e->x = SnapLeft(e, e->x + step) - 1;
        e->xf = 0;
        if (EntityApplyMovementCallbacks(e, e->x, e->y) == 0x53) { EntitySetState(e, (TickFn)&PlayerMoves::Elevator); return; }
    } else e->carryX = e->push << 16;
    t4 = EntityApplyMovementCallbacks(e, e->x, e->y - 7);
    if (t4 == 0x53) { EntitySetState(e, (TickFn)&PlayerMoves::Elevator); return; }
    if (IsSolid(t4)) { e->y = PlayerApplyPositionWithCollision(e, t4, e->x, e->y - 7); return; }
    t4 = EntityApplyMovementCallbacks(e, e->x, e->y + 2);
    if (e->Lethal(&t4)) { PlayerProcessBounceCollision(e, t4); return; }
    if (IsSolid(t4)) { e->y = PlayerApplyPositionWithCollision(e, t4, e->x, e->y + 2); return; }
    if (t4 == 0) {
        t4 = EntityApplyMovementCallbacks(e, e->x, e->y + 0x10);
        if (IsSolid(t4)) { e->y = PlayerApplyPositionWithCollision(e, t4, e->x, e->y + 0x10); return; }
        s16 d = 0xC;
        if (e->flipX) d = -0xC;
        t4 = EntityApplyMovementCallbacks(e, e->x + d, e->y + 2);
        if (t4 == 0) EntitySetState(e, (TickFn)&Player::Fall);
    }
}
void PlayerCallback_HandleMovementAndCollision(Player *e) {
    u8 t0, t1, t2, t3, t4;
    s16 oldX = e->x;
    s32 fx = (e->x << 16) + e->xf, fy = (e->y << 16) + e->yf;
    if (e->flipX) fx -= e->stepX; else fx += e->stepX;
    if (e->flipY) fy -= e->stepY; else fy += e->stepY;
    e->x = fx >> 16;
    e->y = fy >> 16;
    e->xf = fx;
    e->yf = fy;
    e->x += e->push;
    s16 dx = e->x - oldX;
    s16 step;
    step = 2; if (dx == 0) step = 0;
    else if (dx < 0) step = -2;
    t0 = EntityApplyMovementCallbacks(e, e->x + step, e->y - 0xF);
    t1 = EntityApplyMovementCallbacks(e, e->x + step, e->y - 0x10);
    t2 = EntityApplyMovementCallbacks(e, e->x + step, e->y - 0x20);
    t3 = EntityApplyMovementCallbacks(e, e->x + step, e->y - 0x30);
    if (e->Lethal(&t0)) { PlayerProcessBounceCollision(e, t0); return; }
    if (e->Lethal(&t1)) { PlayerProcessBounceCollision(e, t1); return; }
    if (e->Lethal(&t2)) { PlayerProcessBounceCollision(e, t2); return; }
    if (e->Lethal(&t3)) { PlayerProcessBounceCollision(e, t3); return; }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (dx < 0) e->x = TransformXCoordWithScaleSnapped(e, e->x + step);
        else if (dx > 0) e->x = SnapLeft(e, e->x + step) - 1;
        e->xf = 0;
        if (!e->isShooting && e->state != (TickFn)&Player::PushWall && e->state != (TickFn)&PlayerMoves::PushRelease && !(u8)CheckWallCollision(e, e->flipX)) {
            EntitySetState(e, (TickFn)&Player::PushWall);
            return;
        }
    } else if (dx < 0) e->carryX = (e->push << 16) - e->stepX;
    else e->carryX = e->stepX + (e->push << 16);
    t4 = EntityApplyMovementCallbacks(e, e->x, e->y - 7);
    if (t4 == 0x53) { EntitySetState(e, (TickFn)&PlayerMoves::Elevator); return; }
    if (IsSolid(t4)) { e->y = PlayerApplyPositionWithCollision(e, t4, e->x, e->y - 7); return; }
    t4 = EntityApplyMovementCallbacks(e, e->x, e->y + 2);
    if (e->Lethal(&t4)) { PlayerProcessBounceCollision(e, t4); return; }
    if (IsSolid(t4)) { e->y = PlayerApplyPositionWithCollision(e, t4, e->x, e->y + 2); return; }
    if (t4 == 0) {
        t4 = EntityApplyMovementCallbacks(e, e->x, e->y + 0x10);
        if (IsSolid(t4)) e->y = PlayerApplyPositionWithCollision(e, t4, e->x, e->y + 0x10);
        else EntitySetState(e, (TickFn)&Player::Fall);
    }
}
}

static inline s16 SnapUp(Entity *e, s16 y) { return Unscale(e->ToWorldY(y) | 0xF, e->scaleY); }
extern "C" void PlayerCallback_FallingPhysicsMain(PlayerMoves *e) {
    u8 t0, t1, t2, t3;
    u8 landed = 0;
    s32 fy = (e->y << 16) + e->yf;
    s32 fx = (e->x << 16) + e->xf;
    if (e->carryX > 0) {
        e->carryX -= 0x4000;
        if (e->carryX < 0) e->carryX = 0;
    } else if (e->carryX < 0) {
        e->carryX += 0x4000;
        if (e->carryX > 0) e->carryX = 0;
    }
    if (e->velX > 0) {
        if (e->carryX < e->velX) e->carryX = e->velX;
    } else if (e->velX < 0) {
        if (e->carryX > e->velX) e->carryX = e->velX;
    }
    fx += e->carryX;
    e->velX = 0;
    if (e->drifting) fx += e->push << 16;
    e->x = fx >> 16;
    e->xf = fx;
    t0 = EntityApplyMovementCallbacks(e, e->x, e->y);
    if (e->Lethal(&t0)) { PlayerProcessBounceCollision(e, t0); return; }
    t1 = EntityApplyMovementCallbacks(e, e->x, e->y - 0x10);
    if (e->Lethal(&t1)) { PlayerProcessBounceCollision(e, t1); return; }
    t2 = EntityApplyMovementCallbacks(e, e->x, e->y - 0x20);
    if (e->Lethal(&t2)) { PlayerProcessBounceCollision(e, t2); return; }
    t3 = EntityApplyMovementCallbacks(e, e->x, e->y - 0x30);
    if (e->Lethal(&t3)) { PlayerProcessBounceCollision(e, t3); return; }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (e->carryX > 0) {
            e->carryX = 0;
            e->x = SnapLeft(e, e->x) - 1;
            e->xf = 0;
        } else if (e->carryX < 0) {
            e->carryX = 0;
            e->x = TransformXCoordWithScaleSnapped(e, e->x);
            e->xf = 0;
        }
    }
    if (e->cushion) {
        e->velY += e->cushion;
        fy += e->velY;
        e->cushion = 0;
    } else if (!e->drifting) {
        e->velY += 0x5000;
        if (e->velY > 0x80000) e->velY = 0x80000;
        fy += e->velY;
    } else {
        fy += e->driftY << 16;
        if (e->velY > 0) fy += 0xC000;
        else fy += e->velY;
    }
    e->y = fy >> 16;
    e->yf = fy;
    if (e->velY < 0) {
        u8 head = EntityApplyMovementCallbacks(e, e->x, e->y - 0x40);
        if (e->Lethal(&head)) {
            e->y = SnapUp(e, e->y - 0x40) + 0x40;
            PlayerProcessBounceCollision(e, head);
        } else if (head == 0x65) {
            e->velY = 0;
            e->landingTimer = 0;
            e->bounceLock = 0;
            e->jumpHold = 0;
            e->altSpeed = 0;
            PlayEntityPositionSound(e, FX_KLAY_HIT_HEAD);
            e->y = SnapUp(e, e->y - 0x40) + 0x40;
            EntitySetState(e, (TickFn)&Player::Fall);
        }
    } else if (e->velY > 0) {
        s16 d = 0xC;
        if (e->flipX) d = -0xC;
        u8 t = EntityApplyMovementCallbacks(e, e->x, e->y);
        u8 lethal = e->Lethal(&t);
        if (t == 0x5B || e->y > Unscale(g_pGameState->levelBottom, e->scaleY)) {
            if (!e->phartHeadTimer) EntitySetState(e, (TickFn)&PlayerMoves::DeathStart);
            else EntitySetState(e, (TickFn)&PlayerMoves::LoseHead);
            return;
        }
        if (lethal) {
            e->y = TransformYCoordWithScaleSnapped(e, e->y) - 1;
            PlayerProcessBounceCollision(e, t);
        } else if (t == 0x7D) {
            t = EntityApplyMovementCallbacks(e, e->x, e->y - 0x40);
            if (t == 0x7D) {
                e->x = SnapLeft(e, e->x) + 8;
                EntitySetState(e, (TickFn)&PlayerMoves::GrabPole);
            }
        } else {
            u8 caught = 0;
            if (t == 0x65) {
                e->y = TransformYCoordWithScaleSnapped(e, e->y) - 1;
                landed = 1;
            } else {
                s32 on = IsSolid(t) && IsEntityNearSoundTrigger(e, t, e->x, e->y, e->y);
                if (on) {
                    landed = 1;
                    e->y = PlayerApplyPositionWithCollision(e, t, e->x, e->y);
                } else {
                    u8 above = EntityApplyMovementCallbacks(e, e->x, e->y - 8);
                    s32 on = IsSolid(above) && IsEntityNearSoundTrigger(e, above, e->x, e->y - 8, e->y);
                    if (on) {
                        e->y = PlayerApplyPositionWithCollision(e, above, e->x, e->y - 8);
                        landed = 1;
                    }
                }
            }
            if (!landed) {
                t = EntityApplyMovementCallbacks(e, e->x + d, TransformYCoordWithScaleSnapped(e, e->y) - 1);
                e->Lethal(&t);
                if (t != 0x65) {
                    t = EntityApplyMovementCallbacks(e, e->x + d, e->y);
                    lethal = e->Lethal(&t);
                    if (lethal) {
                        e->y = TransformYCoordWithScaleSnapped(e, e->y) - 1;
                        PlayerProcessBounceCollision(e, t);
                    } else if (t == 0x65) {
                        e->x += d;
                        e->y = TransformYCoordWithScaleSnapped(e, e->y) - 1;
                        landed = 1;
                    } else {
                        s32 on = IsSolid(t) && IsEntityNearSoundTrigger(e, t, e->x + d, e->y, e->y);
                        if (on) {
                            e->x += d;
                            e->y = PlayerApplyPositionWithCollision(e, t, e->x + d, e->y);
                            landed = 1;
                        } else {
                            s32 above = EntityApplyMovementCallbacks(e, e->x + d, e->y - 8);
                            s32 on = IsSolid(above) && IsEntityNearSoundTrigger(e, above, e->x + d, e->y - 8, e->y);
                            if (on) {
                                e->x += d;
                                e->y = PlayerApplyPositionWithCollision(e, above, e->x + d, e->y - 8);
                                landed = 1;
                            }
                        }
                    }
                }
            }
            if (!landed && !caught) {
                t = EntityApplyMovementCallbacks(e, e->x + 0x10, e->y);
                if (t == 0x7D) {
                    t = EntityApplyMovementCallbacks(e, e->x + 0x10, e->y - 0x40);
                    if (t == 0x7D) {
                        e->x = SnapLeft(e, e->x + 0x10) + 8;
                        EntitySetState(e, (TickFn)&PlayerMoves::GrabPole);
                    }
                } else {
                    t = EntityApplyMovementCallbacks(e, e->x - 0x10, e->y);
                    if (t == 0x7D) {
                        t = EntityApplyMovementCallbacks(e, e->x - 0x10, e->y - 0x40);
                        if (t == 0x7D) {
                            e->x = SnapLeft(e, e->x - 0x10) + 8;
                            EntitySetState(e, (TickFn)&PlayerMoves::GrabPole);
                        }
                    }
                }
            }
        }
    }
    if (!landed) {
        s16 d = 0xC;
        if (e->flipX) d = -0xC;
        Lift *on = (Lift *)CheckEntityPointCollisionWithOffsets(e, 8, EV_FIND_PLATFORM, 0);
        if (!on) {
            s32 px = e->ToWorldX(e->x + d);
            on = (Lift *)CheckPointCollisionAndNotify(g_pGameState, px, e->WorldY(), 8, EV_FIND_PLATFORM, 0, e);
        }
        if (on) {
            s32 speed = on->speed;
            if (e->scaleX == 0x8000) speed <<= 1;
            Rect b;
            GetEntityScreenBounds(on, &b);
            b.l = Unscale(b.l, e->scaleX);
            b.r = Unscale(b.r, e->scaleX);
            b.t = Unscale(b.t, e->scaleY);
            b.b = Unscale(b.b, e->scaleY);
            if (e->velY - speed > 0 && e->y - b.t < 0xD - (speed >> 16)
                && ((e->x >= b.l && e->x <= b.r) || (e->x + d >= b.l && e->x + d <= b.r))) {
                if (e->x < b.l || e->x > b.r) e->x += d;
                e->y = b.t - 1;
                e->plat = on;
                s32 v = e->velY;
                if (e->scaleX == 0x8000) v >>= 1;
                e->plat->Send(EV_RIDER_ON, v, e);
                e->offX = e->x - Unscale(e->plat->WorldX(), e->scaleX);
                e->offY = e->y - Unscale(e->plat->WorldY(), e->scaleY);
                landed = 1;
            }
        }
    }
    if (landed) {
        if (e->timer13C && (e->pInput->held & jumpButton)) {
            SpawnPlayerDeathEffect(e, 1);
            if (e->isShooting) EntitySetState(e, (TickFn)&PlayerMoves::ShootJump);
            else EntitySetState(e, (TickFn)&PlayerMoves::Ride);
        } else if (e->pInput->held & 0x2000) {
            SpawnPlayerDeathEffect(e, 1);
            e->flipX = 0;
            if (e->isShooting) EntitySetState(e, (TickFn)&PlayerMoves::ShootRun);
            else EntitySetState(e, (TickFn)&PlayerMoves::Run);
        } else if (e->pInput->held & 0x8000) {
            SpawnPlayerDeathEffect(e, 1);
            e->flipX = 1;
            if (e->isShooting) EntitySetState(e, (TickFn)&PlayerMoves::ShootRun);
            else EntitySetState(e, (TickFn)&PlayerMoves::Run);
        } else if (e->isShooting) {
            SpawnPlayerDeathEffect(e, 1);
            EntitySetState(e, (TickFn)&PlayerMoves::ShootStand);
        } else {
            SpawnPlayerDeathEffect(e, 0);
            EntitySetState(e, (TickFn)&PlayerMoves::Land);
        }
    } else if (e->velY > 0) {
        s16 d = 0x10;
        if (e->flipX) d = -0x10;
        u8 mid = EntityApplyMovementCallbacks(e, e->x + d, e->y);
        u8 low = EntityApplyMovementCallbacks(e, e->x + d, e->y + 0x10);
        u8 high = EntityApplyMovementCallbacks(e, e->x + d, e->y - 0xF);
        s32 edge = ((IsSolid(low) || low == 0x65) && !(IsSolid(mid) || mid == 0x65)) || ((IsSolid(mid) || mid == 0x65) && !(IsSolid(high) || high == 0x65));
        if (edge) g_pGameState->bouncing = 0;
    }
}
