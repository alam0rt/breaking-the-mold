/*
 * Player per-frame callbacks for standing on, walking on and riding a platform.
 * Built with cc1plus and included into playst.c (see tools/cxx_functions.py).
 *
 * The constants below are the compiler's pooled &Player::X literals, which
 * still live in the .sdata of player.c / playst.c:
 * @const PlayerStateInit_Fall     D_800A5D30
 * @const PlayerStateInit_PushWall D_800A5E20
 */
#include "entity.hh"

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
                if (!e->isShooting && e->nextState != (TickFn)&Player::PushWall) EntitySetState(e, (TickFn)&Player::PushWall);
            }
            e->carryX = 0;
        } else {
            e->x = SnapLeft(e, e->x + step) - 1;
            e->xf = 0;
            e->offX = e->x - (e->plat->ToWorldX(e->plat->x) << 16) / e->scaleX;
            if (dx > 0) {
                if (!e->isShooting && e->nextState != (TickFn)&Player::PushWall) EntitySetState(e, (TickFn)&Player::PushWall);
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
