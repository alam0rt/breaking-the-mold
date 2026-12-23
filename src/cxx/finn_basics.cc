/*
 * Klaymen in the car: the simple parts.
 *
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @symbol _vt.3Car            D_80011E14
 * @symbol _._3Car             FinnDestroyWithSoundCleanup
 * @symbol _vt.5Plain          D_80011E34
 * @symbol _._5Plain           FinnDestroyCallback_Vtable0x80011e34
 * @symbol __dl__5PlainPvUi    FreeEntityNoTeardown_80074f68
 */
#include "game.hh"

struct Car : Entity { Pad *input; u8 p104[0xC]; s32 voice; ~Car(); }; /* 100, 110 */
Car::~Car() { StopSPUVoice(voice); }
extern "C" {
Pad *FinnGetInput(Car *c) { return c->input; }
void FinnSetInput(Car *c, Pad *pad) { c->input = pad; }
void NopStub_80074f24(void) { }
void NopStub_80074f2c(void) { }
}
#include "plain.hh"
