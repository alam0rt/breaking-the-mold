/*
 * How loud a sound is in each ear, from where it is across the screen.
 */
#include "sound.hh"
extern "C" {
u8 stereo asm("D_800A607E") = 0;
u8 effectVolume asm("D_800A607F") = 0;
void CalculateStereoVolume(Volume *v, s16 volume, s16 at) {
    v->left = 0;
    v->right = 0;
    if (at > -160 && at < 480) {
        if (stereo == 1) {
            if (at < 0) v->left = (at + 160) * (s16)(volume / 160);
            else if (at > 320) v->left = (480 - at) * (s16)(volume / 160);
            else v->left = volume;
            v->right = v->left;
        } else {
            if (at < 320) {
                if (at < 0) v->left = (at + 160) * (s16)(volume / 160);
                else if (at > 160) v->left = (320 - at) * (s16)(volume / 160);
                else v->left = volume;
            }
            if (at > 0) {
                if (at < 160) v->right = at * (volume / 160);
                else if (at > 320) v->right = (480 - at) * (s16)(volume / 160);
                else v->right = volume;
            }
        }
        v->left = v->left * effectVolume / 4;
        v->right = v->right * effectVolume / 4;
    }
}
}
