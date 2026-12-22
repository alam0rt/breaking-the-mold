/*
 * The level files number their objects separately for each of three layers.
 * This turns those numbers into one list, the index of the table of makers.
 *
 * @switch RemapEntityTypesForLevel jtbl_80012158
 * @switch RemapEntityTypesForLevel jtbl_80012390
 * @switch RemapEntityTypesForLevel jtbl_80012628
 */
#include "game.hh"

extern "C" s32 GetLevelFlags(u8 *level);

struct DefNode { DefNode *next; SpawnDef *def; };
struct LevelState { u8 p00[0x28]; DefNode *defs; u8 p2C[0x58]; u8 level[0x10A]; u8 f18E; };

extern "C" void RemapEntityTypesForLevel(LevelState *gs) {
    DefNode *n = gs->defs;
    gs->f18E = 0;
    if (n) do {
        SpawnDef *def = n->def;
        switch (def->p14[0]) {
        case 1:
            switch (def->type) {
            case 5: def->type = 112; break;
            case 6: def->type = 113; break;
            case 7: def->type = 114; break;
            case 8: def->type = 115; break;
            case 9: def->type = 116; break;
            case 10: def->type = 117; break;
            case 21: def->type = 118; break;
            case 22: def->type = 27; break;
            case 23: def->type = 10; break;
            case 24: def->type = 26; break;
            case 45: def->type = 24; break;
            case 25: def->type = 0; break;
            case 26: def->type = 3; break;
            case 27: def->type = 4; break;
            case 28: def->type = 41; break;
            case 29: def->type = 99; break;
            case 30: def->type = 109; break;
            case 33: def->type = 84; break;
            case 34: def->type = 96; break;
            case 35: def->type = 86; break;
            case 36: def->type = 87; break;
            case 37: def->type = 88; break;
            case 48: def->type = 106; break;
            case 49: def->type = 107; break;
            case 50: def->type = 108; break;
            case 64: def->type = 45; break;
            case 65: def->type = 42; break;
            case 66: def->type = 43; break;
            case 67: def->type = 44; break;
            case 68: def->type = 47; break;
            case 69: def->type = 48; break;
            case 70: def->type = 80; break;
            case 81: def->type = 30; break;
            case 82: def->type = 31; break;
            case 83: def->type = 32; break;
            case 84: def->type = 33; break;
            case 85: def->type = 34; break;
            case 86: def->type = 35; break;
            case 87: def->type = 36; break;
            case 88: def->type = 37; break;
            case 89: def->type = 38; break;
            case 90: def->type = 46; break;
            case 101: def->type = 39; break;
            case 102: def->type = 40; break;
            case 103: def->type = 52; break;
            case 105: def->type = 53; break;
            case 106: def->type = 54; break;
            case 107: def->type = 55; break;
            case 109: def->type = 120; break;
            case 127: def->type = 60; break;
            case 141: def->type = 71; break;
            case 142: def->type = 101; break;
            case 143: def->type = 100; break;
            case 144: def->type = 102; break;
            case 145: def->type = 103; break;
            default: def->type = 8; break;
            }
            break;
        case 2:
            if (def->type >= 201 && def->type <= 228) {
                def->group = def->type;
                def->type = 95;
                break;
            }
            switch (def->type) {
            case 2: def->type = 7; break;
            case 3: def->type = 2; break;
            case 8: def->type = 22; break;
            case 9: def->type = 11; break;
            case 10: def->type = 9; break;
            case 11: def->type = 75; break;
            case 12: def->type = 61; break;
            case 13: def->type = 25; break;
            case 14: def->type = 72; break;
            case 16: def->type = 23; break;
            case 21: def->type = 28; break;
            case 22: def->type = 29; break;
            case 23: def->type = 69; break;
            case 24: def->type = 70; break;
            case 25: def->type = 79; break;
            case 26: def->type = 81; break;
            case 27: def->type = 97; break;
            case 28: def->type = 89; break;
            case 29: def->type = 98; break;
            case 30: def->type = 110; break;
            case 31: def->type = 111; break;
            case 41: def->type = 83; break;
            case 42: def->type = 85; break;
            case 43: def->type = 104; break;
            case 44: def->type = 105; break;
            case 45: def->type = 119; break;
            case 61: def->type = 94; break;
            case 62: def->group = 201; def->type = 95; break;
            case 81: def->type = 65; break;
            case 167: if (GetLevelFlags(gs->level) & 0x2000) gs->f18E = 1; break;
            default: def->type = 8; break;
            }
            break;
        case 3:
            switch (def->type) {
            case 43: def->type = 82; break;
            case 4: def->type = 92; break;
            case 24: def->type = 91; break;
            case 44: def->type = 90; break;
            case 5: def->type = 93; break;
            case 25: def->type = 76; break;
            case 6: def->type = 68; break;
            case 26: def->type = 67; break;
            case 46: def->type = 66; break;
            case 8: def->type = 6; break;
            case 28: def->type = 5; break;
            case 48: def->type = 1; break;
            case 14: def->type = 18; break;
            case 34: def->type = 17; break;
            case 54: def->type = 12; break;
            case 11: def->type = 21; break;
            case 31: def->type = 20; break;
            case 51: def->type = 19; break;
            case 7: def->type = 51; break;
            case 27: def->type = 50; break;
            case 47: def->type = 49; break;
            case 15: def->type = 59; break;
            case 35: def->type = 58; break;
            case 55: def->type = 57; break;
            case 16: def->type = 64; break;
            case 36: def->type = 63; break;
            case 56: def->type = 62; break;
            default: def->type = 8; break;
            }
            break;
        default:
            def->type = 8;
            break;
        }
        n = n->next;
    } while (n);
}
