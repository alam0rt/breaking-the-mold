/*
 * Dust and splashes the player's animations ask for by name.
 */
#include "player.hh"
#include "asset_names.hh"
#include "events.hh"
s32 Player::OnFrame(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    switch (ev) {
    case EV_GONE:
        if (from == attached) attached = 0;
        return result;
    case EV_ANIM_CUE:
        switch ((u32)arg) {
        case 0x11022025:
            attachedYOff = 0;
            ShowAttached(SPR_KLAY_IDLE_NIPPLES);
            return result;
        case 0x1020AC7D:
            attachedYOff = 0;
            ShowAttached(SPR_KLAY_IDLE_HEAD_BOUNCE);
            return result;
        case 0x70032814:
            attachedYOff = 0;
            if (PlainScaleY() != 0x10000) {
                attachedYOff = 2;
                if (scaleX == 0xC000) {
                    s32 step = ((u16)y + 2) & 3;
                    if (step == 1 || step == 2) attachedYOff = 3;
                }
            }
            ShowAttached(SPR_KLAY_IDLE_ARM_WAVE);
            return result;
        case 0x1002A434:
            attachedYOff = 0;
            ShowAttached(SPR_KLAY_IDLE_EXPLODE_HEAD);
            attached->ctx->SetBlend(1);
            return result;
        case 0x20833814:
            attachedYOff = 0;
            ShowAttached(SPR_KLAY_IDLE_EXPLODE_SMOKE);
            attached->ctx->SetBlend(1);
            return result;
        }
        break;
    }
    return result;
}
