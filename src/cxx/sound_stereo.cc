/*
 * How loud a sound is in each ear, from where it is across the screen.
 */
typedef unsigned char u8; typedef short s16; typedef unsigned short u16; typedef int s32;
struct Volume { s16 left, right; };
extern "C" {
u8 stereoMode asm("D_800A607E") = 0;
u8 effectsVolume asm("D_800A607F") = 0;
void CalculateStereoVolume(Volume *v, s16 volume, s16 at) {
    v->left = 0;
    v->right = 0;
    if (at > -160 && at < 480) {
        if (stereoMode == 1) {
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
        v->left = v->left * effectsVolume / 4;
        v->right = v->right * effectsVolume / 4;
    }
}
}
