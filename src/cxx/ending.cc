/*
 * The ending screens: pictures appear one by one, then wait for a button.
 */
#include "game.hh"
#include "asset_names.hh"
extern "C" {
extern char D_800A603C[];
void PlaySoundEffect(u32 id, s32 pan, s32 mode);
void initPlayerState(PlayerState *p);
void FindSaveSlotByName(void *level, char *name);
}
struct Ending : Entity {
    Pad *pad; Entity *pictures[12];         /* 100, 104 */
    u8 shown, count; s16 p136; u8 p138[8]; s16 p140, p142, p144, p146; /* 134 .. 146 */
    u8 wait, done, p14A[2], complete, p14D[3]; s32 voice; u16 delay; /* 148 .. 154 */
    void Tick() asm("EndingTickCallback");
    void Reveal() asm("EndingCreditsRevealTick");
    void Pause() asm("EndingCreditsDelayTick");
    void FadeOut() asm("EndingCreditsFadeOutTick");
    void Finish() asm("TriggerEndingSequence");
};
void Ending::Reveal() {
    if ((g_pGameState->frame & 3) == 0) {
        if (shown < count) {
            PlaySoundEffect(FX_MENU_PASSWORD, 160, 0);
            pictures[shown]->ctx->visible = 1;
            shown++;
        } else {
            wait = 60;
            SetTick((TickFn)&Ending::Pause);
        }
    }
    Tick();
}

void Ending::Tick() {
    u8 restart = 0;
    u8 secret = 0;
    if (delay) delay--;
    if (pad->pressed & 0x800) {
        if (done) restart = 1;
        else Finish();
    } else if ((pad->pressed & 0x10) && complete && g_pPlayerState->swirlyQTotal >= 48) {
        if (done) {
            restart = 0;
            secret = 1;
        } else Finish();
    }
    if (!delay) {
        if (restart) {
            g_pGameState->nextLevel = 99;
            if (complete) initPlayerState(g_pPlayerState);
        } else if (secret) {
            FindSaveSlotByName(g_pGameState->level, D_800A603C);
            g_pGameState->nextLevel = 99;
        }
    }
    EntityUpdateCallback(this);
}

void Ending::Finish() {
    done = 1;
    if (!complete) {
        SetTick((TickFn)&Ending::FadeOut);
        PlaySoundEffect(0x02990901, 160, 0);
        u8 i = 0;
        while (1) {
            if (i >= count) break;
            pictures[i]->ctx->visible = 1;
            i++;
        }
    } else SetTick((TickFn)&Ending::Tick);
    p136 = 0;
    p142 = 0;
    p140 = 0;
    p144 = p146;
    StopSPUVoice(voice);
    voice = -1;
    PlaySoundEffect(FX_PICKUP_PRESENT_BALL, 160, 0);
}
