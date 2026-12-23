/*
 * Things in the levels that are neither enemies nor pickups: text boxes, fire,
 * bubbles, electric beams, the teleporters in and out of a level, and spots
 * that make a sound.
 */
#include "asset_names.hh"
#include "object.hh"
#include "cues.hh"
#include "effects.hh"

extern "C" {
s32 PlayGameSoundById(u16 id, s32 x);
}

extern "C" void SetVoicePanning(s32 voice, s32 pan);
extern "C" {
 s32 catan(s32 v); 
s32 CalculateVectorMagnitude(s16 x, s16 y); 
}
#define NEXT_MODE (((u8 *)g_pGameState)[0x148])

s16 bobSteps[] asm("D_8009B684") = { 0, -1, -1, -1, -1, -1, -1, -1, 0, 1, 1, 1, 1, 1, 1, 1 };
u32 teleporterSprites[] asm("D_8009B6A4") = {
    SPR_OBJECT_LEVEL_EXIT_BALL_IDLE, SPR_OBJECT_LEVEL_EXIT_BALL_SPLOOSH, 0
};
u32 teleporterImages[] asm("D_8009B6B0") = { SPR_OBJECT_LEVEL_EXIT_BALL_IDLE, SPR_OBJECT_LEVEL_EXIT_BALL_BURST, 0 };
u32 bubbleSprites[] asm("D_8009B6BC") = {
    SPR_OBJECT_BUBBLE_BOUNCE_IDLE, SPR_OBJECT_BUBBLE_BOUNCE_BURST,
    SPR_OBJECT_BUBBLE_BOUNCE_REGENERATE, 0
};
u32 curlySignSprites[] asm("D_8009B6CC") = { SPR_OBJECT_CURLY_BONUS_EXIT, SPR_OBJECT_LEVEL_EXIT_CURLY_TACK_ON, 0 };
u32 sign1970Sprites[] asm("D_8009B6D8") = {
    SPR_OBJECT_LEVEL_EXIT_1970_TACK_ON_1, SPR_OBJECT_LEVEL_EXIT_1970_TACK_ON_2, 0
};
s32 shrinkSizes[] asm("D_8009B6E4") = { 256, 252, 240, 228, 224, 228, 240, 252 };
/* What a decoration looks like: groups 181 to 220. */
u32 fluffSprites[] asm("D_8009B704") = {
    SPR_FLUFF_181, SPR_FLUFF_182, SPR_FLUFF_183, SPR_FLUFF_184, 0x404a1c10u, SPR_FLUFF_186,
    SPR_FLUFF_187, SPR_FLUFF_188, SPR_FLUFF_189, SPR_FLUFF_190, SPR_FLUFF_191, SPR_FLUFF_192,
    SPR_FLUFF_193, 0x404a2c10u, 0x41ca2c10u, 0x42ca2c10u, 0x44ca2c10u, 0x48ca2c10u, 0x50ca2c10u,
    0x80ca0430u, 0x80ca1c30u, 0x80ca2c30u, 0x80ca4c30u, 0x80ca8c30u, 0x80cb0c30u, 0x80c80c30u,
    0x80ce0c30u, 0x80c20c30u, 0x80da0c30u, 0x80ca1c50u, 0x80ca2c50u, 0x80ca4c50u, 0x80ca8c50u,
    0x80cb0c50u, 0x80c80c50u, 0x80ce0c50u, 0x80c20c50u, 0x80da0c50u, 0x80ea0c50u, 0x80ca2c90u
};

TextBox::TextBox(SpawnDef *s) : Entity(SPR_OBJECT_TEXT_BOX_MESSAGES, 0x3DE, s->x - 30, s->y + 2, 0) {
    allocSize = 900;
    spawn = s;
    SetTick((TickFn)&TextBox::Tick);
    SetEvent((EventFn)&TextBox::OnEvent);
    phase = g_pGameState->frame & 3;
    if ((u32)spawn->group < 15) SetFrame(spawn->group);
    SetAnimating(0);
    back = new Entity(SPR_OBJECT_TEXT_BOX, 0x3DD, spawn->x - 30, spawn->y + 2, 0);
    g_pGameState->Add(back);
    read = 0;
    step = 0;
}

TextBox::~TextBox() {
    g_pGameState->Remove(back);
    back = 0;
}
void TextBox::Tick() {
    if (g_pGameState->frame & 1) {
        y += bobSteps[step];
        back->y = y;
        if (++step >= 16) step = 0;
    }
    Entity::Update();
    if (Touches(2)) {
        spawn->flags |= 2;
        read = 1;
    }
    s32 gone = 0;
    if ((g_pGameState->frame & 3) == phase && IsOffScreen()) {
        if (!spawn) gone = 1;
        else if (g_pGameState->IsOffScreen(spawn)) gone = 1;
    }
    if (gone) {
        if (spawn && !read) {
            spawn->flags &= ~1;
            spawn = 0;
        }
        g_pGameState->Send(EV_REMOVE, 0, this);
    }
}

FireBall::FireBall(SpawnDef *d) : Entity(SPR_OBJECT_FIRE_BALL, 0x3CA, d->x, d->y - 1, 0) {
    allocSize = 0x384;
    spawn = d;
    SetTick((TickFn)&FireBall::WaitTick);
    SetSprite(SPR_OBJECT_FIRE_BALL, 1);
    SetLastFrame(0);
    SetLoops(0);
    ctx->visible = 0;
    ctx->SetBlend(1);
    UseWorldScale();
    mask = 0;
    goesWithHead = 0;
}

/* Flares up every 80 frames. */
void FireBall::WaitTick() {
    Update();
    if ((g_pGameState->frame + spawn->group) % 80 < 2) {
        ctx->visible = 1;
        SetTick((TickFn)&FireBall::BurnTick);
        SetSprite(SPR_OBJECT_FIRE_BALL, 1);
    }
    DropFarAway();
}
void FireBall::BurnTick() {
    Update();
    HitBox(2, EV_HURT, 1);
    DropFarAway();
}
/* Once out of sight, let the level make it again and ask the game to remove it. */
void FireBall::DropFarAway() {
    if (IsGone()) {
        spawn->flags &= 0xFE;
        spawn = 0;
        g_pGameState->Send(EV_REMOVE, 0, this);
    }
}

FireVent::FireVent(SpawnDef *d, u32 *s) : Entity(s, 0x3CA, d->x, d->y - 1) {
    images = s;
    allocSize = 0x384;
    spawn = d;
    if (d->type == 0x22 || d->type == 0x23 || d->type == 0x24) {
        scaleX = baseScaleX = g_pGameState->worldScale * 2;
        if (SCREEN->h == 0xF0) scaleY = baseScaleY = 0x20000;
        else scaleY = baseScaleY = 0x21800;
        x = Unscale(x, scaleX);
        y = 0;
        SetXform(&Entity::ScaleX);
        SetYform(&Entity::ParallaxY);
        off.x = 0xE;
        off.y = SCREEN->h - 0x7C;
    } else {
        off.x = 0;
        off.y = 0;
        Entity::UseWorldScale();
    }
    loops = 0;
    odd = 0;
    ctx->SetBlend(1);
    Entity::SetState((TickFn)&FireVent::Hide);
    mask = 0;
    goesWithHead = 0;
}

void FireVent::WaitTick() {
    if ((g_pGameState->frame & 0x7F) == spawn->group) SetState((TickFn)&FireVent::Smoke);
    Update();
    DropFarAway();
}
void FireVent::SmokeTick() {
    Update();
    DropFarAway();
}
void FireVent::BurnTick() {
    Update();
    HitBox(2, EV_HURT, 1);
    DropFarAway();
}
void FireVent::DropFarAway() {
    if (IsGone()) {
        spawn->flags &= 0xFE;
        spawn = 0;
        g_pGameState->Send(EV_REMOVE, 0, this);
    }
}

s32 FireVent::OnEndEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) ProcessQueue();
    return 0;
}
s32 FireVent::OnBurnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) {
        if (--loops == 0) ProcessQueue();
        else if (spawn->type == 0x22 || spawn->type == 0x23 || spawn->type == 0x24) g_pGameState->shake = 0x14;
    }
    return 0;
}
void FireVent::Hide() {
    ctx->visible = 0;
    SetLoops(0);
    SetTick((TickFn)&FireVent::WaitTick);
    SetEvent(0);
}
void FireVent::Smoke() {
    x += off.x;
    y += off.y;
    ctx->visible = 1;
    SetTick((TickFn)&FireVent::SmokeTick);
    SetEvent((EventFn)&FireVent::OnEndEvent);
    SetSprite(images[0], 1);
    QueueState((TickFn)&FireVent::Burn);
}

void FireVent::Burn() {
    x -= off.x;
    y -= off.y;
    if (spawn->type == 0x22 || spawn->type == 0x23 || spawn->type == 0x24) g_pGameState->shake = 29;
    if (spawn->type == 0x21) {
        odd = (odd + 1) & 1;
        if (!odd) loops = 2;
        else loops = 4;
    } else if (spawn->type == 0x24) {
        odd = (odd + 1) & 1;
        if (!odd) loops = 2;
        else loops = 3;
    } else if (spawn->type == 0x20 || spawn->type == 0x23) loops = 3;
    else loops = 1;
    ctx->visible = 1;
    SetTick((TickFn)&FireVent::BurnTick);
    SetEvent((EventFn)&FireVent::OnBurnEvent);
    SetSprite(images[1], 1);
    SetLoopByCue(CUE_LOOP_START);
    SetLastByCue(CUE_LOOP_END);
    SetFrame(0);
    QueueState((TickFn)&FireVent::GoOut);
}
void FireVent::GoOut() {
    SetTick((TickFn)&FireVent::BurnTick);
    SetEvent((EventFn)&FireVent::OnEndEvent);
    SetSprite(images[1], 1);
    SetLoopByCue(CUE_END_WAIT);
    QueueState((TickFn)&FireVent::Hide);
}

SideBlast::SideBlast(SpawnDef *d, u8 on) : Entity(SPR_UNNAMED_SIDE_BLAST, 0x3CA, d->x, d->y - 1, 0) {
    second = on;
    done = 0;
    spawn = d;
    SetTick((TickFn)&SideBlast::WaitTick);
    if (spawn->type == 0x25) Placed::SetFlipX(1);
    if (second) {
        if (flipX) x -= 0x40;
        else x += 0x40;
        Entity::SetState((TickFn)&SideBlast::Burn);
        allocSize = 0x38E;
    } else {
        Entity::SetState((TickFn)&SideBlast::Hide);
        allocSize = 0x384;
    }
    ctx->SetBlend(1);
    Rescale(this, g_pGameState->worldScale * 2);
    SetXform(&Entity::ScaleX);
    SetYform(&Entity::ScaleY);
    mask = 0;
    goesWithHead = 0;
}

void SideBlast::WaitTick() {
    if (second) {
        if (done) g_pGameState->Send(EV_REMOVE, 0, this);
    } else if ((u8)g_pGameState->frame == spawn->group) SetState((TickFn)&SideBlast::Burn);
    Update();
    DropFarAway();
}

void SideBlast::BurnTick() {
    Update();
    HitBox(2, EV_HURT, 1);
    DropFarAway();
}
void SideBlast::DropFarAway() {
    if (IsGone()) {
        spawn->flags &= 0xFE;
        spawn = 0;
        g_pGameState->Send(EV_REMOVE, 0, this);
    }
}
s32 SideBlast::OnEvent(u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case EV_ANIM_END:
        if (second) done = 1;
        ProcessQueue();
        break;
    case EV_ANIM_CUE:
        switch ((u32)arg) {
        case CUE_SIDE_BLAST:
        case CUE_SIDE_BLAST_2: {
            Point at;
            at.x = x;
            at.y = y;
            Particle *p = new Particle(SPR_UNNAMED_SIDE_BLAST, at, flipX, baseScaleX, 0x3D4, 0);
            g_pGameState->Add(p);
            p->ctx->SetBlend(1);
            break;
        }
        case CUE_SECOND_BLAST:
            if (!second) g_pGameState->Add(new SideBlast(spawn, 1));
            break;
        }
        break;
    }
    return 0;
}
void SideBlast::Hide() {
    ctx->visible = 0;
    SetLoops(0);
    SetTick((TickFn)&SideBlast::WaitTick);
    SetEvent(0);
}
void SideBlast::Burn() {
    ctx->visible = 1;
    SetTick((TickFn)&SideBlast::BurnTick);
    SetEvent((EventFn)&SideBlast::OnEvent);
    SetSprite(SPR_UNNAMED_SIDE_BLAST, 1);
    QueueState((TickFn)&SideBlast::Hide);
}

Bubble::Bubble(SpawnDef *s) : Entity(bubbleSprites, 0x3CA, s->x, s->y) {
    allocSize = 900;
    spawn = s;
    UseWorldScale();
    timer = 0;
    home.x = x;
    home.y = y;
    u16 path = spawn->group;
    if (path) {
        SetRender((TickFn)&Bubble::Follow);
        g_pGameState->SwitchMap(path, &points, &count);
        if (count) {
            Point at;
            along = g_pGameState->frame % (count * 8);
            InterpolateTimedPathPosition(&along, &at, points, count, 8);
            x = home.x + at.x;
            y = home.y + at.y;
        } else path = 0;
    }
    if (!path) {
        points = 0;
        x = home.x;
        y = home.y;
    }
    SetState((TickFn)&Bubble::Idle);
    mask = 0;
    goesWithHead = 0;
}
void Bubble::DropFarAway() {
    if (IsGone()) {
        spawn->flags &= 0xFE;
        spawn = 0;
        g_pGameState->Send(EV_REMOVE, 0, this);
    }
}

void Bubble::Tick() {
    Update();
    HitBox(2, EV_HURT, 2);
    DropFarAway();
}
void Bubble::HiddenTick() {
    Update();
    DropFarAway();
    if (timer && --timer == 0) SetState((TickFn)&Bubble::Grow);
}
s32 Bubble::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_STOMPED) SetState((TickFn)&Bubble::Burst);
    return 0;
}
s32 Bubble::OnGrowEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_STOMPED) SetState((TickFn)&Bubble::Burst);
    if (ev == EV_ANIM_END) ProcessQueue();
    return 0;
}
s32 Bubble::OnBurstEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) ProcessQueue();
    return 0;
}
void Bubble::Follow() {
    Point at;
    along++;
    InterpolateTimedPathPosition(&along, &at, points, count, 8);
    x = home.x + at.x;
    y = home.y + at.y;
}
void Bubble::Idle() {
    SetTick((TickFn)&Bubble::Tick);
    SetEvent((EventFn)&Bubble::OnEvent);
    SetSprite(SPR_OBJECT_BUBBLE_BOUNCE_IDLE, 1);
}
void Bubble::Burst() {
    timer = 300;
    SetTick((TickFn)&Bubble::HiddenTick);
    SetEvent((EventFn)&Bubble::OnBurstEvent);
    SetSprite(SPR_OBJECT_BUBBLE_BOUNCE_BURST, 1);
    QueueState((TickFn)&Bubble::Hide);
}
void Bubble::Grow() {
    SetTick((TickFn)&Bubble::Tick);
    SetEvent((EventFn)&Bubble::OnGrowEvent);
    SetSprite(SPR_OBJECT_BUBBLE_BOUNCE_REGENERATE, 1);
    ctx->visible = 1;
    QueueState((TickFn)&Bubble::Idle);
}
void Bubble::Hide() {
    SetEvent(0);
    SetTick((TickFn)&Bubble::HiddenTick);
    SetSprite(SPR_OBJECT_BUBBLE_BOUNCE_REGENERATE, 1);
    SetLastFrame(0);
    SetLoops(0);
    ctx->visible = 0;
}

FireWall::FireWall(SpawnDef *d) : Entity(SPR_OBJECT_FIRE_WALL, 0x3CA, d->x, d->y - 1, 0) {
    allocSize = 0x384;
    spawn = d;
    s32 s = g_pGameState->worldScale * 2;
    RescaleX(this, s);
    y = 0;
    baseScaleX = s;
    baseScaleY = 0x20000;
    scaleY = 0x20000;
    SetXform(&Entity::ScaleX);
    SetYform(&Entity::ParallaxY);
    ctx->SetBlend(1);
    Entity::SetState((TickFn)&FireWall::Hide);
    mask = 0;
    goesWithHead = 0;
}

void FireWall::WaitTick() {
    if (timer && --timer == 0) ProcessQueue();
    Update();
}
void FireWall::BurnTick() {
    if (timer && --timer == 0) ProcessQueue();
    MoveTick();
}
void FireWall::MoveTick() {
    Update();
    HitBox(2, EV_HURT, 1);
}
s32 FireWall::OnBurnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END && (spawn->type == 0x22 || spawn->type == 0x23 || spawn->type == 0x24)) g_pGameState->shake = 0x14;
    return 0;
}
void FireWall::Drift() { x++; }
void FireWall::Hide() {
    timer = 30;
    ctx->visible = 0;
    SetLoops(0);
    SetTick((TickFn)&FireWall::WaitTick);
    SetEvent(0);
    QueueState((TickFn)&FireWall::Burn);
}
void FireWall::Burn() {
    timer = 30;
    g_pGameState->shake = 29;
    ctx->visible = 1;
    SetTick((TickFn)&FireWall::BurnTick);
    SetEvent((EventFn)&FireWall::OnBurnEvent);
    SetSprite(SPR_OBJECT_FIRE_WALL, 1);
    SetLoopByCue(CUE_LOOP_START);
    SetLastByCue(CUE_LOOP_END);
    SetFrame(0);
    QueueState((TickFn)&FireWall::Move);
}
void FireWall::Move() {
    SetTick((TickFn)&FireWall::MoveTick);
    SetRender((TickFn)&FireWall::Drift);
}

ElectroBeam::ElectroBeam(u32 sprite, s16 z) : Entity(sprite, z, 160, 120, 0) {
    allocSize = 901;
    gone = 0;
    from = 0;
    to = 0;
    fromOff.x = 0;
    fromOff.y = 0;
    toOff.x = 0;
    toOff.y = 0;
    if (g_pGameState->worldScale == 0xC000 && !g_pGameState->level.FullSizeObjects()) UseWorldScale();
    SetTick((TickFn)&ElectroBeam::Tick);
    SetEvent((EventFn)&ElectroBeam::OnEvent);
    squash = 1;
    drawAlways = 1;
    ctx->SetBlend(1);
}

void ElectroBeam::Tick() {
    s16 tx, ty;
    Update();
    if (from) {
        x = Unscale(from->WorldX(), scaleX);
        y = Unscale(from->WorldY(), scaleY);
    } else {
        x = 0;
        y = 0;
    }
    x += fromOff.x;
    y += fromOff.y;
    if (to) {
        tx = Unscale(to->WorldX(), scaleX);
        ty = Unscale(to->WorldY(), scaleY);
    } else {
        tx = 0;
        ty = 0;
    }
    tx += toOff.x;
    ty += toOff.y;
    s16 dx = tx - x, dy = ty - y;
    s32 a;
    s32 ay = __builtin_abs(dy);
    if (ay) a = catan((dx << 12) / ay);
    else if (dx < 0) a = 0xC00;
    else a = 0x400;
    if (a < 0) a += 0x1000;
    if (dy > 0) a = 0x800 - a;
    rotation = a;
    dx = tx - x;
    dy = ty - y;
    s32 len;
    if (dx >= 0x200 || dy >= 0x200 || dx < -0x1FF || dy < -0x1FF) len = 0x200;
    else len = (s16)CalculateVectorMagnitude(dx, dy);
    if (len == 0) len = 1;
    baseScaleY = (len << 16) / box.b;
    if (squash) baseScaleX = (box.b << 14) / len;
    else baseScaleX = 0x10000;
    if (gone) g_pGameState->Send(EV_REMOVE, 0, this);
}
s32 ElectroBeam::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_GONE) gone = 1;
    return 0;
}

DriftSource::DriftSource(SpawnDef *s) : EntityBase(100) {
    parallaxX = 0x8000;
    parallaxY = 0x8000;
    spawn = s;
    at.x = s->x;
    at.y = s->y;
    SetTick((TickFn)&DriftSource::Tick);
    wait = (rand() & 0x7F) + 8;
}
void DriftSource::Tick() {
    if (--wait == 0) {
        s16 px = (at.x << 15) / parallaxX;
        s16 py = (at.y << 15) / parallaxY;
        g_pGameState->Add(new Shrapnel(0x8000, px, py, 0, 0));
        wait = (rand() & 0x7F) + 8;
    }
    if (spawn && g_pGameState->IsOffScreen(spawn)) {
        spawn->flags &= ~1;
        spawn = 0;
        g_pGameState->Send(EV_REMOVE, 1, (Entity *)this);
    }
}
TeleporterIn::TeleporterIn(SpawnDef *s) : Entity(teleporterSprites, 0x3CA, s->x, s->y - 1) {
    allocSize = 900;
    spawn = s;
    SetTick((TickFn)&TeleporterIn::Tick);
    UseWorldScale();
    u8 dark = 0, red = 0;
    u32 zone;
    s32 value;
    size = g_pGameState->subject->baseScaleX;
    flashed = 0;
    faded = 0;
    if (g_pGameState->FindZone(WorldX(), WorldY() + 16, &zone, &value)) {
        switch (zone) {
        case 0x2C: dark = 1; break;
        case 0x2E: red = 1; break;
        }
    }
    sign = 0;
    if (red) ctx->SetColour(0x74, 0x24, 0x38);
    else if (dark) ctx->SetColour(0x38, 0x38, 0x60);
    if (spawn->type == 0x68) {
        ctx->SetColour(0x38, 0x38, 0x60);
        sign = new Entity(curlySignSprites, 0x3CB, s->x, s->y - 1);
        sign->UseWorldScale();
        g_pGameState->Add(sign);
    } else if (spawn->type == 0x69) {
        ctx->SetColour(0x40, 0x40, 0x60);
        sign = new Entity(sign1970Sprites, 0x3CB, s->x, s->y - 1);
        sign->UseWorldScale();
        g_pGameState->Add(sign);
    }
}

void TeleporterIn::Tick() {
    u8 n = 3;
    if (spawn->type == 0x68) n = g_pPlayerState->swirlyQs;
    else if (spawn->type == 0x69) n = g_pPlayerState->icons1970;
    if (n >= 3) {
        ctx->visible = 1;
        if (sign) sign->ctx->visible = 1;
    } else {
        ctx->visible = 0;
        if (sign) sign->ctx->visible = 0;
    }
    Entity *p = g_pGameState->subject;
    size = p->baseScaleX;
    if (size == 0x8000) {
        bx0 = -0x10; by0 = -0x10; bx1 = 0x20; by1 = 0x20;
    } else if (size == 0x10000) {
        bx0 = -0x20; by0 = -0x20; bx1 = 0x40; by1 = 0x40;
    }
    s16 d = Unscale(p->WorldX(), scaleX) - x;
    if (d < 0) d = -d;
    if (d < 0x20) baseScaleX = size;
    else {
        baseScaleX = size - (d - 0x20) * (size / 160);
        if (baseScaleX < 0) baseScaleX = 0;
    }
    baseScaleY = baseScaleX;
    if (sign) sign->baseScaleY = sign->baseScaleX = baseScaleX;
    if (Touches(2)) {
        if (spawn->type == 0x55 || (spawn->type == 0x68 && g_pPlayerState->swirlyQs >= 3) || (spawn->type == 0x69 && g_pPlayerState->icons1970 >= 3)) {
            if (g_pGameState->subject->Send(EV_CAN_LEAVE, 0, this)) SetState((TickFn)&TeleporterIn::Swallow);
        }
    } else {
        if (IsGone()) {
            spawn->flags &= 0xFE;
            spawn = 0;
            g_pGameState->Send(EV_REMOVE, 0, this);
            if (sign) {
                g_pGameState->Remove(sign);
                sign = 0;
            }
        }
    }
    Update();
}
void TeleporterIn::LeaveTick() {
    if (left) {
        left--;
        if (left <= 32) {
            if (!faded) {
                g_pGameState->canPause = 0;
                g_pGameState->AddTicking(new FadeOverlay);
                faded = 1;
            }
        } else if (left <= 48) {
            if (!flashed) {
                Point pos;
                pos.x = x;
                pos.y = y;
                Particle *flash = new Particle(SPR_FX_EXIT_DISAPPEAR, pos, flipX, size, 0x3D4, 0);
                flash->ctx->SetBlend(1);
                g_pGameState->Add(flash);
                flashed = 1;
            }
        } else if (left <= 77) SetBaseScale((left - 48) * (size / 30));
    } else {
        u8 mode = spawn->group;
        NEXT_MODE = mode;
    }
    if (sign) sign->SetBaseScale(baseScaleX);
    Entity::Update();
}
s32 TeleporterIn::OnEndEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) ProcessQueue();
    return 0;
}

void TeleporterIn::Swallow() {
    Entity *p = g_pGameState->subject;
    if (x < Unscale(p->WorldX(), scaleX)) SetFlipX(1);
    p->Send(EV_DISAPPEAR, 0, this);
    baseScaleX = size;
    baseScaleY = size;
    SetTick((TickFn)&TeleporterIn::PlainTick);
    SetEvent((EventFn)&TeleporterIn::OnEndEvent);
    SetSprite(SPR_OBJECT_LEVEL_EXIT_BALL_SPLOOSH, 1);
    if (sign) {
        if (spawn->type == 0x68) sign->SetSprite(SPR_OBJECT_LEVEL_EXIT_CURLY_TACK_ON, 1);
        else if (spawn->type == 0x69) sign->SetSprite(SPR_OBJECT_LEVEL_EXIT_1970_TACK_ON_2, 1);
        else sign->ctx->visible = 0;
    }
    QueueState((TickFn)&TeleporterIn::Leave);
}
void TeleporterIn::Leave() {
    left = 108;
    SetSprite(SPR_OBJECT_LEVEL_EXIT_BALL_IDLE, 1);
    SetTick((TickFn)&TeleporterIn::LeaveTick);
    if (sign) {
        if (spawn->type == 0x68) sign->SetSprite(SPR_OBJECT_CURLY_BONUS_EXIT, 1);
        else if (spawn->type == 0x69) sign->SetSprite(SPR_OBJECT_LEVEL_EXIT_1970_TACK_ON_1, 1);
    }
}
TeleporterOut::TeleporterOut(s16 px, s16 py, s32 s) : Entity(teleporterImages, 0x3CA, px, py) {
    allocSize = 0x384;
    SetTick((TickFn)&TeleporterOut::Tick);
    if (s) {
        if (s != 0x10000) {
            baseScaleX = s; baseScaleY = s;
            scaleX = s; scaleY = s;
            SetXform(&Entity::ScaleX);
            SetYform(&Entity::ScaleY);
            s16 nx = Unscale(x, scaleX);
            s16 ny = Unscale(y, scaleY);
            x = nx;
            y = ny;
        }
    } else UseWorldScale();
    size = baseScaleX;
    u8 blue = 0, pink = 0;
    u32 zone; s32 arg;
    s32 wx = WorldX();
    if (g_pGameState->FindZone(wx, WorldY(), &zone, &arg)) {
        switch (zone) {
        case 0x2C: blue = 1; break;
        case 0x2E: pink = 1; break;
        }
    }
    if (((u8 *)g_pGameState)[0x19C]) blue = 1;
    glow = 0;
    if (pink) ctx->SetColour(0x74, 0x24, 0x38);
    else if (blue) ctx->SetColour(0x38, 0x38, 0x60);
    left = 0x5A;
}

void TeleporterOut::Tick() {
    if (left) {
        left--;
        if (left < 32) SetBaseScale((shrinkSizes[left & 7] * size) >> 8);
        else if (left >= 60) SetBaseScale(size - (left - 60) * (size / 30));
    } else SetState((TickFn)&TeleporterOut::Burst);
    if (glow) glow->SetBaseScale(baseScaleX);
    Entity::Update();
}
s32 TeleporterOut::OnBurstEvent(u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case EV_ANIM_END:
        if (glow) {
            g_pGameState->Remove(glow);
            glow = 0;
        }
        g_pGameState->Send(EV_REMOVE, 0, this);
        break;
    case EV_ANIM_CUE:
        if (arg == CUE_IN_BALL || arg == FX_OBJECT_BALL_BURST) g_pGameState->subject->Send(EV_APPEAR, 0, this);
        break;
    }
    return 0;
}

void TeleporterOut::Burst() {
    if (glow) glow->ctx->visible = 0;
    baseScaleX = size;
    baseScaleY = size;
    SetTick((TickFn)&TeleporterOut::PlainTick);
    SetEvent((EventFn)&TeleporterOut::OnBurstEvent);
    SetSprite(SPR_OBJECT_LEVEL_EXIT_BALL_BURST, 1);
    SetLoops(0);
}
Decoration::Decoration(SpawnDef *s) : Entity(fluffSprites[s->group - 181], 0x3C5, s->x, s->y - 1, 0) {
    ctx->SetBlend(1);
    spawn = s;
    SetTick((TickFn)&Decoration::Tick);
}
void Decoration::Tick() {
    if (IsGone()) {
        spawn->flags &= 0xFE;
        spawn = 0;
        g_pGameState->Send(EV_REMOVE, 0, this);
    }
    Update();
}
SoundSpot::SoundSpot(SpawnDef *s) : EntityBase(1100) {
    spawn = s;
    x = s->x;
    voice = PlayGameSoundById(spawn->group, x - g_pGameState->camX);
    SetTick((TickFn)&SoundSpot::Tick);
}

SoundSpot::~SoundSpot() { StopSPUVoice(voice); }

void SoundSpot::Tick() {
    s32 x = this->x;
    x -= g_pGameState->camX;
    SetVoicePanning(voice, x);
    if (spawn && g_pGameState->IsOffScreen(spawn)) {
        spawn->flags &= 0xFE;
        spawn = 0;
        g_pGameState->Send(EV_REMOVE, 1, (Entity *)this);
    }
}
