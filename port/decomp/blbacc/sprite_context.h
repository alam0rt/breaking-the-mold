#ifndef PORT_SPRITE_CONTEXT_H
#define PORT_SPRITE_CONTEXT_H

#include "Game/blbacc_records.h"

s32 SpriteRef_Load(SpriteContext *ctx, u32 spriteId);
SpriteContext *SpriteRef_ctor_u32(SpriteContext *ctx, u32 spriteId);

#endif
