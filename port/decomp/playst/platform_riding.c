/* =============================================================================
 * platform_riding.c  --  PC port bodies for the three platform callbacks
 *   PlayerCallback_RidingPlatformPhysics  0x80061934  standing on a platform
 *   PlayerCallback_WalkingOnPlatform      0x80062AD4  walking on a platform
 *   PlayerCallback_IdleOnPlatform         0x80064008  jumping off a platform
 * =============================================================================
 * The byte-matching source is src/cxx/player_platform.cc (C++, cc1plus). It
 * cannot be compiled for the host because gcc 2.7.2's pointer-to-member layout
 * differs from the host ABI, so these are the same bodies in C. Keep the two in
 * step.
 * ========================================================================== */
#include "common.h"
#include "globals.h"
#include <stdint.h>

extern u8   EntityApplyMovementCallbacks(void *e, s16 x, s16 y);
extern s16  TransformXCoord(Entity *e, s16 x);
extern s16  TransformYCoord(Entity *e, s16 y);
extern s16  TransformXCoordWithScaleSnapped(void *e, s16 x);
extern void PlayerProcessBounceCollision(void *e, u8 tile);
extern void GetEntityScreenBounds(Entity *e, s16 *out);
extern void EntitySetState(void *e, u32 marker, u32 fn);
extern void PlayerStateInit_PushWall(void);

extern u32 D_800A5D30 asm("D_800A5D30");  /* &Player::Fall */
extern u32 D_800A5D34 asm("D_800A5D34");
extern u32 D_800A5E20 asm("D_800A5E20");  /* &Player::PushWall */
extern u32 D_800A5E24 asm("D_800A5E24");

#define WALL 0x65

static s16 unscale(s16 v, s32 scale) {
    return (s16)((s32)((u32)(s32)v << 16) / scale);
}

/* Lethal tiles count as a wall while invincible. */
static int lethal(PlayerEntity *p, u8 *tile) {
    u8 t = *tile;
    if ((u8)(t + 0x4B) < 3 || t == 0xC9 || t == 0xCB || (u8)(t + 0x23) < 3) {
        if (p->invincibilityTimer != 0) {
            *tile = WALL;
            return 0;
        }
        return 1;
    }
    return 0;
}

/* Distance from the player to where the platform now holds them. */
static void platform_delta(PlayerEntity *p, s16 *dx, s16 *dy) {
    Entity *e = (Entity *)p;
    Entity *plat = p->interactEntity;
    s16 x, y;
    if (e->scalePowerupX != 0xC000) {
        x = unscale(TransformXCoord(plat, plat->worldX), e->scalePowerupX) + p->platformOffsetX;
        y = unscale(TransformYCoord(plat, plat->worldY), e->scalePowerupY) + p->platformOffsetY;
    } else {
        x = unscale(TransformXCoord(plat, plat->worldX) + TransformXCoord(e, p->platformOffsetX),
                    e->scalePowerupX);
        if ((x & 3) == 1 || (x & 3) == 2) x++;
        y = unscale(TransformYCoord(plat, plat->worldY) + TransformYCoord(e, p->platformOffsetY),
                    e->scalePowerupY);
        if ((y & 3) == 1 || (y & 3) == 2) y++;
    }
    *dx = x - e->worldX;
    *dy = y - e->worldY;
}

/* Probe the body column at x. Returns 1 if a lethal tile ended the update. */
static int probe_column(PlayerEntity *p, s16 step, int skipUpper, int *wall) {
    Entity *e = (Entity *)p;
    int i;
    *wall = 0;
    for (i = 0; i < 4; i++) {
        u8 t;
        if (i == 2 && skipUpper) break;
        t = EntityApplyMovementCallbacks(e, e->worldX + step, e->worldY - i * 0x10);
        if (lethal(p, &t)) {
            PlayerProcessBounceCollision(p, t);
            return 1;
        }
        if (t == WALL) *wall = 1;
    }
    return 0;
}

static void reattach_x(PlayerEntity *p) {
    Entity *e = (Entity *)p;
    Entity *plat = p->interactEntity;
    e->velocityX = 0;
    p->platformOffsetX = e->worldX - unscale(TransformXCoord(plat, plat->worldX), e->scalePowerupX);
}

/* Snap against a wall on the right / on the left of x. */
static void snap_left_of_wall(PlayerEntity *p, s16 x) {
    Entity *e = (Entity *)p;
    e->worldX = unscale(TransformXCoord(e, x) & ~0xF, e->scalePowerupX) - 1;
    reattach_x(p);
}

static void snap_right_of_wall(PlayerEntity *p, s16 x) {
    Entity *e = (Entity *)p;
    e->worldX = TransformXCoordWithScaleSnapped(e, x);
    reattach_x(p);
}

/* Idle / riding: only the platform moves the player. */
static int ride_x(PlayerEntity *p, s16 dx) {
    Entity *e = (Entity *)p;
    int wall;
    if (probe_column(p, 0, e->hitboxHeight < 0x18, &wall)) return 1;
    if (wall) {
        if (dx > 0) snap_left_of_wall(p, e->worldX);
        else if (dx < 0) snap_right_of_wall(p, e->worldX);
    }
    return 0;
}

/* Move by dy; when rising, check the head. */
static int ride_y(PlayerEntity *p, s16 dy, s16 headOffset) {
    Entity *e = (Entity *)p;
    e->worldY += dy;
    if (dy < 0) {
        u8 t = EntityApplyMovementCallbacks(e, e->worldX, e->worldY + headOffset);
        if (lethal(p, &t)) {
            e->worldY += 0xE;
            PlayerProcessBounceCollision(p, t);
            return 1;
        }
    }
    return 0;
}

static s16 head_offset(Entity *e) {
    return e->hitboxHeight < 0x18 ? 0x18 : -0x40;
}

static void platform_bounds(PlayerEntity *p, s16 *left, s16 *right) {
    Entity *e = (Entity *)p;
    s16 rc[4];
    GetEntityScreenBounds(p->interactEntity, rc);
    *left = unscale(rc[0], e->scalePowerupX);
    *right = unscale(rc[2], e->scalePowerupX);
}

void PlayerCallback_RidingPlatformPhysics(PlayerEntity *p) {
    Entity *e = (Entity *)p;
    s16 dx, dy, left, right;

    platform_delta(p, &dx, &dy);
    p->velocityY_fixed = (s32)((u32)(s32)dy << 16);
    p->carryMotionX = (s32)((u32)(s32)dx << 16);
    e->worldX += dx;
    if (ride_x(p, dx)) return;
    if (ride_y(p, dy, head_offset(e))) return;

    platform_bounds(p, &left, &right);
    if (e->worldX < left || e->worldX > right) {
        s32 ahead = e->worldX + (e->facing ? -0xC : 0xC);
        if (ahead < left || ahead > right) {
            EntitySetState(e, D_800A5D30, D_800A5D34);
        }
    }
}

void PlayerCallback_WalkingOnPlatform(PlayerEntity *p) {
    Entity *e = (Entity *)p;
    SpriteEntity *s = (SpriteEntity *)p;
    s16 dx, dy, step, left, right;
    s16 oldX = e->worldX;
    s32 fx = (s32)((u32)(s32)e->worldX << 16) + (u16)e->velocityX;
    s32 fy = (s32)((u32)(s32)e->worldY << 16) + (u16)e->velocityY;
    int wall;

    fx += e->facing ? -s->frameMotionX : s->frameMotionX;
    fy += e->flipY ? -s->frameMotionY : s->frameMotionY;
    e->worldX = fx >> 16;
    e->velocityX = fx;
    e->worldY = fy >> 16;
    e->velocityY = fy;

    platform_delta(p, &dx, &dy);
    p->velocityY_fixed = (s32)((u32)(s32)dy << 16);
    p->platformOffsetX += e->worldX - oldX;
    e->worldX += dx;
    p->carryMotionX = (s32)((u32)(s32)dx << 16) + (e->facing ? -s->frameMotionX : s->frameMotionX);
    step = e->facing ? -1 : 1;

    if (probe_column(p, step, 0, &wall)) return;
    if (wall) {
        int intoWall;
        if (e->facing) {
            snap_right_of_wall(p, e->worldX + step);
            intoWall = dx < 0;
        } else {
            snap_left_of_wall(p, e->worldX + step);
            intoWall = dx > 0;
        }
        if (intoWall && p->isShooting == 0 &&
            ((s16)(s->activeStateMarker >> 16) != -1 ||
             s->activeStateCallback != (void *)PlayerStateInit_PushWall)) {
            EntitySetState(e, D_800A5E20, D_800A5E24);
        }
        p->carryMotionX = 0;
    }
    if (ride_y(p, dy, -0x40)) return;

    platform_bounds(p, &left, &right);
    if (e->worldX < left || e->worldX > right) {
        e->worldY += 0xE;
        EntitySetState(e, D_800A5D30, D_800A5D34);
    }
}

void PlayerCallback_IdleOnPlatform(PlayerEntity *p) {
    Entity *e = (Entity *)p;
    s16 dx, dy;
    s16 oldX = e->worldX;
    s32 fx = (s32)((u32)(s32)e->worldX << 16) + (u16)e->velocityX + p->carryMotionX;

    e->worldX = fx >> 16;
    e->velocityX = fx;
    platform_delta(p, &dx, &dy);
    p->velocityY_fixed = (s32)((u32)(s32)dy << 16);
    p->platformOffsetX += e->worldX - oldX;
    e->worldX += dx;
    if (ride_x(p, dx)) return;
    ride_y(p, dy, head_offset(e));
}
