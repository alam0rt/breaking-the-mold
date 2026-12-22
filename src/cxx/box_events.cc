/*
 * Sending an event to whatever a box touches.
 */
#include "game.hh"
extern "C" u8 CheckBoxOverlap(Entity *e, Point from, Point to);
extern "C" u8 CheckPointInBox(Entity *e, s16 x, s16 y);
extern "C" {

/* The first one touched answers. Mask 2 means the player alone. */
s32 DispatchEventToCollidingEntity(GameState *gs, Point a, Point b, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && gs->subject) {
        if (CheckBoxOverlap(gs->subject, a, b)) return gs->subject->Send(ev, arg, from);
        return 0;
    }
    for (ListNode *n = gs->updateList; n; n = n->next) {
        Entity *e = n->entity;
        s32 hit = 0;
        if (e != from && (e->mask & mask)) hit = CheckBoxOverlap(e, a, b) != 0;
        if (hit) return e->Send(ev, arg, from);
    }
    return 0;
}
/* Everything touched is told. */
void BroadcastBoxCollision(GameState *gs, Point a, Point b, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && gs->subject) {
        if (CheckBoxOverlap(gs->subject, a, b)) gs->subject->Send(ev, arg, from);
        return;
    }
    for (ListNode *n = gs->updateList; n; n = n->next) {
        Entity *e = n->entity;
        s32 hit = 0;
        if (e != from && (e->mask & mask)) hit = CheckBoxOverlap(e, a, b) != 0;
        if (hit) e->Send(ev, arg, from);
    }
}
/* The same for a point. Mask 2 means the player alone. */
s32 CheckPointCollisionAndNotify(GameState *gs, s16 x, s16 y, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && gs->subject) {
        if (CheckPointInBox(gs->subject, x, y)) return gs->subject->Send(ev, arg, from);
        return 0;
    }
    for (ListNode *n = gs->updateList; n; n = n->next) {
        Entity *e = n->entity;
        s32 hit = 0;
        if (e != from && (e->mask & mask)) hit = CheckPointInBox(e, x, y) != 0;
        if (hit) return e->Send(ev, arg, from);
    }
    return 0;
}
void BroadcastPointCollision(GameState *gs, s16 x, s16 y, u16 mask, u16 ev, s32 arg, Entity *from) {
    if (mask == 2 && gs->subject) {
        if (CheckPointInBox(gs->subject, x, y)) gs->subject->Send(ev, arg, from);
        return;
    }
    for (ListNode *n = gs->updateList; n; n = n->next) {
        Entity *e = n->entity;
        s32 hit = 0;
        if (e != from && (e->mask & mask)) hit = CheckPointInBox(e, x, y) != 0;
        if (hit) e->Send(ev, arg, from);
    }
}
u8 CheckBoxCollision(GameState *gs, Point a, Point b, u16 mask) {
    if (mask == 2 && gs->subject) {
        if (CheckBoxOverlap(gs->subject, a, b)) return 1;
    } else {
        for (ListNode *n = gs->updateList; n; n = n->next) {
            Entity *e = n->entity;
            s32 hit = 0;
            if (e->mask & mask) hit = CheckBoxOverlap(e, a, b) != 0;
            if (hit) return 1;
        }
    }
    return 0;
}
}
