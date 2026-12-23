/*
 * @symbol _._6Entity       DestroyEntityAndFreeMemory
 * @const MonkeyMageState_Die D_800A5B78
 * @const MonkeyMageState_Hit D_800A5B80
 * @symbol _vt.10MonkeyMage D_80011308
 * @symbol _vt.5Enemy       D_80011388
 * @symbol _._10MonkeyMage  MonkeyMageDestroyCallback
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "boss.hh"
#include "cues.hh"

inline Enemy::~Enemy() { }
MonkeyMage::~MonkeyMage() {
    StopSPUVoice(voice);
    voice = -1;
    for (s16 i = 0; i < NumSkulls(); i++) {
        if (skulls[i]) {
            g_pGameState->RemoveTicking(skulls[i]);
            g_pGameState->RemoveDrawing(skulls[i]->ctx);
            g_pGameState->RemoveSolid(skulls[i]);
            delete skulls[i];
        }
    }
}

s32 MonkeyMage::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_SHOT:
        if (open) LoseHeart();
        if (from == attacker) attacker = 0;
        result = (s32)this;
        break;
    case EV_STOMPED:
        if (open) LoseHeart();
        break;
    case EV_CLAIM:
        if (!attacker) {
            attacker = from;
            result = 1;
        }
        break;
    case EV_RIDER_ON:
        held = from;
        break;
    case EV_ANIM_CUE:
        switch ((u32)arg) {
        case CUE_MAGE_SHIELD_OFF: {
            Shield *s = shield;
            s->off = 1;
            s->SetLastFrame(-1);
            s->SetFrameByCue(CUE_LOOP_END);
            open = 1;
            touchHarm = 0;
            break;
        }
        case CUE_MAGE_SHIELD_ON: {
            Shield *s = shield;
            s->ctx->visible = 1;
            s->off = 0;
            s->SetLoops(1);
            s->SetLoopByCue(CUE_LOOP_START);
            s->SetLastByCue(CUE_LOOP_END);
            s->SetFrame(0);
            TakeSkull();
            open = 0;
            touchHarm = 1;
            break;
        }
        case CUE_MAGE_HUM:
            if (voice == -1) voice = Play(FX_BOSS_WIZARD_IDLE);
            break;
        }
        break;
    }
    return result;
}

struct TimedEffect : Entity {
    u8 p100, expired, timer;                /* 101, 102 */
    void Tick() asm("EntityTickWithTimer");
};

void TimedEffect::Tick() {
    if (timer && --timer == 0) ProcessQueue();
    Update();
    if (expired) g_pGameState->Send(EV_REMOVE, 0, this);
}
