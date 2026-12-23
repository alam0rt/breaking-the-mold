/* What the options and password pages leave behind when they close. */
#include "game.hh"

struct Page : Entity { u8 p100[0x2E], effects, music, mono, p131[0xB]; u16 idle; }; /* 12E, 13C */
struct Rgb { u8 r, g, b; };
extern "C" {
void SetReverbLevel(u8 level);
void SetAudioVolume(u8 level);
void SetStereoMode(u8 mode);
u8 colourChoice asm("D_800A6042") = 0;
u8 firstLevel asm("D_800A6045") = 0;
extern Rgb colours[] asm("D_8009CBAC");
extern s16 backR asm("D_800A5970"), backG asm("D_800A596C"), backB asm("D_800A596E");
void UpdateBackgroundColor();

void ApplyAudioSettings(Page *p) {
    SetReverbLevel(p->effects);
    SetAudioVolume(p->music);
    SetStereoMode(p->mono + 1);
}
void UpdateBackgroundColorWrapper() { UpdateBackgroundColor(); }
void UpdateBackgroundColor() {
    backR = colours[colourChoice].r;
    backG = colours[colourChoice].g;
    backB = colours[colourChoice].b;
}
/* The demo starts when nobody has touched the pad for a while. */
void DemoCountdownCallback(Page *p) {
    if (--p->idle == 0) g_pGameState->nextLevel = firstLevel;
    EntityUpdateCallback(p);
}
}
