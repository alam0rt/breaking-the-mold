/*
 * How loud a sound is in each ear, from where it is across the screen.
 */
#include "sound.hh"
extern "C" u8 stereo asm("D_800A607E") = 0;
extern "C" u8 effectVolume asm("D_800A607F") = 0;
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
