/* Use the port's C layouts and tagged event slots, not game.hh's classes. */
#include <stddef.h>
extern "C" {
#define bool psx_bool  /* common.h typedefs bool to s32 */
#include "common.h"
#undef bool
#include "globals.h"
#include "../fsm_event.h"
u32 PlaySoundEffect(u32 soundId, s16 pan, u8 force);
}

static_assert(offsetof(GameState, hud_entity_ptr) == 0x14C, "HUD pointer offset");
static_assert(offsetof(PlayerState, lives) == 0x11 &&
              offsetof(PlayerState, orb_count) == 0x12 &&
              offsetof(PlayerState, green_bullets) == 0x13 &&
              offsetof(PlayerState, phoenix_hands) == 0x14 &&
              offsetof(PlayerState, phart_heads) == 0x15 &&
              offsetof(PlayerState, universe_enemas) == 0x16 &&
              offsetof(PlayerState, icon_1970_count) == 0x19 &&
              offsetof(PlayerState, swirly_q_count) == 0x1A &&
              offsetof(PlayerState, total_swirly_qs) == 0x1B &&
              offsetof(PlayerState, super_willies) == 0x1C, "HUD counter offsets");

static inline void NotifyHUD(s32 counter) {
    u8 *hud = static_cast<u8 *>(g_pGameState->hud_entity_ptr);
    if (hud) fsm_send_event(hud, 0x1013, counter, 0);
}

#include "hud_counters.hh"

/* Match the C pickup callers; the shared computations take unsigned bytes. */
extern "C" {
void AddGreenBullets(PlayerState *p, s8 n) { HUDCounters::Bullets(p->green_bullets, n); }
void AddPlayerLives(PlayerState *p, s8 n) { HUDCounters::Lives(p->lives, n); }
void AddPlayerOrbs(PlayerState *p, s8 n) { HUDCounters::Orbs(p->orb_count, p->lives, n); }
void AddPhoenixHands(PlayerState *p, s8 n) { HUDCounters::PhoenixHands(p->phoenix_hands, n); }
void AddPhartHeads(PlayerState *p, s8 n) { HUDCounters::PhartHeads(p->phart_heads, n); }
void AddUniverseEnemas(PlayerState *p, s8 n) { HUDCounters::UniverseEnemas(p->universe_enemas, n); }
void Add1970Icons(PlayerState *p, s8 n) { HUDCounters::Icons1970(p->icon_1970_count, n); }
void AddSwirlyQs(PlayerState *p, s8 n) { HUDCounters::SwirlyQs(p->total_swirly_qs, p->swirly_q_count, n); }
void AddSuperWillies(PlayerState *p, s8 n) { HUDCounters::SuperWillies(p->super_willies, n); }
}
