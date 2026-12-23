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
extern "C" Throw *kloggMoves[] asm("D_8009BA34");
void Klogg::Throw() {
    u8 kind = kloggMoves[stage][move].left;
    if (kind == 1) g_pGameState->Add(new SplitBall(SPR_BOSS_KLOGG_DROP_BAD, x - 0x30, y - 0x20, 1));
    else if (kind == 2) g_pGameState->Add(new SplitBall(SPR_BOSS_KLOGG_DROP_GOOD, x - 0x30, y - 0x20, 0));
    kind = kloggMoves[stage][move].right;
    if (kind == 1) g_pGameState->Add(new SplitBall(SPR_BOSS_KLOGG_DROP_BAD, x + 0x30, y - 0x20, 1));
    else if (kind == 2) g_pGameState->Add(new SplitBall(SPR_BOSS_KLOGG_DROP_GOOD, x + 0x30, y - 0x20, 0));
    SetRender(0);
    SetQueued((TickFn)&Klogg::Move);
    move++;
    if (kloggMoves[stage][move].left == 3) move = 0;
    SetTick((TickFn)&Klogg::Tick);
    SetEvent((EventFn)&Klogg::OnEndEvent);
    SetSprite(SPR_KLOGG_SHOOT, 1);
}
