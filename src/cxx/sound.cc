/*
 * Sound effects, the voices of the sound chip that play them, and the music of
 * a level.
 */
#include "sound.hh"
#include "asset_names.hh"
#include "cues.hh"

struct SoundEntry { u32 id, size, offset; };
/* A song: one of the five music files, and one of the eight songs that are
   interleaved in it. */
struct Song { u8 track, channel; };
extern "C" {
void SsUtReverbOff();
void SpuSetCommonAttr(CommonAttr *a);
void SpuSetTransferMode(s32 mode);
void SpuSetTransferStartAddr(u32 a);
void SpuRead(void *p, u32 size);
void SpuIsTransferCompleted(s32 wait);
void SpuQuit();
void SpuSetCommonCDVolume(s16 left, s16 right);
void SpuSetVoiceVolume(s32 voice, s16 left, s16 right);
void SpuGetVoicePitch(s32 voice, u16 *pitch);
void SpuSetVoicePitch(s32 voice, u16 pitch);
s32 SpuGetKeyStatus(u32 voices);
void SpuSetVoiceAttr(VoiceAttr *a);
void StopCDAudio();
void PauseCDAudio();
void ResumeCDAudio();
void ProcessCDStreamState();
void PlayCDAudioTrack(s32 track, s32 channel);
s32 rand();

u32 musicTicks asm("D_800A6074") = 0;
u32 soundCount asm("D_800A6078") = 0;
u16 unused607C asm("D_800A607C") = 0;
u8 stereo asm("D_800A607E") = 2;                /* 1 = mono, 2 = stereo */
u8 effectVolume asm("D_800A607F") = 4;          /* 0 to 4 */
u8 musicVolume asm("D_800A6080") = 4;
u8 bankCount asm("D_800A6081") = 0;
u8 variant asm("D_800A6082") = 0;               /* which level's own footsteps to play */
u8 unused6083 asm("D_800A6083") = 0, unused6084 asm("D_800A6084") = 0;
u8 musicOn asm("D_800A6085") = 0;
u8 unused6086 asm("D_800A6086") = 0;
u8 muted asm("D_800A6087") = 0;
u8 nextVoice asm("D_800A6088") = 0;

u8 voiceSounds[24] asm("D_8009CC18") = { 0 };
u16 savedPitches[24] asm("D_8009CC30") = { 0 }; /* while muted */
Sound sounds[70] asm("D_8009CC60") = { 0 };
Bank banks[4] asm("D_8009CFA8") = { 0 };
/* The music of each level's six stages; 9 is none. */
Song songs[26 * 6] asm("D_8009CFD8") = {
    { 2, 6 }, { 2, 6 }, { 2, 6 }, { 2, 6 }, { 2, 6 }, { 2, 6 },
    { 2, 5 }, { 2, 4 }, { 0, 0 }, { 9, 9 }, { 9, 9 }, { 9, 9 },
    { 3, 1 }, { 3, 1 }, { 3, 0 }, { 3, 0 }, { 0, 0 }, { 9, 9 },
    { 0, 2 }, { 0, 1 }, { 0, 1 }, { 0, 0 }, { 9, 9 }, { 9, 9 },
    { 1, 2 }, { 9, 9 }, { 9, 9 }, { 9, 9 }, { 9, 9 }, { 4, 2 },
    { 0, 3 }, { 9, 9 }, { 9, 9 }, { 9, 9 }, { 9, 9 }, { 4, 2 },
    { 1, 6 }, { 1, 6 }, { 1, 5 }, { 1, 5 }, { 1, 5 }, { 0, 0 },
    { 4, 5 }, { 4, 4 }, { 4, 4 }, { 4, 4 }, { 4, 4 }, { 0, 0 },
    { 3, 6 }, { 1, 7 }, { 1, 7 }, { 0, 0 }, { 9, 9 }, { 9, 9 },
    { 1, 2 }, { 9, 9 }, { 9, 9 }, { 9, 9 }, { 9, 9 }, { 9, 9 },
    { 1, 1 }, { 1, 1 }, { 1, 0 }, { 1, 0 }, { 0, 0 }, { 9, 9 },
    { 0, 5 }, { 0, 5 }, { 0, 4 }, { 0, 4 }, { 0, 4 }, { 0, 0 },
    { 2, 3 }, { 2, 3 }, { 2, 2 }, { 2, 2 }, { 0, 0 }, { 9, 9 },
    { 0, 6 }, { 0, 6 }, { 0, 6 }, { 0, 0 }, { 9, 9 }, { 9, 9 },
    { 2, 1 }, { 2, 1 }, { 2, 0 }, { 2, 0 }, { 0, 0 }, { 9, 9 },
    { 1, 2 }, { 9, 9 }, { 9, 9 }, { 9, 9 }, { 9, 9 }, { 9, 9 },
    { 4, 7 }, { 4, 7 }, { 4, 6 }, { 4, 6 }, { 4, 6 }, { 0, 0 },
    { 4, 3 }, { 3, 7 }, { 3, 7 }, { 3, 7 }, { 3, 7 }, { 9, 9 },
    { 1, 4 }, { 1, 3 }, { 1, 3 }, { 1, 3 }, { 1, 3 }, { 0, 0 },
    { 2, 7 }, { 2, 7 }, { 2, 6 }, { 2, 6 }, { 2, 6 }, { 0, 0 },
    { 4, 1 }, { 4, 1 }, { 4, 0 }, { 4, 0 }, { 0, 0 }, { 9, 9 },
    { 1, 2 }, { 9, 9 }, { 9, 9 }, { 9, 9 }, { 9, 9 }, { 9, 9 },
    { 3, 4 }, { 0, 0 }, { 9, 9 }, { 9, 9 }, { 9, 9 }, { 9, 9 },
    { 3, 3 }, { 3, 3 }, { 3, 2 }, { 3, 2 }, { 3, 2 }, { 0, 0 },
    { 9, 9 }, { 9, 9 }, { 9, 9 }, { 9, 9 }, { 9, 9 }, { 9, 9 },
    { 0, 7 }, { 0, 7 }, { 0, 7 }, { 0, 7 }, { 0, 7 }, { 9, 9 },
};
/* Klaymen's footsteps in levels that have their own: left, right, quiet, unnamed, landing. */
u32 variants[6 * 5] asm("D_8009D110") = {
    0x40400270u, 0x0120e27au, 0x44d6c8cdu, 0x012484d2u, 0x5870c6e8u,
    0x486002dbu, 0x0478a37au, 0x25d2c8d8u, 0x83248e62u, 0x5050c643u,
    0x001822d8u, 0x0462e0bbu, 0x4cddccd8u, 0x04a68e56u, 0x1828e640u,
    0x401106dau, 0x2470e0f2u, 0x04dce858u, 0x0434ce72u, 0x5821c242u,
    0xca182248u, 0x00e4b0bbu, 0x559dcccau, 0xa4a6875au, 0xd228e6d0u,
    0x40550a52u, 0x4030e2d2u, 0x04d469c9u, 0x007406f2u, 0x5865cecau,
};
/* The sounds of objects in level files, which number them from 201. */
u32 commonSounds[28] asm("D_8009D188") = {
    0x80a0c240u, FX_AMBIENT_RAINSTORM, 0x90d85954u, 0x10f0e983u,
    0x92f8f1c0u, 0x9291d400u, 0x98855443u, 0xb0809c40u,
    FX_AMBIENT_SLOP, FX_AMBIENT_THERMAL, FX_AMBIENT_THERMAL_BLUE, 0xb0835461u,
    FX_AMBIENT_BLEEP, 0x90820c21u, 0x9980d651u, 0x90985240u,
    0x908c3002u, 0x10904443u, FX_AMBIENT_GLOBE, 0x98985560u,
    0x80808846u, 0x94884c02u, 0x90905cc4u, 0x958a5d50u,
    FX_AMBIENT_PLUMBING, 0xd0cc5442u, FX_AMBIENT_SHUTTLE_STONE, 0x9cc87050u,
};
VoiceAttr voiceAttr asm("D_8009D1F8") = { 0 };
}

extern "C" void InitSPUDefaults() {
    CommonAttr a;
    SsUtReverbOff();
    a.mask = 0x2C3;
    a.main.left = 0x3FFF;
    a.main.right = 0x3FFF;
    a.cd.volume.left = 0x7FFF;
    a.cd.volume.right = 0x7FFF;
    a.cd.mix = 1;
    SpuSetCommonAttr(&a);
    voiceAttr.mask = 0xFF93;
    voiceAttr.volume.left = 0x3FFF;
    voiceAttr.volume.right = 0x3FFF;
    voiceAttr.pitch = 0x800;
    voiceAttr.attackMode = 1;
    voiceAttr.sustainMode = 1;
    voiceAttr.releaseMode = 3;
    voiceAttr.attack = 0;
    voiceAttr.decay = 0;
    voiceAttr.sustain = 0;
    voiceAttr.release = 0;
    voiceAttr.sustainLevel = 15;
    nextVoice = 0;
}

extern "C" void UploadAudioToSPU(u32 *data, u16 *settings, s32 size) {
    s32 address;
    if (bankCount) address = banks[bankCount - 1].address + banks[bankCount - 1].size;
    else address = 0x1010;
    if (data == 0) {
        banks[bankCount].address = address;
        banks[bankCount].size = 0;
        banks[bankCount].sounds = 0;
        bankCount++;
        return;
    }
    bankCount++;
    s16 count = *data;
    s32 header = count * sizeof(SoundEntry) + 4;
    SoundEntry *e = (SoundEntry *)(data + 1);
    if (soundCount + count > 70) count = soundCount - 70;
    for (s32 i = 0; i < count; i++) {
        sounds[soundCount + i].id = e->id;
        sounds[soundCount + i].address = e->offset + address - header;
        if (settings) {
            sounds[soundCount + i].volume = settings[0];
            sounds[soundCount + i].flags = settings[1];
            settings += 2;
        } else {
            sounds[soundCount + i].volume = 0x3FFF;
            sounds[soundCount + i].flags = 0;
        }
        e++;
    }
    SpuSetTransferMode(0);
    SpuSetTransferStartAddr(address);
    SpuRead(e, size - header);
    SpuIsTransferCompleted(1);
    soundCount += count;
    banks[bankCount - 1].address = address;
    banks[bankCount - 1].size = size - header;
    banks[bankCount - 1].sounds = count;
    s32 v = 23;
    u8 *p = &voiceSounds[23];
    for (; v >= 0; v--, p--) *p = 0;
    variant = 0;
}

extern "C" void PopSPUUploadBlock() {
    if (bankCount) {
        bankCount--;
        soundCount -= banks[bankCount].sounds;
    }
}
extern "C" void ForgetAllSounds() {
    soundCount = 0;
    bankCount = 0;
}
extern "C" void ShutdownSPUAndResetSoundState() {
    SpuQuit();
    soundCount = 0;
    bankCount = 0;
}
extern "C" void Sound_Unused1() { }
extern "C" void Sound_Unused2() { }
extern "C" void SetGameMode(u8 n) { if (n < 7) variant = n; }

/* Returns the voice used, or -1 if the sound was not played. */
extern "C" s32 PlaySoundEffect(u32 id, s32 pan, u8 force) {
    if (soundCount == 0) return -1;
    if (muted && !force) return -1;
    if (variant) {
        u8 which = 0xFF;
        switch (id) {
        case FX_KLAY_FOOTSTEP_LEFT_NORMAL: which = 0; break;
        case FX_KLAY_FOOTSTEP_RIGHT_NORMAL: which = 1; break;
        case FX_KLAY_FOOTSTEP_QUIET: which = 2; break;
        case FX_UNNAMED_FOOTSTEP: which = 3; break;
        case FX_KLAY_LAND: which = 4; break;
        }
        if (which != 0xFF) id = variants[(variant - 1) * 5 + which];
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
    voiceAttr.voice = 1 << voice;
    voiceAttr.address = sounds[i].address;
    voiceAttr.volume.Set(sounds[i].volume, pan);
    voiceAttr.pitch = 0x400;
    if (sounds[i].flags & 1) voiceAttr.pitch = 0x800;
    if (sounds[i].flags & 0xF0) {
        if (sounds[i].flags & 0x10) voiceAttr.pitch = (rand() & 0x17F) + 0x380;
        else if (sounds[i].flags & 0x20) voiceAttr.pitch = (rand() & 0x2FF) + 0x300;
        else if (sounds[i].flags & 0x40) voiceAttr.pitch = (rand() & 0x5FF) + 0x200;
    }
    SpuSetVoiceAttr(&voiceAttr);
    SpuSetKey(1, 1 << voice);
    return voice;
}
extern "C" s32 PlayGameSoundById(u16 number, s32 pan) {
    if (number < 201 || number > 228) return -1;
    return PlaySoundEffect(commonSounds[number - 201], pan, 0);
}
extern "C" void StopSPUVoice(s32 voice) { if (voice != -1) SpuSetKey(0, 1 << voice); }
extern "C" void StopAllSPUVoices() {
    SpuSetKey(0, 0xFFFFFF);
    nextVoice = 0;
}
void Volume::Set(s16 volume, s16 at) {
    left = 0;
    right = 0;
    if (at > -160 && at < 480) {
        if (stereo == 1) {
            if (at < 0) left = (at + 160) * (s16)(volume / 160);
            else if (at > 320) left = (480 - at) * (s16)(volume / 160);
            else left = volume;
            right = left;
        } else {
            if (at < 320) {
                if (at < 0) left = (at + 160) * (s16)(volume / 160);
                else if (at > 160) left = (320 - at) * (s16)(volume / 160);
                else left = volume;
            }
            if (at > 0) {
                if (at < 160) right = at * (volume / 160);
                else if (at > 320) right = (480 - at) * (s16)(volume / 160);
                else right = volume;
            }
        }
        left = left * effectVolume / 4;
        right = right * effectVolume / 4;
    }
}
extern "C" void SetVoicePanning(s32 voice, s16 pan) {
    if ((u32)voice < 24) {
        Volume v;
        v.Set(sounds[voiceSounds[voice]].volume, pan);
        SpuSetVoiceVolume(voice, v.left, v.right);
    }
}
/* Six songs for each level; stages count from 1. */
extern "C" void StartCDAudioForLevel(u8 level, s32 stage) {
    s32 n = stage - 1;
    if (level < 26 && (u8)n < 6) {
        s32 row = level * 6;
        u8 at = n;
        s32 i = at + row;
        if (songs[i].track < 5) {
            PlayCDAudioTrack(songs[i].track, songs[i].channel);
            musicOn = 1;
        }
    }
}
extern "C" void StopCDStreaming() {
    StopCDAudio();
    musicOn = 0;
}
extern "C" void SaveAndMuteAllVoicePitches() {
    if (!muted) {
        u16 pitch;
        for (s32 i = 0; i < 24; i++) {
            SpuGetVoicePitch(i, &pitch);
            savedPitches[i] = pitch;
            SpuSetVoicePitch(i, 0);
        }
        PauseCDAudio();
        muted = 1;
    }
}
extern "C" void ResumeAllVoicePitches() {
    if (muted) {
        for (s32 i = 0; i < 24; i++) SpuSetVoicePitch(i, savedPitches[i]);
        ResumeCDAudio();
        muted = 0;
    }
}
extern "C" void SetStereoMode(u8 mode) { if ((u8)(mode - 1) < 2) stereo = mode; }
extern "C" void SetReverbLevel(u8 level) { if (level < 5) effectVolume = level; }
extern "C" void SetAudioVolume(u8 level) {
    if (level < 5) {
        musicVolume = level;
        s16 v = level * 0x7FFF / 4;
        SpuSetCommonCDVolume(v, v);
    }
}
extern "C" void TickCDStreamBuffer() {
    if (musicOn) if ((musicTicks++ & 3) == 0) ProcessCDStreamState();
}
