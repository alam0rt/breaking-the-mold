/* =============================================================================
 * PlaySoundEffect.c  --  PC-port sound-effect trigger
 * =============================================================================
 * Transcribed from asm/nonmatchings/sound/PlaySoundEffect.s (0x8007C388).
 * Returns the SPU voice the sound was started on, or -1 if it did not play.
 *
 *   1. bail if no bank is loaded, or if audio is suppressed and the caller did
 *      not pass force;
 *   2. when a variant set is active (D_800A6082), remap a handful of sound ids
 *      through D_8009D0FC so the same call site plays a different take;
 *   3. look the id up in the sound table (D_8009CC60);
 *   4. flags & 0xF00 is a "play only sometimes" probability -- roll for it;
 *   5. round-robin a free voice from D_800A6088 (free == key status 0 or 3);
 *   6. build a SpuVoiceAttr: stereo volume from the sound's volume and the
 *      caller's pan, base pitch 0x400 (0x800 if flags bit0), optionally
 *      randomised by flags bits 4..6;
 *   7. program it and key the voice on.
 *
 * The attr lives in the game's own static at D_8009D1F8 with real libspu
 * offsets (volume @+0x08, pitch @+0x14, addr @+0x1C).
 * ========================================================================== */
#include "common.h"
#include <stdlib.h>
extern void port_log(const char *fmt, ...);

#define SPULOG(...) do { if (getenv("PORT_LOG_SPU")) port_log(__VA_ARGS__); } while (0)

extern void CalculateStereoVolume(s16 *out, s32 vol, s32 pan);
extern long SpuGetKeyStatus(unsigned long voice_bits);
extern long SpuSetVoiceAttr(void *attr);
extern void SpuSetKey(int on_off, int voice_bits);
extern int  rand(void);

extern u8  SOUND_TABLE[] asm("D_8009CC60");   /* 12B: id/addr/volume/flags   */
extern u8  VOICE_SOUND[] asm("D_8009CC18");   /* [24] voice -> sound index   */
extern u8  VARIANT_TABLE[] asm("D_8009D0FC"); /* [set][5] id remap           */
extern u8  VOICE_ATTR[]  asm("D_8009D1F8");   /* the shared SpuVoiceAttr     */
extern s32 g_SoundCount  asm("D_800A6078");
extern u8  g_VariantSet  asm("D_800A6082");
extern u8  g_AudioMuted  asm("D_800A6087");
extern u8  g_VoiceCursor asm("D_800A6088");

#define SND(i) (SOUND_TABLE + (i) * 12)

/* The five ids that have per-set variants, in the order the ROM tests them. */
static int variant_slot(u32 soundId) {
    switch (soundId) {
    case 0x44D4C8D8: return 2;
    case 0x00248E52: return 3;
    case 0x246166FA: return 1;
    case 0x5860C640: return 4;
    case 0x70D006D8: return 0;
    default:         return 0xFF;
    }
}

u32 PlaySoundEffect(u32 soundId, s16 pan, u8 force) {
    s32 idx = 0;
    s32 found = 0;
    s32 i;
    u8 *rec;
    u16 flags;
    u16 pitch;
    s32 voice;
    s32 tries;

    if (g_SoundCount == 0) {
        SPULOG("spu: play %08X -> no bank loaded", soundId);
        return 0xFFFFFFFFu;
    }
    if (g_AudioMuted != 0 && force == 0) {
        SPULOG("spu: play %08X -> muted", soundId);
        return 0xFFFFFFFFu;
    }

    /* 2. variant remap */
    if (g_VariantSet != 0) {
        int slot = variant_slot(soundId);
        if (slot != 0xFF) {
            soundId = *(u32 *)(VARIANT_TABLE + (g_VariantSet * 5 + slot) * 4);
        }
    }

    /* 3. sound-table lookup */
    for (i = 0; i < g_SoundCount; i++) {
        if (*(u32 *)(SND(i) + 0) == soundId) {
            idx = i;
            found = 1;
            break;
        }
    }
    if (!found) {
        SPULOG("spu: play %08X -> not in table (%d sounds)", soundId, g_SoundCount);
        return 0xFFFFFFFFu;
    }

    rec   = SND(idx);
    flags = *(u16 *)(rec + 10);

    /* 4. probabilistic playback: 0x100 = 3-in-4, 0x200 = 1-in-2, 0x400 = 1-in-4 */
    if (flags & 0xF00) {
        int r = rand() & 3;
        switch (flags & 0xF00) {
        case 0x100: if (r == 0) return 0xFFFFFFFFu; break;
        case 0x200: if (r >= 2) return 0xFFFFFFFFu; break;
        case 0x400: if (r != 0) return 0xFFFFFFFFu; break;
        default: break;
        }
    }

    /* 5. round-robin voice allocation */
    voice = g_VoiceCursor;
    found = 0;
    for (tries = 0; tries < 24; tries++) {
        long st = SpuGetKeyStatus(1u << voice);
        if (st == 0 || st == 3) {
            found = 1;
            break;
        }
        voice++;
        if ((u32)voice >= 24) {
            voice = 0;
        }
    }
    if (!found) {
        return 0xFFFFFFFFu;
    }
    g_VoiceCursor = (u8)(voice + 1);
    if (g_VoiceCursor >= 24) {
        g_VoiceCursor = 0;
    }

    /* 6. program the attr */
    *(u32 *)(VOICE_ATTR + 0x00) = 1u << voice;      /* voice bitmask */
    VOICE_SOUND[voice] = (u8)idx;
    *(u32 *)(VOICE_ATTR + 0x1C) = *(u32 *)(rec + 4); /* SPU sample address */
    CalculateStereoVolume((s16 *)(VOICE_ATTR + 0x08),
                          *(s16 *)(rec + 8), pan);

    pitch = (flags & 1) ? 0x800 : 0x400;
    if (flags & 0xF0) {
        if (flags & 0x10)      pitch = (u16)((rand() & 0x17F) + 0x380);
        else if (flags & 0x20) pitch = (u16)((rand() & 0x2FF) + 0x300);
        else if (flags & 0x40) pitch = (u16)((rand() & 0x5FF) + 0x200);
    }
    *(u16 *)(VOICE_ATTR + 0x14) = pitch;

    SPULOG("spu: play %08X idx %d -> voice %d addr 0x%05X pitch %04X vol %d/%d",
           soundId, idx, voice, *(u32 *)(VOICE_ATTR + 0x1C), pitch,
           *(s16 *)(VOICE_ATTR + 0x08), *(s16 *)(VOICE_ATTR + 0x0A));
    SpuSetVoiceAttr(VOICE_ATTR);
    SpuSetKey(1, 1 << voice);
    return (u32)voice;
}
