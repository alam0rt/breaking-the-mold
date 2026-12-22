/*
 * Reading a password: twelve buttons of three bits, the last of them a check sum.
 */
#include "game.hh"
struct BitPlace { u8 item, bit; };
extern "C" {
extern BitPlace D_8009B198[];
extern u8 D_800A5980[];
u8 DecodePassword(PlayerState *ps, u8 *buttons, u8 n) {
    u8 code[12];
    u8 item[8];
    if (n == 0) return 0;
    for (u8 i = 0; i < n; i++) code[i] = buttons[i];
    u8 sum = 0;
    for (u8 i = 0; i < n - 1; i++) sum += code[i];
    if ((sum & 7) != code[n - 1]) return 0;
    for (u8 i = n - 1; i < 12; i++) code[i] = 0;
    for (u8 i = 0; i < 8; i++) item[i] = 0;
    u8 at = 0, bit = 0;
    for (u8 i = 0; i < 32; i++) {
        if ((code[at] >> bit) & 1) item[D_8009B198[i].item] |= 1 << D_8009B198[i].bit;
        bit++;
        if (bit >= 3) {
            bit = 0;
            at++;
        }
    }
    for (u8 i = 0; i < 8; i++) if (item[i] > D_800A5980[i]) return 0;
    u8 level = item[0];
    if (level < 13 && item[5]) return 0;
    if (level < 10 && item[4]) return 0;
    if (level < 3 && (item[3] || item[2])) return 0;
    ps->lives = item[1];
    ps->phoenixHands = item[2];
    ps->phartHeads = item[3];
    ps->universeEnemas = item[4];
    ps->superWillies = item[5];
    ps->icons1970 = item[6];
    ps->swirlyQTotal = item[7];
    return level;
}
}
