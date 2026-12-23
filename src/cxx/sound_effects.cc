/*
 * Starting a sound effect.
 */
#include "asset_names.hh"
typedef unsigned char u8; typedef short s16; typedef unsigned short u16; typedef int s32; typedef unsigned int u32;
struct Sound { u32 id, address; s16 volume; u16 flags; };
struct Volume { s16 left, right; };
struct VoiceAttr { u32 voice, mask; Volume volume, mode, now; u16 pitch, note, sampleNote; s16 envelope; u32 address; };
extern "C" {
u32 soundCount asm("D_800A6078") = 0;
u8 variant asm("D_800A6082") = 0;           /* which level's own versions to play */
u8 muted asm("D_800A6087") = 0;
u8 nextVoice asm("D_800A6088") = 0;
extern Sound sounds[] asm("D_8009CC60");
extern u8 voiceSounds[24] asm("D_8009CC18");
extern u32 variants[] asm("D_8009D0FC");
extern VoiceAttr attr asm("D_8009D1F8");
s32 rand();
s32 SpuGetKeyStatus(u32 voices);
void SpuSetVoiceAttr(VoiceAttr *a);
void SpuSetKey(s32 on, u32 voices);
void CalculateStereoVolume(Volume *out, s16 volume, s16 pan);

/* Returns the voice used, or -1 if the sound was not played. */
s32 PlaySoundEffect(u32 id, s16 pan, u8 force) {
    if (soundCount == 0) return -1;
    if (muted && !force) return -1;
    if (variant) {
        u8 which = 0xFF;
        switch (id) {
        case FX_KLAY_FOOTSTEP_LEFT_NORMAL: which = 0; break;
        case FX_KLAY_FOOTSTEP_RIGHT_NORMAL: which = 1; break;
        case FX_KLAY_FOOTSTEP_QUIET: which = 2; break;
        case 0x248E52: which = 3; break;
        case FX_KLAY_LAND: which = 4; break;
        }
        if (which != 0xFF) id = variants[variant * 5 + which];
    }
    u8 found = 0;
    u32 i;
    for (i = 0; i < soundCount; i++) {
        if (id == sounds[i].id) {
            found = 1;
            break;
        }
    }
    if (!found) return -1;
    if (sounds[i].flags & 0xF00) {
        u32 chance = rand() & 3;
        switch (sounds[i].flags & 0xF00) {
        case 0x100:
            if (chance != 0) return -1;
            break;
        case 0x200:
            if (chance >= 2) return -1;
            break;
        case 0x400:
            if (chance == 0) return -1;
            break;
        }
    }
    u16 voice = nextVoice;
    found = 0;
    for (s32 n = 0; n < 24; n++) {
        s32 status = SpuGetKeyStatus(1 << voice);
        if (status == 0 || status == 3) {
            found = 1;
            break;
        }
        voice++;
        if (voice >= 24) voice = 0;
    }
    if (!found) return -1;
    nextVoice = voice + 1;
    if (nextVoice >= 24) nextVoice = 0;
    voiceSounds[voice] = i;
    attr.voice = 1 << voice;
    attr.address = sounds[i].address;
    CalculateStereoVolume(&attr.volume, sounds[i].volume, pan);
    attr.pitch = 0x400;
    if (sounds[i].flags & 1) attr.pitch = 0x800;
    if (sounds[i].flags & 0xF0) {
        if (sounds[i].flags & 0x10) attr.pitch = (rand() & 0x17F) + 0x380;
        else if (sounds[i].flags & 0x20) attr.pitch = (rand() & 0x2FF) + 0x300;
        else if (sounds[i].flags & 0x40) attr.pitch = (rand() & 0x5FF) + 0x200;
    }
    SpuSetVoiceAttr(&attr);
    SpuSetKey(1, 1 << voice);
    return voice;
}
}
