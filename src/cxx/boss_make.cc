/*
 * Making the bosses, and what happens during their death animations.
 *
 * @symbol __6EntityUisssUc       InitEntitySprite
 * @symbol __6EntityPUisss       InitEntityWithSprite
 * @symbol __5EnemyP8SpawnDefPUi CreateCollectibleFromSpawn
 * @symbol __7BossBarUis         InitBonusItemEntity
 * @symbol __5SkullUissP6EntityUc InitCircularPlatformEntity
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 * @symbol __6DebrisUissiiii     InitDebrisParticleEntity
 * @symbol __11LayerSpritePUiG5PointsUc InitScrollingLayerEntity
 * @symbol __11FadeOverlay       CreateFadeOverlayEntity
 * @symbol __9SmokeRingsssi      InitScaledMenuEntityWithChild
 * @symbol __9RoundBallssUc      InitJoeHeadJoeBallRegular
 * @symbol __9SpikyBallssUcs    InitJoeHeadJoeBallSpiky
 * @symbol __11SpecialBallssUc   InitJoeHeadJoeBallSpecial
 * @symbol __10MonkeyMageP8SpawnDef InitMonkeyMageBoss
 * @symbol __12ShrineyGuardP8SpawnDef InitShrineyGuardBoss
 * @symbol __10JoeHeadJoeP8SpawnDef InitJoeHeadJoeBoss
 * @symbol __10GlennYntisP8SpawnDef InitGlennYntisBoss
 * @symbol __5KloggP8SpawnDef    InitKloggBoss
 * @symbol _vt.10GlennYntis      D_800112C8
 * @symbol _vt.5Klogg            D_80011268
 * @symbol _vt.10MonkeyMage      D_80011308
 * @symbol _vt.5Staff            D_80011328
 * @symbol _vt.7Sparkle          D_80011348
 * @symbol _vt.12ShrineyGuard    D_800112A8
 * @symbol _vt.10JoeHeadJoe      D_80011288
 * @symbol _vt.7BossBar          D_800112E8
 * @const MonkeyMageLightningState_Idle D_800A5B60
 * @const MonkeyMageState_Idle   D_800A5B70
 * @const BossRandomAttackChoice D_800A5BE8
 * @const JoeHeadJoeDeathAnimState D_800A5C28
 * @const JoeHeadJoeState_Hit    D_800A5C30
 * @const GlennYntisState_Idle D_800A5B90
 * @const KloggState_Idle D_800A5C58
 * @const JoeHeadJoeClearVoice D_800A5C48
 * @const JoeHeadJoeClearVoiceAlt D_800A5C50
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
extern "C" { u8 JoeHeadJoeCheckPlayerInAttackRange(Entity *joe); void JoeHeadJoeState_Turn(Entity *joe); }

struct Enemy;
extern "C" {
extern u32 D_8009BA64[], D_8009BAE4[], D_8009BA48[], D_8009BA88[], D_8009BAAC[], D_8009BACC[];
extern Point D_8009B860[], D_8009BBA8[], D_8009BB04[];
void AddToUpdateQueue(GameState *gs, Entity *e);
void SetEntityAnimationState(Entity *e);
void EntitySetRenderFlags(Entity *e, s32 flags);
s16 CalcEntityYFromTileHeight(Entity *e, u8 tile, s16 px, s16 py);
}
struct Enemy : Entity {
    SpawnDef *spawn;                        /* 100 */
    u8 p104[4]; Entity *attacker; u8 p10C, hasDebris, p10E[2]; /* 108, 10D */
    Enemy(SpawnDef *s, u32 *sprites);
    ~Enemy();
    /* Come down onto the floor, if there is one below. */
    void StandOnFloor() {
        u8 tile = EntityApplyMovementCallbacks(this, x, y + 2);
        if (tile && tile < 0x3C) y = CalcEntityYFromTileHeight(this, tile, x, y + 2);
    }
    void Explode(s16 dx, s16 dy) asm("SpawnCollectibleParticles");
    void MovePath() asm("ApplyAnimationPositionOffsets");
};
struct SmokeRing : EntityBase { u8 p1C[0x10]; SmokeRing(s16 x, s16 y, s16 z, s32 scale); };

/* The row of hearts for the boss. */
struct BossBar : Entity {
    u8 shown;                               /* 100 */
    void Tick() asm("BossHPBarTickCallback");
    s16 PlainX(s16 v) asm("GetWorldPositionX");
    s16 PlainY(s16 v) asm("GetWorldPositionY");
    BossBar(u32 sprite, s16 dy);
    ~BossBar();
};
struct Skull : Entity { u8 p100[0x30]; Skull(u32 sprite, s16 x, s16 y, Entity *owner, u8 number); };
struct Staff : Entity {
    u8 count, p101; u8 p102[2]; s32 p104; s16 homeX, homeY; u8 p10C, p10D, p10E[2]; /* 100 .. 10D */
    void Idle() asm("MonkeyMageLightningState_Idle");
    void MovePath() asm("ApplyAnimationPositionOffsets");
    Staff(s16 px, s16 py) : Entity(D_8009BACC, 0x3D4, px, py) {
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
    ~Staff();
};
struct Sparkle : Entity {
    u8 p100, glow;
    void Tick() asm("BackgroundSparkleFadeTickCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("BackgroundSparkleContactEventHandler");
    Sparkle(s16 px, s16 py) : Entity(SPR_BOSS_WIZARD_INVULNERABLE_BUBBLE, 0x3C0, px, py, 0) {
        allocSize = 0x447;
        ctx->SetBlend(1);
        SetEntityAnimationState(this);
        SetEvent((EventFn)&Sparkle::OnEvent);
        SetTick((TickFn)&Sparkle::Tick);
        glow = 0;
    }
    ~Sparkle();
};
struct MonkeyMage : Enemy {
    u8 p110, shielded, open, p113; Entity *parts[6]; s32 p12C; Entity *staff, *shield; /* 111 .. 134 */
    u8 p138[8], type, p141[3]; s32 voice;   /* 140, 144 */
    void Idle() asm("MonkeyMageState_Idle");
    MonkeyMage(SpawnDef *s);
    ~MonkeyMage();
};
MonkeyMage::MonkeyMage(SpawnDef *s) : Enemy(s, D_8009BA48) {
    voice = -1;
    g_pPlayerState->bossHP = 5;
    AddEntityToSortedRenderList(g_pGameState, new BossBar(SPR_BOSS_WIZARD_POINTER, 0));
    type = spawn->group;
    allocSize = 0x442;
    mask = 4;
    p70 = 0;
    shielded = 1;
    open = 0;
    p12C = 0;
    StandOnFloor();
    for (s16 i = 0; i < 6; i++) {
        parts[i] = new Skull(SPR_PLATFORM_BALL_C, x + D_8009B860[i].x, y + D_8009B860[i].y, this, i);
        AddEntityToSortedRenderList(g_pGameState, parts[i]);
        AddToUpdateQueue(g_pGameState, parts[i]);
    }
    staff = new Staff(x, y);
    AddEntityToSortedRenderList(g_pGameState, staff);
    AddToUpdateQueue(g_pGameState, staff);
    shield = new Sparkle(x, y);
    AddEntityToSortedRenderList(g_pGameState, shield);
    EntitySetState(this, (TickFn)&MonkeyMage::Idle);
}

BossBar::BossBar(u32 sprite, s16 dy) : Entity(sprite, 10000, 162, dy + 244, 0) {
    SetTick((TickFn)&BossBar::Tick);
    SetAnimationTargetFrameIndex(this, 0);
    SetAnimationFrameIndex(this, 0);
    EntitySetRenderFlags(this, 0);
    SetXform((CoordFn)&BossBar::PlainX);
    SetYform((CoordFn)&BossBar::PlainY);
    shown = g_pPlayerState->bossHP;
}
void BossBar::Tick() {
    s16 left;
    s32 lost = shown - g_pPlayerState->bossHP;
    left = lost;
    if (shown - 1 < lost) {
    if (g_pPlayerState->bossHP == 0) g_pGameState->Send(EV_GAME, 0, this);
        left = shown - 1;
    }
    if (frame != left) {
        SetAnimationTargetFrameIndex(this, left);
        SetAnimationFrameIndex(this, left);
        EntitySetRenderFlags(this, 0);
    }
    Update();
}

struct GlennYntis : Enemy {
    u8 type, p111[7]; s32 voice;            /* 110, 118 */
    void Idle() asm("GlennYntisState_Idle");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("GlennYntisEventHandler");
    GlennYntis(SpawnDef *s);
    ~GlennYntis();
};
GlennYntis::GlennYntis(SpawnDef *s) : Enemy(s, D_8009BA64) {
    g_pPlayerState->bossHP = 5;
    AddEntityToSortedRenderList(g_pGameState, new BossBar(SPR_BOSS_YNT_POINTER, 0));
    type = spawn->group;
    StandOnFloor();
    SetEvent((EventFn)&GlennYntis::OnEvent);
    SetRender((TickFn)&Enemy::MovePath);
    voice = -1;
    EntitySetState(this, (TickFn)&GlennYntis::Idle);
}

struct ShrineyGuard : Enemy {
    u8 type, p111, wait, p113, p114, p115;  /* 110 .. 115 */
    void Choose() asm("BossRandomAttackChoice");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("ShrineyGuardBossEventHandler");
    ShrineyGuard(SpawnDef *s);
    ~ShrineyGuard();
};
ShrineyGuard::ShrineyGuard(SpawnDef *s) : Enemy(s, D_8009BA88) {
    g_pPlayerState->bossHP = 3;
    AddEntityToSortedRenderList(g_pGameState, new BossBar(SPR_SHRINEY_GUARD_BASE, -4));
    x = WorldX();
    y = WorldY();
    scaleX = 0x10000;
    scaleY = 0x10000;
    SetSize(0x10000);
    SetXform(0);
    SetYform(0);
    type = spawn->group;
    StandOnFloor();
    SetEvent((EventFn)&ShrineyGuard::OnEvent);
    p114 = 0;
    wait = 0;
    EntitySetState(this, (TickFn)&ShrineyGuard::Choose);
    wait = 180;
    p115 = 1;
}

struct RoundBall : Entity { u8 p100[4]; RoundBall(s16 x, s16 y, u8 flip); };
struct SpikyBall : Entity { u8 p100[8]; SpikyBall(s16 x, s16 y, u8 flip, s16 bounces); };
struct SpecialBall : Entity { SpecialBall(s16 x, s16 y, u8 flip); };
struct JoeHeadJoe : Enemy {
    u8 type, p111; u16 wait; u8 ball, p115, p116, p117; s32 voice; /* 110 .. 118 */
    void Die() asm("JoeHeadJoeDeathAnimState");
    void Hit() asm("JoeHeadJoeState_Hit");
    void Rest() asm("JoeHeadJoeSetIdleState");
    void Hurt() {
        p115 = 0;
        g_pPlayerState->bossHP--;
        if (g_pPlayerState->bossHP == 0) EntitySetState(this, (TickFn)&JoeHeadJoe::Die);
        else EntitySetState(this, (TickFn)&JoeHeadJoe::Hit);
    }
    s32 OnAttack(u16 ev, u32 arg, Entity *from) asm("JoeHeadJoeAttackEventHandler");
    s32 Say(u32 id) { return PlayEntityPositionSound(this, id); }
    void Shout(u32 id) { *(volatile s32 *)&voice = PlayEntityPositionSound(this, id); }
    void LookForPlayer() asm("JoeHeadJoeMoveAndCheckAttack");
    void Throwing() asm("JoeHeadJoe_CheckAttackAndUpdate");
    void Bouncing() asm("JoeHeadJoeUpdateWithCollisionCheck");
    s32 OnBounce(u16 ev, u32 arg, Entity *from) asm("JoeHeadJoeBounceEventHandler");
    void ThrowOver() asm("JoeHeadJoeClearVoice");
    void BounceOver() asm("JoeHeadJoeClearVoiceAlt");
    JoeHeadJoe(SpawnDef *s);
    ~JoeHeadJoe();
};
JoeHeadJoe::JoeHeadJoe(SpawnDef *s) : Enemy(s, D_8009BAAC) {
    g_pPlayerState->bossHP = 5;
    AddEntityToSortedRenderList(g_pGameState, new BossBar(SPR_BOSS_JOEHEAD_POINTER, 0));
    voice = -1;
    x = WorldX();
    y = WorldY();
    scaleX = 0x10000;
    scaleY = 0x10000;
    SetSize(0x10000);
    SetXform(0);
    SetYform(0);
    type = spawn->group;
    StandOnFloor();
    SetRender((TickFn)&Enemy::MovePath);
    Rest();
    wait = 180;
    ball = 0;
    p115 = 0;
    p116 = 0;
}
s32 JoeHeadJoe::OnAttack(u16 ev, u32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_SHOT:
        Hurt();
        if (from == attacker) attacker = 0;
        result = (s32)this;
        break;
    case EV_STOMPED:
        Hurt();
        break;
    case EV_CLAIM:
        if (!attacker) {
            attacker = from;
            result = 1;
        }
        break;
    case EV_ANIM_CUE:
        if (arg == 0x684D3884) {
            if (ball == 0) {
                s32 dx = -18;
                if (flipX) dx = 18;
                AddEntityToSortedRenderList(g_pGameState, new RoundBall(x + dx, y - 62, flipX));
                PlayEntityPositionSound(this, FX_BOSS_HEAD_ATTACK_01);
            } else if (ball == 1) {
                s32 dx = -42;
                if (flipX) dx = 42;
                s32 bounces = 2;
                if (g_pPlayerState->bossHP < 2) bounces = 4;
                else if (g_pPlayerState->bossHP < 3) bounces = 3;
                AddEntityToSortedRenderList(g_pGameState, new SpikyBall(x + dx, y - 44, flipX, bounces));
                PlayEntityPositionSound(this, FX_BOSS_HEAD_ATTACK_01);
            } else {
                s32 dx = -20;
                if (flipX) dx = 20;
                AddEntityToSortedRenderList(g_pGameState, new SpecialBall(x + dx, y - 32, flipX));
                PlayEntityPositionSound(this, FX_BOSS_HEAD_ATTACK_02);
            }
        }
        break;
    }
    return result;
}

struct DyingBoss : Enemy {
    u8 p110[4], kloggStep, p115, glennStep; /* 114, 116 */
    void Burst(s16 dx, s16 dy) asm("SpawnParticleAndMenuEntity");
    s32 KloggDying(u16 ev, u32 arg, Entity *from) asm("KloggDeathEventHandler");
    s32 GlennDying(u16 ev, u32 arg, Entity *from) asm("GlennYntisDeathEventHandler");
};
#define PIECE(sprite) AddEntityToSortedRenderList(g_pGameState, new Debris(sprite, pos.x, pos.y, baseScaleX))
void DyingBoss::Burst(s16 dx, s16 dy) {
    Point pos;
    pos.x = x + dx;
    pos.y = y + dy;
    Particle *burst = new Particle(SPR_FX_EXPLODE_NORMAL, pos, flipX, baseScaleX, 0x3D4, 0);
    burst->ctx->SetBlend(1);
    AddEntityToSortedRenderList(g_pGameState, burst);
    AddToZOrderList(g_pGameState, new SmokeRing(ToWorldX(pos.x), ToWorldY(pos.y), 0x3D3, baseScaleX));
}
void Enemy::Explode(s16 dx, s16 dy) {
    Point pos;
    pos.x = x + dx;
    pos.y = y + dy;
    Particle *burst = new Particle(SPR_FX_EXPLODE_NORMAL, pos, flipX, baseScaleX, 0x3D4, 0);
    burst->ctx->SetBlend(1);
    AddEntityToSortedRenderList(g_pGameState, burst);
    AddToZOrderList(g_pGameState, new SmokeRing(ToWorldX(pos.x), ToWorldY(pos.y), 0x3D3, baseScaleX));
    if (hasDebris) {
        PIECE(SPR_SKULL_EXPLODE_PIECE_02);
        PIECE(SPR_SKULL_EXPLODE_PIECE_03);
        PIECE(SPR_SKULL_EXPLODE_PIECE_04);
    }
}
s32 DyingBoss::KloggDying(u16 ev, u32 arg, Entity *from) {
    switch (ev) {
    case EV_ANIM_CUE:
        switch (arg) {
        case 0x80CA433: {
            Point pos;
            pos.x = 0;
            pos.y = 0;
            AddEntityToBothLists(g_pGameState, new LayerSprite(D_8009C288, pos, 9000, 1));
            break;
        }
        case 0xE1C40AD: {
            Point pos;
            pos.x = x + D_8009BBA8[kloggStep].x;
            pos.y = y + D_8009BBA8[kloggStep].y;
            PIECE(SPR_BOSS_KLOGG_PIECE_02);
            PIECE(SPR_BOSS_KLOGG_PIECE_03);
            PIECE(SPR_BOSS_KLOGG_PIECE_04);
            PIECE(SPR_BOSS_KLOGG_PIECE_05);
            kloggStep++;
            break;
        }
        case 0x63C00AD:
            AddEntityToSortedRenderList(g_pGameState, new Debris(SPR_BOSS_KLOGG_PIECE_01, x, y, baseScaleX, 0x10000, -0x40000, 0x800));
            break;
        case 0x21444AD: {
            Point pos;
            pos.x = x;
            pos.y = y;
            AddEntityToSortedRenderList(g_pGameState, new Particle(SPR_BOSS_KLOGG_PIECE_BIG, pos, flipX, baseScaleX, 0x3D4, 0));
        }
        case 0xC44CB02:
            Burst(D_8009BBA8[kloggStep].x, D_8009BBA8[kloggStep].y);
            kloggStep++;
            break;
        case 0x46384180:
            g_pGameState->canPause = 0;
            AddToZOrderList(g_pGameState, new FadeOverlay);
            break;
        }
        break;
    case EV_ANIM_END:
        EntityProcessCallbackQueue(this);
        break;
    }
    return 0;
}
s32 DyingBoss::GlennDying(u16 ev, u32 arg, Entity *from) {
    switch (ev) {
    case EV_ANIM_CUE:
        switch (arg) {
        case 0xC44CB02:
            Explode(D_8009BB04[glennStep].x, D_8009BB04[glennStep].y);
            glennStep++;
            break;
        case 0x80CA433: {
            Point pos;
            pos.x = 0;
            pos.y = 0;
            AddEntityToBothLists(g_pGameState, new LayerSprite(D_8009C288, pos, 9000, 1));
            break;
        }
        case 0x6284680:
        case 0x629C680:
        case 0x62AC680: {
            Point pos;
            pos.x = x + D_8009BB04[glennStep].x;
            pos.y = y + D_8009BB04[glennStep].y;
            PIECE(SPR_BOSS_YNT_PIECE_01);
            PIECE(SPR_BOSS_YNT_PIECE_02);
            PIECE(SPR_BOSS_YNT_PIECE_03);
            glennStep++;
            break;
        }
        case 0x6394380:
            AddEntityToSortedRenderList(g_pGameState, new Debris(SPR_BOSS_YNT_PIECE_HEAD, x, y - 160, baseScaleX, -0x10000, -0x70000, 0x800));
            break;
        case 0x46384180:
            g_pGameState->canPause = 0;
            AddToZOrderList(g_pGameState, new FadeOverlay);
            break;
        }
        break;
    case EV_ANIM_END:
        EntityProcessCallbackQueue(this);
        break;
    }
    return 0;
}

/* Klogg stands on nothing, so he is built straight on Entity. */
struct Klogg : Entity {
    SpawnDef *spawn; s16 p104; u8 type, p107; s32 p108; u8 p10C, p10D[3]; s32 voice; u8 p114[2]; s16 p116; /* 100 .. 116 */
    void Start() asm("KloggState_Idle");
    Klogg(SpawnDef *s);
    ~Klogg();
};
Klogg::Klogg(SpawnDef *s) : Entity(D_8009BAE4, 0x3CA, s->x, s->y) {
    allocSize = 900;
    spawn = s;
    g_pPlayerState->bossHP = 5;
    AddEntityToSortedRenderList(g_pGameState, new BossBar(SPR_BOSS_KLOGG_POINTER, 0));
    type = spawn->group;
    p107 = 0;
    p108 = 0;
    p104 = 0;
    p116 = 0;
    EntitySetState(this, (TickFn)&Klogg::Start);
    p10C = 0;
    mask = 4;
    p70 = 0;
    voice = PlayEntityPositionSound(this, FX_BOSS_KLOGG_IDLE);
}

void JoeHeadJoe::LookForPlayer() {
    s16 dx = -0x30;
    p117 = 1;
    p116 = 0;
    if (flipX) dx = 0x30;
    if (EntityApplyMovementCallbacks(this, x + dx, y + 8) != 0x65) {
        if (!JoeHeadJoeCheckPlayerInAttackRange(this)) {
            p117 = 0;
            wait = 40;
            if (ball == 0) wait = 70;
            if (g_pPlayerState->bossHP >= 2) wait += 30;
            if (g_pPlayerState->bossHP) wait += 20;
            SetTick((TickFn)&JoeHeadJoe::Throwing);
            SetEvent((EventFn)&JoeHeadJoe::OnAttack);
            SetEntitySpriteId(this, SPR_BOSS_JOEHEAD_IDLE_1, 1);
            do { voice = PlayEntityPositionSound(this, FX_BOSS_HEAD_IDLE_01); } while (0);
            EntitySetCallback(this, (TickFn)&JoeHeadJoe::ThrowOver);
        }
    } else {
        SetTick((TickFn)&JoeHeadJoe::Bouncing);
        SetEvent((EventFn)&JoeHeadJoe::OnBounce);
        SetEntitySpriteId(this, SPR_BOSS_JOEHEAD_WALK, 1);
        SetQueued((TickFn)&JoeHeadJoe::Rest);
        voice = PlayEntityPositionSound(this, FX_SKULL_GRUNT_01);
        EntitySetCallback(this, (TickFn)&JoeHeadJoe::BounceOver);
    }
}
/* Turn round if the player is level and behind. */
extern "C" u8 JoeHeadJoeCheckPlayerInAttackRange(Entity *joe) {
    s16 px = g_pGameState->subject->WorldX();
    s16 py = g_pGameState->subject->WorldY();
    if (py == joe->y && px < joe->x && joe->flipX) {
        JoeHeadJoeState_Turn(joe);
        return 1;
    }
    if (py == joe->y && px > joe->x && !joe->flipX) {
        JoeHeadJoeState_Turn(joe);
        return 1;
    }
    return 0;
}
