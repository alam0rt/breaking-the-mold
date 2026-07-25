/* =============================================================================
 * CalculateStereoVolume.c  --  PC-port SFX pan law
 * =============================================================================
 * Transcribed from asm/nonmatchings/sound/CalculateStereoVolume.s (0x8007C818).
 * Turns (volume, pan) into a stereo pair. Pan is in screen-ish units: 0 is hard
 * left, 0xA0 (160) centre-left, 0x140 (320) centre-right, 0x1E0 (480) hard
 * right -- i.e. the 320-wide screen with a 160-unit fade skirt on each side.
 *
 *   left  : 0 beyond 0x140; full inside [0, 0xA0]; linear fades over
 *           [-0xA0, 0] and [0xA0, 0x140]
 *   right : 0 at or below 0; full inside [0xA0, 0x140]; linear fades over
 *           [0, 0xA0] and [0x140, 0x1E0]
 *
 * The fades are `distance * (vol / 160)` -- the ROM's 0x66666667 multiply is
 * just the compiler's magic-number division by 160.
 *
 * D_800A607E == 1 selects a mono law (one value copied to both sides); the
 * shipped setting is 2, so the stereo path is the live one. Both then scale by
 * D_800A607F / 4 (shipped 4, i.e. unity), rounding toward zero.
 *
 * Still INCLUDE_ASM in src/sound.c (the match is 16 instructions short because
 * cc1 CSEs the per-branch divisions the original duplicates), so the port needs
 * its own body -- and without one every sound plays at volume zero.
 * ========================================================================== */
#include "common.h"

extern u8 STEREO_MODE_SETTING  asm("D_800A607E");
extern u8 REVERB_LEVEL_SETTING asm("D_800A607F");

void CalculateStereoVolume(s16 *out, s32 vol, s32 pan) {
    s32 p = (s16)pan;
    s32 k = (s32)(s16)vol / 160;      /* per-unit fade slope */
    s32 l, r;

    out[0] = 0;
    out[1] = 0;
    if ((u16)(pan + 0x9F) >= 0x27F) {
        return;                        /* fully outside the audible span */
    }

    if (STEREO_MODE_SETTING == 1) {
        /* mono: one law, same value both sides */
        if (p < 0) {
            out[0] = (s16)((p + 0xA0) * k);
        } else if (p >= 0x141) {
            out[0] = (s16)((0x1E0 - p) * k);
        } else {
            out[0] = (s16)vol;
        }
        out[1] = out[0];
    } else {
        if (p < 0x140) {
            if (p < 0) {
                out[0] = (s16)((p + 0xA0) * k);
            } else if (p >= 0xA1) {
                out[0] = (s16)((0x140 - p) * k);
            } else {
                out[0] = (s16)vol;
            }
        }
        if (p > 0) {
            if (p < 0xA0) {
                out[1] = (s16)(p * k);
            } else if (p >= 0x141) {
                out[1] = (s16)((0x1E0 - p) * k);
            } else {
                out[1] = (s16)vol;
            }
        }
    }

    /* Output scale, /4 rounding toward zero. */
    l = (s32)out[0] * REVERB_LEVEL_SETTING;
    if (l < 0) l += 3;
    out[0] = (s16)(l >> 2);
    r = (s32)out[1] * REVERB_LEVEL_SETTING;
    if (r < 0) r += 3;
    out[1] = (s16)(r >> 2);
}
