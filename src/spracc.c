#include "common.h"

/*
 * Tiny accessor functions for the sprite render object
 * (0x80018BD8 - 0x80018D4B, tail of Game/RENDER_5C3C).
 *
 * Field layout is only what these accessors touch; the full struct is
 * not yet known, so a local view is used (same approach as
 * src/assets/blb_memory.c).
 */

/*
 * Initialize a PrimObject - the per-sprite slot in the GPU primitive
 * buffer that SubmitPrimitiveBufferToGPU walks each frame. Wires up
 * the base + override vtables (D_8001039C then D_80010344 - the double
 * store is needed to byte-match), zeroes width/height, enables the
 * slot, and stamps the caller's id.
 */
INCLUDE_ASM("build/cxx", InitSpriteObject); /* src/cxx/spracc_basics.cc */

/* SubmitPrimitiveBufferToGPU @ 0x800188E0 - matches as C except an 8-instruction
 * register-coloring diff; shelved as asm via maspsx-keep INCLUDE_ASM (mid-file,
 * before the accessors below) until the match lands. */
INCLUDE_ASM("build/cxx", SubmitPrimitiveBufferToGPU); /* src/cxx/packet_list.cc */

/* Setter for the u8 at +0x54 (tail of the render context) - likely a
 * per-sprite visibility / sort-bucket flag. */
INCLUDE_ASM("build/cxx", SetRenderSpriteFlag54); /* src/cxx/spracc_basics.cc */

/* Pack-write both vramX (+0x10) and vramY (+0x12) in a single 32-bit
 * store - used to stamp this sprite's assigned VRAM rect origin. */
INCLUDE_ASM("build/cxx", SetRenderSpriteVRAMOrigin); /* src/cxx/spracc_basics.cc */

/* Getter: PSX CLUT id (16-bit palette handle for 4/8-bit textures). */
INCLUDE_ASM("build/cxx", GetRenderSpriteClut); /* src/cxx/spracc_basics.cc */

/* Getter: paired bytes at +0x30/+0x31 - the SPRT u0/v0 texture-page
 * coordinates written together with tpage in SetRenderSpriteTPageAndTexBytes. */
INCLUDE_ASM("build/cxx", GetRenderSpriteTexPageBytes); /* src/cxx/spracc_basics.cc */

/* Getter: PSX GPU tpage handle (page index + color mode + ABR blend bits). */
INCLUDE_ASM("build/cxx", GetRenderSpriteTPage); /* src/cxx/spracc_basics.cc */

/* Getter: u8 at +0x37 - semi-transparency enable flag (drives SetSemiTrans
 * in RenderSpriteOrScaledQuad). */
INCLUDE_ASM("build/cxx", GetRenderSpriteSemiTrans); /* src/cxx/spracc_basics.cc */

/* Getter: u8 at +0x38 - alternate semi-transparency request, OR'd with +0x37. */
INCLUDE_ASM("build/cxx", GetRenderSpriteSemiTrans2); /* src/cxx/spracc_basics.cc */

/* Setter for u8 at +0x37 (see GetRenderSpriteSemiTrans). */
INCLUDE_ASM("build/cxx", SetRenderSpriteSemiTrans); /* src/cxx/spracc_basics.cc */

/* Setter for u8 at +0x38 (see GetRenderSpriteSemiTrans2). */
INCLUDE_ASM("build/cxx", SetRenderSpriteSemiTrans2); /* src/cxx/spracc_basics.cc */

/* Setter: rotation pivot (+0x2A/+0x2C) - the center the sprite rotates
 * about on the POLY_FT4 slow path. Only consulted when rotationAngle
 * (+0x28) is nonzero; ignored on the axis-aligned SPRT fast path. */
INCLUDE_ASM("build/cxx", SetRenderSpriteRotationPivot); /* src/cxx/spracc_basics.cc */

/* Getter: u16 at +0x28 - the RotMatrixZ rotation angle applied when the
 * sprite is drawn as a rotated POLY_FT4 (0 = unrotated fast path). */
INCLUDE_ASM("build/cxx", GetRenderSpriteRotation); /* src/cxx/spracc_basics.cc */

/* Setter for the u16 at +0x28 (see GetRenderSpriteRotation). */
INCLUDE_ASM("build/cxx", SetRenderSpriteRotation); /* src/cxx/spracc_basics.cc */

/* Getter: s32 at +0x20 - the 16.16 render scale Y (1.0 = 0x10000). */
INCLUDE_ASM("build/cxx", GetRenderSpriteScaleY); /* src/cxx/spracc_basics.cc */

/* Getter: s32 at +0x1C - the 16.16 render scale X (1.0 = 0x10000). */
INCLUDE_ASM("build/cxx", GetRenderSpriteScaleX); /* src/cxx/spracc_basics.cc */

/* Setter for the s32 at +0x20. */
INCLUDE_ASM("build/cxx", SetRenderSpriteScaleY); /* src/cxx/spracc_basics.cc */

/* Setter for the s32 at +0x1C. */
INCLUDE_ASM("build/cxx", SetRenderSpriteScaleX); /* src/cxx/spracc_basics.cc */

/* Seed both 16.16 scale slots at +0x1C/+0x20 to the same value - the
 * uniform-scale reset (scaleX = scaleY = X). */
INCLUDE_ASM("build/cxx", SetRenderSpriteScaleUniform); /* src/cxx/spracc_basics.cc */

/* Setter for the u8 at +0x33 - the color-modulation toggle: nonzero blends
 * the RGB tint into the textured quad (SetShadeTex), zero draws raw texture. */
INCLUDE_ASM("build/cxx", SetRenderSpriteColorModulate); /* src/cxx/spracc_basics.cc */

/* Getter: sprite tint RGB at +0x34..+0x36 (the per-vertex color the GPU
 * modulates the textured quad with). */
INCLUDE_ASM("build/cxx", GetRenderSpriteColor); /* src/cxx/spracc_basics.cc */

/* Setter: sprite tint RGB at +0x34..+0x36 (see GetRenderSpriteColor). */
INCLUDE_ASM("build/cxx", SetRenderSpriteColor); /* src/cxx/spracc_basics.cc */

/* Setter: CLUT id (see GetRenderSpriteClut). */
INCLUDE_ASM("build/cxx", SetRenderSpriteClut); /* src/cxx/spracc_basics.cc */

/* Re-arm the sprite's GPU draw state after a frame/texture change:
 * mark it dirty (re-upload pending), refresh the SPRT u0/v0 texture
 * coords at +0x30/+0x31, and overwrite tpage while preserving the ABR
 * (semi-transparency mode) bits 0x60 from the previous tpage. */
INCLUDE_ASM("build/cxx", SetRenderSpriteTPageAndTexBytes); /* src/cxx/spracc_basics.cc */

/* Build the GPU tpage handle from this sprite's assigned VRAM rect:
 * snaps (vramX, vramY) to its 64x256 PSX texture-page origin, with
 * the color mode taken from spr->colorMode (4/8/16-bit) and the
 * caller-supplied blend mode (abr). */
INCLUDE_ASM("build/cxx", SetSpriteTPageFromVRAMCoords); /* src/cxx/spracc_basics.cc */
