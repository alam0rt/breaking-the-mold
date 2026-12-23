#ifndef PORT_ANIM_CALLBACKS_H
#define PORT_ANIM_CALLBACKS_H

#include "Game/entity.h"

s32 Entity_FindEvent(SpriteEntity *entity, u32 value);
void Entity_SetOnExit(Entity *entity, u32 marker, EntityCallback callback);

#endif
