#ifndef PORT_ANIM_CALLBACKS_H
#define PORT_ANIM_CALLBACKS_H

#include "Game/entity.h"

s32 FindFrameIndexByValue(SpriteEntity *entity, u32 value);
void EntitySetCallback(Entity *entity, u32 marker, EntityCallback callback);

#endif
