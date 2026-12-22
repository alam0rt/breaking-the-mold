/*
 * Setting the sound chip up.
 */
typedef unsigned char u8; typedef short s16; typedef unsigned short u16; typedef int s32; typedef unsigned int u32;
struct Volume { s16 l, r; };
struct ExtAttr { Volume volume; s32 reverb, mix; };
struct CommonAttr { u32 mask; Volume main, mode, now; ExtAttr cd, ext; };
struct VoiceAttr { u32 voice, mask; Volume volume, mode, now; u16 pitch, note, sampleNote; s16 env; u32 addr, loop; s32 aMode, sMode, rMode; u16 ar, dr, sr, rr, sl, adsr1, adsr2; };
extern "C" {
extern VoiceAttr D_8009D1F8;
u8 reverbOn asm("D_800A6088") = 0;
void SsUtReverbOff();
void SpuSetCommonAttr(CommonAttr *a);
void InitSPUDefaults() {
    CommonAttr a;
    SsUtReverbOff();
    a.mask = 0x2C3;
    a.main.l = 0x3FFF;
    a.main.r = 0x3FFF;
    a.cd.volume.l = 0x7FFF;
    a.cd.volume.r = 0x7FFF;
    a.cd.mix = 1;
    SpuSetCommonAttr(&a);
    D_8009D1F8.mask = 0xFF93;
    D_8009D1F8.volume.l = 0x3FFF;
    D_8009D1F8.volume.r = 0x3FFF;
    D_8009D1F8.pitch = 0x800;
    D_8009D1F8.aMode = 1;
    D_8009D1F8.sMode = 1;
    D_8009D1F8.rMode = 3;
    D_8009D1F8.ar = 0;
    D_8009D1F8.dr = 0;
    D_8009D1F8.sr = 0;
    D_8009D1F8.rr = 0;
    D_8009D1F8.sl = 15;
    reverbOn = 0;
}
}
