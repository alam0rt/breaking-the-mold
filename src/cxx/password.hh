/*
 * A password holds eight items: the level, then what the player carries. Their
 * 32 bits are shuffled over eleven buttons of three bits; the twelfth button is
 * a check sum.
 */
#ifndef PASSWORD_HH
#define PASSWORD_HH
#include "types.hh"

/* Which bit of which item each bit of a password is. */
struct BitPlace { u8 item, bit; };
extern "C" BitPlace passwordBits[32] asm("D_8009B198");
#endif
