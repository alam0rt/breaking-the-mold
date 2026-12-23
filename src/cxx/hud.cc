#include "game.hh"
#include "events.hh"

extern "C" void PlaySoundEffect(u32 id, s32 pan, s32 flag);

/* Tell the HUD which counter changed. */
static inline void NotifyHUD(s32 counter) {
    Entity *hud = g_pGameState->hud;
    if (hud) hud->Send(EV_COUNTER, counter, 0);
}

#include "hud_counters.hh"

extern "C" {
void AddGreenBullets(PlayerState *p, u8 n) { HUDCounters::Bullets(p->bullets, n); }
void AddPlayerLives(PlayerState *p, u8 n) { HUDCounters::Lives(p->lives, n); }
void AddPlayerOrbs(PlayerState *p, u8 n) { HUDCounters::Orbs(p->orbs, p->lives, n); }
void AddPhoenixHands(PlayerState *p, u8 n) { HUDCounters::PhoenixHands(p->phoenixHands, n); }
void AddPhartHeads(PlayerState *p, u8 n) { HUDCounters::PhartHeads(p->phartHeads, n); }
void AddUniverseEnemas(PlayerState *p, u8 n) { HUDCounters::UniverseEnemas(p->universeEnemas, n); }
void Add1970Icons(PlayerState *p, u8 n) { HUDCounters::Icons1970(p->icons1970, n); }
void AddSwirlyQs(PlayerState *p, u8 n) { HUDCounters::SwirlyQs(p->swirlyQTotal, p->swirlyQs, n); }
void AddSuperWillies(PlayerState *p, u8 n) { HUDCounters::SuperWillies(p->superWillies, n); }
}
