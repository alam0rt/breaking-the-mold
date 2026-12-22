#include "game.hh"

struct FinnPlayer : Entity { void *pInput; TickFn input; };

extern "C" void FINNCallback_DispatchToEntityHandler(FinnPlayer *p) {
    if (p->input) (p->*p->input)();
}
