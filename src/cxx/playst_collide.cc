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
void FntPrint(char *fmt, ...);
extern char fmtS[] asm("g_FntFmt_PercentS"), fmtPos[] asm("g_FntFmt_StagePos");
}
/* Something that can be stood on. */
struct Lift : Entity { u8 p100[0x14]; s32 speed; };

void Player::RandomIdle() {
    u32 id = SPR_KLAYMEN_IDLEBLINK_ANIM;
    if (idleCount) {
        u8 n = rand() % idleCount;
        if (n == lastIdle) {
            n++;
            if (n >= idleCount) n = 0;
        }
        id = idleSprites[n];
        lastIdle = n;
    }
    if (id == SPR_KLAY_IDLE_EXPLODE_BODY) ctx->SetBlend(1);
    SetHandlers((TickFn)&Player::AttachedTick, (EventFn)&Player::OnFrame, (TickFn)&Player::IdleInput, (TickFn)(plat ? &Player::RidePlatform : &Player::WallMove));
    SetSprite(id, 1);
    SetQueued((TickFn)&Player::IdleHandlers);
    SetOnExit((TickFn)&Player::HideGlow);
}

void Player::DebugInput() {
    s32 step = 4;
    if (pInput->held & runButton) step = 0x10;
    else if (pInput->held & jumpButton) step = 1;
    if (pInput->held & 0x8000) x -= Unscale(step, PlainScaleX());
    else if (pInput->held & 0x2000) x += Unscale(step, PlainScaleX());
    if (pInput->held & 0x1000) y -= Unscale(step, PlainScaleY());
    else if (pInput->held & 0x4000) y += Unscale(step, PlainScaleY());
    g_pGameState->PlaceCamera(0, 0);
    FntPrint(fmtS, g_pGameState->level.Id());
    FntPrint(fmtPos, g_pGameState->StageIndex(), WorldX() >> 4, WorldY() >> 4);
}
void Player::FollowPlatform() {
    s16 dx, dy;
    if (scaleX != 0xC000) {
        dx = Unscale(plat->WorldX(), scaleX) + offX - x;
        dy = Unscale(plat->WorldY(), scaleY) + offY - y;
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
    carryX = dx << 16;
    x += dx;
    y += dy;
}
void Player::WalkMove() {
    u8 t0, t1, t2, t3, t4;
    s16 step = 1;
    s32 fx = (x << 16) + xf + carryX;
    x = fx >> 16;
    xf = fx;
    if (carryX < 0) step = -1;
    t0 = EntityApplyMovementCallbacks(this, x + step, y - 0xF);
    t1 = EntityApplyMovementCallbacks(this, x + step, y - 0x10);
    t2 = EntityApplyMovementCallbacks(this, x + step, y - 0x20);
    t3 = EntityApplyMovementCallbacks(this, x + step, y - 0x30);
    if (Lethal(&t0)) { HitTile(t0); return; }
    if (Lethal(&t1)) { HitTile(t1); return; }
    if (Lethal(&t2)) { HitTile(t2); return; }
    if (Lethal(&t3)) { HitTile(t3); return; }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (carryX < 0) x = SnapUpX(x + step);
        else x = SnapLeft(this, x + step) - 1;
        xf = 0;
        return;
    }
    t4 = EntityApplyMovementCallbacks(this, x, y - 7);
    if (IsSolid(t4)) { y = GroundY(t4, x, y - 7); return; }
    t4 = EntityApplyMovementCallbacks(this, x, y + 2);
    if (Lethal(&t4)) { HitTile(t4); return; }
    if (IsSolid(t4)) y = GroundY(t4, x, y + 2);
}
void Player::WallMove() {
    u8 t0, t1, t2, t3, t4;
    s16 step = 1;
    x += push;
    if (push < 0) step = -1;
    t0 = EntityApplyMovementCallbacks(this, x + step, y - 0xF);
    t1 = EntityApplyMovementCallbacks(this, x + step, y - 0x10);
    t2 = EntityApplyMovementCallbacks(this, x + step, y - 0x20);
    t3 = EntityApplyMovementCallbacks(this, x + step, y - 0x30);
    if (Lethal(&t0)) { HitTile(t0); return; }
    if (Lethal(&t1)) { HitTile(t1); return; }
    if (Lethal(&t2)) { HitTile(t2); return; }
    if (Lethal(&t3)) { HitTile(t3); return; }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (push < 0) x = SnapUpX(x + step);
        else x = SnapLeft(this, x + step) - 1;
        xf = 0;
        if (EntityApplyMovementCallbacks(this, x, y) == 0x53) { SetState((TickFn)&Player::Elevator); return; }
    } else carryX = push << 16;
    t4 = EntityApplyMovementCallbacks(this, x, y - 7);
    if (t4 == 0x53) { SetState((TickFn)&Player::Elevator); return; }
    if (IsSolid(t4)) { y = GroundY(t4, x, y - 7); return; }
    t4 = EntityApplyMovementCallbacks(this, x, y + 2);
    if (Lethal(&t4)) { HitTile(t4); return; }
    if (IsSolid(t4)) { y = GroundY(t4, x, y + 2); return; }
    if (t4 == 0) {
        t4 = EntityApplyMovementCallbacks(this, x, y + 0x10);
        if (IsSolid(t4)) { y = GroundY(t4, x, y + 0x10); return; }
        s16 d = 0xC;
        if (flipX) d = -0xC;
        t4 = EntityApplyMovementCallbacks(this, x + d, y + 2);
        if (t4 == 0) SetState((TickFn)&Player::Fall);
    }
}
void Player::GroundMove() {
    u8 t0, t1, t2, t3, t4;
    s16 oldX = x;
    s32 fx = (x << 16) + xf, fy = (y << 16) + yf;
    if (flipX) fx -= stepX; else fx += stepX;
    if (flipY) fy -= stepY; else fy += stepY;
    x = fx >> 16;
    y = fy >> 16;
    xf = fx;
    yf = fy;
    x += push;
    s16 dx = x - oldX;
    s16 step;
    step = 2; if (dx == 0) step = 0;
    else if (dx < 0) step = -2;
    t0 = EntityApplyMovementCallbacks(this, x + step, y - 0xF);
    t1 = EntityApplyMovementCallbacks(this, x + step, y - 0x10);
    t2 = EntityApplyMovementCallbacks(this, x + step, y - 0x20);
    t3 = EntityApplyMovementCallbacks(this, x + step, y - 0x30);
    if (Lethal(&t0)) { HitTile(t0); return; }
    if (Lethal(&t1)) { HitTile(t1); return; }
    if (Lethal(&t2)) { HitTile(t2); return; }
    if (Lethal(&t3)) { HitTile(t3); return; }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (dx < 0) x = SnapUpX(x + step);
        else if (dx > 0) x = SnapLeft(this, x + step) - 1;
        xf = 0;
        if (!isShooting && state != (TickFn)&Player::PushWall && state != (TickFn)&Player::PushWallRelease && !(u8)CanMove(flipX)) {
            SetState((TickFn)&Player::PushWall);
            return;
        }
    } else if (dx < 0) carryX = (push << 16) - stepX;
    else carryX = stepX + (push << 16);
    t4 = EntityApplyMovementCallbacks(this, x, y - 7);
    if (t4 == 0x53) { SetState((TickFn)&Player::Elevator); return; }
    if (IsSolid(t4)) { y = GroundY(t4, x, y - 7); return; }
    t4 = EntityApplyMovementCallbacks(this, x, y + 2);
    if (Lethal(&t4)) { HitTile(t4); return; }
    if (IsSolid(t4)) { y = GroundY(t4, x, y + 2); return; }
    if (t4 == 0) {
        t4 = EntityApplyMovementCallbacks(this, x, y + 0x10);
        if (IsSolid(t4)) y = GroundY(t4, x, y + 0x10);
        else SetState((TickFn)&Player::Fall);
    }
}

static inline s16 SnapUp(Entity *e, s16 y) { return Unscale(e->ToWorldY(y) | 0xF, e->scaleY); }
void Player::AirMove() {
    u8 t0, t1, t2, t3;
    u8 landed = 0;
    s32 fy = (y << 16) + yf;
    s32 fx = (x << 16) + xf;
    if (carryX > 0) {
        carryX -= 0x4000;
        if (carryX < 0) carryX = 0;
    } else if (carryX < 0) {
        carryX += 0x4000;
        if (carryX > 0) carryX = 0;
    }
    if (velX > 0) {
        if (carryX < velX) carryX = velX;
    } else if (velX < 0) {
        if (carryX > velX) carryX = velX;
    }
    fx += carryX;
    velX = 0;
    if (drifting) fx += push << 16;
    x = fx >> 16;
    xf = fx;
    t0 = EntityApplyMovementCallbacks(this, x, y);
    if (Lethal(&t0)) { HitTile(t0); return; }
    t1 = EntityApplyMovementCallbacks(this, x, y - 0x10);
    if (Lethal(&t1)) { HitTile(t1); return; }
    t2 = EntityApplyMovementCallbacks(this, x, y - 0x20);
    if (Lethal(&t2)) { HitTile(t2); return; }
    t3 = EntityApplyMovementCallbacks(this, x, y - 0x30);
    if (Lethal(&t3)) { HitTile(t3); return; }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (carryX > 0) {
            carryX = 0;
            x = SnapLeft(this, x) - 1;
            xf = 0;
        } else if (carryX < 0) {
            carryX = 0;
            x = SnapUpX(x);
            xf = 0;
        }
    }
    if (cushion) {
        velY += cushion;
        fy += velY;
        cushion = 0;
    } else if (!drifting) {
        velY += 0x5000;
        if (velY > 0x80000) velY = 0x80000;
        fy += velY;
    } else {
        fy += driftY << 16;
        if (velY > 0) fy += 0xC000;
        else fy += velY;
    }
    y = fy >> 16;
    yf = fy;
    if (velY < 0) {
        u8 head = EntityApplyMovementCallbacks(this, x, y - 0x40);
        if (Lethal(&head)) {
            y = SnapUp(this, y - 0x40) + 0x40;
            HitTile(head);
        } else if (head == 0x65) {
            velY = 0;
            landingTimer = 0;
            bounceLock = 0;
            jumpHold = 0;
            altSpeed = 0;
            Play(FX_KLAY_HIT_HEAD);
            y = SnapUp(this, y - 0x40) + 0x40;
            SetState((TickFn)&Player::Fall);
        }
    } else if (velY > 0) {
        s16 d = 0xC;
        if (flipX) d = -0xC;
        u8 t = EntityApplyMovementCallbacks(this, x, y);
        u8 lethal = Lethal(&t);
        if (t == 0x5B || y > Unscale(g_pGameState->levelBottom, scaleY)) {
            if (!phartHeadTimer) SetState((TickFn)&Player::StartDying);
            else SetState((TickFn)&Player::BackToBody);
            return;
        }
        if (lethal) {
            y = SnapY(y) - 1;
            HitTile(t);
        } else if (t == 0x7D) {
            t = EntityApplyMovementCallbacks(this, x, y - 0x40);
            if (t == 0x7D) {
                x = SnapLeft(this, x) + 8;
                SetState((TickFn)&Player::GrabPole);
            }
        } else {
            u8 caught = 0;
            if (t == 0x65) {
                y = SnapY(y) - 1;
                landed = 1;
            } else {
                s32 on = IsSolid(t) && NearGround(t, x, y, y);
                if (on) {
                    landed = 1;
                    y = GroundY(t, x, y);
                } else {
                    u8 above = EntityApplyMovementCallbacks(this, x, y - 8);
                    s32 on = IsSolid(above) && NearGround(above, x, y - 8, y);
                    if (on) {
                        y = GroundY(above, x, y - 8);
                        landed = 1;
                    }
                }
            }
            if (!landed) {
                t = EntityApplyMovementCallbacks(this, x + d, SnapY(y) - 1);
                Lethal(&t);
                if (t != 0x65) {
                    t = EntityApplyMovementCallbacks(this, x + d, y);
                    lethal = Lethal(&t);
                    if (lethal) {
                        y = SnapY(y) - 1;
                        HitTile(t);
                    } else if (t == 0x65) {
                        x += d;
                        y = SnapY(y) - 1;
                        landed = 1;
                    } else {
                        s32 on = IsSolid(t) && NearGround(t, x + d, y, y);
                        if (on) {
                            x += d;
                            y = GroundY(t, x + d, y);
                            landed = 1;
                        } else {
                            s32 above = EntityApplyMovementCallbacks(this, x + d, y - 8);
                            s32 on = IsSolid(above) && NearGround(above, x + d, y - 8, y);
                            if (on) {
                                x += d;
                                y = GroundY(above, x + d, y - 8);
                                landed = 1;
                            }
                        }
                    }
                }
            }
            if (!landed && !caught) {
                t = EntityApplyMovementCallbacks(this, x + 0x10, y);
                if (t == 0x7D) {
                    t = EntityApplyMovementCallbacks(this, x + 0x10, y - 0x40);
                    if (t == 0x7D) {
                        x = SnapLeft(this, x + 0x10) + 8;
                        SetState((TickFn)&Player::GrabPole);
                    }
                } else {
                    t = EntityApplyMovementCallbacks(this, x - 0x10, y);
                    if (t == 0x7D) {
                        t = EntityApplyMovementCallbacks(this, x - 0x10, y - 0x40);
                        if (t == 0x7D) {
                            x = SnapLeft(this, x - 0x10) + 8;
                            SetState((TickFn)&Player::GrabPole);
                        }
                    }
                }
            }
        }
    }
    if (!landed) {
        s16 d = 0xC;
        if (flipX) d = -0xC;
        Lift *on = (Lift *)HitAtPoint(8, EV_FIND_PLATFORM, 0);
        if (!on) {
            s32 px = ToWorldX(x + d);
            on = (Lift *)g_pGameState->SendAt(px, WorldY(), 8, EV_FIND_PLATFORM, 0, this);
        }
        if (on) {
            s32 speed = on->speed;
            if (scaleX == 0x8000) speed <<= 1;
            Rect b;
            on->GetScreenBox(&b);
            b.l = Unscale(b.l, scaleX);
            b.r = Unscale(b.r, scaleX);
            b.t = Unscale(b.t, scaleY);
            b.b = Unscale(b.b, scaleY);
            if (velY - speed > 0 && y - b.t < 0xD - (speed >> 16)
                && ((x >= b.l && x <= b.r) || (x + d >= b.l && x + d <= b.r))) {
                if (x < b.l || x > b.r) x += d;
                y = b.t - 1;
                plat = on;
                s32 v = velY;
                if (scaleX == 0x8000) v >>= 1;
                plat->Send(EV_RIDER_ON, v, this);
                offX = x - Unscale(plat->WorldX(), scaleX);
                offY = y - Unscale(plat->WorldY(), scaleY);
                landed = 1;
            }
        }
    }
    if (landed) {
        if (timer13C && (pInput->held & jumpButton)) {
            ShowDust(1);
            if (isShooting) SetState((TickFn)&Player::ContinueShootJumping);
            else SetState((TickFn)&Player::LandFromRide);
        } else if (pInput->held & 0x2000) {
            ShowDust(1);
            flipX = 0;
            if (isShooting) SetState((TickFn)&Player::ContinueShootRunning);
            else SetState((TickFn)&Player::Run);
        } else if (pInput->held & 0x8000) {
            ShowDust(1);
            flipX = 1;
            if (isShooting) SetState((TickFn)&Player::ContinueShootRunning);
            else SetState((TickFn)&Player::Run);
        } else if (isShooting) {
            ShowDust(1);
            SetState((TickFn)&Player::ContinueShootStandingFromAir);
        } else {
            ShowDust(0);
            SetState((TickFn)&Player::Land);
        }
    } else if (velY > 0) {
        s16 d = 0x10;
        if (flipX) d = -0x10;
        u8 mid = EntityApplyMovementCallbacks(this, x + d, y);
        u8 low = EntityApplyMovementCallbacks(this, x + d, y + 0x10);
        u8 high = EntityApplyMovementCallbacks(this, x + d, y - 0xF);
        s32 edge = ((IsSolid(low) || low == 0x65) && !(IsSolid(mid) || mid == 0x65)) || ((IsSolid(mid) || mid == 0x65) && !(IsSolid(high) || high == 0x65));
        if (edge) g_pGameState->bouncing = 0;
    }
}
