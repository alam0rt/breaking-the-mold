/*
 * The flash of the Universe Enema: a particle that starts at four times size.
 *
 * @symbol __6EntityUisssUc InitEntitySprite
 * @symbol _vt.5Spark D_80010BA8
 * @symbol __10EnemaShockG5Pointi InitUniverseEnemaShockEntity
 * @symbol _vt.10EnemaShock D_800108F0
 */
#include "game.hh"
#include "asset_names.hh"
struct Spark : Entity {
    u16 left; u8 ends, p103; Entity *owner; /* 100, 102, 104 */
    void Tick() asm("EntityTimerTickAndNotify");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("DecorHandleCallback");
    Spark(u32 image, Point pos, u8 flip, s32 scale, s32 z, s32 flag) : Entity(image, z, pos.x, pos.y, 0) {
        allocSize = 1200;
        SetTick((TickFn)&Spark::Tick);
        SetEvent((EventFn)&Spark::OnEvent);
        EntitySetRenderFlags(this, flag);
        flipX = flip;
        if (scale != 0x10000) {
            scaleX = scale;
            scaleY = scale;
            SetSize(scale);
            SetXform((CoordFn)&Placed::ScaleX);
            SetYform((CoordFn)&Placed::ScaleY);
        }
        ends = 0;
        left = 0;
        owner = 0;
    }
    ~Spark();
};
struct EnemaShock : Spark {
    u8 p108;
    void Tick() asm("ZOrderChangeAndTimerTick");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("HandleEventAndChangeZOrder");
    EnemaShock(Point pos, s32 scale);
    ~EnemaShock();
};
EnemaShock::EnemaShock(Point pos, s32 scale) : Spark(SPR_FX_UNIVERSE_ENEMA_SHOCK, pos, 0, scale, 0x7D0, 0) {
    ctx->SetBlend(1);
    SetSize(0x40000);
    SetEvent((EventFn)&EnemaShock::OnEvent);
    SetTick((TickFn)&EnemaShock::Tick);
    p108 = 0;
}
