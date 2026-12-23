/* Asking for another sprite. The change is made at the next update. */
#include "game.hh"

extern "C" {
void SetSprite(Entity *e, u32 sprite, u16 flags) asm("SetEntitySpriteId");
void SetSprite(Entity *e, u32 sprite, u16 flags) {
    e->animFlags = flags | 0x1FC;
    e->newLast = 0xFFFF;
    e->newSprite = sprite;
    e->newFrame = 0;
    e->newLoop = 0;
    e->newF0 = 0;
    e->newF1 = 1;
    e->newF2 = 1;
}
void SetAnimationSpriteFlags(Entity *e, u32 sprite, u16 flags) {
    e->animFlags = flags | 4;
    e->newSprite = sprite;
}
}
