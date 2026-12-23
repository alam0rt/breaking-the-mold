/* What the options and password pages leave behind when they close. */
#include "game.hh"
#include "menu.hh"

extern "C" void SetReverbLevel(u8 level);
extern "C" void SetAudioVolume(u8 level);
extern "C" void SetStereoMode(u8 mode);
extern "C" u8 colourChoice asm("D_800A6042") = 0;
extern "C" u8 firstLevel asm("D_800A6045") = 0;
extern Color colours[] asm("D_8009CBAC");
extern s16 backR asm("D_800A5970"), backG asm("D_800A596C"), backB asm("D_800A596E");
extern "C" void UpdateBackgroundColor();

void OptionsMenu::ApplyAudio() {
    SetReverbLevel(effects);
    SetAudioVolume(music);
    SetStereoMode(mode + 1);
}
extern "C" void UpdateBackgroundColorWrapper() { UpdateBackgroundColor(); }
extern "C" void UpdateBackgroundColor() {
    backR = colours[colourChoice].r;
    backG = colours[colourChoice].g;
    backB = colours[colourChoice].b;
}
/* The demo starts when nobody has touched the pad for a while. */
void OptionsMenu::Countdown() {
    if (--countdown == 0) g_pGameState->nextLevel = firstLevel;
    Update();
}
