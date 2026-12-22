#include "game.hh"

struct Finn : Entity {
    u8 p100[0xC], turning;                  /* 10C */
    s32 OnCollision(u16 ev, s32 arg, Entity *from) asm("FinnCollisionEventHandler");
    void Spawn() asm("FinnState_Spawn");
};

extern "C" void RunnState_DeathAdvanceLevel(Entity *e) {
    g_pGameState->f146 = 1;
    e->SetTick(0);
    e->SetRender(0);
}

extern "C" void FinnSetTurnState(Finn *f) {
    f->turning = 1;
    f->SetEvent((EventFn)&Finn::OnCollision);
    SetEntitySpriteId(f, 0x1B280858, 1);
    f->SetQueued((TickFn)&Finn::Spawn);
}
