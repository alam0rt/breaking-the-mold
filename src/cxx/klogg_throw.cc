/*
 * Klogg throws things to either side, as a list says.
 *
 * @symbol __9SplitBallUissUc InitConditionalStateEntity
 */
#include "game.hh"
#include "asset_names.hh"
#include "boss.hh"
#include "shot.hh"
struct Throw { u8 left, right, p02; };
extern "C" Throw *D_8009BA34[];
void Klogg::Throw() {
    u8 kind = D_8009BA34[stage][move].left;
    if (kind == 1) AddEntityToSortedRenderList(g_pGameState, new SplitBall(SPR_BOSS_KLOGG_DROP_BAD, x - 0x30, y - 0x20, 1));
    else if (kind == 2) AddEntityToSortedRenderList(g_pGameState, new SplitBall(SPR_BOSS_KLOGG_DROP_GOOD, x - 0x30, y - 0x20, 0));
    kind = D_8009BA34[stage][move].right;
    if (kind == 1) AddEntityToSortedRenderList(g_pGameState, new SplitBall(SPR_BOSS_KLOGG_DROP_BAD, x + 0x30, y - 0x20, 1));
    else if (kind == 2) AddEntityToSortedRenderList(g_pGameState, new SplitBall(SPR_BOSS_KLOGG_DROP_GOOD, x + 0x30, y - 0x20, 0));
    SetRender(0);
    SetQueued((TickFn)&Klogg::Move);
    move++;
    if (D_8009BA34[stage][move].left == 3) move = 0;
    SetTick((TickFn)&Klogg::Tick);
    SetEvent((EventFn)&Klogg::OnEndEvent);
    SetEntitySpriteId(this, SPR_KLOGG_SHOOT, 1);
}
