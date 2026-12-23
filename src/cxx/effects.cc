/*
 * Particles and the other effects: ripples, smoke, ropes, ribbons and full-
 * screen pictures.
 */
#include "asset_names.hh"
#include "effects.hh"
#include "cues.hh"

extern "C" {
void memset_entrypoint(void *p, s32 size, s32 value);
}
struct FivePart : Entity {
    SpawnDef *spawn; Entity *parts[5]; Drawable *extra; u8 near, hidden; /* 100, 104, 118, 11C */
    void Tick() asm("MultiPartEntityTick");
    s32 IsGone() {
        s32 gone = 0;
        if (IsOffScreen()) {
            if (!spawn) gone = 1;
            else if (g_pGameState->IsOffScreen(spawn)) gone = 1;
        }
        return gone;
    }
};
extern "C" {
s32 csin(s32 angle);
s32 ccos(s32 angle);
s16 CalculateVectorMagnitude(s16 x, s16 y);
}

#define NEW_ARRAY(T, n) ((T *)AllocateFromHeap(g_pBlbHeapBase, sizeof(T), n, 0))
#define FREE_ARRAY(p) FreeFromHeap(g_pBlbHeapBase, p, 0, 0)

struct SpawnInfo2 { u8 p00[0xC]; u16 mesh; };

/* What a path entity looks like: looks 101 to 150. */
u32 pathSprites[] asm("D_8009B2D8") = {
    SPR_POLY_SHORE_1, SPR_POLY_SHORE_1, SPR_POLY_SHORE_3, SPR_POLY_SHORE_2, SPR_POLY_SHORE_2,
    SPR_POLY_SHORE_X, SPR_POLY_SHORE_X, SPR_POLY_SHORE_X, SPR_POLY_SHORE_4, SPR_POLY_SHORE_X,
    SPR_POLY_SHORE_1, SPR_POLY_SHORE_X, SPR_POLY_SHORE_3, SPR_POLY_SHORE_X, SPR_POLY_SHORE_1,
    SPR_POLY_SHORE_1, SPR_POLY_SHORE_4, SPR_POLY_SHORE_X, SPR_POLY_SHORE_X, SPR_POLY_SHORE_X,
    SPR_POLY_SHORE_3, SPR_POLY_SHORE_X, SPR_POLY_SHORE_1, SPR_POLY_SHORE_X, SPR_POLY_SHORE_3,
    SPR_POLY_SHORE_X, SPR_POLY_SHORE_1, SPR_POLY_SHORE_X, SPR_POLY_SHORE_X, SPR_POLY_SHORE_X,
    SPR_POLY_SHORE_X, SPR_POLY_SHORE_X, SPR_POLY_SHORE_X, SPR_POLY_SHORE_X, SPR_POLY_SHORE_X,
    SPR_POLY_SHORE_X, SPR_POLY_SHORE_X, SPR_POLY_SHORE_X, SPR_POLY_SHORE_X, SPR_POLY_SHORE_X,
    SPR_POLY_SHORE_X, SPR_POLY_SHORE_X, SPR_POLY_SHORE_X, SPR_POLY_SHORE_X, SPR_POLY_SHORE_X,
    SPR_POLY_SHORE_X, SPR_POLY_SHORE_5, 0x83c8300u, SPR_POLY_SHORE_7, 0x8508000au
};
u32 signSpeeds[] asm("D_8009B3A0") = { 0x10000u, 0xffff0000u, 32768, 0x20000u, 0xffff4000u };
u32 signSprites[] asm("D_8009B3B4") = {
    SPR_FLARE_DISC_1, SPR_FLARE_DISC_2, SPR_FLARE_DISC_3, SPR_FLARE_DISC_4, SPR_FLARE_DISC_5
};
u8 stripOffsets[] asm("D_8009B3C8") = { 0, 4, 10, 14, 16, 12, 6, 2, 0, 4, 10, 14, 16, 12, 6, 2 };

Particle::Particle(u32 sprite, Point pos, u8 flip, s32 scale, s16 z, u8 flag) : Entity(sprite, z, pos.x, pos.y, flag) {
    allocSize = 1200;
    SetTick((TickFn)&Particle::Tick);
    SetEvent((EventFn)&Particle::OnEvent);
    SetLoops(0);
    flipX = flip;
    if (scale != 0x10000) {
        scaleX = scale;
        scaleY = scale;
        SetBaseScale(scale);
        SetXform(&Placed::ScaleX);
        SetYform(&Placed::ScaleY);
    }
    done = 0;
    left = 0;
    owner = 0;
}
void Particle::Tick() {
    Update();
    if (left) {
        if (--left == 0) done = 1;
    }
    if (done) {
        if (owner) owner->Send(EV_GONE, 0, this);
        g_pGameState->Send(EV_REMOVE, 0, this);
    }
}

s32 Particle::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END && !left) done = 1;
    return 0;
}

TurnedFrame::TurnedFrame() : Drawable(-30000) {
    Cover(0, 0, SCREEN->w, SCREEN->h);
    colour[0] = 20;
    colour[1] = 1;
    colour[2] = 20;
    shade = 100;
    turn = 21;
    dx = 10;
    dy = 15;
    w = 222;
    h = 222;
}

/* The last frame shown, turned about the middle of the screen. */
void TurnedFrame::Draw() {
    PolyFT4 *p = g_pBlbHeapBase->NewTexturedQuad();
    SetPolyFT4(p);
    p->r0 = shade + colour[0];
    p->g0 = shade + colour[1];
    p->b0 = shade + colour[2];
    SetShadeTex(p, 0);
    SetSemiTrans(p, 0);
    s16 wide = w;
    s16 high = h;
    Matrix m = { { { 0x1000, 0, 0 }, { 0, 0x1000, 0 }, { 0, 0, 0x1000 } }, { 0, 0, 0 } };
    SetTransMatrix(&m);
    RotMatrixZ(turn, &m);
    SetRotMatrix(&m);
    ShortVector v[4];
    v[0].x = drawX - 0x78;
    v[0].y = drawY - 0x78;
    v[0].z = 0;
    v[1].x = drawX + wide - 0x78;
    v[1].y = drawY - 0x78;
    v[1].z = 0;
    v[2].x = drawX - 0x78;
    v[2].y = drawY + high - 0x78;
    v[2].z = 0;
    v[3].x = drawX + wide - 0x78;
    v[3].y = drawY + high - 0x78;
    v[3].z = 0;
    Vector o0;
    s32 flag;
    RotTrans(&v[0], &o0, &flag);
    Vector o1;
    RotTrans(&v[1], &o1, &flag);
    Vector o2;
    RotTrans(&v[2], &o2, &flag);
    Vector o3;
    RotTrans(&v[3], &o3, &flag);
    s16 x0_ = o0.x + 0x78;
    p->x0 = dx + x0_;
    s16 y0_ = o0.y + 0x78;
    p->y0 = dy + y0_;
    s16 x1_ = o1.x + 0x78;
    p->x1 = dx + x1_;
    s16 y1_ = o1.y + 0x78;
    p->y1 = dy + y1_;
    s16 x2_ = o2.x + 0x78;
    p->x2 = dx + x2_;
    s16 y2_ = o2.y + 0x78;
    p->y2 = dy + y2_;
    s16 x3_ = o3.x + 0x78;
    p->x3 = dx + x3_;
    s16 y3_ = o3.y + 0x78;
    p->y3 = dy + y3_;
    s32 other = SCREEN->buffer == 0;
    p->u0 = 0;
    p->v0 = 0;
    p->u1 = 255;
    p->v1 = 0;
    p->u2 = 0;
    p->v2 = SCREEN->h - 1;
    p->u3 = 255;
    p->v3 = SCREEN->h - 1;
    p->clut = 0;
    p->tpage = GetTPage(2, 0, 0, other << 8);
    ADD(p);
}
FrameDrift::FrameDrift() : EntityBase((s16)0) {
    effect = new TurnedFrame;
    SetTick((TickFn)&FrameDrift::Tick);
    wait = 10;
    lookWait = 10;
    waitLeft = wait;
    lookWaitLeft = lookWait;
    shape = 0;
    look = 0;
    step = 0;
    lookStep = 0;
    goal = 222;
    lookGoal = 15;
}

FrameDrift::~FrameDrift() { FreeFromHeap(g_pBlbHeapBase, effect, 0, 0); }

void FrameDrift::Tick() {
    u8 done = 0;
    if (shape == 1) {
        if (effect->turn == (u16)goal) done = 1;
        else effect->turn += step;
    } else {
        if (effect->w == goal) done = 1;
        else {
            effect->w += step;
            effect->h += step;
        }
    }
    if (done) {
        shape = rand() & 1;
        if (shape == 1) {
            goal = rand() & 0x1FF;
            if (effect->turn < goal) step = 1;
            else step = -1;
        } else {
            goal = (rand() & 0x1F) + 200;
            if (effect->w < goal) step = 1;
            else step = -1;
        }
    }
    done = 0;
    if (look == 3) {
        if (effect->shade == lookGoal) done = 1;
        else effect->shade += lookStep;
    } else if (look == 2) {
        if (effect->colour[channel] == lookGoal) done = 1;
        else effect->colour[channel] += lookStep;
    } else if (look == 1) {
        if (effect->dx == lookGoal) done = 1;
        else effect->dx += lookStep;
    } else {
        if (effect->dy == lookGoal) done = 1;
        else effect->dy += lookStep;
    }
    if (done) {
        look = rand() & 3;
        if (look == 3) {
            lookGoal = (rand() & 0x3F) + 0x20;
            if (effect->shade < lookGoal) lookStep = 1;
            else lookStep = -1;
        } else if (look == 2) {
            channel = rand() % 3;
            lookGoal = rand() & 0x3F;
            if (effect->colour[channel] < lookGoal) lookStep = 1;
            else lookStep = -1;
        } else if (look == 1) {
            lookGoal = rand() & 0x3F;
            if (effect->dx < lookGoal) lookStep = 1;
            else lookStep = -1;
        } else {
            lookGoal = rand() & 0x1F;
            if (effect->dy < lookGoal) lookStep = 1;
            else lookStep = -1;
        }
    }
}
VRAMOverlay::VRAMOverlay() : Drawable(1999) {
    allocated = g_pBlbHeapBase->TakeTexture(&vram, 2, 8, 16);
    if (allocated) {
        tpage = GetTPage(2, 0, vram.X() & ~0x3F, vram.Y() & ~0xFF);
        u = vram.x & 0x3F;
        v = vram.y;
    }
}
VRAMOverlay::~VRAMOverlay() { if (allocated) g_pBlbHeapBase->FreeTexture(vram); }
static inline u8 Same(s32 v) { return v; }

static inline s32 Wide(s16 v) { return v; }

void VRAMOverlay::Draw() {
    if (visible) {
        s32 page = SCREEN->buffer;
        u8 buffer = Same(page);
        s16 px = drawX;
        s16 py = drawY;
        s16 sy = py;
        if (page) sy += 0x100;
        Point at;
        at.x = 0;
        at.y = page << 8;
        DrOffset *o = &offset[page];
        SetDrawOffset(o, &at);
        ADD(o);
        VramRect r;
        r.x = 0;
        r.y = page << 8;
        r.w = SCREEN->w;
        r.h = SCREEN->h;
        DrArea *a = &area[page];
        SetDrawArea(a, &r);
        ADD(a);
        u8 u = px & 0x3F;
        u8 v = sy;
        if (px >= 0 && px < SCREEN->w && py >= 0 && py < SCREEN->h) {
            Sprt *p = &sprt[page];
            SetSprt(p);
            p->r0 = 0;
            p->g0 = 0;
            p->b0 = 0;
            SetShadeTex(p, 1);
            SetSemiTrans(p, 0);
            p->w = 1;
            p->h = 1;
            p->x0 = vram.x;
            p->y0 = vram.y;
            p->u0 = u;
            p->v0 = v;
            p->clut = 0;
            ADD(p);
            u16 tpage = GetTPage(2, 0, Wide(px) & ~0x3F, Wide(sy) & ~0xFF);
            DrMode *m = &mode[page];
            SetDrawTPage(m, 0, 0, tpage);
            ADD(m);
        }
        TilePrim1 *t = &dot[buffer];
        SetTile1(t);
        t->x0 = vram.x;
        t->y0 = vram.y;
        t->r0 = 0;
        t->g0 = 0;
        t->b0 = 0;
        ADD(t);
        at.x = 0;
        at.y = 0;
        DrOffset *o2 = &noOffset[buffer];
        SetDrawOffset(o2, &at);
        ADD(o2);
        r.x = 0;
        r.y = 0;
        r.w = 0x400;
        r.h = 0x200;
        DrArea *a2 = &fullArea[buffer];
        SetDrawArea(a2, &r);
        ADD(a2);
    }
}

/* Reads one pixel back from VRAM and compares it with a fixed colour. */
u8 VRAMOverlay::IsKeyColour() {
    u8 hit = 0;
    if (allocated) {
        VramRect r;
        u16 px[2];
        r.x = vram.x;
        r.y = vram.y;
        r.w = 1;
        r.h = 1;
        StoreImage(&r, px);
        DrawSync(0);
        hit = px[0] == 0x3C0F;
    }
    return hit;
}
PasswordSign::PasswordSign(SpawnDef *s) : Entity(SPR_FLARE_DISC_6, 0x2BC, s->x, s->y - 1, 0) {
    ctx->SetColour(0x40, 0x40, 0x40);
    allocSize = 0x834;
    spawn = s;
    SetTick((TickFn)&PasswordSign::Tick);
    ctx->SetBlend(1);
    hit = 0;
    for (u8 i = 0; i < 5; i++) {
        parts[i] = new SignTop(signSprites[i], signSpeeds[i], x, y, i == 0);
        g_pGameState->Add(parts[i]);
    }
    overlay = new VRAMOverlay;
    g_pGameState->AddDrawing(overlay);
    dead = 0;
}

PasswordSign::~PasswordSign() {
    g_pGameState->RemoveDrawing(overlay);
    delete overlay;
}
void FivePart::Tick() {
    Update();
    if (near) {
        for (u8 i = 0; i < 5; i++) parts[i]->Send(EV_APPEAR, 0, this);
    } else {
        for (u8 i = 0; i < 5; i++) parts[i]->Send(EV_DISAPPEAR, 0, this);
    }
    if (IsGone()) {
        if (spawn) {
            spawn->flags &= ~1;
            spawn = 0;
        }
        ctx->visible = 0;
        extra->visible = 0;
        hidden = 1;
        for (u8 i = 0; i < 5; i++) parts[i]->Send(EV_GONE, 0, this);
    }
}

void PasswordSign::Place() {
    Entity::Place();
    overlay->drawX = x - g_pGameState->CameraX();
    overlay->drawY = y - g_pGameState->CameraY();
}

void PasswordSign::Flush() {
    Entity::Flush();
    hit = overlay->IsKeyColour();
    if (dead) g_pGameState->Send(EV_REMOVE, 0, this);
}
SignTop::SignTop(u32 sprite, u32 depth, s16 px, s16 py, u8 spin) : Entity(sprite, 2000, px, py, 0) {
    allocSize = 2300;
    SetTick((TickFn)&SignTop::Tick);
    SetEvent((EventFn)&SignTop::OnEvent);
    ctx->SetBlend(1);
    nearness = depth;
    at.x = px;
    at.y = py;
    gone = 0;
    ctx->visible = 0;
    spins = spin;
}
static inline s32 Scaled(s16 d, s32 near, s32 half) { return ((d * near) >> 16) + half; }
void SignTop::Tick() {
    s16 dx = at.x - 160;
    dx -= g_pGameState->CameraX();
    s16 dy;
    x = g_pGameState->CameraX() + Scaled(dx, nearness, 160);
    if (spins) rotation = (dx << 2) & 0xFFC;
    dy = at.y - 120;
    dy -= g_pGameState->CameraY();
    y = g_pGameState->CameraY() + Scaled(dy, nearness, 120);
    Update();
    if (gone) g_pGameState->Send(EV_REMOVE, 0, this);
}
s32 SignTop::OnEvent(u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case EV_GONE:
        gone = 1;
        break;
    case EV_DISAPPEAR:
        ctx->visible = 0;
        break;
    case EV_APPEAR:
        ctx->visible = 1;
        break;
    }
    return 0;
}

Star::Star(s32 small) : Drawable(999) {
    size = 2;
    seed = g_pGameState->frame;
    moving = 0;
    if ((u8)small) {
        innerW = 16;
        outerW = 4;
        innerH = 16;
        outerH = 4;
        dropY = 0;
    } else {
        innerW = 32;
        outerW = 8;
        innerH = 16;
        outerH = 4;
        dropY = 5;
    }
}

void Star::Draw() {
    if (visible) {
        u8 buffer = SCREEN->buffer;
        if (moving) seed = g_pGameState->frame;
        u16 angle = seed << 5;
        u8 glow = seed;
        if (glow >= 0x80) glow = -glow;
        for (u8 i = 0; i < 4; i++) {
            PolyG3 *p = &points[buffer][i];
            PolyG3 *q = &points[buffer][i + 4];
            SetPolyG3(p);
            SetPolyG3(q);
            u16 a = angle + 0x100;
            s32 d = ccos(a) * outerW * size >> 13;
            s32 tipX = drawX + d;
            s32 farX = drawX - d;
            s32 tipY = drawY + (csin(a) * outerH * size >> 13) + dropY;
            s32 farY = drawY + (csin(a + 0x800) * outerH * size >> 13) + dropY;
            a = angle + 0x80;
            d = ccos(a) * innerW * size >> 13;
            s32 leftX = drawX + d;
            s32 farLeftX = drawX - d;
            d = csin(a) * innerH * size >> 13;
            s32 leftY = drawY + d;
            s32 farLeftY = drawY - d;
            a = angle + 0x180;
            d = ccos(a) * innerW * size >> 13;
            s32 rightX = drawX + d;
            s32 farRightX = drawX - d;
            d = csin(a) * innerH * size >> 13;
            s32 rightY = drawY + d;
            s32 farRightY = drawY - d;
            SetSemiTrans(p, 1);
            p->r0 = glow;
            p->g0 = 0x60;
            p->b0 = 0x10;
            p->r1 = 0;
            p->g1 = 0;
            p->b1 = 0;
            p->r2 = 0;
            p->g2 = 0;
            p->b2 = 0;
            p->x0 = tipX;
            p->y0 = tipY;
            p->x1 = leftX;
            p->y1 = leftY;
            p->x2 = rightX;
            p->y2 = rightY;
            ADD(p);
            SetSemiTrans(q, 1);
            q->r0 = glow;
            q->g0 = 0x60;
            q->b0 = 0x10;
            q->r1 = 0;
            q->g1 = 0;
            q->b1 = 0;
            q->r2 = 0;
            q->g2 = 0;
            q->b2 = 0;
            q->x0 = farX;
            q->y0 = farY;
            q->x1 = farLeftX;
            q->y1 = farLeftY;
            q->x2 = farRightX;
            q->y2 = farRightY;
            angle += 0x200;
            ADD(q);
        }
        DrMode *m = &mode[buffer];
        SetDrawTPage(m, 0, 0, (u16)GetTPage(0, 1, 0, 0));
        ADD(m);
        if (moving && size > 2) size--;
    }
    moving = 0;
}

Rope::Rope(u8 far, s32 frontPath, s32 backPath, s16 depthKey, s16 w, s16 h, u8 bits) : SpriteContext(depthKey + 1, w, h, bits) {
    backFar = far;
    g_pGameState->SwitchMap(frontPath, &front, &count);
    g_pGameState->SwitchMap(backPath, &back, &backCount);
    step = w / (count - 1);
    quads[0] = (PolyGT4 *)AllocateFromHeap(g_pBlbHeapBase, sizeof(PolyGT4), count - 1, 0);
    quads[1] = (PolyGT4 *)AllocateFromHeap(g_pBlbHeapBase, sizeof(PolyGT4), count - 1, 0);
    lengths = (u16 *)AllocateFromHeap(g_pBlbHeapBase, sizeof(u16), count - 1, 0);
    measure = 1;
    lit = 0;
}

Rope::~Rope() {
    FreeFromHeap(g_pBlbHeapBase, quads[0], 0, 0);
    FreeFromHeap(g_pBlbHeapBase, quads[1], 0, 0);
    FreeFromHeap(g_pBlbHeapBase, lengths, 0, 0);
}
/* A rough distance: half the sum of both sides, at most 512. */
static inline s16 RoughLength(s16 x, s16 y) {
    s16 n = (u32)((x < 0 ? -x : x) + (y < 0 ? -y : y)) >> 1;
    if (n > 0x200) n = 0x200;
    return n;
}

void Rope::Draw() {
    if (!ownsVram) return;
    if (!visible) return;
    if (!width) return;
    if (!height) return;
    u8 u = texU;
    u8 phase = (g_pGameState->frame >> 3) & 0xF;
    u8 buffer = SCREEN->buffer;
    for (u16 i = 0; i < count - 1; i++) {
        PolyGT4 *p = &quads[buffer][i];
        SetShadeTex(p, !shaded);
        SetSemiTrans(p, seeThrough || ghost);
        Point *far = &back[i];
        Point *near = &front[i];
        p->x0 = backX + far[0].x;
        p->y0 = backY + far[0].y;
        p->x1 = backX + far[1].x;
        p->y1 = backY + far[1].y;
        p->x2 = drawX + near[0].x;
        p->y2 = drawY + near[0].y;
        p->x3 = drawX + near[1].x;
        p->y3 = drawY + near[1].y;
        Point *next = far + 1;
        if (measure) {
            s16 x = 0xA0 - ((drawX + near[0].x + drawX + near[1].x) >> 1);
            s16 y = 0x78 - ((drawY + near[0].y + drawY + near[1].y) >> 1);
            if (x >= 0x200 || y >= 0x200 || x < -0x1FF || y < -0x1FF) lengths[i] = 0x200;
            else lengths[i] = CalculateVectorMagnitude(x, y);
        }
        p->pad2 = lengths[i];
        s32 du = i == count - 2 ? -1 : 0;
        p->u0 = u;
        p->v0 = texV;
        p->u1 = u + (step + du);
        p->v1 = texV;
        p->u2 = u;
        p->v2 = texV + (height - 1);
        p->u3 = u + (step + du);
        p->v3 = texV + (height - 1);
        p->clut = clutUsed;
        p->tpage = tpage;
        if (!lit) {
            p->r0 = r;
            p->g0 = g;
            p->b0 = b;
            p->r1 = r;
            p->g1 = g;
            p->b1 = b;
            p->r2 = r;
            p->g2 = g;
            p->b2 = b;
            p->r3 = r;
            p->g3 = g;
            p->b3 = b;
        } else if (backFar) {
            s16 n = 0x40 - (RoughLength((s16)(0xA0 - ((backX + far[0].x + backX + next->x) >> 1)), (s16)(0x78 - ((backY + far[0].y + backY + next->y) >> 1))) >> 1);
            s16 v = n < 0 ? 0 : n;
            v += stripOffsets[phase];
            p->r0 = v;
            p->g0 = v;
            p->b0 = v;
            p->r1 = v;
            p->g1 = v;
            p->b1 = v;
            p->r2 = r;
            p->g2 = g;
            p->b2 = b;
            p->r3 = r;
            p->g3 = g;
            p->b3 = b;
        } else {
            s16 n = 0x40 - (p->pad2 >> 1);
            s16 v = n < 0 ? 0 : n;
            v += stripOffsets[phase];
            p->r0 = r;
            p->g0 = g;
            p->b0 = b;
            p->r1 = r;
            p->g1 = g;
            p->b1 = b;
            p->r2 = v;
            p->g2 = v;
            p->b2 = v;
            p->r3 = v;
            p->g3 = v;
            p->b3 = v;
        }
        g_pGameState->AddPolygon(p);
        phase = (phase + 1) & 0xF;
        u += step;
    }
    measure = !measure;
}
Ribbon::Ribbon(u8 far, s32 frontPath, s32 backPath, s16 depthKey, s16 w, s16 h, u8 bits) : SpriteContext(depthKey + 2, w, h, bits) {
    backFar = far;
    g_pGameState->SwitchMap(frontPath, &front, &count);
    g_pGameState->SwitchMap(backPath, &back, &backCount);
    step = w / (count - 1);
    quads[0] = (PolyGT4 *)AllocateFromHeap(g_pBlbHeapBase, sizeof(PolyGT4), count - 1, 0);
    quads[1] = (PolyGT4 *)AllocateFromHeap(g_pBlbHeapBase, sizeof(PolyGT4), count - 1, 0);
    lit = 0;
}
Ribbon::~Ribbon() {
    FreeFromHeap(g_pBlbHeapBase, quads[0], 0, 0);
    FreeFromHeap(g_pBlbHeapBase, quads[1], 0, 0);
}

void Ribbon::Draw() {
    if (!ownsVram) return;
    if (!visible) return;
    if (!width) return;
    if (!height) return;
    u8 u = texU;
    u8 phase = (g_pGameState->frame >> 3) & 0xF;
    u8 buffer = SCREEN->buffer;
    for (u16 i = 0; i < count - 1; i++) {
        PolyGT4 *p = &quads[buffer][i];
        SetPolyGT4(p);
        SetShadeTex(p, !shaded);
        SetSemiTrans(p, seeThrough || ghost);
        Point *far = &back[i];
        Point *near = &front[i];
        p->x0 = backX + far[0].x;
        p->y0 = backY + far[0].y;
        p->x1 = backX + far[1].x;
        p->y1 = backY + far[1].y;
        p->x2 = drawX + near[0].x;
        p->y2 = drawY + near[0].y;
        p->x3 = drawX + near[1].x;
        p->y3 = drawY + near[1].y;
        s32 du = i == count - 2 ? -1 : 0;
        p->u0 = u;
        p->v0 = texV;
        p->u1 = u + (step + du);
        p->v1 = texV;
        p->u2 = u;
        p->v2 = texV + (height - 1);
        p->u3 = u + (step + du);
        p->v3 = texV + (height - 1);
        p->clut = clutUsed;
        p->tpage = tpage;
        if (!lit) {
            p->r0 = r;
            p->g0 = g;
            p->b0 = b;
            p->r1 = r;
            p->g1 = g;
            p->b1 = b;
            p->r2 = r;
            p->g2 = g;
            p->b2 = b;
            p->r3 = r;
            p->g3 = g;
            p->b3 = b;
        } else if (backFar) {
            s16 n = 0x40 - (RoughLength((s16)(0xA0 - ((backX + far[0].x + backX + far[1].x) >> 1)), (s16)(0x78 - ((backY + far[0].y + backY + far[1].y) >> 1))) >> 1);
            s16 v = n < 0 ? 0 : n;
            v += stripOffsets[phase];
            p->r0 = v;
            p->g0 = v;
            p->b0 = v;
            p->r1 = v;
            p->g1 = v;
            p->b1 = v;
            p->r2 = r;
            p->g2 = g;
            p->b2 = b;
            p->r3 = r;
            p->g3 = g;
            p->b3 = b;
        } else {
            s16 n = 0x40 - (RoughLength((s16)(0xA0 - ((drawX + near[0].x + drawX + near[1].x) >> 1)), (s16)(0x78 - ((drawY + near[0].y + drawY + near[1].y) >> 1))) >> 1);
            s16 v = n < 0 ? 0 : n;
            v += stripOffsets[phase];
            p->r0 = r;
            p->g0 = g;
            p->b0 = b;
            p->r1 = r;
            p->g1 = g;
            p->b1 = b;
            p->r2 = v;
            p->g2 = v;
            p->b2 = v;
            p->r3 = v;
            p->g3 = v;
            p->b3 = v;
        }
        ADD(p);
        phase = (phase + 1) & 0xF;
        u += step;
    }
}
RopeBack::RopeBack(s16 z) : Drawable(z) { }
void RopeBack::Draw() { g_pGameState->DrawPolygons(); }

PathEntity::PathEntity(PathDef *d) : Entity(1100) {
    back = 0;
    def = d;
    SetTick((TickFn)&PathEntity::Tick);
    MakeStrip();
    x = def->at.x;
    y = def->at.y;
    Entity::SetSprite(pathSprites[def->look - 101], 1);
    if (ctx) {
        ctx->SetColour(g_pGameState->tint[0], g_pGameState->tint[1], g_pGameState->tint[2]);
        ctx->shaded = 1;
    }
    parallax = def->parallaxX;
    parallaxY = def->parallaxY;
    gone = 0;
}

PathEntity::~PathEntity() {
    if (back) {
        g_pGameState->RemoveDrawing(back);
        FreeFromHeap(g_pBlbHeapBase, back, 0, 0);
    }
}
/* A sprite whose first picture carries one of these two events hangs as a rope;
 * the rest are ribbons. */
void PathEntity::MakeStrip() {
    SpriteRef s(pathSprites[def->look - 101]);
    s16 w = (u16)(s.Size().x + 3) & 0xFFFC;
    Frame *first = s.frames;
    if (s.frames->event == CUE_ROPE || s.frames->event == CUE_ROPE_LIT) {
        Rope *r = new Rope(def->backZ < def->z, def->path, def->backPath, def->z, w, s.Size().y, 1);
        ctx = r;
        r->lit = first->event == CUE_ROPE_LIT;
        back = new RopeBack(def->z - 1);
        g_pGameState->AddDrawing(back);
        isRope = 1;
    } else {
        Ribbon *r = new Ribbon(def->backZ < def->z, def->path, def->backPath, def->z, w, s.Size().y, 1);
        ctx = r;
        r->lit = first->event == CUE_RIBBON_LIT;
        isRope = 0;
        back = 0;
    }
    pixelBytes = w * s.Size().y;
    pixels = AllocateFromHeap(g_pBlbHeapBase, 1, pixelBytes, 0);
}
void PathEntity::Tick() {
    Update();
    if (Outside()) {
        def->shown = 0;
        def = 0;
        ctx->visible = 0;
        gone = 1;
    }
}

void PathEntity::Place() {
    box.l = 0;
    box.t = 0;
    Entity::Place();
    s16 sx, sy;
    if (def->backParallaxX == 0x10000) sx = g_pGameState->camX;
    else sx = (g_pGameState->camX * def->backParallaxX) >> 16;
    if (def->backParallaxY == 0x10000) sy = g_pGameState->camY;
    else sy = (g_pGameState->camY * def->backParallaxX) >> 16;
    if (isRope) {
        ((Rope *)ctx)->backX = TransformX(def->backAt.x) - sx;
        ((Rope *)ctx)->backY = TransformY(def->backAt.y) - sy;
    } else {
        ((Ribbon *)ctx)->backX = TransformX(def->backAt.x) - sx;
        ((Ribbon *)ctx)->backY = TransformY(def->backAt.y) - sy;
    }
}
u8 PathEntity::Outside() {
    s32 cx = g_pGameState->camX;
    s16 sx = cx;
    if (parallax != 0x10000) sx = (cx * parallax) >> 16;
    s32 cy = g_pGameState->camY;
    s16 sy = cy;
    if (parallaxY != 0x10000) sy = (cy * parallaxY) >> 16;
    u8 out = 0;
    if (def->area.r < sx - 16 || sx + SCREEN->w + 16 < def->area.l || def->area.b < sy - 16 || sy + SCREEN->h + 16 < def->area.t) out = 1;
    return out;
}
void PathEntity::Flush() {
    Entity::Flush();
    if (gone) g_pGameState->Send(EV_REMOVE, 0, this);
}

Shade::Shade(u8 red, u8 green, u8 blue, u8 k, s16 z) : Drawable(z) {
    SetColour(red, green, blue);
    blend = k;
}

void Shade::Draw() {
    if (visible) {
        u8 page = SCREEN->buffer;
        TilePrim *t = &tile[page];
        SetTile(t);
        SetSemiTrans(t, 1);
        t->x0 = 0;
        t->y0 = 0;
        t->w = SCREEN->w;
        t->h = SCREEN->h;
        t->r0 = r;
        t->g0 = g;
        t->b0 = b;
        ADD(t);
        DrMode *m = &mode[page];
        SetDrawTPage(m, 0, 0, (u16)GetTPage(0, blend, 0, 0));
        ADD(m);
    }
}

LayerSprite::LayerSprite(StripFrame *frames, Point pos, s16 z, u8 flag) : ScreenSprite(frames, z, pos.x, pos.y, flag) {
    allocSize = 1100;
    SetEvent((EventFn)&LayerSprite::OnEvent);
    done = 0;
}
s32 LayerSprite::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) {
        ctx->visible = 0;
        done = 1;
    }
    return 0;
}
void LayerSprite::Flush() { if (done) g_pGameState->Send(EV_REMOVE, (s32)ctx, (Entity *)this); }

Shrapnel::Shrapnel(s32 depth, s16 px, s16 py, s32 dx, s32 dy) : Entity(SPR_LEVEL_FLAG2_EXTRA, 959, px, py, 1) {
    vx = dx;
    vy = dy;
    SetTick((TickFn)&Shrapnel::Tick);
    left = (rand() & 0x3F) + 0x40;
    nearness = depth;
    at.x = px;
    at.y = py;
}

static inline s16 Project(s16 v, s16 cam, s32 near, s32 half) { return cam + ((u32)((v - half - cam) * near) >> 16) + half; }
void Shrapnel::Tick() {
    Slow(&vx);
    Slow(&vy);
    s32 fx = (at.x << 16) + xf;
    s32 fy = (at.y << 16) + yf;
    fx += vx;
    fy += vy;
    at.x = fx >> 16;
    at.y = fy >> 16;
    xf = fx;
    yf = fy;
    x = Project(at.x, g_pGameState->camX, nearness, 160);
    y = Project(at.y, g_pGameState->camY, nearness, 120);
    nearness += 0x200;
    SetBaseScale((u32)nearness >> 1);
    g_pGameState->ChangeDepth(ctx, (s16)(nearness >> 6));
    if (--left == 0) g_pGameState->Send(EV_REMOVE, 0, this);
    Update();
}
Debris::Debris(u32 image, s16 px, s16 py, s32 scale, s32 dx, s32 dy, s32 g) : Entity(image, 3000, px, py, 0) {
    allocSize = 1100;
    vx = dx;
    vy = dy;
    gravity = g;
    if (vx == RANDOM_MOTION) vx = (rand() & 0x7FFF) * 32 - 0x60000;
    if (vy == RANDOM_MOTION) vy = -((rand() & 0x7FFF) * 16 + 0x20000);
    if (gravity == RANDOM_MOTION) gravity = (rand() & 0x1FFF) - 0x400;
    SetFrame(rand() % 5);
    xf = 0;
    yf = 0;
    SetTick((TickFn)&Debris::Tick);
    SetRender((TickFn)&Debris::Move);
    SetBaseScale(scale);
    scaleX = scale;
    scaleY = scale;
    SetXform(&Placed::ScaleX);
    SetYform(&Placed::ScaleY);
    gravity = gravity * scale >> 16;
}
void Debris::Tick() {
    Update();
    if (IsOffY()) g_pGameState->Send(EV_REMOVE, 0, this);
}

void Debris::Move() {
    vy += 0x5000;
    if (vy > 0xA0000) vy = 0xA0000;
    s32 fx = (x << 16) + xf;
    s32 fy = (y << 16) + yf;
    fx += vx;
    fy += vy;
    baseScaleX += gravity;
    baseScaleY += gravity;
    x = fx >> 16;
    y = fy >> 16;
    xf = fx;
    yf = fy;
    if (baseScaleX > 0x40000) {
        SetBaseScale(0x40000);
        gravity = -gravity;
    }
    if (baseScaleX <= 0x2000) g_pGameState->Send(EV_REMOVE, 0, this);
}

WarpedGrid::WarpedGrid(s16 z, void *mesh, u16 n)
    : SpriteContext(z, (u16)(((Mesh *)mesh)->w + 3) & 0xFFFC, ((Mesh *)mesh)->h, 2) {
    corners = (Point *)mesh;
    frames = n;
    SetColour(0x80, 0x80, 0x80);
    cols = ((Mesh *)corners)->cols - 1;
    rows = ((Mesh *)corners)->rows - 1;
    count = cols * rows;
    quads[0] = NEW_ARRAY(PolyFT4, count);
    quads[1] = NEW_ARRAY(PolyFT4, count);
}

WarpedGrid::~WarpedGrid() {
    FREE_ARRAY(quads[0]);
    FREE_ARRAY(quads[1]);
}

void WarpedGrid::Draw() {
    if (!ownsVram) return;
    if (!visible) return;
    if (!width) return;
    if (!height) return;
    u8 buffer = SCREEN->buffer;
    u8 cellW = (width - 1) / cols;
    u8 cellH = (height - 1) / rows;
    for (s16 i = 0; i < count; i++) {
        PolyFT4 *p = &quads[buffer][i];
        SetPolyFT4(p);
        p->r0 = r;
        p->g0 = g;
        p->b0 = b;
        SetShadeTex(p, !shaded);
        SetSemiTrans(p, seeThrough || ghost);
        u8 n = i * (cols + 1) / cols + 2;
        ShortVector v[4];
        v[0].x = drawX + corners[n].x;
        v[0].y = drawY + corners[n].y;
        v[1].x = drawX + corners[n + 1].x;
        v[1].y = drawY + corners[n + 1].y;
        v[2].x = drawX + corners[n + cols + 1].x;
        v[2].y = drawY + corners[n + cols + 1].y;
        v[3].x = drawX + corners[cols + n + 2].x;
        v[3].y = drawY + corners[cols + n + 2].y;
        p->x0 = v[0].x;
        p->y0 = v[0].y;
        p->x1 = v[1].x;
        p->y1 = v[1].y;
        p->x2 = v[2].x;
        p->y2 = v[2].y;
        p->x3 = v[3].x;
        p->y3 = v[3].y;
        p->u0 = texU + cellW * (i % cols);
        p->v0 = texV + cellH * (i / cols);
        p->u1 = cellW + (texU + cellW * (i % cols));
        p->v1 = texV + cellH * (i / cols);
        p->u2 = texU + cellW * (i % cols);
        p->v2 = cellH + (texV + cellH * (i / cols));
        p->u3 = cellW + (texU + cellW * (i % cols));
        p->v3 = cellH + (texV + cellH * (i / cols));
        p->clut = clutUsed;
        p->tpage = tpage;
        ADD(p);
    }

    s16 x = drawX;
    s16 y = drawY;
    s16 w = width;
    s16 h = height;
    s16 toX = vram.x;
    s16 toY = vram.y;
    if (x < 0) {
        w += x;
        toX -= x;
        x = 0;
    }
    s32 left = x;
    if (left + w > SCREEN->w) w = SCREEN->w - x;
    if (y < 0) {
        h += y;
        toY -= y;
        y = 0;
    }
    if (y + h > SCREEN->h) h = SCREEN->h - y;
    s16 fromY = y;
    s32 b = buffer;
    if (b) fromY += 0x100;
    u8 fromU = x & 0x3F;
    u16 at[2];
    at[0] = 0;
    at[1] = b << 8;
    SetDrawOffset(&move[buffer], at);
    ADD(&move[buffer]);
    VramRect clip;
    clip.x = 0;
    clip.y = b << 8;
    clip.w = SCREEN->w;
    clip.h = SCREEN->h;
    SetDrawArea(&area[buffer], &clip);
    ADD(&area[buffer]);
    u8 fromV = fromY;
    if (w > 0 && h > 0) {
        Sprt *s = &copy[buffer];
        SetSprt(s);
        s->r0 = 0xFF;
        s->g0 = 0xFF;
        s->b0 = 0xFF;
        SetShadeTex(s, 1);
        SetSemiTrans(s, 0);
        s->u0 = fromU;
        s->v0 = fromV;
        s->w = w;
        s->h = h;
        s->x0 = toX;
        s->y0 = toY;
        s->clut = 0;
        ADD(s);
        s32 fy = fromY;
        SetDrawTPage(&mode[buffer], 0, 0, (u16)GetTPage(2, 0, left & ~0x3F, fy & ~0xFF));
        ADD(&mode[buffer]);
    }
    TilePrim *t = &clear[buffer];
    SetTile(t);
    t->w = vram.w;
    t->h = vram.h;
    t->x0 = vram.x;
    t->y0 = vram.y;
    t->r0 = 0;
    t->g0 = 0;
    t->b0 = 0;
    ADD(t);
    at[0] = 0;
    at[1] = 0;
    SetDrawOffset(&moveBack[buffer], at);
    ADD(&moveBack[buffer]);
    clip.x = 0;
    clip.y = 0;
    clip.w = 0x400;
    clip.h = 0x200;
    SetDrawArea(&areaBack[buffer], &clip);
    ADD(&areaBack[buffer]);
}

TileSet::TileSet(TileDef *d, s16 z, u8 onPath, s32 depth) : Placed(1100) {
    parallax = depth;
    parallaxY = depth;
    SetTick((TickFn)&TileSet::Tick);
    def = d;
    MakeContext(z);
    x = def->x;
    y = def->y;
    if (onPath) {
        Point at = g_pGameState->SwitchMapAt(def->path);
        x = at.x;
        y = at.y;
        SetXform(&Placed::FixedX);
        SetYform(&Placed::FixedY);
        ctx->SetColour(0x40, 0x40, 0x40);
    }
    gone = 0;
}
void TileSet::Tick() {
    s32 off = 0;
    if (IsOffScreen()) off = g_pGameState->IsOffScreen(def) != 0;
    if (off) {
        if (def) {
            def->flags &= ~1;
            def = 0;
        }
        ctx->visible = 0;
        gone = 1;
    }
}
extern "C" void InitGridSpriteContext(Entity *e, s16 z) {
    void *mesh;
    s32 n;
    g_pGameState->SwitchMap((*(SpawnInfo2 **)&e->sprite)->mesh, &mesh, &n);
    e->ctx = new WarpedGrid(z, mesh, n);
}

void TileSet::Flush() { if (gone) g_pGameState->Send(EV_REMOVE, 0, (Entity *)this); }

static inline s32 Depth(SpriteContext *c) { return c->z; }
Afterimage::Afterimage(Entity *of) : Placed(1200) {
    owner = of;
    SetTick((TickFn)&Afterimage::Tick);
    {
        Rect b = owner->Box();
        MakeContext(Depth(owner->ctx) - 1, b.r, b.b, 1);
        box = b;
    }
    solid = 1;
    x = owner->x;
    y = owner->y;
    SetBaseScale(owner->baseScaleX);
    s32 s = PlainScaleX(owner);
    scaleX = s;
    scaleY = s;
    if (PlainScaleX(this) != 0x10000) {
        CoordFn f;
        SetXform(&Placed::ScaleX);
        SetYform(&Placed::ScaleY);
    }
    flipX = owner->flipX;
    flipY = owner->flipY;
    image = owner->spriteId;
    frame = owner->frame;
    life = 24;
    changed = 1;
}
void Afterimage::Tick() { if (life && --life == 0) g_pGameState->Send(EV_REMOVE, 0, (Entity *)this); }
static inline s32 Width(SpriteContext *c) { return c->width; }
void Afterimage::Flush() {
    if (changed) {
        SpriteRef s(image);
        ctx->UploadPalette(s.palette);
        DrawSync(0);
        u8 *k = (u8 *)AllocateFromHeap(g_pBlbHeapBase, 1, ctx->width * ctx->height, 0);
        s32 full = Width(ctx);
        s16 w = full;
        u8 *pixels = k;
        s16 skip;
        if (flipX) skip = full - box.r;
        else skip = 0;
        memset_entrypoint(pixels, (u16)(w * box.b), 0);
        s.Draw(frame, pixels + skip, w, flipX, flipY);
        if (solid) ctx->SetSeeThrough(s.Blend());
        ctx->UploadPixels(pixels);
        FreeFromHeap(g_pBlbHeapBase, pixels, 0, 0);
        DrawSync(0);
        changed = 0;
    }
}
Ghost::Ghost(Entity *of) : Afterimage(of) {
    shade = 0x40;
    SetTick((TickFn)&Ghost::Tick);
    ctx->SetBlend(1);
}
void Ghost::Tick() {
    if (life && --life == 0) g_pGameState->Send(EV_REMOVE, 0, (Entity *)this);
    if (shade) shade -= 2;
    ctx->SetColour(shade, shade, shade);
}

Spark::Spark(Entity *of) : Afterimage(of) {
    SetTick((TickFn)&Spark::Tick);
    colour[0] = (g_pGameState->frame & 0x1F) + 0x20;
    colour[1] = (g_pGameState->frame & 0x3F) + 0x10;
    colour[2] = 0x40;
    solid = 0;
    ctx->SetSeeThrough(1);
    ctx->SetBlend(1);
    s16 sx = ScrollX(this);
    s16 sy = ScrollY(this);
    x = WorldX() - sx;
    y = WorldY() - sy;
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
    life = 30;
}
void Spark::Tick() {
    y--;
    if (!(g_pGameState->frame & 1)) x++;
    rotation += 0x10;
    if (life) {
        if (--life == 0) g_pGameState->Send(EV_REMOVE, 0, (Entity *)this);
    }
    if (colour[0]) colour[0] -= 2;
    if (colour[1]) colour[1] -= 2;
    if (colour[2]) colour[2] -= 2;
    ctx->SetColour(colour[0], colour[1], colour[2]);
}

Ripple::Ripple(u8 size) : Drawable(0x3CA) {
    moving = 0;
    radius = size;
    speed = size;
    growth = size;
    seed = g_pGameState->frame;
}

void Ripple::Draw() {
    u16 angle = 0x100;
    u8 buffer;
    if (visible) {
        u8 glow = (seed & 7) << 4;
        buffer = SCREEN->buffer;
        if (moving) seed = g_pGameState->frame;
        s16 above = 0x78 - drawY;
        if (above < 0) above = -above;
        if (above < 8) above = 8;
        s16 tall = radius * above / 480;
        Point inner[8], outer[8];
        for (u8 i = 0; i < 4; i++) {
            u16 a = angle;
            s32 dx = ccos(a) * radius >> 12;
            outer[i].x = drawX + dx;
            outer[i + 4].x = drawX - dx;
            outer[i].y = drawY + (csin(a) * tall >> 12);
            outer[i + 4].y = drawY + (csin(a + 0x800) * tall >> 12);
            a = angle + 0x100;
            dx = ccos(a) * radius >> 13;
            inner[i].x = drawX + dx;
            inner[i + 4].x = drawX - dx;
            inner[i].y = drawY + (csin(a) * tall >> 13);
            inner[i + 4].y = drawY + (csin(a + 0x800) * tall >> 13);
            angle += 0x200;
        }
        for (u8 i = 0; i < 8; i++) {
            PolyG3 *p = &spokes[buffer][i];
            PolyG3 *q = &spokes[buffer][i + 8];
            SetPolyG3(p);
            SetPolyG3(q);
            SetSemiTrans(p, 1);
            p->x0 = inner[(i - 1) & 7].x;
            p->y0 = inner[(i - 1) & 7].y;
            p->x1 = outer[i].x;
            p->y1 = outer[i].y;
            p->x2 = inner[i].x;
            p->y2 = inner[i].y;
            p->r0 = 0x40;
            p->g0 = 0;
            p->b0 = 0;
            p->r1 = 0x80;
            p->g1 = 0x80;
            p->b1 = 0;
            p->r2 = 0x40;
            p->g2 = 0;
            p->b2 = 0;
            ADD(p);
            SetSemiTrans(q, 1);
            q->x0 = outer[i].x;
            q->y0 = outer[i].y;
            q->x1 = outer[(i + 1) & 7].x;
            q->y1 = outer[(i + 1) & 7].y;
            q->x2 = inner[i].x;
            q->y2 = inner[i].y;
            q->r0 = 0;
            q->g0 = 0;
            q->b0 = 0;
            q->r1 = 0;
            q->g1 = 0;
            q->b1 = 0;
            q->r2 = glow + 0x60;
            q->g2 = 0x40;
            q->b2 = 0x30;
            ADD(q);
        }
        DrMode *m = &mode[buffer];
        SetDrawTPage(m, 0, 0, (u16)GetTPage(0, 1, 0, 0));
        ADD(m);
    }
    if (moving) {
        moving = 0;
        radius += speed;
        speed += growth;
    }
}
SmokeRing::SmokeRing(s16 px, s16 py, s16 unused, s32 scale) : EntityBase(1100) {
    u8 n = 4;
    if (scale == 0xC000) n = 3;
    else if (scale == 0x8000) n = 2;
    ring = new Ripple(n);
    ring->moving = 1;
    g_pGameState->AddDrawing(ring);
    SetTick((TickFn)&SmokeRing::Tick);
    at.x = px;
    at.y = py;
    left = 16;
    done = 0;
}
SmokeRing::~SmokeRing() {
    g_pGameState->RemoveDrawing(ring);
    FreeFromHeap(g_pBlbHeapBase, ring, 0, 0);
}
void SmokeRing::Tick() {
    if (--left == 0) {
        done = 1;
        ring->visible = 0;
    }
}
void SmokeRing::Place() {
    ring->drawX = at.x - g_pGameState->CameraX();
    ring->drawY = at.y - g_pGameState->CameraY();
    ring->moving = 1;
}
void SmokeRing::Flush() { if (done) g_pGameState->Send(EV_REMOVE, 1, (Entity *)this); }

Beam::Beam() : Drawable(3000) { }

void Beam::Draw() {
    if (visible) {
        u8 buffer = SCREEN->buffer;
        PolyG3 *p = &halves[buffer][0];
        PolyG3 *q = &halves[buffer][1];
        SetPolyG3(p);
        SetPolyG3(q);
        s32 midY = drawY + (csin(angle) * 300 >> 12);
        s32 midX = drawX + (ccos(angle) * 300 >> 12);
        s32 leftY = drawY + (csin(angle - 0x60) * 300 >> 12);
        s32 leftX = drawX + (ccos(angle - 0x60) * 300 >> 12);
        s32 rightY = drawY + (csin(angle + 0x60) * 300 >> 12);
        s32 rightX = drawX + (ccos(angle + 0x60) * 300 >> 12);
        SetSemiTrans(p, 1);
        p->x0 = drawX;
        p->y0 = drawY;
        p->r0 = 0;
        p->g0 = 0;
        p->b0 = 0;
        p->r1 = 0;
        p->g1 = 0;
        p->b1 = 0;
        p->r2 = 255;
        p->g2 = 255;
        p->b2 = 255;
        p->x1 = leftX;
        p->y1 = leftY;
        p->x2 = midX;
        p->y2 = midY;
        ADD(p);
        SetSemiTrans(q, 1);
        q->x0 = drawX;
        q->y0 = drawY;
        q->r0 = 0;
        q->g0 = 0;
        q->b0 = 0;
        q->r1 = 0;
        q->g1 = 0;
        q->b1 = 0;
        q->r2 = 255;
        q->g2 = 255;
        q->b2 = 255;
        q->x1 = rightX;
        q->y1 = rightY;
        q->x2 = midX;
        q->y2 = midY;
        ADD(q);
        DrMode *m = &mode[buffer];
        SetDrawTPage(m, 0, 0, (u16)GetTPage(0, 1, 0, 0));
        ADD(m);
    }
}
EnemaTrail::EnemaTrail(s16 px, s16 py, s16 turn, s16 speed, s16 time) : EntityBase(1100) {
    beam = new Beam;
    g_pGameState->AddDrawing(beam);
    left = time;
    at.x = px;
    at.y = py;
    angle = turn;
    spin = speed;
    SetTick((TickFn)&EnemaTrail::Tick);
    done = 0;
    mask = 0x40;
}
EnemaTrail::~EnemaTrail() {
    g_pGameState->RemoveDrawing(beam);
    FreeFromHeap(g_pBlbHeapBase, beam, 0, 0);
}
void EnemaTrail::Tick() {
    angle += spin;
    if (--left == 0) {
        beam->visible = 0;
        done = 1;
    }
}
void EnemaTrail::Place() {
    beam->drawX = at.x - g_pGameState->CameraX();
    beam->drawY = at.y - g_pGameState->CameraY();
    beam->angle = angle;
}
void EnemaTrail::Flush() { if (done) g_pGameState->Send(EV_REMOVE, 1, (Entity *)this); }

Ring::Ring(Point pos, s32 scale, u8 grow) : Particle(SPR_PREFIX_UNIVERSE_ENEMA_1, pos, 0, scale, 2000, 0) {
    size = scale;
    grows = grow;
    if (!grow) size >>= 1;
    SetTick((TickFn)&Ring::Tick);
}
void Ring::Tick() {
    u32 f = g_pGameState->frame;
    s16 turn = (f << 2) & 0xFFC;
    u16 t = f;
    u32 a = (t << 9) & 0x3FFF;
    rotation = turn;
    if (a > 0x2000) a = 0x4000 - a;
    baseScaleX = size + a;
    u32 b = (t << 8) & 0x3FFF;
    if (b > 0x2000) b = 0x4000 - b;
    baseScaleY = size + b;
    if (grows) size += 0x147;
    Particle::Tick();
}
EnemaFade::EnemaFade() : EntityBase(1100) {
    level = 255;
    shade = new Shade(level, level, level, 1, 9000);
    g_pGameState->AddDrawing(shade);
    left = 80;
    SetTick((TickFn)&EnemaFade::Tick);
    SetEvent((EventFn)&EnemaFade::OnEvent);
    done = 0;
    mask = 0x40;
}

EnemaFade::~EnemaFade() {
    g_pGameState->RemoveDrawing(shade);
    FreeFromHeap(g_pBlbHeapBase, shade, 0, 0);
}
void EnemaFade::Tick() {
    if (--left < 30) {
        level -= 8;
        if (level < 0) level = 0;
        shade->SetColour(level, level, level);
    }
    if (left == 0) {
        shade->visible = 0;
        done = 1;
    }
}
void EnemaFade::Flush() { if (done) g_pGameState->Send(EV_REMOVE, 1, (Entity *)this); }
s32 EnemaFade::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ENEMA) done = 1;
    return 0;
}
EnemaShock::EnemaShock(Point pos, s32 scale) : Particle(SPR_FX_UNIVERSE_ENEMA_SHOCK, pos, 0, scale, 0x7D0, 0) {
    ctx->SetBlend(1);
    SetBaseScale(0x40000);
    SetEvent((EventFn)&EnemaShock::OnEvent);
    SetTick((TickFn)&EnemaShock::Tick);
    raiseIn = 0;
}
void EnemaShock::Tick() {
    if (raiseIn && --raiseIn == 0) g_pGameState->ChangeDepth(ctx, 0x3D4);
    Particle::Tick();
}

static inline s32 ParticleEvent(Particle *e, u16 ev) {
    s32 result = 0;
    if (ev == EV_ANIM_END) {
        if (!e->left) e->done = 1;
    }
    return result;
}
s32 EnemaShock::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = ParticleEvent(this, ev);
    if (ev == EV_ANIM_CUE && arg == CUE_RAISE) {
        g_pGameState->ChangeDepth(ctx, 0x2329);
        raiseIn = 4;
    }
    return result;
}
FadeDown::FadeDown() : EntityBase(1100) {
    level = 0;
    shade = new Shade(level, level, level, 2, 20000);
    g_pGameState->AddDrawing(shade);
    SetTick((TickFn)&FadeDown::Tick);
}

FadeDown::~FadeDown() {
    g_pGameState->RemoveDrawing(shade);
    FreeFromHeap(g_pBlbHeapBase, shade, 0, 0);
}
void FadeDown::Tick() {
    level += 8;
    if (level >= 0x100) level = 0xFF;
    shade->SetColour(level, level, level);
}
