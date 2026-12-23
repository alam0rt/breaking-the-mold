/*
 * The camera: follows the player with a little inertia.
 */
#include "game.hh"

struct ScreenSize { s16 w, h; };
#define SCREEN ((ScreenSize *)g_pBlbHeapBase)
extern "C" {
extern s16 D_8009B038[];                    /* shake, by frames left */
extern s32 D_8009B074[18], D_8009B0BC[18], D_8009B104[18]; /* speed by distance */
}

/* The two halves of each curve: how fast to go for a distance left. */
#define SPEED_CURVE(name, table) \
static inline s32 name(s16 distance) { \
    s32 speed; \
    if (distance < 0x90) speed = table[((u16)distance >> 3) & 0x1F]; \
    else speed = 0xA0000; \
    return speed; \
} \
static inline s32 name##Signed(s16 distance) { \
    u8 back = 0; \
    if (distance < 0) { \
        back = 1; \
        distance = -distance; \
    } \
    s32 speed = name(distance); \
    if (back) speed = -speed; \
    return speed; \
}
SPEED_CURVE(Slow, D_8009B074)
SPEED_CURVE(Falling, D_8009B0BC)
SPEED_CURVE(Moving, D_8009B104)

extern "C" void UpdateCameraPositionSmooth(GameState *gs) {
    if (!gs->player || gs->camFrozen) return;
    s16 ahead = gs->lookAhead;
    if (gs->player->flipX == 1) ahead = -ahead;
    if (gs->lookBehind) ahead = -ahead;
    s16 down = gs->camLow ? 0x60 : 0;
    s16 toX = gs->look.x + (gs->lead.x + (gs->player->WorldX() + (s16)(ahead - 0xA0)));
    s16 toY = gs->look.y + (gs->lead.y + (gs->player->WorldY() + (s16)(down - 0x78)));
    s16 movedY = gs->player->WorldY() - gs->lastSeen.y;
    s16 movedX = gs->player->WorldX() - gs->lastSeen.x;
    toY += movedY;
    toX += movedX;
    if (gs->limitLeft && toX < 0) toX = 0;
    if (gs->limitRight) {
        if (toX > gs->levelRight - SCREEN->w) toX = gs->levelRight - SCREEN->w;
        if (toX < 0) toX = 0;
    }
    if (gs->limitTop && toY < 5) toY = 5;
    if (gs->limitBottom) {
        if (toY > gs->levelBottom - SCREEN->h - 5) toY = gs->levelBottom - SCREEN->h - 5;
        if (toY < 0) toY = 0;
    }
    Rect near;
    near.l = gs->camX - 50;
    near.t = gs->camY - 0x66;
    near.r = gs->camX + 50;
    near.b = gs->camY + 0x10;

    s16 dx = toX - gs->camX;
    if (dx == 0) gs->camVelX = 0;
    else {
        s32 want;
        if (movedX) want = MovingSigned(dx);
        else want = SlowSigned(dx);
        if (gs->camVelX < want) {
            if (gs->camVelX < 0) gs->camVelX += 0x8000;
            else gs->camVelX += 0x10000;
            if (gs->camVelX > want) gs->camVelX = want;
        } else if (gs->camVelX > want) {
            if (gs->camVelX > 0) gs->camVelX -= 0x8000;
            else gs->camVelX -= 0x10000;
            if (gs->camVelX < want) gs->camVelX = want;
        }
    }

    s16 dy = toY - gs->camY;
    if (dy == 0) gs->camVelY = 0;
    else if (gs->bouncing && toY >= near.t && toY <= near.b) {
        if (gs->camVelY > 0) gs->camVelY = gs->camVelY + (movedY < 0 ? -0x10000 : -0x8000);
        else if (gs->camVelY < 0) gs->camVelY = gs->camVelY + (movedY > 0 ? 0x10000 : 0x8000);
    } else {
        s32 want;
        if (dy > 0) {
            if (movedY) want = Falling(dy);
            else want = Slow(dy);
        } else {
            if (movedY) want = MovingSigned(dy);
            else want = SlowSigned(dy);
        }
        if (gs->camVelY < want) {
            if (gs->camVelY < 0) gs->camVelY += 0x8000;
            else gs->camVelY += 0x10000;
            if (gs->camVelY > want) gs->camVelY = want;
        } else if (gs->camVelY > want) {
            /* Both alike, unlike the other three: probably a slip in the original. */
            if (gs->camVelY > 0) gs->camVelY -= 0x10000;
            else gs->camVelY -= 0x10000;
            if (gs->camVelY < want) gs->camVelY = want;
        }
    }

    s32 px = (gs->camX << 16) + gs->camSubX;
    s32 py = (gs->camY << 16) + gs->camSubY;
    px += gs->camVelX;
    py += gs->camVelY;
    gs->camX = px >> 16;
    gs->camY = py >> 16;
    gs->camSubX = px;
    gs->camSubY = py;
    if (gs->limitLeft && gs->camX < 0) gs->camX = 0;
    if (gs->limitRight) {
        if (gs->camX > gs->levelRight - SCREEN->w) gs->camX = gs->levelRight - SCREEN->w;
        if (gs->camX < 0) gs->camX = 0;
    }
    if (gs->limitTop && gs->camY < 5) gs->camY = 5;
    if (gs->limitBottom) {
        if (gs->camY > gs->levelBottom - SCREEN->h - 5) gs->camY = gs->levelBottom - SCREEN->h - 5;
        if (gs->camY < 0) gs->camY = 0;
    }
    gs->camY += D_8009B038[gs->shake];
    gs->lastSeen.x = gs->player->WorldX();
    gs->lastSeen.y = gs->player->WorldY();
}

/* Put the camera straight on the player, with an offset. */
extern "C" void SetCameraPositionDirect(GameState *gs, s16 dx, s16 dy) {
    if (gs->camFrozen) return;
    s16 ahead = gs->lookAhead;
    if (gs->player->flipX == 1) ahead = -ahead;
    if (gs->lookBehind) ahead = -ahead;
    s16 down = gs->camLow ? 0x60 : 0;
    s16 x = dx + (gs->look.x + (gs->lead.x + (gs->player->WorldX() + (s16)(ahead - 0xA0))));
    s16 y = dy + (gs->look.y + (gs->lead.y + (gs->player->WorldY() + (s16)(down - 0x78))));
    gs->camX = x;
    gs->camY = y;
    if (gs->limitLeft && gs->camX < 0) gs->camX = 0;
    if (gs->limitRight) {
        if (gs->camX > gs->levelRight - SCREEN->w) gs->camX = gs->levelRight - SCREEN->w;
        if (gs->camX < 0) gs->camX = 0;
    }
    if (gs->limitTop && gs->camY < 5) gs->camY = 5;
    if (gs->limitBottom) {
        if (gs->camY > gs->levelBottom - SCREEN->h - 5) gs->camY = gs->levelBottom - SCREEN->h - 5;
        if (gs->camY < 0) gs->camY = 0;
    }
    gs->camY += D_8009B038[gs->shake];
    gs->lastSeen.x = gs->player->WorldX();
    gs->lastSeen.y = gs->player->WorldY();
}

/* The curves as GameState methods; nothing calls these copies. */
extern "C" {
s32 GetCameraSpeedSlow(GameState *gs, s16 distance) { return SlowSigned(distance); }
s32 GetCameraSpeedFalling(GameState *gs, s16 distance) { return FallingSigned(distance); }
s32 GetCameraSpeedMoving(GameState *gs, s16 distance) { return MovingSigned(distance); }
}
