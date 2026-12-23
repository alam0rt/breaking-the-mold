/*
 * The camera: follows the player with a little inertia.
 */
#include "player.hh"
#include "screen.hh"

extern "C" {
extern s16 shakeOffsets[] asm("D_8009B038");                    /* shake, by frames left */
extern s32 slowSpeeds[18] asm("D_8009B074"), fallingSpeeds[18] asm("D_8009B0BC"), movingSpeeds[18] asm("D_8009B104"); /* speed by distance */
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
SPEED_CURVE(Slow, slowSpeeds)
SPEED_CURVE(Falling, fallingSpeeds)
SPEED_CURVE(Moving, movingSpeeds)

void GameState::MoveCamera() {
    if (!player || camFrozen) return;
    s16 ahead = lookAhead;
    if (player->flipX == 1) ahead = -ahead;
    if (lookBehind) ahead = -ahead;
    s16 down = camLow ? 0x60 : 0;
    s16 toX = look.x + (lead.x + (player->WorldX() + (s16)(ahead - 0xA0)));
    s16 toY = look.y + (lead.y + (player->WorldY() + (s16)(down - 0x78)));
    s16 movedY = player->WorldY() - lastSeen.y;
    s16 movedX = player->WorldX() - lastSeen.x;
    toY += movedY;
    toX += movedX;
    if (limitLeft && toX < 0) toX = 0;
    if (limitRight) {
        if (toX > levelRight - SCREEN->w) toX = levelRight - SCREEN->w;
        if (toX < 0) toX = 0;
    }
    if (limitTop && toY < 5) toY = 5;
    if (limitBottom) {
        if (toY > levelBottom - SCREEN->h - 5) toY = levelBottom - SCREEN->h - 5;
        if (toY < 0) toY = 0;
    }
    Rect near;
    near.l = camX - 50;
    near.t = camY - 0x66;
    near.r = camX + 50;
    near.b = camY + 0x10;

    s16 dx = toX - camX;
    if (dx == 0) camVelX = 0;
    else {
        s32 want;
        if (movedX) want = MovingSigned(dx);
        else want = SlowSigned(dx);
        if (camVelX < want) {
            if (camVelX < 0) camVelX += 0x8000;
            else camVelX += 0x10000;
            if (camVelX > want) camVelX = want;
        } else if (camVelX > want) {
            if (camVelX > 0) camVelX -= 0x8000;
            else camVelX -= 0x10000;
            if (camVelX < want) camVelX = want;
        }
    }

    s16 dy = toY - camY;
    if (dy == 0) camVelY = 0;
    else if (bouncing && toY >= near.t && toY <= near.b) {
        if (camVelY > 0) camVelY = camVelY + (movedY < 0 ? -0x10000 : -0x8000);
        else if (camVelY < 0) camVelY = camVelY + (movedY > 0 ? 0x10000 : 0x8000);
    } else {
        s32 want;
        if (dy > 0) {
            if (movedY) want = Falling(dy);
            else want = Slow(dy);
        } else {
            if (movedY) want = MovingSigned(dy);
            else want = SlowSigned(dy);
        }
        if (camVelY < want) {
            if (camVelY < 0) camVelY += 0x8000;
            else camVelY += 0x10000;
            if (camVelY > want) camVelY = want;
        } else if (camVelY > want) {
            /* Both alike, unlike the other three: probably a slip in the original. */
            if (camVelY > 0) camVelY -= 0x10000;
            else camVelY -= 0x10000;
            if (camVelY < want) camVelY = want;
        }
    }

    s32 px = (camX << 16) + camSubX;
    s32 py = (camY << 16) + camSubY;
    px += camVelX;
    py += camVelY;
    camX = px >> 16;
    camY = py >> 16;
    camSubX = px;
    camSubY = py;
    if (limitLeft && camX < 0) camX = 0;
    if (limitRight) {
        if (camX > levelRight - SCREEN->w) camX = levelRight - SCREEN->w;
        if (camX < 0) camX = 0;
    }
    if (limitTop && camY < 5) camY = 5;
    if (limitBottom) {
        if (camY > levelBottom - SCREEN->h - 5) camY = levelBottom - SCREEN->h - 5;
        if (camY < 0) camY = 0;
    }
    camY += shakeOffsets[shake];
    lastSeen.x = player->WorldX();
    lastSeen.y = player->WorldY();
}

/* Put the camera straight on the player, with an offset. */
void GameState::PlaceCamera(s16 dx, s16 dy) {
    if (camFrozen) return;
    s16 ahead = lookAhead;
    if (player->flipX == 1) ahead = -ahead;
    if (lookBehind) ahead = -ahead;
    s16 down = camLow ? 0x60 : 0;
    s16 x = dx + (look.x + (lead.x + (player->WorldX() + (s16)(ahead - 0xA0))));
    s16 y = dy + (look.y + (lead.y + (player->WorldY() + (s16)(down - 0x78))));
    camX = x;
    camY = y;
    if (limitLeft && camX < 0) camX = 0;
    if (limitRight) {
        if (camX > levelRight - SCREEN->w) camX = levelRight - SCREEN->w;
        if (camX < 0) camX = 0;
    }
    if (limitTop && camY < 5) camY = 5;
    if (limitBottom) {
        if (camY > levelBottom - SCREEN->h - 5) camY = levelBottom - SCREEN->h - 5;
        if (camY < 0) camY = 0;
    }
    camY += shakeOffsets[shake];
    lastSeen.x = player->WorldX();
    lastSeen.y = player->WorldY();
}

/* The curves as GameState methods; nothing calls these copies. */
s32 GameState::SlowSpeed(s16 distance) { return SlowSigned(distance); }
s32 GameState::FallSpeed(s16 distance) { return FallingSigned(distance); }
s32 GameState::MoveSpeed(s16 distance) { return MovingSigned(distance); }
