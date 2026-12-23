/*
 * The Soar level: the auto-running player on the ground and in the air, its
 * launch sequence and its death.
 */
#include "vehicle.hh"
#include "asset_names.hh"
#include "events.hh"
#include "pad.hh"
#include "cues.hh"
#include "effects.hh"


u32 soarSprites[] asm("D_8009CABC") = {
    SPR_KLAY_DRIVEY_RUN_NORMAL, SPR_KLAY_DRIVEY_DIE, SPR_KLAY_DRIVEY_JUMP_NORMAL, SPR_KLAY_ENTER_LEVEL,
    SPR_KLAY_DRIVEY_RUN_START, SPR_KLAY_DRIVEY_STOP, SPR_OBJECT_DRIVEY_IDLE, 0
};

SoarLaunch::SoarLaunch(s16 px, s16 py) : Entity(SPR_PROJECTILE_NORMAL_BALL, 0x7D0, px, py, 0) {
    SetLastFrame(frame);
    SetLoops(0);
    SetTick((TickFn)&SoarLaunch::Tick);
    countdown = 0xAA;
}

void SoarLaunch::Tick() {
    g_pGameState->player = this;
    if (countdown != 0) {
        countdown--;
        if (countdown == 0) SetRender((TickFn)&SoarLaunch::MoveRight);
    }
    Entity::Update();
}

void SoarLaunch::MoveRight() {
    x += 5;
    if (x >= g_pGameState->levelRight - 0xA0) SetRender(0);
}

SoarDeath::SoarDeath(s16 px, s16 py) : Entity(SPR_KLAY_DIE_EXPLODE, 0x3E8, px, py, 0) {
    baseScaleX = 0xA000;
    baseScaleY = 0xA000;
    allocSize = 0x442;
    SetEvent((EventFn)&SoarDeath::OnEvent);
    SetLoops(0);
    SetRender((TickFn)&SoarDeath::Slide);
    SetXform(&Placed::ScaleX);
    SetYform(&Placed::ScaleY);
}

void SoarDeath::Slide() {
    MoveByFrame();
    if (frame < 0x11) x += 5;
}

s32 SoarDeath::OnEvent(u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case EV_ANIM_END:
        g_pGameState->levelOver = 1;
        break;
    case EV_ANIM_CUE:
        if (arg == FX_KLAY_DIE_EXPLODE) {
            s16 px = (x << 16) / baseScaleX, py = (y << 16) / baseScaleY;
            g_pGameState->shake = 0x1D;
            for (s16 i = 0; i < 2; i++) {
                g_pGameState->Add(new Debris(SPR_KLAY_EXPLODE_PIECE_01, px, py - 0x1E, baseScaleX));
                g_pGameState->Add(new Debris(SPR_KLAY_EXPLODE_PIECE_02, px, py - 0x1E, baseScaleX));
                g_pGameState->Add(new Debris(SPR_KLAY_EXPLODE_PIECE_03, px, py - 0x1E, baseScaleX));
            }
            g_pGameState->Add(new Debris(SPR_KLAY_EXPLODE_HEAD, px, y - 0x32, baseScaleX, 0x60000, -0xD0000, 0x400));
        } else if (arg == CUE_EXPLODE) {
            s16 px = (x << 16) / baseScaleX, py = (y << 16) / baseScaleY;
            g_pGameState->Add(new Debris(SPR_KLAY_EXPLODE_PIECE_01, px, py - 0x1E, baseScaleX));
            g_pGameState->Add(new Debris(SPR_KLAY_EXPLODE_PIECE_02, px, py - 0x1E, baseScaleX));
            g_pGameState->Add(new Debris(SPR_KLAY_EXPLODE_PIECE_03, px, py - 0x1E, baseScaleX));
            Point pos;
            pos.x = 0;
            pos.y = 0;
            g_pGameState->AddSprite(new LayerSprite(whiteFlash, pos, 0x2710, 1));
            pos.x = x;
            pos.y = y - 0x32;
            LayerSprite *flash = new LayerSprite(blastFlash, pos, 0x3D6, 0);
            flash->ctx->blend = 3;
            g_pGameState->AddSprite(flash);
        }
        break;
    }
    return 0;
}

Soar::Soar(Pad *pad, s16 px, s16 py) : Entity(soarSprites, 0x3E8, px, py) {
    allocSize = 0x3E8;
    input = pad;
    jumpTime = 0;
    launchTime = 0;
    airborne = 0;
    leaveTimer = 0;
    jumpBuffer = 0;
    nextLevel = 0;
    exitTimer = 0;
    r = 0x40;
    g = 0x40;
    b = 0x40;
    active = 0;
    SetTick((TickFn)&Soar::Tick);
    SetEvent((EventFn)&Soar::OnEvent);
    g_pGameState->AddTicking(new SoarLaunch(x, y + 0x80));
    Point pos;
    pos.x = x;
    pos.y = y + 0x80;
    CheckZones();
    Particle *puff = new Particle(SPR_OBJECT_DRIVEY_IDLE, pos, 0, 0x10000, 0x3D4, 0);
    puff->left = 0x6F;
    puff->SetLoops(1);
    puff->ctx->SetColour(r, g, b);
    g_pGameState->Add(puff);
    velX = 0;
    voice = -1;
    SetState((TickFn)&Soar::Wait);
}

Soar::~Soar() {
    StopSPUVoice(voice);
}

s16 Soar::GroundY(u8 tile, s16 px, s16 py) {
    s16 wy = TransformY(py);
    s16 gy = (wy | 0xF) - g_pGameState->SlopeHeight(tile, TransformX(px));
    gy = Unscale(gy, scaleY);
    if (scaleX == 0xC000 && ((gy & 3) == 1 || (gy & 3) == 2)) gy++;
    return gy;
}

u8 Soar::NearGround(u8 tile, s16 px, s16 py, s16 at) {
    s16 wy = TransformY(py);
    s16 gy = (wy | 0xF) - g_pGameState->SlopeHeight(tile, TransformX(px));
    gy = Unscale(gy, scaleY);
    return (u16)(at - gy) < 10;
}

void Soar::Tick() {
    PanVoice(voice);
    if (leaveTimer && --leaveTimer == 0) SetState((TickFn)&Soar::Leave);
    if (exitTimer && --exitTimer == 0) g_pGameState->nextLevel = nextLevel;
    if (jumpBuffer) jumpBuffer--;
    screenX = WorldX() - g_pGameState->CameraX();
    if (active) Steer();
    CheckZones();
    Entity::Update();
}

s32 Soar::OnEvent(u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case EV_APPEAR:
        x = from->WorldX();
        y = from->WorldY() + 0x20;
        SetState((TickFn)&Soar::Drop);
        break;
    case EV_HURT:
        SetState((TickFn)&Soar::Die);
        break;
    }
    return 0;
}

s32 Soar::OnEventQueue(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}

s32 Soar::OnEventDying(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) ProcessQueue();
    return 0;
}

void Soar::AdvanceX() {
    s32 nx = (x << 16) + xf;
    nx += velX;
    x = nx >> 16;
    xf = nx;
}

/* Tile 0xB5 kills. */
void Soar::Run() {
    AdvanceX();
    u8 t0 = TileAt(x + 2, y - 0xF);
    u8 t1 = TileAt(x + 2, y - 0x10);
    u8 t2 = TileAt(x + 2, y - 0x20);
    u8 t3 = TileAt(x + 2, y - 0x30);
    u8 t4 = TileAt(x + 2, y - 0x40);
    if (t0 == 0xB5 || t1 == 0xB5 || t2 == 0xB5 || t3 == 0xB5 || t4 == 0xB5) {
        SetState((TickFn)&Soar::Die);
        return;
    }
    u8 tile = TileAt(x, y - 7);
    if (IsSolid(tile)) y = GroundY(tile, x, y - 7);
    else {
        tile = TileAt(x, y + 2);
        if (tile == 0xB5) SetState((TickFn)&Soar::Die);
        else if (IsSolid(tile)) y = GroundY(tile, x, y + 2);
        else if (tile == 0) {
            tile = TileAt(x, y + 0x10);
            if (IsSolid(tile)) y = GroundY(tile, x, y + 0x10);
            else SetState((TickFn)&Soar::Fall);
        }
    }
}

void Soar::RunAhead() {
    u8 done = 0;
    if (screenX < 0x100) {
        if (velX < 0x80000) {
            velX += 0x4000;
            if (velX > 0x80000) velX = 0x80000;
            done = 1;
        }
    }
    if (!done && velX > 0x50000) {
        velX -= 0x8000;
        if (velX < 0x50000) velX = 0x50000;
    }
    Run();
}

void Soar::Fly() {
    u8 landed = 0;
    AdvanceX();
    s32 ny = (y << 16) + yf;
    u8 t0 = TileAt(x, y);
    u8 t1 = TileAt(x, y - 0x10);
    u8 t2 = TileAt(x, y - 0x20);
    u8 t3 = TileAt(x, y - 0x30);
    if (t0 == 0xB5 || t1 == 0xB5 || t2 == 0xB5 || t3 == 0xB5) {
        SetState((TickFn)&Soar::Die);
        return;
    }
    if (lift) {
        velY += lift;
        ny += velY;
        lift = 0;
    } else {
        velY += 0x5000;
        if (velY > 0x80000) velY = 0x80000;
        ny += velY;
    }
    y = ny >> 16;
    yf = ny;
    if (velY < 0) {
        if (TileAt(x, y - 0x40) == 0xB5) {
            y = ((y - 0x40) & ~0xF) + 0x50;
            SetState((TickFn)&Soar::Die);
        }
    } else if (velY > 0) {
        u8 tile = TileAt(x, y);
        if (tile == 0x5B || y > Unscale(g_pGameState->levelBottom, scaleY)) SetState((TickFn)&Soar::EndLevel);
        else if (tile == 0xB5) {
            y = (y & ~0xF) - 1;
            SetState((TickFn)&Soar::Die);
        } else {
            if (IsSolid(tile) && NearGround(tile, x, y, y)) {
                y = GroundY(tile, x, y);
                landed = 1;
            } else {
                u8 above = TileAt(x, y - 8);
                if (IsSolid(above) && NearGround(above, x, y - 8, y)) {
                    y = GroundY(above, x, y - 8);
                    landed = 1;
                }
            }
            if (!landed) {
                tile = TileAt(x + 0xC, y);
                if (tile == 0xB5) {
                    y = (y & ~0xF) - 1;
                    SetState((TickFn)&Soar::Die);
                } else {
                    if (IsSolid(tile) && NearGround(tile, x + 0xC, y, y)) {
                        x += 0xC;
                        y = GroundY(tile, x + 0xC, y);
                        landed = 1;
                    } else {
                        s32 above = TileAt(x + 0xC, y - 8);
                        if (IsSolid(above) && NearGround(above, x + 0xC, y - 8, y)) {
                            x += 0xC;
                            y = GroundY(above, x + 0xC, y - 8);
                            landed = 1;
                        }
                    }
                }
            }
        }
    }
    if (landed) {
        if (jumpBuffer && (input->held & jumpButton)) SetState((TickFn)&Soar::Jump);
        else SetState((TickFn)&Soar::Land);
    }
}

void Soar::Tumble() {
    s32 nx = (x << 16) + xf, ny = (y << 16) + yf;
    velY += 0x5000;
    if (velY > 0x80000) velY = 0x80000;
    nx += velX;
    ny += velY;
    y = ny >> 16;
    x = nx >> 16;
    yf = ny;
    xf = nx;
}

void Soar::Steer() {
    u8 done = 0;
    lift = 0;
    if (input->pressed & jumpButton) {
        if (airborne) jumpBuffer = 10;
        else SetState((TickFn)&Soar::Jump);
    }
    if ((input->held & PADLright) && screenX < 0x100) {
        if (velX < 0x80000) {
            velX += 0x4000;
            if (velX > 0x80000) velX = 0x80000;
            done = 1;
        }
    }
    if ((input->held & PADLleft) && screenX > 0x40) {
        if (velX > 0x20000 && !done) {
            velX -= 0x8000;
            if (velX < 0x20000) velX = 0x20000;
            done = 1;
        }
    }
    if (!done) {
        if (velX < 0x50000) {
            velX += 0x4000;
            if (velX > 0x50000) velX = 0x50000;
        } else if (velX > 0x50000) {
            velX -= 0x8000;
            if (velX < 0x50000) velX = 0x50000;
        }
    }
    if (launchTime) {
        launchTime--;
        jumpTime--;
        lift = -0x1200;
    } else if (jumpTime) {
        jumpTime--;
        if (input->held & jumpButton) lift = -0x1200;
        else if (velY < -0x48000) velY = -0x48000;
    }
}

void Soar::CheckZones() {
    u32 zone; s32 arg;
    if (g_pGameState->FindZone(WorldX(), WorldY(), &zone, &arg)) {
        switch (zone) {
        case 0x2D:
            if (active) {
                if (state == (TickFn)&Soar::StartRun) SetRender((TickFn)&Soar::RunAhead);
                if (g_pPlayerState->swirlyQs < 3) nextLevel = 0x63;
                else nextLevel = arg;
                active = 0;
                leaveTimer = 0x5A;
            }
            break;
        case 0:
            if (active) {
                if (state == (TickFn)&Soar::StartRun) SetRender((TickFn)&Soar::RunAhead);
                nextLevel = arg;
                active = 0;
                leaveTimer = 0x5A;
            }
            break;
        case 0x51: g_pGameState->SetLeadX(1); break;
        case 0x65: g_pGameState->SetLeadX(0); break;
        case 0x79: g_pGameState->SetLeadX(2); break;
        case 0x52: g_pGameState->SetLeadY(1); break;
        case 0x66: g_pGameState->SetLeadY(0); break;
        case 0x7A: g_pGameState->SetLeadY(2); break;
        default:
            if (g_pGameState->ZoneTint(zone, &r, &g, &b)) ctx->SetColour(r, g, b);
            break;
        }
    }
}

void Soar::StartRun() {
    voice = Play(FX_KLAY_DRIVEY_RUN);
    velY = 0;
    airborne = 0;
    if (active) SetRender((TickFn)&Soar::Run);
    else SetRender((TickFn)&Soar::RunAhead);
    SetEvent((EventFn)&Soar::OnEvent);
    SetTick((TickFn)&Soar::Tick);
    SetSprite(SPR_KLAY_DRIVEY_RUN_NORMAL, 1);
    SetOnExit((TickFn)&Soar::StopSound);
}

void Soar::StopSound() {
    StopSPUVoice(voice);
    voice = -1;
}

void Soar::Jump() {
    jumpTime = 5;
    launchTime = 0;
    lift = -0x1200;
    velY = -0x60000;
    jumpBuffer = 0;
    airborne = 1;
    SetRender((TickFn)&Soar::Fly);
    SetEvent((EventFn)&Soar::OnEvent);
    SetTick((TickFn)&Soar::Tick);
    SetSprite(SPR_KLAY_DRIVEY_JUMP_NORMAL, 1);
    SetLoopByCue(CUE_LOOP_START);
    SetLastByCue(CUE_LOOP_END);
    SetFrame(0);
}

void Soar::Fall() {
    jumpTime = 0;
    launchTime = 0;
    lift = 0;
    velY = 0;
    jumpBuffer = 0;
    airborne = 1;
    SetRender((TickFn)&Soar::Fly);
    SetEvent((EventFn)&Soar::OnEvent);
    SetTick((TickFn)&Soar::Tick);
    SetSprite(SPR_KLAY_DRIVEY_JUMP_NORMAL, 1);
    SetLoopByCue(CUE_LOOP_START);
    SetLastByCue(CUE_LOOP_END);
    SetFrame(0);
}

void Soar::Wait() {
    g_pGameState->bouncing = 1;
    SetTick((TickFn)&Soar::Update);
    SetEvent((EventFn)&Soar::OnEvent);
    SetRender(0);
    SetLastFrame(frame);
    SetLoops(0);
    ctx->visible = 0;
}

void Soar::Drop() {
    baseScaleX = 0xA000;
    baseScaleY = 0xA000;
    ctx->visible = 1;
    jumpTime = 0;
    launchTime = 0;
    lift = 0;
    velY = 0;
    jumpBuffer = 0;
    airborne = 1;
    SetRender((TickFn)&Soar::Fly);
    SetEvent((EventFn)&Soar::OnEventQueue);
    SetTick((TickFn)&Soar::Tick);
    active = 0;
    SetSprite(SPR_KLAY_ENTER_LEVEL, 1);
    QueueState((TickFn)&Soar::Touchdown);
}

void Soar::Touchdown() {
    baseScaleX = 0x10000;
    baseScaleY = 0x10000;
    y += 0x1E;
    velY = 0;
    velX = 0x50000;
    airborne = 0;
    SetRender((TickFn)&Soar::MoveByFrame);
    SetEvent((EventFn)&Soar::OnEventQueue);
    SetTick((TickFn)&Soar::Tick);
    active = 0;
    SetSprite(SPR_KLAY_DRIVEY_RUN_START, 1);
    QueueState((TickFn)&Soar::StartRun);
    SetOnExit((TickFn)&Soar::EnableInput);
}

void Soar::EnableInput() {
    active = 1;
    g_pGameState->SendToSubject(4, EV_APPEAR, 0, 0);
}

void Soar::Land() {
    velY = 0;
    airborne = 0;
    SetRender((TickFn)&Soar::Run);
    SetEvent((EventFn)&Soar::OnEventQueue);
    SetTick((TickFn)&Soar::Tick);
    SetSprite(SPR_KLAY_DRIVEY_JUMP_NORMAL, 1);
    SetFrameByCue(FX_KLAY_DRIVEY_LAND);
    SetLastFrame(-1);
    QueueState((TickFn)&Soar::StartRun);
}

void Soar::Die() {
    airborne = 0;
    SetRender((TickFn)&Soar::Tumble);
    SetEvent((EventFn)&Soar::OnEventDying);
    SetTick((TickFn)&Soar::Update);
    SetSprite(SPR_KLAY_DRIVEY_DIE, 1);
    Play(FX_KLAY_DRIVEY_DIE);
    g_pGameState->Add(new SoarDeath(x, y - 0x1E));
}

void Soar::EndLevel() {
    g_pGameState->levelOver = 1;
    SetTick(0);
    SetRender(0);
}

void Soar::Leave() {
    airborne = 0;
    SetRender((TickFn)&Soar::MoveByFrame);
    SetEvent((EventFn)&Soar::OnEventQueue);
    SetTick((TickFn)&Soar::Tick);
    active = 0;
    SetSprite(SPR_KLAY_DRIVEY_STOP, 1);
    QueueState((TickFn)&Soar::FadeOut);
}

void Soar::FadeOut() {
    g_pGameState->AddTicking(new ScreenFade);
    exitTimer = 0x20;
    SetSprite(SPR_OBJECT_DRIVEY_IDLE, 1);
    SetEvent((EventFn)&Soar::OnEvent);
    SetTick((TickFn)&Soar::Tick);
    SetRender(0);
}

Pad *Soar::GetInput() { return input; }
void Soar::SetInput(Pad *pad) { input = pad; }
u8 Soar::IsSolidTile(u8 tile) { return tile != 0 && tile < 0x3C; }
