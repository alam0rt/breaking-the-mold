/*
 * Klogg throws things to either side, as a list says.
 *
 * @symbol __6ThrownUissUc InitConditionalStateEntity
 */
#include "game.hh"
#include "asset_names.hh"
struct Throw { u8 left, right, p02; };
extern "C" Throw *D_8009BA34[];
struct Thrown : Entity { u8 p100[8]; Thrown(u32 sprite, s16 px, s16 py, u8 kind); };
struct Klogg : Entity {
    u8 p100[7], step; s32 p108; u8 stage;   /* 107, 10C */
    void Move() asm("KloggSetMoveState");
    void Tick() asm("KloggUpdateWithSound");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityCollision_EnemyHitWithCallback");
    void ThrowThings() asm("KloggSpawnProjectilesCallback");
};
void Klogg::ThrowThings() {
    u8 kind = D_8009BA34[stage][step].left;
    if (kind == 1) AddEntityToSortedRenderList(g_pGameState, new Thrown(SPR_BOSS_KLOGG_DROP_BAD, x - 0x30, y - 0x20, 1));
    else if (kind == 2) AddEntityToSortedRenderList(g_pGameState, new Thrown(SPR_BOSS_KLOGG_DROP_GOOD, x - 0x30, y - 0x20, 0));
    kind = D_8009BA34[stage][step].right;
    if (kind == 1) AddEntityToSortedRenderList(g_pGameState, new Thrown(SPR_BOSS_KLOGG_DROP_BAD, x + 0x30, y - 0x20, 1));
    else if (kind == 2) AddEntityToSortedRenderList(g_pGameState, new Thrown(SPR_BOSS_KLOGG_DROP_GOOD, x + 0x30, y - 0x20, 0));
    SetRender(0);
    SetQueued((TickFn)&Klogg::Move);
    step++;
    if (D_8009BA34[stage][step].left == 3) step = 0;
    SetTick((TickFn)&Klogg::Tick);
    SetEvent((EventFn)&Klogg::OnEvent);
    SetEntitySpriteId(this, SPR_KLOGG_SHOOT, 1);
}
