/* The part of the replays that knows the game. See include/replay.h. */
#include "player.hh"
#include "title.h"
#include "events.h"
#include "play.h"
#include "view.h"
#include "replay.h"

extern "C" unsigned port_rand_seed();

static ReplayKeys s_keys;                   /* of this step */
static u32 s_pausedSeed;

extern "C" void replay_load() {
    ReplayStart s;
    u32 i;
    u8 *has = (u8 *)g_pPlayerState;
    for (i = 0; i < REPLAY_PLAYER; i++) s.player[i] = i < sizeof(PlayerState) ? has[i] : 0;
    s.seed = port_rand_seed();
    s.buttons[0] = jumpButton;
    s.buttons[1] = shootButton;
    s.buttons[2] = runButton;
    s.view[0] = g_playMargin;
    s.view[1] = g_playMarginY;
    s.view[2] = g_playEdge;
    if (!replay_begins(&s)) return;
    for (i = 0; i < sizeof(PlayerState); i++) has[i] = s.player[i];
    srand(s.seed);
    jumpButton = s.buttons[0];
    shootButton = s.buttons[1];
    runButton = s.buttons[2];
}

static void Next() {
    Pad *pad = g_pGameState->pad;
    int what;
    s_keys.held = pad->held;
    s_keys.pressed = pad->pressed;
    what = replay_next(&s_keys);
    if (what == 1) {
        pad->held = s_keys.held;
        pad->pressed = s_keys.pressed;
    } else if (what == -1) replay_go(0, 0);
}

extern "C" void replay_first() { Next(); }

extern "C" void replay_tick() {
    GameState *g = g_pGameState;
    if (g->paused || !g->player) return;
    /* Start still pauses a replay, for the menu. */
    if (evil_watching() && !evil_checking() && g->pad->pressed & PADstart && g->canPause && !g->pauseTimer) return;
    Next();
}

extern "C" void replay_pause(int on) {
    if (on) s_pausedSeed = port_rand_seed();        /* the menu's sounds draw from it */
    else {
        srand(s_pausedSeed);
        Next();
    }
}

static inline void Mix(u32 *sum, s32 v) { *sum = (*sum ^ (u32)v) * 16777619u; }
static const ReplaySums *Sums() {
    static ReplaySums s;
    GameState *g = g_pGameState;
    Entity *p = g->player;
    u8 *has = (u8 *)g_pPlayerState;
    u32 i;
    s.who = s.things = s.luck = 2166136261u;
    Mix(&s.who, p->x << 16 | (u16)p->y);
    Mix(&s.who, p->spriteId);
    Mix(&s.who, p->frame);
    Mix(&s.who, g->camX << 16 | (u16)g->camY);
    for (SolidNode *l = g->solids; l; l = l->next) {
        if (l->item->mask == 0x10) continue;    /* on its way to the counter: in a pause too, and for looks */
        Mix(&s.things, l->item->x << 16 | (u16)l->item->y);
        Mix(&s.things, l->item->mask);
    }
    Mix(&s.luck, port_rand_seed());
    for (i = 0; i < sizeof(PlayerState); i++) Mix(&s.luck, has[i]);
    return &s;
}

extern "C" void replay_look(ReplayLook *to) {
    Entity *p = g_pGameState->player;
    to->x = p->WorldX();
    to->y = p->WorldY();
    to->sprite = p->ctx && p->ctx->visible && p->xform != (CoordFn)&Placed::FixedX ? p->spriteId : 0;
    to->frame = p->frame;
    to->flip = (p->flipX != 0) | (p->flipY != 0) << 1;
    to->scale = p->ctx ? p->ctx->sx : 0x10000;
}
extern "C" void replay_camera(int *x, int *y) {
    *x = g_pGameState->camX;
    *y = g_pGameState->camY;
}
extern "C" const u8 *replay_sprite(unsigned id) { return (const u8 *)g_pGameState->level.FindSprite(id); }

extern "C" void replay_stepped() { if (g_pGameState->player) replay_done(Sums); }

extern "C" void replay_go(int level, int stage) {
    evil_gave_up();
    port_title_after(level, stage, 0);
}
