#ifndef CXX_HUD_COUNTERS_HH
#define CXX_HUD_COUNTERS_HH

#include "cues.hh"
#include "hud_groups.hh"
#include "hud.hh"
#include "events.hh"

/* Tell the HUD which counter changed. */
static inline void NotifyHUD(s32 counter) {
    Hud *hud = g_pGameState->hud;
    if (hud) hud->Send(EV_COUNTER, counter, 0);
}

/* Only the counter bytes cross this boundary. Each target supplies NotifyHUD
 * and PlaySoundEffect; the PC never needs the PSX entity or member-pointer ABI.
 * Truncate each sum to a byte before clamping; literal limits give cc1plus
 * the original immediate comparisons. */
struct HUDCounters {
    static void Bullets(u8 &bullets, u8 n) {
        bullets += n;
        if (bullets > 20) bullets = 20;
        NotifyHUD(HUD_BULLETS);
    }
    static void Lives(u8 &lives, u8 n) {
        lives += n;
        if (lives > 99) lives = 99;
        NotifyHUD(HUD_LIVES);
    }
    static void Orbs(u8 &orbs, u8 &lives, u8 n) {
        orbs += n;
        if (orbs > 99) {
            orbs -= 99;
            Lives(lives, 1);
            PlaySoundEffect(FX_UNNAMED_EXTRA_LIFE, 0xA0, 0);
        }
        NotifyHUD(HUD_CLAY);
    }
    static void PhoenixHands(u8 &hands, u8 n) {
        hands += n;
        if (hands > 7) hands = 7;
        NotifyHUD(HUD_PHOENIX_HANDS);
    }
    static void PhartHeads(u8 &heads, u8 n) {
        heads += n;
        if (heads > 7) heads = 7;
        NotifyHUD(HUD_PHART_HEADS);
    }
    static void UniverseEnemas(u8 &enemas, u8 n) {
        enemas += n;
        if (enemas > 7) enemas = 7;
        NotifyHUD(HUD_ENEMAS);
    }
    static void Icons1970(u8 &icons, u8 n) {
        icons += n;
        if (icons > 3) icons = 3;
        NotifyHUD(HUD_ICONS_1970);
    }
    static void SwirlyQs(u8 &total, u8 &held, u8 n) {
        total += n;
        if (total > 48) total = 48;
        held += n;
        if (held > 3) held = 3;
        NotifyHUD(HUD_SWIRLY_QS);
    }
    static void SuperWillies(u8 &willies, u8 n) {
        willies += n;
        if (willies > 7) willies = 7;
        NotifyHUD(HUD_WILLIES);
    }
};

#endif
