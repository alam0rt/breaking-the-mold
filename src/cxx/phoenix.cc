/*
 * The Phoenix Hand and the plain shot.
 *
 * @symbol __6EntityUisssUc InitEntitySprite
 * @symbol __9PlainShotssUciUi InitScaledEntityWithSprite
 * @symbol _vt.9PlainShot D_800115C8
 */
#include "game.hh"
struct Projectile : Entity {
    Projectile(u32 *sprites, s16 z, s16 px, s16 py) : Entity(sprites, z, px, py) { }
    Projectile(u32 image, s16 z, s16 px, s16 py) : Entity(image, z, px, py, 0) { }
    void Resize(s32 s) {
        if (s != 0x10000) {
            SetSize(s);
            scaleX = s;
            scaleY = s;
            SetXform((CoordFn)&Placed::ScaleX);
            SetYform((CoordFn)&Placed::ScaleY);
        }
    }
    ~Projectile();
};
struct Phoenix : Projectile {
    u8 turning, wander, angle, p103; s16 speed, p106; Entity *target; /* 100, 104, 108 */
    void Move() asm("HomingProjectile_TrackTarget");
    void Tick() asm("EnemyAIUpdateWithRandomization");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEvent_ClearTargetOnDestroy");
    void Fly() asm("PhoenixHandState_Fly");
    Phoenix(s16 px, s16 py, u8 left, s32 scale);
    ~Phoenix();
};
struct PlainShot : Projectile {
    void Move() asm("EntityMoveHorizontalByFacing");
    void Tick() asm("ProjectileUpdateWithCleanup");
    PlainShot(s16 px, s16 py, u8 left, s32 scale, u32 image);
    ~PlainShot();
};
void Phoenix::Tick() {
    if (--wander == 0) {
        turning = rand() & 7;
        wander = (rand() & 0x1F) + 0x20;
    }
    EntityUpdateCallback(this);
    if (!target && IsEntityOffScreen(this)) g_pGameState->Send(3, 0, this);
    Entity *hit = (Entity *)CollisionCheckWrapper(this, 4, 0x1002, 0);
    if (hit && hit == target) g_pGameState->Send(3, 0, this);
}
PlainShot::PlainShot(s16 px, s16 py, u8 left, s32 scale, u32 image) : Projectile(image, 0x406, px, py) {
    allocSize = 100;
    SetRender((TickFn)&PlainShot::Move);
    SetTick((TickFn)&PlainShot::Tick);
    SetEntityFacingDirection(this, left);
    Resize(scale);
    ctx->SetBlend(1);
    if (tick) (this->*tick)();
}
