/* Sound effects, the voices that play them, and the music of a level. */
typedef unsigned char u8; typedef short s16; typedef unsigned short u16; typedef int s32; typedef unsigned int u32;
struct Sound { u32 id, address; s16 volume; u16 flags; };
struct Bank { s32 address, size; u16 sounds; };
struct Song { u8 track, channel; };
struct Volume { s16 left, right; };
extern "C" {
extern u32 commonSounds[] asm("D_8009CE64");
extern Song songs[] asm("D_8009CFD8");
extern u8 voiceSounds[24] asm("D_8009CC18");
extern Sound sounds[] asm("D_8009CC60");
extern u16 savedPitches[24] asm("D_8009CC30");
extern Bank banks[] asm("D_8009CFA8");
u32 musicTicks asm("D_800A6074") = 0;
u32 soundCount asm("D_800A6078") = 0;
u8 stereo asm("D_800A607E") = 0;
u8 effectVolume asm("D_800A607F") = 0;
u8 musicVolume asm("D_800A6080") = 0;
u8 bankCount asm("D_800A6081") = 0;
u8 variant asm("D_800A6082") = 0;
u8 musicOn asm("D_800A6085") = 0;
u8 muted asm("D_800A6087") = 0;
u8 nextVoice asm("D_800A6088") = 0;
void SpuSetKey(s32 on, u32 voices);
void StopCDAudio(); void PauseCDAudio(); void ResumeCDAudio();
void SpuQuit();
void SpuSetCommonCDVolume(s16 left, s16 right);
s32 PlaySoundEffect(u32 id, s32 pan, s32 flag);
void ProcessCDStreamState();
void PlayCDAudioTrack(s32 track, s32 channel);
void CalculateStereoVolume(Volume *v, s32 volume, s32 pan);
void SpuSetVoiceVolume(s32 voice, s16 left, s16 right);
void SpuGetVoicePitch(s32 voice, u16 *pitch);
void SpuSetVoicePitch(s32 voice, u16 pitch);

void PopSPUUploadBlock() {
    if (bankCount) {
        bankCount--;
        soundCount -= banks[bankCount].sounds;
    }
}
void func_8007C324() {
    soundCount = 0;
    bankCount = 0;
}
void ShutdownSPUAndResetSoundState() {
    SpuQuit();
    soundCount = 0;
    bankCount = 0;
}
void func_8007C35C() { }
void func_8007C364() { }
void SetGameMode(u8 n) { if (n < 7) variant = n; }
s32 PlayGameSoundById(u16 number, s32 pan) {
    if (number < 201 || number > 228) return -1;
    return PlaySoundEffect(commonSounds[number], pan, 0);
}
void StopSPUVoice(s32 voice) { if (voice != -1) SpuSetKey(0, 1 << voice); }
void StopAllSPUVoices() {
    SpuSetKey(0, 0xFFFFFF);
    nextVoice = 0;
}
void SetVoicePanning(s32 voice, s16 pan) {
    if ((u32)voice < 24) {
        Volume v;
        CalculateStereoVolume(&v, sounds[voiceSounds[voice]].volume, pan);
        SpuSetVoiceVolume(voice, v.left, v.right);
    }
}
/* Six songs for each level; stages count from 1. */
void StartCDAudioForLevel(u8 level, s32 stage) {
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
void StopCDStreaming() {
    StopCDAudio();
    musicOn = 0;
}
void SaveAndMuteAllVoicePitches() {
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
void ResumeAllVoicePitches() {
    if (muted) {
        for (s32 i = 0; i < 24; i++) SpuSetVoicePitch(i, savedPitches[i]);
        ResumeCDAudio();
        muted = 0;
    }
}
void SetStereoMode(u8 mode) { if ((u8)(mode - 1) < 2) stereo = mode; }
void SetReverbLevel(u8 level) { if (level < 5) effectVolume = level; }
void SetAudioVolume(u8 level) {
    if (level < 5) {
        musicVolume = level;
        s16 v = level * 0x7FFF / 4;
        SpuSetCommonCDVolume(v, v);
    }
}
void TickCDStreamBuffer() {
    if (musicOn) if ((musicTicks++ & 3) == 0) ProcessCDStreamState();
}
}
