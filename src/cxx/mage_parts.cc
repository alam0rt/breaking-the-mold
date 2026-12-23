/*
 * What the Monkey Mage carries: the staff, and the glow of the shield.
 *
 * @symbol __6EntityUisssUc       InitEntitySprite
 * @symbol __6EntityPUisss       InitEntityWithSprite
 * @symbol __5Staffss            InitMonkeyMageLightningEntity
 * @symbol _vt.5Staff            D_80011328
 * @symbol __7Sparkless          InitBackgroundSparkleEntity
 * @symbol _vt.7Sparkle          D_80011348
 * @const MonkeyMageLightningState_Idle D_800A5B60
 */
#include "game.hh"
#include "asset_names.hh"
extern "C" { extern u32 D_8009BACC[]; void SetEntityAnimationState(Entity *e); }
struct Staff : Entity {
    u8 count, p101; u8 p102[2]; s32 p104; s16 homeX, homeY; u8 p10C, p10D, p10E[2]; /* 100 .. 10D */
    void Idle() asm("MonkeyMageLightningState_Idle");
    void MovePath() asm("ApplyAnimationPositionOffsets");
    Staff(s16 px, s16 py);
    ~Staff();
};
Staff::Staff(s16 px, s16 py) : Entity(D_8009BACC, 0x3D4, px, py) {
        allocSize = 0x447;
        homeX = px;
        homeY = py;
        p101 = 0;
        p104 = 0;
        p10D = 1;
        ctx->SetBlend(1);
        SetRender((TickFn)&Staff::MovePath);
        count = 5;
        EntitySetState(this, (TickFn)&Staff::Idle);
}
struct Sparkle : Entity {
    u8 p100, glow;
    void Tick() asm("BackgroundSparkleFadeTickCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("BackgroundSparkleContactEventHandler");
    Sparkle(s16 px, s16 py);
    ~Sparkle();
};
Sparkle::Sparkle(s16 px, s16 py) : Entity(SPR_BOSS_WIZARD_INVULNERABLE_BUBBLE, 0x3C0, px, py, 0) {
        allocSize = 0x447;
        ctx->SetBlend(1);
        SetEntityAnimationState(this);
        SetEvent((EventFn)&Sparkle::OnEvent);
        SetTick((TickFn)&Sparkle::Tick);
        glow = 0;
}
void Sparkle::Tick() {
    if (glow) {
        glow--;
        u8 v = (glow >= 11 ? (20 - glow) << 4 : glow << 4) + 0x40;
        ctx->SetColour(v, v, 0x40);
    }
    Update();
}
