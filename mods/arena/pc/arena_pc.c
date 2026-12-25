/* =============================================================================
 * arena_pc.c  --  the arena in the menu, and what it sounds like there
 * =============================================================================
 * The game's sounds are muffled, as if through a helmet, and echo in a very large and
 * empty place; of the music only a little does. Four delays that feed each other, each
 * duller than the last time round, whose lengths have no common rhythm.
 * ========================================================================== */
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "evil.h"
#include "title.h"

enum { LINES = 4, LONGEST = 8192, BEFORE = 2048 };
static const int k_length[LINES] = { 4297, 5273, 6473, 7919 };     /* a tenth to a fifth of a second */
static volatile int s_on;
void arena_sound(int on) { s_on = on; }

typedef struct Room {
    float line[LINES][LONGEST], dull[LINES], before[BEFORE], low[2][2];
    int at;
} Room;
static float s_amount;                      /* it comes and goes, so that nothing clicks */

/* muffle: how much of the new comes through at each of the two steps; 1 = all. */
static void in_room(Room *r, short *lr, int frames, float muffle, float dry, float wet, float amount) {
    int i, k, side;
    for (i = 0; i < frames; i++, r->at++) {
        float in[2], out[2], line[LINES], sum = 0, feed;
        for (side = 0; side < 2; side++) {
            in[side] = lr[i * 2 + side];
            r->low[side][0] += (in[side] - r->low[side][0]) * muffle;
            r->low[side][1] += (r->low[side][0] - r->low[side][1]) * muffle;
        }
        /* The first echo is late: the walls are far away. */
        feed = r->before[r->at % BEFORE];
        r->before[r->at % BEFORE] = (r->low[0][1] + r->low[1][1]) * 0.5f;
        for (k = 0; k < LINES; k++) {
            line[k] = r->line[k][(r->at + LONGEST - k_length[k]) % LONGEST];
            r->dull[k] += (line[k] - r->dull[k]) * 0.32f;
            sum += r->dull[k];
        }
        for (k = 0; k < LINES; k++) r->line[k][r->at % LONGEST] = feed + (r->dull[k] - sum * 0.5f) * 0.87f + 1e-9f;
        out[0] = line[0] + line[2];
        out[1] = line[1] + line[3];
        for (side = 0; side < 2; side++) {
            float v = in[side] + (r->low[side][1] * dry + out[side] * wet - in[side]) * amount;
            lr[i * 2 + side] = (short)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
    }
    r->at &= 0xFFFFFF;
}

static void sound(short *lr, int frames, int music) {
    static Room rooms[2];
    if (!music) s_amount += s_on ? (s_amount < 1 ? 0.05f : 0) : s_amount > 0 ? -0.05f : 0;
    if (s_amount > 1) s_amount = 1;
    if (s_amount <= 0) {
        if (rooms[music].at) memset(&rooms[music], 0, sizeof(rooms[music]));
        return;
    }
    if (music) in_room(&rooms[1], lr, frames, 0.30f, 0.85f, 0.16f, s_amount);
    else in_room(&rooms[0], lr, frames, 0.13f, 0.95f, 0.42f, s_amount);
}

/* On the way to the menu or to another level there is no stage to say so. */
static void frame(void) { arena_sound(g_arenaOn); }

static void init(void) {
    static const TitleLevel k_level = { ARENA_LEVEL, 1, 0, "SPACE ARENA" };
    title_add_level(&k_level);
}
/* A map that is not on the disc has no official runs. */
static const char *unofficial(void) { return g_arenaOn ? "NOT ON THE DISC" : 0; }
/* All those lights. */
static int more_memory(void) { return g_arenaOn ? EVIL_MORE_EFFECTS : 0; }
const EvilMod evil_arena = { .name = "arena", .more_memory = more_memory, .init = init, .frame = frame, .sound = sound, .unofficial = unofficial };
