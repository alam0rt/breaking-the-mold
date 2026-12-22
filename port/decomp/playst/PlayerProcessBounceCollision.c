/* =============================================================================
 * PlayerProcessBounceCollision.c  --  PC-port hazard/bounce tile dispatcher
 * =============================================================================
 * Functional-C body for PlayerProcessBounceCollision
 * (asm/nonmatchings/playst/PlayerProcessBounceCollision.s, 0x1C4).
 * Called with the tile attribute the player just hit. Tile 0xDE on a level
 * with flag bit 15 set spawns the water splash particle (sprite 0x2E2414,
 * z 0x3E9) at the player. Then: if the player's bounce ability flag
 * (PlayerState +0x17 bit 0 via D_800A597C) is set, a 0xB5..0xDF tile switch
 * installs the matching bounce state (jump table D_80011844, state pairs
 * D_800A5D38..D_800A5D74 -- see src/playst.c:3421); with the flag clear the
 * tile is lethal: return-to-Phart-Head-body (D_800A5D78/7C) when +0x144 is
 * armed, else PlayerState_Death (D_800A5D80/84).
 * ========================================================================== */
#include "common.h"
#include "globals.h"

extern u8 *D_800A597C;   /* -> PlayerState */
extern u32 D_800A5D38, D_800A5D3C;   /* 0xB5 bounce right */
extern u32 D_800A5D40, D_800A5D44;   /* 0xB6 bounce up */
extern u32 D_800A5D48, D_800A5D4C;   /* 0xB7 bounce up w/ velocity */
extern u32 PlayerBounceDownMarker asm("D_800A5D50");
extern u32 PlayerBounceDownFn asm("D_800A5D54");        /* 0xC9 */
extern u32 PlayerQuickTurnMarker asm("D_800A5D58");
extern u32 PlayerQuickTurnFn asm("D_800A5D5C");         /* 0xCB */
extern u32 D_800A5D60, D_800A5D64;   /* 0xDD bounce launch */
extern u32 D_800A5D68, D_800A5D6C;   /* 0xDE primary bounce */
extern u32 D_800A5D70, D_800A5D74;   /* 0xDF bounce down fast */
extern u32 PlayerRespawnMarker asm("D_800A5D78");
extern u32 PlayerRespawnFn asm("D_800A5D7C");
extern u32 PlayerDeathMarker asm("D_800A5D80");
extern u32 PlayerDeathFn asm("D_800A5D84");

extern u16 GetLevelFlags(void *ctx);
extern u8 *AllocateFromHeap(void *heap, s32 size, s32 count, s32 flags);
extern void *InitParticleEntity(void *e, u32 spriteId, u32 packedXY, u8 facing,
                                s32 scale, s16 z, u8 flags);
extern void AddEntityToSortedRenderList(void *gs, void *entity);
extern void EntitySetState(void *entity, u32 newMarker, u32 newCallback);

void PlayerProcessBounceCollision(void *entity, s32 tile) {
    u8 *e = (u8 *)entity;
    u8 t = (u8)tile;
    u32 m1, fn;

    if (t == 0xDE &&
        (GetLevelFlags((u8 *)g_pGameState + 0x84) & 0x8000) != 0) {
        u16 x = *(u16 *)(e + 0x68);
        u16 y = *(u16 *)(e + 0x6A);
        u8 *p = AllocateFromHeap(g_pBlbHeapBase, 0x108, 1, 0);
        p = (u8 *)InitParticleEntity(p, 0x2E2414, ((u32)y << 16) | x,
                                     e[0x74], *(s32 *)(e + 0x58), 0x3E9, 0);
        AddEntityToSortedRenderList(g_pGameState, p);
    }

    if (D_800A597C[0x17] & 1) {
        switch (t) {
        case 0xB5: m1 = D_800A5D38; fn = D_800A5D3C; break;
        case 0xB6: m1 = D_800A5D40; fn = D_800A5D44; break;
        case 0xB7: m1 = D_800A5D48; fn = D_800A5D4C; break;
        case 0xC9: m1 = PlayerBounceDownMarker; fn = PlayerBounceDownFn; break;
        case 0xCB: m1 = PlayerQuickTurnMarker; fn = PlayerQuickTurnFn; break;
        case 0xDD: m1 = D_800A5D60; fn = D_800A5D64; break;
        case 0xDE: m1 = D_800A5D68; fn = D_800A5D6C; break;
        case 0xDF: m1 = D_800A5D70; fn = D_800A5D74; break;
        default:
            return;
        }
    } else if (*(u16 *)(e + 0x144) != 0) {
        m1 = PlayerRespawnMarker;
        fn = PlayerRespawnFn;
    } else {
        m1 = PlayerDeathMarker;
        fn = PlayerDeathFn;
    }
    EntitySetState(e, m1, fn);
}
