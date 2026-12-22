#ifndef PORT_SPRITE_CONTEXT_H
#define PORT_SPRITE_CONTEXT_H

#include "Game/blbacc_records.h"

s32 InitSpriteContext(SpriteContext *ctx, u32 spriteId);
SpriteContext *InitSpriteContextWrapper(SpriteContext *ctx, u32 spriteId);

#endif
