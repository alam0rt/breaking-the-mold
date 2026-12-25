/* events.cc  --  works out what a mod is told, see events.h. */
#include "player.hh"
#include "enemy.hh"
#include "events.h"
#include "play.h"

enum { ENEMIES = 512 };
static struct { Enemy *who; s16 type; } s_enemies[ENEMIES];
static s32 s_enemyCount, s_steps;
static u8 s_playing;                    /* a stage has begun, and not ended */
static u8 s_died;                       /* ... and it begins again */
static u8 s_gaveUp, s_scenery;
static u8 s_ending;                     /* the results after the last level */
static s16 s_level, s_stage;            /* when it is left, the game has the next one already */
static Point s_at;                      /* where Klaymen last was in the level */

static u8 Quiet() { return !g_pGameState || g_pGameState->demo; }

static void Tell(EvilWhat what, s32 kind, s32 count, s32 again, Point at, void *who) {
    EvilEvent e = { what, kind, count, again, at.x, at.y, who, evil_watching() };
    evil_pass_on(&e);
}

static void LookWhere() {
    Entity *p = g_pGameState->player;
    /* While he dies he is held in the middle of the picture. */
    if (!p || p->xform == (CoordFn)&Placed::FixedX) return;
    s_at.x = p->WorldX();
    s_at.y = p->WorldY();
}

extern "C" void evil_happened(int what, int kind, int count) {
    if (Quiet() || !s_playing) return;
    if (what == EVIL_DIED) {
        s_died = 1;
        s_enemyCount = 0;               /* the stage is about to be made again */
    }
    if (what == EVIL_STEP) {
        LookWhere();
        count = ++s_steps;
    }
    /* These lead to other levels, the first by the original's list of them. */
    if (what == EVIL_CODE && (kind == 0 || kind == 12 || kind == 13)) s_gaveUp = 1;
    Tell((EvilWhat)what, kind, count, 0, s_at, g_pGameState->player);
}

extern "C" void evil_game(int what, int kind, int count) {
    if (what == EVIL_GAME_FINISHED) {
        if (Quiet()) return;
        s_ending = 1;
    }
    Tell((EvilWhat)what, kind, count, 0, s_at, 0);
}
extern "C" void evil_only_shown() { s_scenery = 1; }
extern "C" void evil_gave_up() { s_gaveUp = 1; }
static u8 Finished(GameState *g) { return g->nextLevel && !g->quit && !s_gaveUp; }

extern "C" int evil_holds() {
    GameState *g = g_pGameState;
    if ((!s_playing && !s_ending) || Quiet() || evil_watching() || g->paused || g->levelOver || !Finished(g)) return 0;
    return evil_hold(g->pad->pressed);
}

extern "C" void evil_stage(int left) {
    GameState *g = g_pGameState;
    if (left) {
        if (s_playing && !Quiet()) Tell(EVIL_STAGE_LEFT, s_level, s_stage, !Finished(g), s_at, g->player);
        s_playing = s_died = s_gaveUp = s_ending = s_scenery = 0;
        s_enemyCount = 0;
        return;
    }
    if (s_scenery || g->level.Flags() & (LEVEL_MENU | LEVEL_RESULTS)) return;
    u8 again = s_died;
    s_playing = 1;
    s_level = g->level.Level();
    s_stage = g->level.Stage();
    s_died = 0;
    if (!again) s_steps = 0;
    if (Quiet()) return;
    LookWhere();
    Tell(EVIL_STAGE_START, s_level, s_stage, again, s_at, g->player);
}

extern "C" void evil_enemy_made(void *enemy, int type) {
    if (s_enemyCount == ENEMIES) return;
    s_enemies[s_enemyCount].who = (Enemy *)enemy;
    s_enemies[s_enemyCount++].type = type;
}

/* It is about to be deleted: beaten, or only too far away? */
extern "C" void evil_gone(void *entity) {
    for (s32 i = 0; i < s_enemyCount; i++) {
        if (s_enemies[i].who != entity) continue;
        Enemy *e = s_enemies[i].who;
        s16 type = s_enemies[i].type;
        s_enemies[i] = s_enemies[--s_enemyCount];
        if (e->hit && !Quiet() && s_playing) {
            Point at;
            at.x = e->WorldX();
            at.y = e->WorldY();
            Tell(EVIL_ENEMY_BEATEN, type, 0, 0, at, e);
        }
        return;
    }
}
