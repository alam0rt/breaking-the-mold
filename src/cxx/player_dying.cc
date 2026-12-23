/*
 * The player falling out of the screen when they die.
 */
#include "game.hh"
#include "asset_names.hh"
extern "C" s32 PlaySoundEffect(u32 id, s32 pan, s32 loop);
struct DyingPlayer : Player {
    void Start() asm("PlayerState_DeathStart");
    void Spin() asm("PlayerState_FallWithRotation");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_DeathDebrisSpawner");
    s16 ScreenX(s16 v) asm("GetWorldPositionX");
    s16 ScreenY(s16 v) asm("GetWorldPositionY");
};
void DyingPlayer::Start() {
    g_pGameState->canPause = 0;
    dying = 1;
    StopSPUVoice(soundHandle);
    soundHandle = PlaySoundEffect(0x4810C2C4, 0xA0, 0);
    SetSize(0x30000);
    scaleX = 0x10000;
    scaleY = 0x10000;
    g_pGameState->playerDead = 1;
    SetXform((CoordFn)&DyingPlayer::ScreenX);
    SetYform((CoordFn)&DyingPlayer::ScreenY);
    x = 160;
    y = 120;
    invuln = 0;
    carryX = 0;
    velY = 0;
    SetHandlers((TickFn)&DyingPlayer::Spin, (EventFn)&DyingPlayer::OnEvent, 0, 0);
    SetEntitySpriteId(this, SPR_KLAY_DIE_FALL, 1);
    deathLoops = 1;
}
