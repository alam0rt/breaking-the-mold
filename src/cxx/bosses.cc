/*
 * The bosses and everything they throw.
 */
#include "asset_names.hh"
#include "boss.hh"
#include "shot.hh"
#include "platform.hh"

/* Play the start once, then loop between two marked frames. */
#define LOOP_BETWEEN_MARKS(e, first) \
    e->SetLoopByCue(first); \
    e->SetLastByCue(CUE_LOOP_END); \
    e->SetFrame(0)

#define PIECE(sprite) g_pGameState->Add(new Debris(sprite, pos.x, pos.y, baseScaleX))

struct TimedEffect : Entity {
    u8 p100, expired, timer;                /* 101, 102 */
    void Tick() asm("EntityTickWithTimer");
};
struct BoltLight : Entity {
    u8 p100, done, left, p103; Entity *owner; s32 p108; u8 fading, p10D; /* 101, 104, 10C */
    void Tick() asm("MonkeyMageLightningLightTickCallback");
};
#define ANY(t) t[(u8)(rand() % 3)]

Point skullPlaces[] asm("D_8009B860") = {
    {-160, -32}, {-160, -32}, {-160, -32}, {144, -32}, {144, -32}, {144, -32}
};
Point mageFallBackPath[] asm("D_8009B878") = {
    {0, 52}, {18, 52}, {36, 52}, {54, 52}, {72, 52}, {90, 52}, {108, 52}, {126, 52}, {144, 52},
    {162, 52}, {180, 52}, {198, 52}, {216, 52}, {234, 52}, {252, 52}, {270, 52}, {288, 52},
    {306, 52}, {319, 52}
};
Point mageFallPath[] asm("D_8009B8C4") = { {319, 147}, {253, 147}, {176, 147}, {109, 147}, {32, 147} };
s16 kloggPlaces[] asm("D_8009B8D8") = { 16, 48, 80, 112, 144, 176, 208, 240, 272, 302 };
KloggMove kloggMoves1[] asm("D_8009B8EC") = {
    {1, 1, 5}, {0, 1, 6}, {1, 1, 5}, {1, 2, 3}, {1, 1, 5}, {0, 1, 8}, {1, 1, 5}, {1, 0, 1},
    {1, 1, 5}, {0, 1, 0}, {1, 1, 5}, {1, 0, 9}, {1, 1, 5}, {0, 1, 2}, {1, 1, 5}, {2, 0, 7},
    {1, 1, 5}, {0, 1, 4}, {1, 1, 5}, {1, 0, 5}, {3, 3, 0}
};
KloggMove kloggMoves2[] asm("D_8009B92C") = {
    {1, 1, 7}, {1, 1, 8}, {1, 1, 9}, {1, 0, 6}, {1, 2, 5}, {0, 1, 5}, {1, 0, 5}, {0, 1, 2},
    {1, 0, 9}, {0, 1, 8}, {1, 1, 7}, {2, 1, 6}, {1, 1, 5}, {0, 1, 4}, {1, 1, 3}, {1, 1, 4},
    {1, 1, 3}, {0, 1, 2}, {1, 0, 1}, {1, 1, 0}, {0, 1, 4}, {1, 1, 5}, {1, 1, 6}, {3, 3, 0}
};
KloggMove kloggMoves3[] asm("D_8009B974") = {
    {1, 1, 3}, {0, 1, 3}, {1, 1, 2}, {0, 1, 3}, {1, 1, 4}, {0, 2, 4}, {1, 1, 5}, {1, 0, 5},
    {1, 1, 4}, {0, 1, 4}, {1, 1, 5}, {1, 0, 5}, {1, 1, 4}, {0, 1, 4}, {1, 1, 5}, {0, 1, 5},
    {1, 1, 6}, {1, 1, 7}, {1, 0, 6}, {1, 1, 5}, {1, 0, 5}, {1, 1, 4}, {1, 0, 4}, {3, 3, 0}
};
KloggMove kloggMoves4[] asm("D_8009B9BC") = {
    {1, 1, 1}, {1, 0, 3}, {1, 1, 2}, {1, 0, 4}, {1, 1, 3}, {1, 0, 5}, {1, 1, 4}, {1, 0, 6},
    {1, 1, 5}, {1, 0, 7}, {1, 1, 6}, {1, 0, 8}, {1, 1, 7}, {0, 1, 5}, {1, 1, 6}, {0, 1, 4},
    {1, 1, 5}, {0, 2, 3}, {1, 1, 4}, {0, 1, 2}, {1, 1, 3}, {0, 1, 0}, {3, 3, 0}, {0, 0, 0}
};
KloggMove kloggMoves5[] asm("D_8009BA04") = {
    {0, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 9}, {1, 0, 8}, {1, 2, 7}, {1, 1, 7}, {1, 0, 9},
    {1, 1, 8}, {1, 1, 7}, {1, 1, 0}, {0, 1, 1}, {2, 1, 2}, {1, 1, 2}, {3, 3, 0}, {0, 0, 0}
};
KloggMove* kloggMoves[] asm("D_8009BA34") = { kloggMoves1, kloggMoves2, kloggMoves3, kloggMoves4, kloggMoves5 };
u32 mageSprites[] asm("D_8009BA48") = {
    SPR_WIZARD_IDLE_01, SPR_WIZARD_ATTACK_01, SPR_WIZARD_HIT_01, SPR_WIZARD_DIE_01,
    SPR_WIZARD_FALL_01, SPR_WIZARD_FALL_02, 0
};
u32 glennSprites[] asm("D_8009BA64") = {
    SPR_YNT_IDLE_1, SPR_YNT_HIT_1, SPR_GLENN_YNTIS_ANIM_B, SPR_GLENN_YNTIS_ANIM_A,
    SPR_GLENN_YNTIS_ANIM_C, SPR_BOSS_YNT_AGRO_1, SPR_YNT_HIT_2, SPR_YNT_DIE, 0
};
u32 shrineySprites[] asm("D_8009BA88") = {
    SPR_SHRINEY_GUARD_WINDUP, SPR_SHRINEY_GUARD_LOOP_LINK, SPR_BOSS_MEGA_PROJECTILE,
    SPR_SHRINEY_GUARD_IDLE, SPR_SHRINEY_GUARD_READY, SPR_SHRINEY_GUARD_SLAM,
    SPR_SHRINEY_GUARD_LOOP_START, SPR_SHRINEY_GUARD_DEATH, 0
};
u32 joeSprites[] asm("D_8009BAAC") = {
    SPR_BOSS_JOEHEAD_IDLE_1, SPR_BOSS_JOEHEAD_ATTACK_1, SPR_BOSS_JOEHEAD_ATTACK_2,
    SPR_BOSS_JOEHEAD_DIE, SPR_BOSS_JOEHEAD_HIT, SPR_BOSS_JOEHEAD_TURN, SPR_BOSS_JOEHEAD_WALK, 0
};
u32 staffSprites[] asm("D_8009BACC") = {
    SPR_BOSS_WIZARD_IDLE_LIGHTNING_01, SPR_BOSS_WIZARD_ATTACK_LIGHTNING_01,
    SPR_BOSS_WIZARD_HIT_LIGHTNING_01, SPR_BOSS_WIZARD_ATTACK_RESUME_01, SPR_WIZARD_LIGHT, 0
};
u32 kloggSprites[] asm("D_8009BAE4") = { SPR_KLOGG_IDLE_1, SPR_KLOGG_HIT, SPR_KLOGG_SHOOT, SPR_KLOGG_DIE, 0 };
u32 mageSounds[] asm("D_8009BAF8") = { FX_BOSS_WIZARD_TAUNT_1, FX_BOSS_WIZARD_TAUNT_2, FX_BOSS_WIZARD_TAUNT_3 };
Point glennBlastPlaces[] asm("D_8009BB04") = {
    {0, -90}, {35, -105}, {10, -55}, {-10, -100}, {20, -70}, {-5, -40}, {5, -45}, {20, -30},
    {0, -80}
};
u8 kloggBalls[][18] asm("D_8009BB28") = {
    { 1, 1, 2, 1, 1, 2, 1, 1, 2, 1, 1, 2, 1, 1, 2, 1, 1, 2 },
    { 1, 0, 1, 1, 2, 1, 0, 1, 1, 2, 0, 0, 1, 1, 2, 0, 1, 2 },
    { 0, 1, 1, 0, 0, 1, 0, 2, 0, 1, 1, 0, 0, 1, 0, 2, 0, 0 },
    { 1, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 2, 0, 1, 0, 2, 0, 0 },
    { 1, 1, 1, 0, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0, 1, 2 }
};
u32 kloggSoundsA[] asm("D_8009BB84") = { FX_BOSS_KLOGG_HIT_1, FX_BOSS_KLOGG_HIT_2, FX_BOSS_KLOGG_HIT_3 };
u32 kloggSoundsB[] asm("D_8009BB90") = { FX_BOSS_KLOGG_FIRE_1, FX_BOSS_KLOGG_FIRE_2, FX_BOSS_KLOGG_FIRE_3 };
u32 kloggHitSounds[] asm("D_8009BB9C") = { FX_BOSS_KLOGG_MISS_1, FX_BOSS_KLOGG_MISS_2, FX_BOSS_KLOGG_MISS_3 };
Point kloggBlastPlaces[] asm("D_8009BBA8") = {
    {-20, -50}, {40, -55}, {20, -45}, {-40, -40}, {-20, -50}, {-10, -55}, {10, 50}, {30, -50}
};

DeathSmoke::DeathSmoke(Point pos) : Entity(SPR_BOSS_WIZARD_SCEPTRE_2, 0x3D6, pos.x, pos.y, 0) {
    allocSize = 0x447;
    SetTick((TickFn)&DeathSmoke::Tick);
    SetEvent((EventFn)&DeathSmoke::OnEvent);
    SetLoops(0);
    SetRender((TickFn)&DeathSmoke::MovePath);
    done = 0;
}
void DeathSmoke::Tick() {
    if (!(g_pGameState->frame & 7) && frame > 0) {
        Point pos;
        pos.x = x - 5;
        pos.y = y - 0x2F;
        Particle *puff = new Particle(SPR_BOSS_WIZARD_STAR_BURST, pos, 0, 0x10000, 0x3D4, 0);
        g_pGameState->Add(puff);
        puff->ctx->SetBlend(1);
    }
    Update();
    if (done) g_pGameState->Send(EV_REMOVE, 0, this);
}

extern "C" s32 DeathSmoke_OnEvent(Shield *e, u16 ev) {
    if (ev == EV_ANIM_END) e->off = 1;
    return 0;
}
Shield::Shield(s16 px, s16 py) : Entity(SPR_BOSS_WIZARD_INVULNERABLE_BUBBLE, 0x3C0, px, py, 0) {
    allocSize = 0x447;
    ctx->SetBlend(1);
    Show();
    SetEvent((EventFn)&Shield::OnEvent);
    SetTick((TickFn)&Shield::Tick);
    glow = 0;
}
void Shield::Tick() {
    if (glow) {
        glow--;
        u8 v = (glow >= 11 ? (20 - glow) << 4 : glow << 4) + 0x40;
        ctx->SetColour(v, v, 0x40);
    }
    Update();
}
s32 Shield::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END && off) {
        ctx->visible = 0;
        SetLastFrame(frame);
        SetLoops(0);
    }
    return 0;
}
void Shield::Hide() {
    off = 1;
    SetLastFrame(-1);
    SetFrameByCue(CUE_LOOP_END);
}
void Shield::Show() {
    ctx->visible = 1;
    off = 0;
    SetLoops(1);
    LOOP_BETWEEN_MARKS(this, CUE_LOOP_START);
}
void Shield::Glow() { glow = 20; }

Staff::Staff(s16 px, s16 py) : Entity(staffSprites, 0x3D4, px, py) {
    allocSize = 0x447;
    homeX = px;
    homeY = py;
    gone = 0;
    skull = 0;
    harm = 1;
    ctx->SetBlend(1);
    SetRender((TickFn)&Staff::MovePath);
    count = 5;
    SetState((TickFn)&Staff::Idle);
}

void Staff::Tick() {
    Update();
    if (gone) g_pGameState->Send(EV_REMOVE, 0, this);
}

void TimedEffect::Tick() {
    if (timer && --timer == 0) ProcessQueue();
    Update();
    if (expired) g_pGameState->Send(EV_REMOVE, 0, this);
}
static inline s16 Lower(s16 a, s16 b) { return b > a ? a : b; }
void BoltLight::Tick() {
    s16 at = 0;
    s32 sum = g_pGameState->camY + (u16)SCREEN->h;
    s16 low = sum;
    Entity *o = owner;
    if (o) {
        s32 nx = o->X() + 16;
        at = o->y;
        x = nx;
    }
    y = Lower(at, low);
    baseScaleX -= 0x800;
    if (!fading && left < 12) {
        if (owner) owner->Send(EV_LIGHT, 0, this);
        SetLastFrame(1);
        fading = 1;
        p10D = 1;
    }
    if (left && --left == 0) ProcessQueue();
    Update();
    if (done) g_pGameState->Send(EV_REMOVE, 0, this);
}
s32 Staff::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_STOMPED:
        SetState((TickFn)&Staff::Hit);
        break;
    case EV_TAKE:
        gone = 1;
        break;
    case EV_ANIM_CUE:
        switch ((u32)arg) {
        case CUE_MAGE_SHIELD_OFF:
            harm = 0;
            break;
        case CUE_MAGE_SHIELD_ON:
            harm = 1;
            break;
        }
        break;
    }
    return result;
}
s32 Staff::OnEndEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
s32 Staff::OnCountEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END && --count == 0) ProcessQueue();
    return result;
}
void Staff::Idle() {
    SetTick((TickFn)&Staff::Tick);
    SetEvent((EventFn)&Staff::OnCountEvent);
    SetSprite(SPR_BOSS_WIZARD_IDLE_LIGHTNING_01, 1);
    QueueState((TickFn)&Staff::Attack);
}
void Staff::Attack() {
    SetTick((TickFn)&Staff::Tick);
    SetEvent((EventFn)&Staff::OnEndEvent);
    SetSprite(SPR_BOSS_WIZARD_ATTACK_LIGHTNING_01, 1);
    QueueState((TickFn)&Staff::AttackWait);
}
void Staff::AttackWait() {
    timer = 0x19;
    SetTick((TickFn)&Staff::TimerTick);
    SetEvent((EventFn)&Staff::OnEvent);
    SetLastFrame(frame);
    SetLoops(0);
    ctx->visible = 0;
    QueueState((TickFn)&Staff::Light);
}
void Staff::Light() {
    harm = 2;
    baseScaleY = 0x100000;
    if (skull) {
        x = skull->X() + 0x10;
        y = skull->Y() + 2;
        skull->Send(EV_CLAIM, 0, this);
    }
    timer = 0x1B;
    fading = 0;
    ctx->visible = 1;
    SetTick((TickFn)&Staff::LightTick);
    SetEvent((EventFn)&Staff::OnEvent);
    SetSprite(SPR_WIZARD_LIGHT, 1);
    SetLastFrame(0);
    SetLoops(0);
    QueueState((TickFn)&Staff::Resume);
}
void Staff::Resume() {
    if (skull) {
        skull->Send(EV_TAKE, 0, this);
        skull = 0;
    }
    GoHome();
    SetTick((TickFn)&Staff::Tick);
    SetEvent((EventFn)&Staff::OnEndEvent);
    SetSprite(SPR_BOSS_WIZARD_ATTACK_RESUME_01, 1);
    count = 5;
    QueueState((TickFn)&Staff::Idle);
}
void Staff::Hit() {
    GoHome();
    SetTick((TickFn)&Staff::Tick);
    SetEvent((EventFn)&Staff::OnEndEvent);
    SetSprite(SPR_BOSS_WIZARD_HIT_LIGHTNING_01, 1);
    count = 4;
    QueueState((TickFn)&Staff::Idle);
}
MonkeyMage::MonkeyMage(SpawnDef *s) : Enemy(s, mageSprites) {
    voice = -1;
    g_pPlayerState->bossHP = 5;
    g_pGameState->Add(new BossBar(SPR_BOSS_WIZARD_POINTER, 0));
    level = spawn->group;
    allocSize = 0x442;
    mask = 4;
    goesWithHead = 0;
    touchHarm = 1;
    open = 0;
    held = 0;
    StandOnFloor();
    for (s16 i = 0; i < 6; i++) {
        skulls[i] = new RingPlatform(SPR_PLATFORM_BALL_C, x + skullPlaces[i].x, y + skullPlaces[i].y, this, i);
        g_pGameState->Add(skulls[i]);
        g_pGameState->AddSolid(skulls[i]);
    }
    staff = new Staff(x, y);
    g_pGameState->Add(staff);
    g_pGameState->AddSolid(staff);
    shield = new Shield(x, y);
    g_pGameState->Add(shield);
    SetState((TickFn)&MonkeyMage::Idle);
}
void MonkeyMage::Tick() {
    PanVoice(voice);
    Update();
    if (touchHarm != 2) HitBox(2, EV_HURT, touchHarm);
    if (hit) {
        LetGo();
        Remove();
        gone = 1;
    }
}

void MonkeyMage::TimerTick() {
    if (timer && --timer == 0) ProcessQueue();
    Update();
}

/* A hit: one heart fewer, or the end of the fight. The staff shows it too. */
static inline void LoseHeart(MonkeyMage *const boss) {
    g_pPlayerState->bossHP--;
    if (g_pPlayerState->bossHP == 0) {
        boss->SetState((TickFn)&MonkeyMage::Dying);
        boss->staff->Send(EV_TAKE, 0, boss);
    } else {
        boss->SetState((TickFn)&MonkeyMage::Hit);
        boss->staff->Send(EV_STOMPED, 0, boss);
    }
}
s32 MonkeyMage::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_SHOT:
        if (open) LoseHeart(this);
        if (from == attacker) attacker = 0;
        result = (s32)this;
        break;
    case EV_STOMPED:
        if (open) LoseHeart(this);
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
s32 MonkeyMage::OnEndEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
s32 MonkeyMage::OnIdleEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) {
        touchHarm = 1;
        if (--loops == 0) ProcessQueue();
        else if (loops == 1) shield->Glow();
    }
    return result;
}
void MonkeyMage::Follow() {
    if (step >= steps) {
        ProcessQueue();
        return;
    }
    x = path[step].x;
    y = path[step].y;
    step++;
}
static inline void CloseShield(MonkeyMage *const mage) {
    if (mage->open) {
        mage->shield->Appear();
        mage->open = 0;
    }
}
void MonkeyMage::Idle() {
    if (rand() & 2) Play(mageSounds[rand() % 3]);
    if (voice == -1) voice = Play(FX_BOSS_WIZARD_IDLE);
    CloseShield(this);
    loops = 5;
    touchHarm = 1;
    SetTick((TickFn)&MonkeyMage::Tick);
    SetEvent((EventFn)&MonkeyMage::OnIdleEvent);
    SetSprite(SPR_WIZARD_IDLE_01, 1);
    QueueState((TickFn)&MonkeyMage::Attack);
    SetOnExit((TickFn)&MonkeyMage::StopVoice);
}
void MonkeyMage::StopVoice() {
    StopSPUVoice(voice);
    voice = -1;
}
void MonkeyMage::Recover() {
    shield->Show();
    Idle();
    touchHarm = 2;
    SetFrame(8);
}
void MonkeyMage::Attack() {
    CloseShield(this);
    touchHarm = 1;
    SetTick((TickFn)&MonkeyMage::Tick);
    SetEvent((EventFn)&MonkeyMage::OnEndEvent);
    SetSprite(SPR_WIZARD_ATTACK_01, 1);
    QueueState((TickFn)&MonkeyMage::Idle);
}
void MonkeyMage::Hit() {
    Point pos;
    pos.x = x;
    pos.y = y;
    g_pGameState->Add(new Particle(SPR_BOSS_WIZARD_SCEPTRE, pos, 0, 0x10000, 0x3D4, 0));
    open = 0;
    touchHarm = 2;
    SetTick((TickFn)&MonkeyMage::Tick);
    SetEvent((EventFn)&MonkeyMage::OnEndEvent);
    SetSprite(SPR_WIZARD_HIT_01, 1);
    QueueState((TickFn)&MonkeyMage::Recover);
}
void MonkeyMage::Dying() {
    BossBeaten(g_pGameState, level);
    mask = 0;
    Point pos;
    pos.x = x;
    pos.y = y;
    g_pGameState->Add(new DeathSmoke(pos));
    open = 0;
    touchHarm = 2;
    SetTick((TickFn)&MonkeyMage::Tick);
    SetEvent((EventFn)&MonkeyMage::OnEndEvent);
    SetRender((TickFn)&DeathSmoke::MovePath);
    SetSprite(SPR_WIZARD_DIE_01, 1);
    falls = 0;
    QueueState((TickFn)&MonkeyMage::Gone);
}
void MonkeyMage::Gone() {
    ctx->visible = 0;
    SetLastFrame(frame);
    SetLoops(0);
    timer = 20;
    SetTick((TickFn)&MonkeyMage::TimerTick);
    SetEvent(0);
    SetRender(0);
    if (falls == 5) {
        g_pGameState->canPause = 0;
        g_pGameState->AddTicking(new FadeOverlay);
    }
    if (falls >= 6) QueueState((TickFn)&MonkeyMage::Beaten);
    else if (falls & 1) QueueState((TickFn)&MonkeyMage::FallBack);
    else QueueState((TickFn)&MonkeyMage::FallFront);
}
void MonkeyMage::FallBack() {
    voice = Play(FX_BOSS_WIZARD_FALL_BACK);
    g_pGameState->ChangeDepth(ctx, 900);
    SetBaseScale(0x10000);
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
    ctx->visible = 1;
    falls++;
    SetTick((TickFn)&MonkeyMage::Tick);
    SetEvent(0);
    SetSprite(SPR_WIZARD_FALL_01, 1);
    steps = 19;
    step = 0;
    path = mageFallBackPath;
    SetRender((TickFn)&MonkeyMage::Follow);
    QueueState((TickFn)&MonkeyMage::Gone);
}
void MonkeyMage::FallFront() {
    voice = Play(FX_BOSS_WIZARD_FALL_FRONT);
    g_pGameState->ChangeDepth(ctx, 2000);
    SetBaseScale(0x20000);
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
    ctx->visible = 1;
    falls++;
    SetTick((TickFn)&MonkeyMage::Tick);
    SetEvent(0);
    SetSprite(SPR_WIZARD_FALL_02, 1);
    steps = 5;
    step = 0;
    path = mageFallPath;
    SetRender((TickFn)&MonkeyMage::Follow);
    QueueState((TickFn)&MonkeyMage::Gone);
}
void MonkeyMage::Beaten() {
    g_pGameState->nextLevel = level;
    ctx->visible = 0;
    SetAnimating(0);
    SetTick((TickFn)&MonkeyMage::Tick);
    SetRender(0);
    hit = 1;
}
/* The skull the staff strikes next: put back the one it has, or take one. */
void MonkeyMage::TakeSkull() {
    s16 i;
    if (held) {
        for (i = 0; i < 6; i++) {
            if (skulls[i] == held) {
                skulls[i] = 0;
                break;
            }
        }
    } else {
        held = 0;
        for (i = 0; i < 6; i++) {
            if (skulls[i]) {
                held = skulls[i];
                skulls[i] = 0;
                break;
            }
        }
    }
    if (held) held->active = 1;
    staff->skull = held;
    held = 0;
}

BossBar::BossBar(u32 sprite, s16 dy) : Entity(sprite, 10000, 162, dy + 244, 0) {
    SetTick((TickFn)&BossBar::Tick);
    SetLastFrame(0);
    SetFrame(0);
    SetLoops(0);
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
    shown = g_pPlayerState->bossHP;
}
void BossBar::Tick() {
    s16 left;
    s32 lost = shown - g_pPlayerState->bossHP;
    left = lost;
    if (shown - 1 < lost) {
    if (g_pPlayerState->bossHP == 0) g_pGameState->Send(EV_REMOVE, 0, this);
        left = shown - 1;
    }
    if (frame != left) {
        SetLastFrame(left);
        SetFrame(left);
        SetLoops(0);
    }
    Update();
}

GlennYntis::GlennYntis(SpawnDef *s) : Enemy(s, glennSprites) {
    g_pPlayerState->bossHP = 5;
    g_pGameState->Add(new BossBar(SPR_BOSS_YNT_POINTER, 0));
    level = spawn->group;
    StandOnFloor();
    SetEvent((EventFn)&GlennYntis::OnIdleEvent);
    SetRender((TickFn)&Enemy::MovePath);
    voice = -1;
    SetState((TickFn)&GlennYntis::Idle);
}

GlennYntis::~GlennYntis() {
    StopSPUVoice(voice);
    voice = -1;
}
void GlennYntis::IdleTick() {
    Tick();
    if (wait && --wait == 0) SetState((TickFn)&GlennYntis::AfterIdle);
}
/* Nothing sets the result unless he was hit: it returns whatever was there. */
s32 GlennYntis::OnIdleEvent(u16 ev, s32 arg, Entity *from) {
    s32 result;
    Point pos;
    if (ev == EV_SHOT) {
        pos.x = from->x;
        pos.y = from->Y();
        if (y - pos.y < 40) {
            SetState((TickFn)&GlennYntis::ShotLow);
            pos.x = pos.x + 32;
        } else {
            SetState((TickFn)&GlennYntis::ShotHigh);
        }
        Particle *burst = new Particle(SPR_OBJECT_RICOCHET_1, pos, flipX, baseScaleX, 0x3D4, 0);
        burst->ctx->SetBlend(1);
        g_pGameState->Add(burst);
        result = (s32)this;
    }
    if (!result) result = OnEvent(ev, arg, from);
    return result;
}
/* Jumping on him counts only while he is open to it. */
s32 GlennYntis::OnOpenEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    Point pos;
    if (ev == EV_SHOT) {
        u32 image;
        pos.x = from->X();
        pos.y = from->Y();
        if (Y() - pos.y < 40) {
            pos.x = pos.x + 32;
            image = SPR_OBJECT_RICOCHET_1;
        } else {
            PlaySoundEffect(FX_SKULL_SCREAM_01, 0xA0, 0);
            g_pPlayerState->bossHP--;
            if (g_pPlayerState->bossHP == 0) SetState((TickFn)&GlennYntis::Dying);
            else SetState((TickFn)&GlennYntis::Hurt);
            image = SPR_FX_EXPLODE_NORMAL;
        }
        Particle *burst = new Particle(image, pos, flipX, baseScaleX, 0x3D4, 0);
        burst->ctx->SetBlend(1);
        g_pGameState->Add(burst);
        result = (s32)this;
    }
    if (!result) result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) {
        if (loops) {
            if (--loops == 0) SetLastFrame(-1);
        } else ProcessQueue();
    }
    return result;
}
s32 GlennYntis::OnAttackEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    Point pos;
    if (ev == EV_SHOT) {
        pos.x = from->X();
        pos.y = from->Y();
        if (y - pos.y < 40) pos.x = pos.x + 32;
        Particle *burst = new Particle(SPR_OBJECT_RICOCHET_1, pos, flipX, baseScaleX, 0x3D4, 0);
        burst->ctx->SetBlend(1);
        g_pGameState->Add(burst);
        result = (s32)this;
    }
    if (!result) result = OnEvent(ev, arg, from);
    switch (ev) {
    case EV_ANIM_END:
        if (loops) {
            if (--loops == 0) SetLastFrame(-1);
        } else if (repeats) {
            repeats--;
            PickAttack();
        } else ProcessQueue();
        break;
    case EV_ANIM_CUE:
        switch ((u32)arg) {
        case CUE_THUMP:
            g_pGameState->shake = 20;
            break;
        case CUE_GLENN_ARM_MID:
        case CUE_GLENN_ARM_LOW:
        case CUE_GLENN_ARM_HIGH: {
            u32 trail;
            if (arg == CUE_GLENN_ARM_HIGH) trail = SPR_BOSS_YNT_ARM_HIGH;
            else if (arg == CUE_GLENN_ARM_MID) trail = SPR_BOSS_YNT_ARM_MID;
            else trail = SPR_BOSS_YNT_ARM_LOW;
            pos.x = x;
            pos.y = y;
            g_pGameState->Add(new Particle(trail, pos, flipX, baseScaleX, 0x3C9, 0));
            break;
        }
        }
        break;
    }
    return result;
}
s32 GlennYntis::OnDyingEvent(u16 ev, u32 arg, Entity *from) {
    switch (ev) {
    case EV_ANIM_CUE:
        switch (arg) {
        case CUE_EXPLODE_PIECE:
            Explode(glennBlastPlaces[piece].x, glennBlastPlaces[piece].y);
            piece++;
            break;
        case CUE_EXPLODE: {
            Point pos;
            pos.x = 0;
            pos.y = 0;
            g_pGameState->AddSprite(new LayerSprite(whiteFlash, pos, 9000, 1));
            break;
        }
        case CUE_GLENN_BLAST_1:
        case CUE_GLENN_BLAST_2:
        case CUE_GLENN_BLAST_3: {
            Point pos;
            pos.x = x + glennBlastPlaces[piece].x;
            pos.y = y + glennBlastPlaces[piece].y;
            PIECE(SPR_BOSS_YNT_PIECE_01);
            PIECE(SPR_BOSS_YNT_PIECE_02);
            PIECE(SPR_BOSS_YNT_PIECE_03);
            piece++;
            break;
        }
        case CUE_GLENN_HEAD_OFF:
            g_pGameState->Add(new Debris(SPR_BOSS_YNT_PIECE_HEAD, x, y - 160, baseScaleX, -0x10000, -0x70000, 0x800));
            break;
        case CUE_FADE_OUT:
            g_pGameState->canPause = 0;
            g_pGameState->AddTicking(new FadeOverlay);
            break;
        }
        break;
    case EV_ANIM_END:
        ProcessQueue();
        break;
    }
    return 0;
}
void GlennYntis::Idle() {
    voice = Play(FX_BOSS_YNT_IDLE_01);
    wait = 300;
    SetEvent((EventFn)&GlennYntis::OnIdleEvent);
    SetTick((TickFn)&GlennYntis::IdleTick);
    SetSprite(SPR_YNT_IDLE_1, 1);
    SetOnExit((TickFn)&GlennYntis::StopIdleSound);
}
void GlennYntis::StopIdleSound() {
    StopSPUVoice(voice);
    voice = -1;
}
void GlennYntis::ShotLow() {
    SetEvent((EventFn)&GlennYntis::OnOpenEvent);
    SetTick((TickFn)&GlennYntis::Tick);
    SetSprite(SPR_BOSS_YNT_AGRO_1, 1);
    LOOP_BETWEEN_MARKS(this, CUE_LOOP_START);
    loops = 3;
    QueueState((TickFn)&GlennYntis::Attacks);
}
void GlennYntis::ShotHigh() {
    voice = Play(FX_BOSS_YNT_IDLE_02);
    SetEvent((EventFn)&GlennYntis::OnAttackEvent);
    SetTick((TickFn)&GlennYntis::Tick);
    SetSprite(SPR_YNT_HIT_1, 1);
    loops = 0;
    repeats = 0;
    QueueState((TickFn)&GlennYntis::Idle);
    SetOnExit((TickFn)&GlennYntis::StopHitSound);
}
void GlennYntis::StopHitSound() {
    StopSPUVoice(voice);
    voice = -1;
}
void GlennYntis::Hurt() {
    SetEvent((EventFn)&GlennYntis::OnAttackEvent);
    SetTick((TickFn)&GlennYntis::Tick);
    SetSprite(SPR_YNT_HIT_2, 1);
    loops = 0;
    repeats = 0;
    QueueState((TickFn)&GlennYntis::Attacks);
}
void GlennYntis::Attacks() {
    repeats = 5 - g_pPlayerState->bossHP;
    PickAttack();
    QueueState((TickFn)&GlennYntis::Idle);
}
void GlennYntis::AfterIdle() {
    repeats = 0;
    PickAttack();
    QueueState((TickFn)&GlennYntis::Idle);
}
void GlennYntis::PickAttack() {
    u32 r = rand() & 7;
    if (r < 3) SetState((TickFn)&GlennYntis::AttackB);
    else if (r < 6) SetState((TickFn)&GlennYntis::AttackA);
    else SetState((TickFn)&GlennYntis::AttackC);
    QueueState((TickFn)&GlennYntis::Idle);
}
void GlennYntis::AttackA() {
    SetEvent((EventFn)&GlennYntis::OnAttackEvent);
    SetTick((TickFn)&GlennYntis::Tick);
    SetSprite(SPR_GLENN_YNTIS_ANIM_A, 1);
    loops = 0;
}
void GlennYntis::AttackB() {
    SetEvent((EventFn)&GlennYntis::OnAttackEvent);
    SetTick((TickFn)&GlennYntis::Tick);
    SetSprite(SPR_GLENN_YNTIS_ANIM_B, 1);
    loops = 0;
}
void GlennYntis::AttackC() {
    SetEvent((EventFn)&GlennYntis::OnAttackEvent);
    SetTick((TickFn)&GlennYntis::Tick);
    SetSprite(SPR_GLENN_YNTIS_ANIM_C, 1);
    loops = 0;
}
void GlennYntis::Dying() {
    BossBeaten(g_pGameState, level);
    hasDebris = 0;
    piece = 0;
    SetEvent((EventFn)&GlennYntis::OnDyingEvent);
    SetTick((TickFn)&GlennYntis::Tick);
    SetSprite(SPR_YNT_DIE, 1);
    SetRender(0);
    QueueState((TickFn)&GlennYntis::Beaten);
}
void GlennYntis::Beaten() {
    g_pGameState->nextLevel = level;
    ctx->visible = 0;
    SetAnimating(0);
    SetTick((TickFn)&GlennYntis::Tick);
    SetRender(0);
    hit = 1;
}

ShrineyGuard::ShrineyGuard(SpawnDef *s) : Enemy(s, shrineySprites) {
    g_pPlayerState->bossHP = 3;
    g_pGameState->Add(new BossBar(SPR_SHRINEY_GUARD_BASE, -4));
    x = WorldX();
    y = WorldY();
    scaleX = 0x10000;
    scaleY = 0x10000;
    SetBaseScale(0x10000);
    SetXform(0);
    SetYform(0);
    level = spawn->group;
    StandOnFloor();
    SetEvent((EventFn)&ShrineyGuard::OnEvent);
    rolls = 0;
    wait = 0;
    SetState((TickFn)&ShrineyGuard::Choose);
    wait = 180;
    open = 1;
}
void ShrineyGuard::Tick() {
    Entity::Update();
    if (harm != 2) HitBox(2, EV_HURT, harm);
    if (hit) {
        LetGo();
        FreeSpawn();
        Remove();
        gone = 1;
        Puff(SPR_FX_EXPLODE_NORMAL, 20);
    }
}

void ShrineyGuard::IdleTick() {
    if (wait && --wait == 0) SetState((TickFn)&ShrineyGuard::NextRoll);
    Tick();
}
void ShrineyGuard::StunTick() {
    if (stun && --stun == 0) {
        open = 0;
        harm = 1;
    }
    Tick();
}
/* A hit: one heart fewer, or the end of the fight. */
static inline void LoseHeart(ShrineyGuard *const boss) {
    g_pPlayerState->bossHP--;
    if (g_pPlayerState->bossHP == 0) boss->SetState((TickFn)&ShrineyGuard::Dying);
    else boss->SetState((TickFn)&ShrineyGuard::Hurt);
}
s32 ShrineyGuard::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_SHOT:
        if (open) LoseHeart(this);
        if (from == attacker) attacker = 0;
        result = (s32)this;
        break;
    case EV_STOMPED:
        if (open) LoseHeart(this);
        break;
    case EV_CLAIM:
        if (!attacker) {
            attacker = from;
            result = 1;
        }
        break;
    case EV_ANIM_CUE:
        if (arg == CUE_GUARD_SHOOT) {
            Point pos;
            s16 dx = -0x38;
            if (flipX) dx = 0x38;
            pos.x = x + dx;
            pos.y = y - 0x32;
            g_pGameState->Add(new SlideShot(pos.x, pos.y, !flipX));
        } else if (arg == CUE_THUMP) g_pGameState->shake = 20;
        else if (arg == CUE_FADE_OUT) {
            g_pGameState->canPause = 0;
            g_pGameState->AddTicking(new FadeOverlay);
        }
        break;
    }
    return result;
}
s32 ShrineyGuard::OnLoopEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) {
        if (loops) {
            if (--loops == 0) SetLastFrame(-1);
        } else ProcessQueue();
    }
    return result;
}
s32 ShrineyGuard::OnRollEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_CUE && arg == CUE_LOOP_START) {
        SetRender((TickFn)&ShrineyGuard::Move);
        harm = 1;
        open = 0;
    }
    return result;
}
void ShrineyGuard::Move() {
    steps++;
    s32 fx = (x << 16) + xf;
    if (!flipX) fx -= speed;
    else fx += speed;
    x = fx >> 16;
    xf = fx;
    if (steps > 24) {
        speed -= 0x1800;
        if (speed < 0) speed = 0;
        if (speed == 0) SetState((TickFn)&ShrineyGuard::Stop);
    } else {
        speed += 0x8000;
        if (speed > 0x50000) speed = 0x50000;
    }
}
void ShrineyGuard::Choose() {
    wait = 90;
    if (!(rand() & 1)) WindUp();
    else WindUpTwice();
}
void ShrineyGuard::NextRoll() {
    if (++rolls < 3) SetState((TickFn)&ShrineyGuard::Roll);
    else {
        SetState((TickFn)&ShrineyGuard::Spit);
        rolls = 0;
    }
}
void ShrineyGuard::WindUp() {
    SetEvent((EventFn)&ShrineyGuard::OnEvent);
    SetTick((TickFn)&ShrineyGuard::IdleTick);
    SetSprite(SPR_SHRINEY_GUARD_WINDUP, 1);
}
void ShrineyGuard::WindUpTwice() {
    SetEvent((EventFn)&ShrineyGuard::OnLoopEvent);
    SetTick((TickFn)&ShrineyGuard::IdleTick);
    SetSprite(SPR_SHRINEY_GUARD_LOOP_LINK, 1);
    loops = 2;
    LOOP_BETWEEN_MARKS(this, FX_GUM_PIERCE_DN);
    QueueState((TickFn)&ShrineyGuard::WindUp);
}
void ShrineyGuard::Spit() {
    SetEvent((EventFn)&ShrineyGuard::OnLoopEvent);
    loops = 0;
    SetTick((TickFn)&ShrineyGuard::Tick);
    SetSprite(SPR_SHRINEY_GUARD_IDLE, 1);
    QueueState((TickFn)&ShrineyGuard::Choose);
}
void ShrineyGuard::Roll() {
    SetEvent((EventFn)&ShrineyGuard::OnRollEvent);
    SetTick((TickFn)&ShrineyGuard::Tick);
    SetSprite(SPR_SHRINEY_GUARD_SLAM, 1);
    speed = 0;
    steps = 0;
    LOOP_BETWEEN_MARKS(this, CUE_LOOP_START);
}
void ShrineyGuard::Stop() {
    open = 1;
    harm = 0;
    SetFlipX(2);
    SetEvent((EventFn)&ShrineyGuard::OnLoopEvent);
    loops = 0;
    SetTick((TickFn)&ShrineyGuard::Tick);
    SetSprite(SPR_SHRINEY_GUARD_READY, 1);
    SetRender(0);
    QueueState((TickFn)&ShrineyGuard::Choose);
}
void ShrineyGuard::Hurt() {
    stun = 5;
    open = 0;
    harm = 2;
    SetEvent((EventFn)&ShrineyGuard::OnLoopEvent);
    loops = 0;
    SetTick((TickFn)&ShrineyGuard::StunTick);
    SetSprite(SPR_SHRINEY_GUARD_LOOP_START, 1);
    SetRender(0);
    QueueState((TickFn)&ShrineyGuard::NextRoll);
}
void ShrineyGuard::Dying() {
    BossBeaten(g_pGameState, level);
    open = 0;
    harm = 2;
    SetEvent((EventFn)&ShrineyGuard::OnLoopEvent);
    loops = 0;
    SetTick((TickFn)&ShrineyGuard::Tick);
    SetSprite(SPR_SHRINEY_GUARD_DEATH, 1);
    SetRender(0);
    SetLoops(0);
    QueueState((TickFn)&ShrineyGuard::Beaten);
}
void ShrineyGuard::Beaten() {
    g_pGameState->nextLevel = level;
    hit = 1;
}

JoeHeadJoe::JoeHeadJoe(SpawnDef *s) : Enemy(s, joeSprites) {
    g_pPlayerState->bossHP = 5;
    g_pGameState->Add(new BossBar(SPR_BOSS_JOEHEAD_POINTER, 0));
    voice = -1;
    x = WorldX();
    y = WorldY();
    scaleX = 0x10000;
    scaleY = 0x10000;
    SetBaseScale(0x10000);
    SetXform(0);
    SetYform(0);
    level = spawn->group;
    StandOnFloor();
    SetRender((TickFn)&Enemy::MovePath);
    Idle();
    wait = 180;
    ball = 0;
    turn = 0;
    hurt = 0;
}

JoeHeadJoe::~JoeHeadJoe() { voice = -1; }

void JoeHeadJoe::Tick() {
    Update();
    if (!hurt && Touches(2)) {
        Entity *player = g_pGameState->subject;
        UpdateScreenBox();
        if (walking || player->WorldY() - screen.t > 20) HitBox(2, EV_HURT, 1);
        else HitBox(2, EV_HURT, 2);
    }
    if (hit) {
        LetGo();
        FreeSpawn();
        Remove();
        gone = 1;
        Point pos;
        pos.x = x;
        pos.y = y - 20;
        Particle *burst = new Particle(SPR_FX_EXPLODE_NORMAL, pos, flipX, baseScaleX, 0x3D4, 0);
        burst->ctx->SetBlend(1);
        g_pGameState->Add(burst);
        g_pGameState->AddTicking(new SmokeRing(TransformX(pos.x), TransformY(pos.y), 0x3D3, baseScaleX));
    }
    DropFarAway();
}
void JoeHeadJoe::IdleTick() {
    TurnToPlayer();
    if (wait && --wait == 0) SetState((TickFn)&JoeHeadJoe::PickAttack);
    Tick();
}
/* A hit: one heart fewer, or the end of the fight. */
static inline void LoseHeart(JoeHeadJoe *const boss) {
    boss->turn = 0;
    g_pPlayerState->bossHP--;
    if (g_pPlayerState->bossHP == 0) boss->SetState((TickFn)&JoeHeadJoe::Dying);
    else boss->SetState((TickFn)&JoeHeadJoe::Hit);
}
s32 JoeHeadJoe::OnEvent(u16 ev, u32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_SHOT:
        LoseHeart(this);
        if (from == attacker) attacker = 0;
        result = (s32)this;
        break;
    case EV_STOMPED:
        LoseHeart(this);
        break;
    case EV_CLAIM:
        if (!attacker) {
            attacker = from;
            result = 1;
        }
        break;
    case EV_ANIM_CUE:
        if (arg == CUE_KLOGG_THROW) {
            if (ball == 0) {
                s32 dx = -18;
                if (flipX) dx = 18;
                g_pGameState->Add(new RoundBall(x + dx, y - 62, flipX));
                Play(FX_BOSS_HEAD_ATTACK_01);
            } else if (ball == 1) {
                s32 dx = -42;
                if (flipX) dx = 42;
                s32 speed = 2;
                if (g_pPlayerState->bossHP < 2) speed = 4;
                else if (g_pPlayerState->bossHP < 3) speed = 3;
                g_pGameState->Add(new SpikyBall(x + dx, y - 44, flipX, speed));
                Play(FX_BOSS_HEAD_ATTACK_01);
            } else {
                s32 dx = -20;
                if (flipX) dx = 20;
                g_pGameState->Add(new SpecialBall(x + dx, y - 32, flipX));
                Play(FX_BOSS_HEAD_ATTACK_02);
            }
        }
        break;
    }
    return result;
}
s32 JoeHeadJoe::OnEndEvent(u16 ev, u32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
s32 JoeHeadJoe::OnDyingEvent(u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case EV_ANIM_END:
        ProcessQueue();
        break;
    case EV_ANIM_CUE:
        if (arg == CUE_FADE_OUT) {
            g_pGameState->canPause = 0;
            g_pGameState->AddTicking(new FadeOverlay);
        }
        break;
    }
    return 0;
}
void JoeHeadJoe::PickAttack() {
    if (!TurnToPlayer()) {
        s16 round = 5 - g_pPlayerState->bossHP;
        if (round >= 5) round = 0;
        ball = kloggBalls[round][turn];
        if (ball == 0) SetState((TickFn)&JoeHeadJoe::RollBall);
        else SetState((TickFn)&JoeHeadJoe::ThrowBall);
        if (++turn >= 18) turn = 0;
    }
}
/* Turn round if the player is level and behind. */
u8 JoeHeadJoe::TurnToPlayer() {
    s16 px = g_pGameState->subject->WorldX();
    s16 py = g_pGameState->subject->WorldY();
    if (py == y && px < x && flipX) {
        Turn();
        return 1;
    }
    if (py == y && px > x && !flipX) {
        Turn();
        return 1;
    }
    return 0;
}
void JoeHeadJoe::Idle() {
    if (!TurnToPlayer()) {
        walking = 0;
        wait = 40;
        if (!ball) wait = 70;
        if (g_pPlayerState->bossHP >= 2) wait += 30;
        if (g_pPlayerState->bossHP >= 1) wait += 20;
        SetTick((TickFn)&JoeHeadJoe::IdleTick);
        SetEvent((EventFn)&JoeHeadJoe::OnEvent);
        SetSprite(SPR_BOSS_JOEHEAD_IDLE_1, 1);
        voice = Play(FX_BOSS_HEAD_IDLE_01);
        SetOnExit((TickFn)&JoeHeadJoe::IdleVoiceOver);
    }
}
void JoeHeadJoe::IdleVoiceOver() { voice = -1; }
void JoeHeadJoe::Turn() {
    walking = 0;
    SetFlipX(2);
    SetTick((TickFn)&JoeHeadJoe::Tick);
    SetEvent((EventFn)&JoeHeadJoe::OnEndEvent);
    SetSprite(SPR_BOSS_JOEHEAD_TURN, 1);
    QueueState((TickFn)&JoeHeadJoe::Idle);
}
void JoeHeadJoe::Hit() {
    walking = 0;
    hurt = 1;
    SetTick((TickFn)&JoeHeadJoe::Tick);
    SetEvent((EventFn)&JoeHeadJoe::OnEndEvent);
    SetSprite(SPR_BOSS_JOEHEAD_HIT, 1);
    QueueState((TickFn)&JoeHeadJoe::Walk);
}

void JoeHeadJoe::Walk() {
    s16 dx = -0x30;
    walking = 1;
    hurt = 0;
    if (flipX) dx = 0x30;
    if (TileAt(x + dx, y + 8) != 0x65) {
        if (!TurnToPlayer()) {
            walking = 0;
            wait = 40;
            if (ball == 0) wait = 70;
            if (g_pPlayerState->bossHP >= 2) wait += 30;
            if (g_pPlayerState->bossHP) wait += 20;
            SetTick((TickFn)&JoeHeadJoe::IdleTick);
            SetEvent((EventFn)&JoeHeadJoe::OnEvent);
            SetSprite(SPR_BOSS_JOEHEAD_IDLE_1, 1);
            do { voice = Play(FX_BOSS_HEAD_IDLE_01); } while (0);
            SetOnExit((TickFn)&JoeHeadJoe::IdleVoiceOver);
        }
    } else {
        SetTick((TickFn)&JoeHeadJoe::Tick);
        SetEvent((EventFn)&JoeHeadJoe::OnEndEvent);
        SetSprite(SPR_BOSS_JOEHEAD_WALK, 1);
        QueueState((TickFn)&JoeHeadJoe::Idle);
        voice = Play(FX_SKULL_GRUNT_01);
        SetOnExit((TickFn)&JoeHeadJoe::WalkVoiceOver);
    }
}
void JoeHeadJoe::WalkVoiceOver() { voice = -1; }
void JoeHeadJoe::RollBall() {
    walking = 0;
    SetTick((TickFn)&JoeHeadJoe::Tick);
    SetEvent((EventFn)&JoeHeadJoe::OnEndEvent);
    SetSprite(SPR_BOSS_JOEHEAD_ATTACK_1, 1);
    QueueState((TickFn)&JoeHeadJoe::Idle);
}
void JoeHeadJoe::ThrowBall() {
    walking = 0;
    SetTick((TickFn)&JoeHeadJoe::Tick);
    SetEvent((EventFn)&JoeHeadJoe::OnEndEvent);
    SetSprite(SPR_BOSS_JOEHEAD_ATTACK_2, 1);
    QueueState((TickFn)&JoeHeadJoe::Idle);
}
void JoeHeadJoe::Dying() {
    BossBeaten(g_pGameState, level);
    walking = 0;
    hurt = 1;
    SetTick((TickFn)&JoeHeadJoe::Tick);
    SetEvent((EventFn)&JoeHeadJoe::OnDyingEvent);
    SetSprite(SPR_BOSS_JOEHEAD_DIE, 1);
    QueueState((TickFn)&JoeHeadJoe::Beaten);
}
/* Joe-Head-Joe's despite the name: Klogg's voice is at 110. */
void JoeHeadJoe::Beaten() {
    ctx->visible = 0;
    g_pGameState->nextLevel = level;
    hit = 1;
}

Klogg::Klogg(SpawnDef *s) : Entity(kloggSprites, 0x3CA, s->x, s->y) {
    allocSize = 900;
    spawn = s;
    g_pPlayerState->bossHP = 5;
    g_pGameState->Add(new BossBar(SPR_BOSS_KLOGG_POINTER, 0));
    level = spawn->group;
    move = 0;
    velX = 0;
    timer = 0;
    quiet = 0;
    SetState((TickFn)&Klogg::Idle);
    stage = 0;
    mask = 4;
    goesWithHead = 0;
    voice = Play(FX_BOSS_KLOGG_IDLE);
}

Klogg::~Klogg() {
    StopSPUVoice(voice);
    voice = -1;
}
void Klogg::Burst(s16 dx, s16 dy) {
    Point pos;
    pos.x = x + dx;
    pos.y = y + dy;
    Particle *burst = new Particle(SPR_FX_EXPLODE_NORMAL, pos, flipX, baseScaleX, 0x3D4, 0);
    burst->ctx->SetBlend(1);
    g_pGameState->Add(burst);
    g_pGameState->AddTicking(new SmokeRing(TransformX(pos.x), TransformY(pos.y), 0x3D3, baseScaleX));
}
void Klogg::Tick() {
    PanVoice(voice);
    if (quiet) quiet--;
    Update();
}
void Klogg::IdleTick() {
    if (timer && --timer == 0) ProcessQueue();
    Tick();
}
s32 Klogg::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_SHOT: {
        Point pos;
        pos.x = from->x;
        pos.y = from->y;
        g_pPlayerState->bossHP--;
        if (stage < 4) {
            stage++;
            move = 0;
        }
        if (g_pPlayerState->bossHP == 0) SetState((TickFn)&Klogg::Dying);
        else SetState((TickFn)&Klogg::Hit);
        Particle *burst = new Particle(SPR_FX_EXPLODE_NORMAL, pos, flipX, baseScaleX, 0x3D4, 0);
        burst->ctx->SetBlend(1);
        g_pGameState->Add(burst);
        result = (s32)this;
        break;
    }
    case 0x1019:
        if (!quiet) {
            if (arg == 1) Play(FX_BOSS_KLOGG_KLAY_DIE);
            else PlaySoundEffect(ANY(kloggHitSounds), 0xA0, 0);
            quiet = 180;
        }
        break;
    case EV_ANIM_CUE:
        switch (arg) {
        case CUE_KLOGG_TALK:
            if (!quiet) {
                Play(ANY(kloggSoundsA));
                quiet = 180;
            }
            break;
        case CUE_KLOGG_MUTTER:
            if (!quiet && !(rand() & 3)) {
                Play(ANY(kloggSoundsB));
                quiet = 180;
            }
            break;
        }
        break;
    }
    return result;
}
s32 Klogg::OnEndEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
s32 Klogg::OnDyingEvent(u16 ev, u32 arg, Entity *from) {
    switch (ev) {
    case EV_ANIM_CUE:
        switch (arg) {
        case CUE_EXPLODE: {
            Point pos;
            pos.x = 0;
            pos.y = 0;
            g_pGameState->AddSprite(new LayerSprite(whiteFlash, pos, 9000, 1));
            break;
        }
        case CUE_KLOGG_BLAST: {
            Point pos;
            pos.x = x + kloggBlastPlaces[piece].x;
            pos.y = y + kloggBlastPlaces[piece].y;
            PIECE(SPR_BOSS_KLOGG_PIECE_02);
            PIECE(SPR_BOSS_KLOGG_PIECE_03);
            PIECE(SPR_BOSS_KLOGG_PIECE_04);
            PIECE(SPR_BOSS_KLOGG_PIECE_05);
            piece++;
            break;
        }
        case CUE_KLOGG_PIECE:
            g_pGameState->Add(new Debris(SPR_BOSS_KLOGG_PIECE_01, x, y, baseScaleX, 0x10000, -0x40000, 0x800));
            break;
        case CUE_KLOGG_LAST_BLAST: {
            Point pos;
            pos.x = x;
            pos.y = y;
            g_pGameState->Add(new Particle(SPR_BOSS_KLOGG_PIECE_BIG, pos, flipX, baseScaleX, 0x3D4, 0));
        }
        case CUE_EXPLODE_PIECE:
            Burst(kloggBlastPlaces[piece].x, kloggBlastPlaces[piece].y);
            piece++;
            break;
        case CUE_FADE_OUT:
            g_pGameState->canPause = 0;
            g_pGameState->AddTicking(new FadeOverlay);
            break;
        }
        break;
    case EV_ANIM_END:
        ProcessQueue();
        break;
    }
    return 0;
}
void Klogg::MoveToTarget() {
    s32 target = kloggPlaces[kloggMoves[stage][move].place];
    s32 limit, dist;
    if (x > target) {
        limit = -0x80000;
        velX += -0x10000;
        if (x - target < 16) limit = -(((x - target) & 15) << 14);
        if (velX < limit) velX = limit;
    } else if (x < target) {
        limit = 0x80000;
        velX += 0x10000;
        if (target - x < 16) limit = ((target - x) & 15) << 14;
        if (velX > limit) velX = limit;
    } else goto arrived;
    {
        s32 fx = (x << 16) + xf + velX;
        x = fx >> 16;
        xf = fx;
    }
    return;
arrived:
    ProcessQueue();
}
void Klogg::Throw() {
    u8 kind = kloggMoves[stage][move].left;
    if (kind == 1) g_pGameState->Add(new SplitBall(SPR_BOSS_KLOGG_DROP_BAD, x - 0x30, y - 0x20, 1));
    else if (kind == 2) g_pGameState->Add(new SplitBall(SPR_BOSS_KLOGG_DROP_GOOD, x - 0x30, y - 0x20, 0));
    kind = kloggMoves[stage][move].right;
    if (kind == 1) g_pGameState->Add(new SplitBall(SPR_BOSS_KLOGG_DROP_BAD, x + 0x30, y - 0x20, 1));
    else if (kind == 2) g_pGameState->Add(new SplitBall(SPR_BOSS_KLOGG_DROP_GOOD, x + 0x30, y - 0x20, 0));
    SetRender(0);
    QueueState((TickFn)&Klogg::Move);
    move++;
    if (kloggMoves[stage][move].left == 3) move = 0;
    SetTick((TickFn)&Klogg::Tick);
    SetEvent((EventFn)&Klogg::OnEndEvent);
    SetSprite(SPR_KLOGG_SHOOT, 1);
}
void Klogg::Move() {
    SetRender((TickFn)&Klogg::MoveToTarget);
    SetTick((TickFn)&Klogg::Tick);
    SetEvent((EventFn)&Klogg::OnEvent);
    SetSprite(SPR_KLOGG_IDLE_1, 1);
    QueueState((TickFn)&Klogg::Throw);
}
void Klogg::Idle() {
    timer = 180;
    SetRender(0);
    SetTick((TickFn)&Klogg::IdleTick);
    SetEvent((EventFn)&Klogg::OnEvent);
    SetSprite(SPR_KLOGG_IDLE_1, 1);
    QueueState((TickFn)&Klogg::Move);
}
void Klogg::Hit() {
    SetRender(0);
    SetTick((TickFn)&Klogg::Tick);
    SetEvent((EventFn)&Klogg::OnEndEvent);
    SetSprite(SPR_KLOGG_HIT, 1);
    QueueState((TickFn)&Klogg::Move);
}
void Klogg::Dying() {
    BossBeaten(g_pGameState, level);
    piece = 0;
    SetEvent((EventFn)&Klogg::OnDyingEvent);
    SetTick((TickFn)&Klogg::Tick);
    SetSprite(SPR_KLOGG_DIE, 1);
    SetRender(0);
    QueueState((TickFn)&Klogg::Beaten);
}
/* Klogg's despite the name. */
void Klogg::Beaten() {
    ctx->visible = 0;
    g_pGameState->nextLevel = level;
}

static inline s16 NumSkulls() { return 6; }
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
