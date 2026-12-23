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

void Player::RidePlatform() {
    u8 t0, t1, t2, t3, t4;
    s16 dx, dy;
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
    carryX = dx << 16;
    x += dx;
    t0 = EntityApplyMovementCallbacks(this, x, y);
    if (Lethal(&t0)) { HitTile(t0); return; }
    t1 = EntityApplyMovementCallbacks(this, x, y - 0x10);
    if (Lethal(&t1)) { HitTile(t1); return; }
    if (by1 < 0x18) {
        t2 = 0;
        t3 = 0;
    } else {
        t2 = EntityApplyMovementCallbacks(this, x, y - 0x20);
        if (Lethal(&t2)) { HitTile(t2); return; }
        t3 = EntityApplyMovementCallbacks(this, x, y - 0x30);
        if (Lethal(&t3)) { HitTile(t3); return; }
    }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (dx > 0) {
            x = SnapLeft(this, x) - 1;
            xf = 0;
            offX = x - (plat->ToWorldX(plat->x) << 16) / scaleX;
        } else if (dx < 0) {
            x = SnapUpX(x);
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
            HitTile(t4);
            return;
        }
    }
    Rect rc;
    plat->GetScreenBox(&rc);
    rc.l = (rc.l << 16) / scaleX;
    rc.r = (rc.r << 16) / scaleX;
    rc.t = (rc.t << 16) / scaleY;
    rc.b = (rc.b << 16) / scaleY;
    if (x < rc.l || x > rc.r) {
        s16 d = 0xC;
        if (flipX) d = -0xC;
        if (x + d < rc.l || x + d > rc.r) SetState((TickFn)&Player::Fall);
    }
}

void Player::WalkOnPlatform() {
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
    if (Lethal(&t0)) { HitTile(t0); return; }
    t1 = EntityApplyMovementCallbacks(this, x + step, y - 0x10);
    if (Lethal(&t1)) { HitTile(t1); return; }
    t2 = EntityApplyMovementCallbacks(this, x + step, y - 0x20);
    if (Lethal(&t2)) { HitTile(t2); return; }
    t3 = EntityApplyMovementCallbacks(this, x + step, y - 0x30);
    if (Lethal(&t3)) { HitTile(t3); return; }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (flipX) {
            x = SnapUpX(x + step);
            xf = 0;
            offX = x - (plat->ToWorldX(plat->x) << 16) / scaleX;
            if (dx < 0) {
                if (!isShooting && state != (TickFn)&Player::PushWall) SetState((TickFn)&Player::PushWall);
            }
            carryX = 0;
        } else {
            x = SnapLeft(this, x + step) - 1;
            xf = 0;
            offX = x - (plat->ToWorldX(plat->x) << 16) / scaleX;
            if (dx > 0) {
                if (!isShooting && state != (TickFn)&Player::PushWall) SetState((TickFn)&Player::PushWall);
            }
            carryX = 0;
        }
    }
    y += dy;
    if (dy < 0) {
        t4 = EntityApplyMovementCallbacks(this, x, y - 0x40);
        if (Lethal(&t4)) {
            y += 0xE;
            HitTile(t4);
            return;
        }
    }
    Rect rc;
    plat->GetScreenBox(&rc);
    rc.l = (rc.l << 16) / scaleX;
    rc.r = (rc.r << 16) / scaleX;
    rc.t = (rc.t << 16) / scaleY;
    rc.b = (rc.b << 16) / scaleY;
    if (x < rc.l || x > rc.r) {
        y += 0xE;
        SetState((TickFn)&Player::Fall);
    }
}

void Player::StandOnPlatform() {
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
    if (Lethal(&t0)) { HitTile(t0); return; }
    t1 = EntityApplyMovementCallbacks(this, x, y - 0x10);
    if (Lethal(&t1)) { HitTile(t1); return; }
    if (by1 < 0x18) {
        t2 = 0;
        t3 = 0;
    } else {
        t2 = EntityApplyMovementCallbacks(this, x, y - 0x20);
        if (Lethal(&t2)) { HitTile(t2); return; }
        t3 = EntityApplyMovementCallbacks(this, x, y - 0x30);
        if (Lethal(&t3)) { HitTile(t3); return; }
    }
    if (t0 == 0x65 || t1 == 0x65 || t2 == 0x65 || t3 == 0x65) {
        if (dx > 0) {
            x = SnapLeft(this, x) - 1;
            xf = 0;
            offX = x - (plat->ToWorldX(plat->x) << 16) / scaleX;
        } else if (dx < 0) {
            x = SnapUpX(x);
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
            HitTile(t4);
        }
    }
}

extern "C" void StopCDStreaming();

void Player::IdleTick() {
    if (--fidgetLong == 0) {
        fidgetLong = (rand() & 0x100) + 0x200;
        SetState((TickFn)&Player::RandomIdle);
    } else if (--fidgetShort == 0) {
        fidgetShort = (rand() & 0x7F) + 0x30;
        SetState((TickFn)&Player::IdleLookAround);
    }
    Tick();
}

void Player::HideAndBounce() {
    g_pGameState->bouncing = 1;
    SetTick((TickFn)&Player::Update);
    SetEvent((EventFn)&Player::OnZoneTrigger);
    SetInput(0);
    SetRender(0);
    SetLastFrame(frame);
    SetLoops(0);
    ctx->visible = 0;
    SetOnExit((TickFn)&Player::ClearBounceFlag);
}

void Player::LeaveLevel() {
    levelExit = 1;
    StopCDStreaming();
    if (halo) {
        halo->done = 1;
        halo = 0;
    }
    invuln = 0;
    carryX = 0;
    velY = 0;
    SetTick((TickFn)&Player::Update);
    SetEvent(0);
    SetInput(0);
    SetRender(0);
    SetLastFrame(frame);
    SetLoops(0);
    ctx->visible = 0;
}

void Player::StickToGround() {
    u8 tile = EntityApplyMovementCallbacks(this, x, y - 7);
    if (IsSolid(tile)) {
        y = GroundY(tile, x, y - 7);
    } else {
        tile = EntityApplyMovementCallbacks(this, x, y + 2);
        if (IsSolid(tile)) y = GroundY(tile, x, y + 2);
    }
}

void Player::KillAllEnemies() {
    for (SolidNode *n = g_pGameState->solids;; n = n->next) {
        if (!n) break;
        if (n->item->mask & 4) n->item->Send(EV_SHOT, 0, this);
    }
    g_pPlayerState->universeEnemas--;
    g_pGameState->freezeWorld = 0;
    if (!invuln) invuln = 1;
}



void Player::Shoot() {
    Point pos;
    pos.x = x + 0x14;
    if (flipX) pos.x = x - 0x14;
    pos.y = y + shotY;
    if (fireHeads) g_pGameState->Add(new Shot(pos.x, pos.y, flipX, scaleX, SPR_KLAY_EXPLODE_HEAD));
    else g_pGameState->Add(new Shot(pos.x, pos.y, flipX, scaleX, SPR_PROJECTILE_NORMAL_BALL));
    g_pPlayerState->bullets--;
}

void Player::ShowDust(u8 sound) {
    if (sound) Play(FX_KLAY_LAND);
    if (g_pGameState->level.Dust()) {
        Point pos; pos.x = x; pos.y = y;
        Particle *q = new Particle(SPR_FX_CLOUD_PUFF, pos, flipX, scaleX, 0x3D4, 0);
        q->ctx->SetBlend(1);
        g_pGameState->Add(q);
    }
}

void Player::ShowAttached(u32 sprite) {
    Point pos; pos.x = x; pos.y = y + attachedYOff;
    attached = new Particle(sprite, pos, flipX, scaleX, 0x3E9, 0);
    ((Particle *)attached)->owner = this;
    attached->ctx->SetColour(rgb[0], rgb[1], rgb[2]);
    if (phartHeadTimer) attached->ctx->ghost = 1; else attached->ctx->ghost = 0;
    g_pGameState->Add(attached);
}

void Player::BounceJump() {
    g_pGameState->bouncing = 1;
    SetHandlers((TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEvent, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_JUMP_NORMAL, 1); SetLoops(1);
    SetLoopByCue(0x1084280); SetLastByCue(0x2421405);
    SetOnExit((TickFn)&Player::ClearBounceFlag);
}

void Player::ShootJumping() {
    g_pGameState->bouncing = 1; shotY = -0x27; isShooting = 1; shotQueued = 0;
    SetHandlers((TickFn)&Player::CooldownTick, (EventFn)&Player::OnShootJumping, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_SHOOT_JUMPING, 1);
    SetQueued((TickFn)&Player::Bounce);
    SetOnExit((TickFn)&Player::StopBouncingAndShooting);
}

void Player::Jump() {
    g_pGameState->bouncing = 1;
    if (*(u16 *)pInput & runButton) maxVel = 0x38000; else maxVel = 0x28000;
    landingTimer = 0; bounceLock = 0; jumpHold = 0; altSpeed = 0; velX = 0; cushion = 0; timer13C = 0;
    SetHandlers((TickFn)&Player::CooldownTick, (EventFn)&Player::OnBounce, (TickFn)&Player::AirInput, (TickFn)(plat ? &Player::StandOnPlatform : &Player::WalkMove));
    SetSprite(SPR_KLAY_JUMP_NORMAL, 1);
    if (spriteId == SPR_KLAY_LAND_FROM_FALL || spriteId == SPR_KLAY_LAND_NORMAL) SetFrame(1);
    SetQueued((TickFn)&Player::Bounce);
    SetOnExit((TickFn)&Player::ClearBounceFlag);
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

inline void MuzzleFlash(Player *p) {
    Point pos;
    pos.x = p->x + 0x14;
    if (p->flipX) pos.x = p->x - 0x14;
    pos.y = p->y + p->shotY;
    g_pGameState->Add(new Particle(SPR_FX_SHOOT_NORMAL, pos, p->flipX, p->scaleX, 0x3D4, 0));
}

void Player::ShowMuzzleFlash() {
    MuzzleFlash(this);
}

s32 Player::OnShoot(u16 ev, s32 arg, Entity *from) {
    s32 r = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    if (ev == EV_ANIM_CUE) switch ((u32)arg) {
        case 0x2809A510:
            Shoot();
            break;
        case 0x382C92C1:
            MuzzleFlash(this);
            break;
        case 0x221017CA:
            if (shotQueued) {
            SetFrameByCue(0x2809A510);
            shotQueued = 0;
        } else isShooting = 0;
            break;
    }
    return r;
}

void Player::RunStop() {
    SetHandlers((TickFn)&Player::Tick, (EventFn)&Player::OnEventClip, (TickFn)&Player::IdleInput, (TickFn)(plat ? &Player::WalkOnPlatform : &Player::GroundMove));
    SetSprite(SPR_KLAY_RUN_STOP, 1);
    SetQueued((TickFn)&Player::Idle);
}

void Player::Shrink() {
    x = WorldX();
    y = WorldY();
    RescaleX(0x8000);
    RescaleY(0x8000);
    g_pPlayerState->small = 1;
}
void Player::Unshrink() {
    x = WorldX();
    y = WorldY();
    RescaleX(0x10000);
    RescaleY(0x10000);
    g_pPlayerState->small = 0;
}
