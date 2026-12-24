/* canal_sim.c  --  shallow water in the canals of a level (see canal.h).
 *
 * Each cell has a height, and the current through its right and its lower side. A slope
 * speeds the current up, the current carries water from cell to cell: what one cell loses
 * the next one gets. The current also carries itself, which makes eddies, and the foam. */
#pragma GCC optimize("O2")              /* also in a debug build: it is every cell of a level */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "canal.h"
#include "port_hal.h"
#include "surface.h"

#define CELL    CANAL_CELL
#define DEPTH   16.0f                   /* how much there is when it is calm         */
#define PULL    0.115f                  /* waves go sqrt(PULL * DEPTH) = 1.36 pixels a step */
#define KEEP    0.9965f                 /* what is left of the current after a step  */
#define FASTEST 2.0f

static int s_w, s_h, s_left, s_top, s_there;
static unsigned char *s_open;           /* cells, with a border of walls             */
static int *s_cells, s_count;           /* those with water                          */
static float *s_z, *s_u, *s_v, *s_f, *s_z2, *s_u2, *s_v2, *s_f2;
static float s_time;
static double s_step_ms, s_net_ms;       /* for the trace: how long the last ones took */

static double ms(void) { return clock() * 1000.0 / CLOCKS_PER_SEC; }

int canal_there(void) { return s_there; }

int canal_trace(void) {
    static int on = -1;
    if (on < 0) on = getenv("PORT_TRACE_WATER") != NULL;
    return on;
}
void canal_log(const char *what, float x, float y, float vx, float vy, int n) {
    port_log("canal: %d %s at %.1f %.1f, speed %.2f %.2f", n, what, x, y, vx, vy);
}

static void put(float **p, int n) {
    free(*p);
    *p = calloc(n, sizeof(**p));
}

void canal_forget(void) { s_there = 0; }

void canal_make(const unsigned char *open, int left, int top, int width, int height) {
    int i, j, n;
    s_left = left - CELL;
    s_top = top - CELL;
    s_w = width / CELL + 2;
    s_h = height / CELL + 2;
    n = s_w * s_h;
    free(s_open);
    free(s_cells);
    s_open = calloc(n, 1);
    s_cells = calloc(n, sizeof(*s_cells));
    put(&s_z, n); put(&s_u, n); put(&s_v, n); put(&s_f, n);
    put(&s_z2, n); put(&s_u2, n); put(&s_v2, n); put(&s_f2, n);
    s_count = 0;
    s_time = 0;
    for (j = 1; j < s_h - 1; j++) for (i = 1; i < s_w - 1; i++) {
        if (!open[((j - 1) * CELL + CELL / 2) * width + (i - 1) * CELL + CELL / 2]) continue;
        s_open[j * s_w + i] = 1;
        s_cells[s_count++] = j * s_w + i;
    }
    s_there = s_count > 0;
}

static int cell_of(float x, float y) {
    int i = (int)floorf((x - s_left) / CELL), j = (int)floorf((y - s_top) / CELL);
    if (!s_there || i < 1 || j < 1 || i >= s_w - 1 || j >= s_h - 1) return -1;
    return j * s_w + i;
}

int canal_open_at(float x, float y) {
    int c = cell_of(x, y);
    return c >= 0 && s_open[c];
}

/* ---- what acts on it ------------------------------------------------------- */
typedef struct Reach { int i0, i1, j0, j1; } Reach;
static Reach reach(float x, float y, float r) {
    Reach a;
    a.i0 = (int)((x - r - s_left) / CELL) - 1;
    a.i1 = (int)((x + r - s_left) / CELL) + 1;
    a.j0 = (int)((y - r - s_top) / CELL) - 1;
    a.j1 = (int)((y + r - s_top) / CELL) + 1;
    if (a.i0 < 1) a.i0 = 1;
    if (a.j0 < 1) a.j0 = 1;
    if (a.i1 > s_w - 2) a.i1 = s_w - 2;
    if (a.j1 > s_h - 2) a.j1 = s_h - 2;
    return a;
}

/* The middle of the right side of cell i, j is (i + 1, j + 0.5), of the lower one (i + 0.5, j + 1). */
void canal_drag(float x, float y, float vx, float vy, float radius, float grip) {
    Reach a;
    int i, j;
    if (!s_there) return;
    a = reach(x, y, radius);
    for (j = a.j0; j <= a.j1; j++) for (i = a.i0; i <= a.i1; i++) {
        int c = j * s_w + i;
        float ax = s_left + (i + 1) * CELL - x, ay = s_top + (j + 0.5f) * CELL - y;
        float bx = ax - CELL * 0.5f, by = ay + CELL * 0.5f, r2 = radius * radius, d;
        if (!s_open[c]) continue;
        d = 1 - (ax * ax + ay * ay) / r2;
        if (d > 0 && s_open[c + 1]) s_u[c] += (vx - s_u[c]) * grip * d;
        d = 1 - (bx * bx + by * by) / r2;
        if (d > 0 && s_open[c + s_w]) s_v[c] += (vy - s_v[c]) * grip * d;
    }
}

void canal_splash(float x, float y, float radius, float force) {
    Reach a;
    int i, j;
    if (!s_there) return;
    a = reach(x, y, radius);
    for (j = a.j0; j <= a.j1; j++) for (i = a.i0; i <= a.i1; i++) {
        int c = j * s_w + i;
        float ax = s_left + (i + 1) * CELL - x, ay = s_top + (j + 0.5f) * CELL - y;
        float bx = ax - CELL * 0.5f, by = ay + CELL * 0.5f, d;
        if (!s_open[c]) continue;
        d = sqrtf(ax * ax + ay * ay) + 1;
        if (d < radius && s_open[c + 1]) s_u[c] += ax / d * force * (1 - d / radius);
        d = sqrtf(bx * bx + by * by) + 1;
        if (d < radius) {
            if (s_open[c + s_w]) s_v[c] += by / d * force * (1 - d / radius);
            s_f[c] += fabsf(force) * 0.25f * (1 - d / radius);
        }
    }
}

/* ---- a step ------------------------------------------------------------------ */
static inline float between(const float *f, int c, float x, float y) {
    float a = f[c] + (f[c + 1] - f[c]) * x, b = f[c + s_w] + (f[c + s_w + 1] - f[c + s_w]) * x;
    return a + (b - a) * y;
}

/* The value from where the current brought it, less than a cell away. */
static inline float brought(const float *f, int c, float u, float v) {
    float x = -u / CELL, y = -v / CELL;
    if (x < 0) { x += 1; c -= 1; }
    if (y < 0) { y += 1; c -= s_w; }
    return between(f, c, x, y);
}

static inline float held(float v, float most) { return v > most ? most : v < -most ? -most : v; }

static void swap(float **a, float **b) { float *t = *a; *a = *b; *b = t; }

/* How much can go: nothing from where nothing is left. */
static inline float depth(float z) {
    z += DEPTH;
    return z < 0 ? 0 : z > 1.6f * DEPTH ? 1.6f * DEPTH : z;
}

/* What goes over a side between two cells just to make it flatter: a step that is too steep
 * breaks. It is the same seen from both, so nothing is lost. More than 0.1 would throw it
 * back and forth between them. */
static inline float level_out(float dz) {
    float a = 0.012f + 0.035f * fabsf(dz);
    return dz * (a > 0.09f ? 0.09f : a);
}

void canal_step(void) {
    int n, c, w = s_w;
    float leanX, leanY;
    double began = ms();
    if (!s_there) return;
    s_time += 1;
    /* It is never quite calm: the level of it leans a little, now here, now there. */
    leanX = 0.0036f * sinf(s_time * 0.047f) + 0.0030f * sinf(s_time * 0.0713f + 1.3f);
    leanY = 0.0036f * sinf(s_time * 0.0407f + 0.7f) + 0.0030f * sinf(s_time * 0.0837f);

    /* The current carries itself. */
    for (n = 0; n < s_count; n++) {
        float u, v;
        c = s_cells[n];
        u = s_u[c];
        v = 0.25f * (s_v[c] + s_v[c + 1] + s_v[c - w] + s_v[c - w + 1]);
        s_u2[c] = s_open[c + 1] ? brought(s_u, c, u, v) : 0;
        v = s_v[c];
        u = 0.25f * (s_u[c] + s_u[c - 1] + s_u[c + w] + s_u[c + w - 1]);
        s_v2[c] = s_open[c + w] ? brought(s_v, c, u, v) : 0;
        u = 0.5f * (s_u[c] + s_u[c - 1]);
        v = 0.5f * (s_v[c] + s_v[c - w]);
        s_f2[c] = brought(s_f, c, u, v);
    }
    swap(&s_u, &s_u2);
    swap(&s_v, &s_v2);
    swap(&s_f, &s_f2);

    /* Neighbours hold on to each other. */
    for (n = 0; n < s_count; n++) {
        c = s_cells[n];
        s_u2[c] = s_open[c + 1] ? s_u[c] + 0.03f * (s_u[c - 1] + s_u[c + 1] + s_u[c - w] + s_u[c + w] - 4 * s_u[c]) : 0;
        s_v2[c] = s_open[c + w] ? s_v[c] + 0.03f * (s_v[c - 1] + s_v[c + 1] + s_v[c - w] + s_v[c + w] - 4 * s_v[c]) : 0;
    }
    swap(&s_u, &s_u2);
    swap(&s_v, &s_v2);

    /* Down the slope. */
    for (n = 0; n < s_count; n++) {
        c = s_cells[n];
        if (s_open[c + 1]) s_u[c] = held((s_u[c] - PULL * (s_z[c + 1] - s_z[c]) / CELL + leanX) * KEEP, FASTEST);
        if (s_open[c + w]) s_v[c] = held((s_v[c] - PULL * (s_z[c + w] - s_z[c]) / CELL + leanY) * KEEP, FASTEST);
    }

    /* And the water with it: as much as there is where it comes from. */
#define FLOW(speed, from, to) ((speed) * depth((speed) > 0 ? s_z[from] : s_z[to]))
    for (n = 0; n < s_count; n++) {
        float out, steep;
        c = s_cells[n];
        out = FLOW(s_u[c], c, c + 1) - FLOW(s_u[c - 1], c - 1, c) + FLOW(s_v[c], c, c + w) - FLOW(s_v[c - w], c - w, c);
        s_z2[c] = s_z[c] - out / CELL;
        /* Foam where it is steep or breaks on something. */
        steep = fabsf(s_u[c] - s_u[c - 1]) + fabsf(s_v[c] - s_v[c - w]) - 0.085f;
        s_f[c] = s_f[c] * 0.975f + (steep > 0 ? steep * 0.17f : 0);
        if (s_f[c] > 1.2f) s_f[c] = 1.2f;
        else if (s_f[c] < 0.001f) s_f[c] = 0;      /* numbers next to nothing are very slow */
    }
#undef FLOW
    /* Waves as short as two cells are none, only the grid. What is taken here is given there. */
    for (n = 0; n < s_count; n++) {
        float sum = 0;
        c = s_cells[n];
        if (s_open[c + 1]) sum += level_out(s_z2[c + 1] - s_z2[c]);
        if (s_open[c - 1]) sum += level_out(s_z2[c - 1] - s_z2[c]);
        if (s_open[c + w]) sum += level_out(s_z2[c + w] - s_z2[c]);
        if (s_open[c - w]) sum += level_out(s_z2[c - w] - s_z2[c]);
        s_z[c] = s_z2[c] + sum;
    }
    s_step_ms = ms() - began;
    if (canal_trace() && (int)s_time % 50 == 0) {
        double all = 0, most = 0, fast = 0, foam = 0, grid = 0;
        for (n = 0; n < s_count; n++) {
            c = s_cells[n];
            all += s_z[c];
            foam += s_f[c] > 0.3f;
            if (s_open[c + 1] && s_open[c - 1]) grid += fabsf(s_z[c] - 0.5f * (s_z[c + 1] + s_z[c - 1]));
            if (fabsf(s_z[c]) > most) most = fabsf(s_z[c]);
            if (fabsf(s_u[c]) > fast) fast = fabsf(s_u[c]);
        }
        port_log("canal: %d cells, water %+.4f each, highest %.2f, fastest %.2f, foam on %.1f%%, rough %.3f, step %.2f ms, net %.2f ms",
                 s_count, all / s_count, most, fast, 100 * foam / s_count, grid / s_count, s_step_ms, s_net_ms);
    }
}

/* ---- what it does ----------------------------------------------------------- */
/* Between the middles of four cells, without those that are wall. */
static float smooth(const float *f, float x, float y, float none) {
    float gx = (x - s_left) / CELL - 0.5f, gy = (y - s_top) / CELL - 0.5f, sum = 0, weight = 0;
    int i = (int)floorf(gx), j = (int)floorf(gy), k;
    if (i < 0 || j < 0 || i >= s_w - 1 || j >= s_h - 1) return none;
    gx -= i;
    gy -= j;
    for (k = 0; k < 4; k++) {
        int c = (j + (k >> 1)) * s_w + i + (k & 1);
        float a = ((k & 1) ? gx : 1 - gx) * ((k >> 1) ? gy : 1 - gy) + 1e-4f;
        if (!s_open[c]) continue;
        sum += f[c] * a;
        weight += a;
    }
    return weight > 0 ? sum / weight : none;
}

void canal_at(float x, float y, CanalPlace *to) {
    float z;
    int c;
    memset(to, 0, sizeof(*to));
    if (!s_there) return;
    z = smooth(s_z, x, y, 0);
    to->height = z;
    to->slopeX = (smooth(s_z, x + CELL, y, z) - smooth(s_z, x - CELL, y, z)) / (2 * CELL);
    to->slopeY = (smooth(s_z, x, y + CELL, z) - smooth(s_z, x, y - CELL, z)) / (2 * CELL);
    to->foam = smooth(s_f, x, y, 0);
    c = cell_of(x, y);
    if (c >= 0 && s_open[c]) {
        to->flowX = 0.5f * (s_u[c] + s_u[c - 1]);
        to->flowY = 0.5f * (s_v[c] + s_v[c - s_w]);
    }
}

/* ---- as a net ------------------------------------------------------------------ */

/* The walls go from the size they have at the top to half of it at the bottom, around the
 * middle of the picture. So the eye is as far above as they are high. The water begins a
 * little below their top, and the waves are drawn somewhat higher than they are. */
#define EYE   300.0f
#define BELOW 9.0f
#define TALL  1.8f

int canal_net(NetPoint *points, unsigned *index, int left, int top, int across, int down, float eyeX, float eyeY) {
    int i, j, k, count = 0, ci = (left - s_left) / CELL, cj = (top - s_top) / CELL;
    double began = ms();
    for (j = 0; j < down; j++) for (i = 0; i < across; i++) {
        /* The four cells that meet here; beside a wall the net goes on for one cell. */
        NetPoint *p = &points[j * across + i];
        int x = ci + i, y = cj + j, n = 0, c = y * s_w + x, at[4];
        float z = 0, f = 0, l = 0, r = 0, u = 0, d = 0, size;
        int nl = 0, nr = 0, nu = 0, nd = 0;
        p->zero = -1;
        if (x < 2 || y < 2 || x >= s_w - 2 || y >= s_h - 2) continue;
        at[0] = c - s_w - 1; at[1] = c - s_w; at[2] = c - 1; at[3] = c;
        for (k = 0; k < 4; k++) {
            float h = s_z[at[k]];
            if (!s_open[at[k]]) continue;
            n++;
            z += h;
            f += s_f[at[k]];
            if (k & 1) { r += h; nr++; } else { l += h; nl++; }
            if (k & 2) { d += h; nd++; } else { u += h; nu++; }
        }
        if (n) {
            z /= n;
            f /= n;
        } else {
            for (k = 0; k < 4; k++) {
                static const int kx[4] = { -2, 1, -2, 1 }, ky[4] = { -2, -2, 1, 1 };
                int o = c + ky[k] * s_w + kx[k];
                if (s_open[o]) { z += s_z[o]; n++; }
            }
            if (!n) continue;
            z /= n;
        }
        size = EYE / (EYE + BELOW - z * TALL);          /* higher is nearer, and so bigger */
        p->x = 160 + (left + i * CELL - eyeX) * size;
        p->y = 120 + (top + j * CELL - eyeY) * size;
        p->mapX = (x - 1) * CELL;
        p->mapY = (y - 1) * CELL;
        p->height = z;
        p->foam = f;
        p->slopeX = nl && nr ? (r / nr - l / nl) / CELL : 0;
        p->slopeY = nu && nd ? (d / nd - u / nu) / CELL : 0;
        p->zero = 0;
    }
    for (j = 0; j < down - 1; j++) for (i = 0; i < across - 1; i++) {
        unsigned n = j * across + i, *q = index + count;
        if (points[n].zero + points[n + 1].zero + points[n + across].zero + points[n + across + 1].zero < 0) continue;
        q[0] = n; q[1] = n + 1; q[2] = n + across;
        q[3] = n + 1; q[4] = n + across + 1; q[5] = n + across;
        count += 6;
    }
    s_net_ms = ms() - began;
    return count;
}
