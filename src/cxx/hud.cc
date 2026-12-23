#include "game.hh"
#include "hud.hh"
#include "events.hh"


/* Tell the HUD which counter changed. */
static inline void NotifyHUD(s32 counter) {
    Hud *hud = g_pGameState->hud;
    if (hud) hud->Send(EV_COUNTER, counter, 0);
}

#include "hud_counters.hh"

void PlayerState::AddBullets(u8 n) { HUDCounters::Bullets(bullets, n); }
void PlayerState::AddLives(u8 n) { HUDCounters::Lives(lives, n); }
void PlayerState::AddOrbs(u8 n) { HUDCounters::Orbs(orbs, lives, n); }
void PlayerState::AddPhoenixHands(u8 n) { HUDCounters::PhoenixHands(phoenixHands, n); }
void PlayerState::AddPhartHeads(u8 n) { HUDCounters::PhartHeads(phartHeads, n); }
void PlayerState::AddUniverseEnemas(u8 n) { HUDCounters::UniverseEnemas(universeEnemas, n); }
void PlayerState::Add1970Icons(u8 n) { HUDCounters::Icons1970(icons1970, n); }
void PlayerState::AddSwirlyQs(u8 n) { HUDCounters::SwirlyQs(swirlyQTotal, swirlyQs, n); }
void PlayerState::AddSuperWillies(u8 n) { HUDCounters::SuperWillies(superWillies, n); }
