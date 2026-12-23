/*
 * Turning what the player has into a password: 32 bits, three to a button,
 * and a checksum.
 */
#include "game.hh"
struct BitPlace { u8 byte, bit; };
extern "C" {
extern BitPlace D_8009B198[32];
void BuildPasswordFromPlayerState(PlayerState *p, u8 *letters, u8 *count) {
    u8 values[8];
    u8 now = p->p00[0];
    u8 world = now + 1;
    if (world == 5) world = now + 2;
    if (world == 17) world++;
    values[0] = world;
    values[1] = p->lives;
    values[2] = p->phoenixHands;
    values[3] = p->phartHeads;
    values[4] = p->universeEnemas;
    values[5] = p->superWillies;
    values[6] = p->icons1970;
    values[7] = p->swirlyQTotal;
    for (u8 i = 0; i < 12; i++) letters[i] = 0;
    u8 n = 0;
    world = 0;
    for (u8 i = 0; i < 32; i++) {
        if (values[D_8009B198[i].byte] >> D_8009B198[i].bit & 1) letters[n] |= 1 << world;
        world++;
        if (world >= 3) {
            world = 0;
            n++;
        }
    }
    world = 0;
    for (u8 i = 0; i < 12; i++) world += letters[i];
    world &= 7;
    u8 last = 11;
    if (!letters[11]) {
        last = 10;
        while (last && !letters[last]) last--;
    }
    letters[last + 1] = world;
    *count = last + 2;
}
}
