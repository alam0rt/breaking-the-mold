/* =============================================================================
 * InitSPUDefaults.c  --  PC-port SPU defaults
 * =============================================================================
 * Transcribed from asm/nonmatchings/sound/InitSPUDefaults.s (0x8007BFB8).
 * Sets the master volume and pre-fills the shared SpuVoiceAttr that
 * PlaySoundEffect reuses for every trigger, so a trigger only has to override
 * the voice bitmask, address, volume and pitch.
 *
 * Attr statics (all inside the D_8009D1F8 SpuVoiceAttr, real libspu offsets):
 *   +0x04 mask 0xFF93   +0x08/+0x0A volume 0x3FFF   +0x14 pitch 0x800
 *   +0x24/+0x28 ADSR mode 1   +0x2C 3   +0x30..0x38 cleared
 *
 * PLUS one thing the ROM does not do here: seed D_800A607E / D_800A607F.
 * Those are the stereo-mode and output-scale settings, and on PSX they are
 * initialised .sdata (2 and 4). src/sound.c can only declare them tentatively
 * -- giving them an initialiser there would shift the whole sdata segment and
 * break the byte-match -- so on PC they start at 0. A zero output scale
 * multiplies every computed volume down to nothing, i.e. total silence, so
 * seed the ROM values here where the rest of the SPU defaults live.
 * ========================================================================== */
#include "common.h"

extern long SpuSetCommonAttr(void *attr);
extern void SsUtReverbOff(void);

extern u8 VOICE_ATTR[] asm("D_8009D1F8");
extern u8 STEREO_MODE_SETTING  asm("D_800A607E");
extern u8 REVERB_LEVEL_SETTING asm("D_800A607F");
extern u8 g_VoiceCursor        asm("D_800A6088");

void InitSPUDefaults(void) {
    u8 common[0x30];

    SsUtReverbOff();

    /* SpuCommonAttr: mask 0x2C3, master volume 0x3FFF both sides, CD volume
     * 0x7FFF both sides, mvol mode 1. */
    __builtin_memset(common, 0, sizeof(common));
    *(s32 *)(common + 0x00) = 0x2C3;
    *(s16 *)(common + 0x04) = 0x3FFF;
    *(s16 *)(common + 0x06) = 0x3FFF;
    *(s16 *)(common + 0x10) = 0x7FFF;
    *(s16 *)(common + 0x12) = 0x7FFF;
    *(s32 *)(common + 0x18) = 1;
    SpuSetCommonAttr(common);

    *(u32 *)(VOICE_ATTR + 0x04) = 0xFF93;   /* which attr fields are live */
    *(u16 *)(VOICE_ATTR + 0x14) = 0x800;    /* pitch                      */
    *(u32 *)(VOICE_ATTR + 0x2C) = 3;
    *(s16 *)(VOICE_ATTR + 0x08) = 0x3FFF;   /* volume left                */
    *(s16 *)(VOICE_ATTR + 0x0A) = 0x3FFF;   /* volume right               */
    *(u32 *)(VOICE_ATTR + 0x24) = 1;
    *(u32 *)(VOICE_ATTR + 0x28) = 1;
    *(s16 *)(VOICE_ATTR + 0x30) = 0;
    *(s16 *)(VOICE_ATTR + 0x32) = 0;
    *(s16 *)(VOICE_ATTR + 0x34) = 0;
    *(s16 *)(VOICE_ATTR + 0x36) = 0;
    *(s16 *)(VOICE_ATTR + 0x38) = 0xF;

    g_VoiceCursor = 0;

    /* PC-only: see the header comment. */
    STEREO_MODE_SETTING  = 2;
    REVERB_LEVEL_SETTING = 4;
}
