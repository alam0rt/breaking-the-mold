#ifndef CXX_HUD_COUNTERS_HH
#define CXX_HUD_COUNTERS_HH

/* Only the counter bytes cross this boundary. Each target supplies NotifyHUD
 * and PlaySoundEffect; the PC never needs the PSX entity or member-pointer ABI.
 * Truncate each sum to a byte before clamping; literal limits give cc1plus
 * the original immediate comparisons. */
struct HUDCounters {
    static void Bullets(u8 &bullets, u8 n) {
        bullets += n;
        if (bullets > 20) bullets = 20;
        NotifyHUD(3);
    }
    static void Lives(u8 &lives, u8 n) {
        lives += n;
        if (lives > 99) lives = 99;
        NotifyHUD(2);
    }
    static void Orbs(u8 &orbs, u8 &lives, u8 n) {
        orbs += n;
        if (orbs > 99) {
            orbs -= 99;
            Lives(lives, 1);
            PlaySoundEffect(0x428254E2, 0xA0, 0);
        }
        NotifyHUD(1);
    }
    static void PhoenixHands(u8 &hands, u8 n) {
        hands += n;
        if (hands > 7) hands = 7;
        NotifyHUD(6);
    }
    static void PhartHeads(u8 &heads, u8 n) {
        heads += n;
        if (heads > 7) heads = 7;
        NotifyHUD(7);
    }
    static void UniverseEnemas(u8 &enemas, u8 n) {
        enemas += n;
        if (enemas > 7) enemas = 7;
        NotifyHUD(8);
    }
    static void Icons1970(u8 &icons, u8 n) {
        icons += n;
        if (icons > 3) icons = 3;
        NotifyHUD(4);
    }
    static void SwirlyQs(u8 &total, u8 &held, u8 n) {
        total += n;
        if (total > 48) total = 48;
        held += n;
        if (held > 3) held = 3;
        NotifyHUD(5);
    }
    static void SuperWillies(u8 &willies, u8 n) {
        willies += n;
        if (willies > 7) willies = 7;
        NotifyHUD(9);
    }
};

#endif
