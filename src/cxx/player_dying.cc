/*
 * The player falling out of the screen when they die.
 */
#include "player.hh"
#include "asset_names.hh"
#include "cues.hh"
void Player::StartDying() {
    g_pGameState->canPause = 0;
    dying = 1;
    StopSPUVoice(soundHandle);
    soundHandle = PlaySoundEffect(FX_UNNAMED_DYING, 0xA0, 0);
    SetSize(0x30000);
    scaleX = 0x10000;
    scaleY = 0x10000;
    g_pGameState->playerDead = 1;
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
    x = 160;
    y = 120;
    invuln = 0;
    carryX = 0;
    velY = 0;
    SetHandlers((TickFn)&Player::SpinTick, (EventFn)&Player::OnDead, 0, 0);
    SetSprite(SPR_KLAY_DIE_FALL, 1);
    deathLoops = 1;
}
