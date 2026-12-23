/* What the options and password pages leave behind when they close. */
#include "game.hh"
#include "menu.hh"

extern "C" void SetReverbLevel(u8 level);
extern "C" void SetAudioVolume(u8 level);
extern "C" void SetStereoMode(u8 mode);
extern "C" u8 layout asm("D_800A6042") = 0;
extern "C" u8 firstLevel asm("D_800A6045") = 0;
struct Layout { u8 run, jump, shoot; };
extern Layout layouts[5] asm("D_8009CBAC");

void OptionsMenu::ApplyAudio() {
    SetReverbLevel(effects);
    SetAudioVolume(music);
    SetStereoMode(mode + 1);
}
void OptionsMenu::SaveControls() { ApplyControls(); }
void OptionsMenu::ApplyControls() {
    runButton = layouts[layout].run;
    jumpButton = layouts[layout].jump;
    shootButton = layouts[layout].shoot;
}
/* The demo starts when nobody has touched the pad for a while. */
void OptionsMenu::Countdown() {
    if (--countdown == 0) g_pGameState->nextLevel = firstLevel;
    Update();
}
