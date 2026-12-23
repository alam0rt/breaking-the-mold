/*
 * The button codes. The last eight buttons pressed are kept in a ring and
 * compared with the 22 codes after every press.
 *
 * @switch CheckCheatCodeInput jtbl_80012700
 */
#include "game.hh"
#include "asset_names.hh"

extern "C" {
extern u16 g_GameFlags;
extern u16 g_CheatCodeTable[22][8] asm("D_8009DAE0");
u16 GetLevelFlags(u8 *level);
u8 GetCurrentLevelAssetIndex(u8 *level);
void ResetPlayerUnlocksByLevel(PlayerState *s, u8 level);
void PlaySoundEffect(u32 id, s32 pan, s32 flag);
void ApplyRandomRGBEffect(Player *p);
}
/* Not a menu, results, underwater, running, flying or gliding level. */
static inline u8 IsPlatformLevel(u8 *level) {
    return !(GetLevelFlags(level) & 0x400) && !(GetLevelFlags(level) & 0x200) && !(GetLevelFlags(level) & 0x2000)
        && !(GetLevelFlags(level) & 0x100) && !(GetLevelFlags(level) & 0x10) && !(GetLevelFlags(level) & 4);
}

extern "C" u8 CheckCheatCodeInput(GameState *gs) {
    if (!gs->pad->pressed) return 0;
    gs->keys[gs->keyPos] = gs->pad->pressed;
    gs->keyPos++;
    if (gs->keyPos >= 8) gs->keyPos = 0;
    u8 code;
    for (code = 0; code < 22; code++) {
        u8 k = gs->keyPos;
        s16 i;
        for (i = 0; i < 8; i++) {
            if (gs->keys[k] != g_CheatCodeTable[code][i]) break;
            k++;
            if (k >= 8) k = 0;
        }
        if (i >= 8) break;
    }
    if (code < 22) {
        PlaySoundEffect(FX_MENU_SELECT, 0xA0, 1);
        switch (code) {
        case 0:
            g_GameFlags ^= 0x80;
            if (g_GameFlags & 0x80) g_GameFlags &= ~0x40;
            return 1;
        case 1:
        case 2:
            g_pPlayerState->lives = 99;
            g_pPlayerState->bullets = 20;
            g_pPlayerState->powerups |= 1;
            g_pPlayerState->phoenixHands = 7;
            g_pPlayerState->phartHeads = 7;
            g_pPlayerState->universeEnemas = 7;
            g_pPlayerState->superWillies = 7;
            if (code == 2) {
                g_pPlayerState->icons1970 = 3;
                g_pPlayerState->swirlyQs = 3;
                g_pPlayerState->swirlyQTotal = 48;
            }
            ResetPlayerUnlocksByLevel(g_pPlayerState, GetCurrentLevelAssetIndex(g_pGameState->level));
            break;
        case 3: g_pPlayerState->bullets = 20; break;
        case 4: g_pPlayerState->powerups |= 1; break;
        case 5: g_pPlayerState->lives = 99; break;
        case 6:
            g_pPlayerState->universeEnemas = 7;
            ResetPlayerUnlocksByLevel(g_pPlayerState, GetCurrentLevelAssetIndex(g_pGameState->level));
            break;
        case 7:
            g_pPlayerState->phoenixHands = 7;
            ResetPlayerUnlocksByLevel(g_pPlayerState, GetCurrentLevelAssetIndex(g_pGameState->level));
            break;
        case 8:
            g_pPlayerState->superWillies = 7;
            ResetPlayerUnlocksByLevel(g_pPlayerState, GetCurrentLevelAssetIndex(g_pGameState->level));
            break;
        case 9:
            g_pPlayerState->phartHeads = 7;
            ResetPlayerUnlocksByLevel(g_pPlayerState, GetCurrentLevelAssetIndex(g_pGameState->level));
            break;
        case 10: g_pPlayerState->swirlyQs = 3; break;
        case 11: g_pPlayerState->icons1970 = 3; break;
        case 12: gs->nextLevel = GetCurrentStageIndex(gs->level) + 1; return 1;
        case 13: gs->nextLevel = 99; return 1;
        case 14: g_GameFlags ^= 1; return 1;
        case 15: gs->frameStep = !gs->frameStep; return 1;
        case 16:
            if (IsPlatformLevel(gs->level)) ApplyRandomRGBEffect(((Player *)gs->subject));
            return 1;
        case 17:
            if (IsPlatformLevel(gs->level)) ((Player *)gs->subject)->afterimages = 1;
            return 1;
        case 18:
            g_GameFlags ^= 2;
            g_GameFlags &= ~4;
            return 1;
        case 19: gs->addPlayer = 1; return 1;
        case 20:
            if (IsPlatformLevel(gs->level)) ((Player *)gs->subject)->tiny = 1;
            return 1;
        case 21:
            if (IsPlatformLevel(gs->level)) ((Player *)gs->subject)->fireHeads = 1;
            return 1;
        }
    }
    return 0;
}
