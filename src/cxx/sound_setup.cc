/*
 * Setting the sound chip up.
 */
#include "sound.hh"
extern "C" {
u8 nextVoice asm("D_800A6088") = 0;
void SsUtReverbOff();
void SpuSetCommonAttr(CommonAttr *a);
void InitSPUDefaults() {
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
}
