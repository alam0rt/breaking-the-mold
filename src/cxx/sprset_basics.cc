/* Asking for another sprite. The change is made at the next update. */
#include "game.hh"

void Entity::SetSprite(u32 sprite, u16 flags) {
    animFlags = flags | 0x1FC;
    newLast = 0xFFFF;
    newSprite = sprite;
    newFrame = 0;
    newLoop = 0;
    newBackwards = 0;
    newLoops = 1;
    newAnimating = 1;
}
void Entity::SwapSprite(u32 sprite, u16 flags) {
    animFlags = flags | 4;
    newSprite = sprite;
}
