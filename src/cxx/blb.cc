#include "game.hh"

extern "C" void PlaySoundEffect(u32 id, s32 pan, s32 flag);

/* Tell the HUD which counter changed. */
static inline void NotifyHUD(s32 counter) {
    Entity *hud = g_pGameState->hud;
    if (hud) hud->Send(0x1013, counter, 0);
}

extern "C" {
void AddGreenBullets(PlayerState *p, u8 n) {
    p->bullets += n;
    if (p->bullets > 20) p->bullets = 20;
    NotifyHUD(3);
}
static inline void AddLives(PlayerState *p, u8 n) {
    p->lives += n;
    if (p->lives > 99) p->lives = 99;
    NotifyHUD(2);
}
void AddPlayerLives(PlayerState *p, u8 n) { AddLives(p, n); }
void AddPlayerOrbs(PlayerState *p, u8 n) {
    p->orbs += n;
    if (p->orbs > 99) {
        p->orbs -= 99;
        AddLives(p, 1);
        PlaySoundEffect(0x428254E2, 0xA0, 0);
    }
    NotifyHUD(1);
}
void AddPhoenixHands(PlayerState *p, u8 n) {
    p->phoenixHands += n;
    if (p->phoenixHands > 7) p->phoenixHands = 7;
    NotifyHUD(6);
}
void AddPhartHeads(PlayerState *p, u8 n) {
    p->phartHeads += n;
    if (p->phartHeads > 7) p->phartHeads = 7;
    NotifyHUD(7);
}
void AddUniverseEnemas(PlayerState *p, u8 n) {
    p->universeEnemas += n;
    if (p->universeEnemas > 7) p->universeEnemas = 7;
    NotifyHUD(8);
}
void Add1970Icons(PlayerState *p, u8 n) {
    p->icons1970 += n;
    if (p->icons1970 > 3) p->icons1970 = 3;
    NotifyHUD(4);
}
void AddSwirlyQs(PlayerState *p, u8 n) {
    p->swirlyQTotal += n;
    if (p->swirlyQTotal > 48) p->swirlyQTotal = 48;
    p->swirlyQs += n;
    if (p->swirlyQs > 3) p->swirlyQs = 3;
    NotifyHUD(5);
}
void AddSuperWillies(PlayerState *p, u8 n) {
    p->superWillies += n;
    if (p->superWillies > 7) p->superWillies = 7;
    NotifyHUD(9);
}
void TriggerFadeTransition(PlayerState *p) {
    if (p->fadePending) g_pGameState->Send(3, 1, (Entity *)p);
}
}

/* The palette-group fields of GameState (the function name is a wrong guess). */
struct PaletteGroups { u8 p00[0x110]; EntityBase **list; u8 count; };

extern "C" {
void RemoveFromZOrderList(PaletteGroups *z) {
    for (s16 i = 0; i < z->count; i++) delete z->list[i];
    if (z->list) {
        FreeFromHeap(g_pBlbHeapBase, z->list, 0, 0);
        z->list = 0;
        z->count = 0;
    }
}
}
