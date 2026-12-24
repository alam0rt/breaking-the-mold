/* clay_sim.c  --  see clay_sim.h. */
#pragma GCC optimize("O3,fast-math")
#pragma GCC target("sse2,fpmath=sse")
#include <stdlib.h>
#include <string.h>

#include "clay_sim.h"
#include "picture.h"

#define CELL    4.0f
#define STEPS   10                      /* a frame                                  */
#define DT      (1.0f / STEPS)
#define SPACE   2.0f                    /* between particles                        */
#define MASS    (SPACE * SPACE)
#define GRAVITY 0.3125f                 /* the game's                               */
#define STIFF   50.0f                   /* against bending ...                      */
#define FIRM    70.0f                   /* ... and against being pressed together   */
#define YIELD   15.0f                   /* from here on it stays as it is           */
#define TEAR    0.06f                   /* how far it can be pulled apart           */
#define GRIP    1.5f                    /* friction                                 */
#define PULL    1.2f                    /* slower than this it does not come off what it sticks to */
#define FASTEST 14.0f
#define FAST_HIT 3.5f
#define MOST    60000

#define BLOCK   32                      /* of the level; clay sleeps by blocks      */
#define CELLS   8                       /* cells across a block                     */
#define QUIET   25                      /* frames until it sleeps                   */
#define CREEP   0.15f                   /* slower than this on average is quiet ... */
#define JUMP    0.8f                    /* ... if nothing in it is as fast as this  */
#define DAMP    0.95f                   /* what is left of inner motion after a step */

#define TILE    64                      /* pictures                                 */
#define EDGE    12
#define FULL    (TILE + 2 * EDGE)

typedef struct {
    float x, y, vx, vy, c00, c01, c10, c11, f00, f01, f10, f11;
    unsigned char r, g, b, wait;
} Bit;
typedef struct { float m, vx, vy; } Node;
typedef struct { signed char nx, ny; unsigned char kind; } Wall;    /* kind: 0 = not known, 1 = open, 2 = solid */
typedef struct { unsigned moved; float speed; int bits; unsigned char quiet, active, moving, near_; } Block;
typedef struct { PortPicture picture; unsigned made; int any; } Tile;

static Bit    s_bits[MOST];
static int    s_count, s_lost, s_broken;
static int    s_list[MOST], s_active;
static Node  *s_nodes;
static Wall  *s_walls;
static unsigned *s_held;                /* frame in which sleeping clay is there    */
static int   *s_used, s_usedCount;
static int    s_w, s_h, s_bw, s_bh, s_tw, s_th, s_right;
static Block *s_blocks;
static Tile **s_tiles;
static unsigned s_frame;

static float root(float v) { return __builtin_sqrtf(v); }
static float size(float v) { return v < 0 ? -v : v; }
/* Fast mathematics does not know about numbers that are none, so look at the bits. */
static int is_number(float v) { unsigned u; memcpy(&u, &v, 4); return (u & 0x7F800000) != 0x7F800000; }

void clay_sim_reset(int width, int height) {
    int i;
    for (i = 0; i < s_tw * s_th; i++) if (s_tiles[i]) s_tiles[i]->any = 0, s_tiles[i]->made = 0;
    /* The pictures are kept for the next level, their textures too. */
    { static Tile *spare[4096]; static int spares;
      for (i = 0; i < s_tw * s_th; i++) if (s_tiles[i] && spares < 4096) spare[spares++] = s_tiles[i];
      free(s_nodes); free(s_walls); free(s_held); free(s_used); free(s_blocks); free(s_tiles);
      s_right = width;
      s_bw = width / BLOCK + 2;
      s_bh = height / BLOCK + 4;
      s_w = s_bw * CELLS;
      s_h = s_bh * CELLS;
      s_tw = width / TILE + 2;
      s_th = height / TILE + 3;
      s_nodes = calloc(s_w * s_h, sizeof(Node));
      s_walls = calloc(s_w * s_h, sizeof(Wall));
      s_held = calloc(s_w * s_h, sizeof(unsigned));
      s_used = malloc(s_w * s_h * sizeof(int));
      s_blocks = calloc(s_bw * s_bh, sizeof(Block));
      s_tiles = calloc(s_tw * s_th, sizeof(Tile *));
      for (i = 0; i < s_tw * s_th && spares; i++) s_tiles[i] = spare[--spares];
    }
    s_count = s_lost = s_active = 0;
    s_frame = 1;
}
int clay_sim_count(void) { return s_count; }
float clay_sim_fastest(void) {
    float most = 0;
    int n;
    for (n = 0; n < s_active; n++) if (s_list[n] < s_count) {
        const Bit *b = &s_bits[s_list[n]];
        float v = size(b->vx) + size(b->vy);
        if (v > most) most = v;
    }
    return most;
}
int clay_sim_awake(void) { return s_active; }
int clay_sim_lost(void) { return s_lost; }
int clay_sim_broken(void) { return s_broken; }

static Block *block_at(float x, float y) {
    int bx = (int)x / BLOCK, by = (int)y / BLOCK;
    if (x < 0 || y < 0 || bx >= s_bw || by >= s_bh) return NULL;
    return &s_blocks[by * s_bw + bx];
}
static void wake(float l, float t, float r, float b) {
    float x, y;
    for (y = t; y < b + BLOCK; y += BLOCK) for (x = l; x < r + BLOCK; x += BLOCK) {
        Block *k = block_at(x < r ? x : r, y < b ? y : b);
        if (k) k->quiet = 0;
    }
}

#define EACH_PLACE(r) \
    for (y = -(r); y <= (r); y += SPACE) for (x = -(r); x <= (r); x += SPACE) if (x * x + y * y <= (r) * (r))
int clay_sim_unit(float r) {
    float x, y;
    int n = 0;
    EACH_PLACE(r) n++;
    return n;
}
void clay_sim_ball(float cx, float cy, float r, float vx, float vy, const unsigned char *colour, int wait) {
    float x, y;
    EACH_PLACE(r) {
        Bit *b;
        int grain = rand() % 17 - 8, i, c[3];
        if (s_count == MOST) { s_lost++; continue; }
        b = &s_bits[s_count++];
        memset(b, 0, sizeof(*b));
        b->x = cx + x + (rand() % 100 - 50) * 0.002f;
        b->y = cy + y + (rand() % 100 - 50) * 0.002f;
        b->vx = vx;
        b->vy = vy;
        b->f00 = b->f11 = 1;
        for (i = 0; i < 3; i++) { c[i] = colour[i] + grain; c[i] = c[i] < 0 ? 0 : c[i] > 255 ? 255 : c[i]; }
        b->r = c[0]; b->g = c[1]; b->b = c[2];
        b->wait = wait;
    }
    wake(cx - r, cy - r, cx + r, cy + r);
}

/* ---- the level ------------------------------------------------------------ */

static int is_solid(int x, int y) {
    int top = x < 0 || x >= s_right ? y & ~15 : clay_top(x, y);
    return top >= 0 && y >= top;
}
static const Wall *wall_at(int i, int j) {
    Wall *w = &s_walls[j * s_w + i];
    int x = i * (int)CELL, y = j * (int)CELL, top, col = x & ~15, row = y & ~15, best = 1000, d;
    if (w->kind) return w;
    w->kind = 1;
    if (!is_solid(x, y)) return w;
    w->kind = 2;
    w->nx = w->ny = 0;
    top = x < 0 || x >= s_right ? row : clay_top(x, y);
    /* Out through the nearest side that is open. */
    if (!is_solid(x, row - 1)) {
        float a = clay_top(x - 4, y), b = clay_top(x + 4, y), slope, n;
        if (a < 0) a = top;
        if (b < 0) b = top;
        slope = (b - a) / 8;
        n = 1 / root(1 + slope * slope);
        best = y - top;
        w->nx = (signed char)(slope * n * 100);
        w->ny = (signed char)(-n * 100);
    }
    d = x - col;      if (d < best && !is_solid(col - 1, y))  { best = d; w->nx = -100; w->ny = 0; }
    d = col + 16 - x; if (d < best && !is_solid(col + 16, y)) { best = d; w->nx = 100; w->ny = 0; }
    d = row + 16 - y; if (d < best && !is_solid(x, row + 16)) { best = d; w->nx = 0; w->ny = 100; }
    return w;
}

/* ---- one step ------------------------------------------------------------- */

static int weights(const Bit *b, float wx[3], float wy[3], float *fx, float *fy) {
    int bx = (int)(b->x / CELL - 0.5f), by = (int)(b->y / CELL - 0.5f);
    if (!(b->x > CELL) || !(b->y > CELL) || bx > s_w - 4 || by > s_h - 4) return -1;
    *fx = b->x / CELL - bx;
    *fy = b->y / CELL - by;
    wx[0] = 0.5f * (1.5f - *fx) * (1.5f - *fx); wx[1] = 0.75f - (*fx - 1) * (*fx - 1); wx[2] = 0.5f * (*fx - 0.5f) * (*fx - 0.5f);
    wy[0] = 0.5f * (1.5f - *fy) * (1.5f - *fy); wy[1] = 0.75f - (*fy - 1) * (*fy - 1); wy[2] = 0.5f * (*fy - 0.5f) * (*fy - 0.5f);
    return by * s_w + bx;
}

static void to_grid(void) {
    int n, i, j;
    for (n = 0; n < s_usedCount; n++) memset(&s_nodes[s_used[n]], 0, sizeof(Node));
    s_usedCount = 0;
    for (n = 0; n < s_active; n++) {
        Bit *b = &s_bits[s_list[n]];
        float wx[3], wy[3], fx, fy, k = -DT * MASS * 4 / (CELL * CELL);
        float m00, m01, m11, mid, half, l1, l2, cs, cu, su, s1, s2, e1, e2, sum, off, t1, t2, a00, a01, a10, a11, most = YIELD / (2 * STIFF);
        int at = weights(b, wx, wy, &fx, &fy), changed = 0;
        if (at < 0) continue;
        /* How far it is stretched, along and across the direction (cu, su) in which it is most. */
        m00 = b->f00 * b->f00 + b->f01 * b->f01;
        m01 = b->f00 * b->f10 + b->f01 * b->f11;
        m11 = b->f10 * b->f10 + b->f11 * b->f11;
        mid = (m00 + m11) / 2;
        half = root((m00 - m11) * (m00 - m11) / 4 + m01 * m01);
        l1 = mid + half;
        l2 = mid - half;
        s1 = root(l1 > 0.04f ? l1 : 0.04f);
        s2 = root(l2 > 0.04f ? l2 : 0.04f);
        cs = half > 1e-7f ? (m00 - m11) / (2 * half) : 1;
        cu = root(cs > -1 ? (1 + cs) / 2 : 0);
        su = root(cs < 1 ? (1 - cs) / 2 : 0);
        if (m01 < 0) su = -su;
        e1 = s1 - 1;
        e2 = s2 - 1;
        sum = e1 + e2;
        off = (e1 - e2) / 2;
        /* Beyond what it can take it gives way, and that is its new shape. */
        if (off > most) { off = most; changed = 1; }
        if (sum > TEAR) { sum = TEAR; changed = 1; }
        if (sum < -0.9f) { sum = -0.9f; changed = 1; }
        if (changed) {
            float q1, q2, p00, p01, p11, f00 = b->f00, f01 = b->f01;
            e1 = sum / 2 + off;
            e2 = sum / 2 - off;
            q1 = (1 + e1) / s1;
            q2 = (1 + e2) / s2;
            p00 = cu * cu * q1 + su * su * q2;
            p01 = cu * su * (q1 - q2);
            p11 = su * su * q1 + cu * cu * q2;
            b->f00 = p00 * f00 + p01 * b->f10;
            b->f01 = p00 * f01 + p01 * b->f11;
            b->f10 = p01 * f00 + p11 * b->f10;
            b->f11 = p01 * f01 + p11 * b->f11;
        }
        t1 = k * (2 * STIFF * e1 + FIRM * sum);
        t2 = k * (2 * STIFF * e2 + FIRM * sum);
        a00 = cu * cu * t1 + su * su * t2 + MASS * b->c00;
        a01 = cu * su * (t1 - t2) + MASS * b->c01;
        a10 = cu * su * (t1 - t2) + MASS * b->c10;
        a11 = su * su * t1 + cu * cu * t2 + MASS * b->c11;
        for (j = 0; j < 3; j++) for (i = 0; i < 3; i++) {
            Node *g = &s_nodes[at + j * s_w + i];
            float w = wx[i] * wy[j], dx = (i - fx) * CELL, dy = (j - fy) * CELL;
            if (w < 1e-7f) continue;            /* on the border of a cell */
            if (g->m == 0) s_used[s_usedCount++] = at + j * s_w + i;
            g->m += w * MASS;
            g->vx += w * (MASS * b->vx + a00 * dx + a01 * dy);
            g->vy += w * (MASS * b->vy + a10 * dx + a11 * dy);
        }
    }
}

/* Against something solid that moves with (wx, wy): grips, sticks, and lets go only of what pulls. */
static float against(float *vx, float *vy, float nx, float ny, float wx, float wy) {
    float x = *vx - wx, y = *vy - wy, into = x * nx + y * ny;
    if (into < 0) {
        float tx = x - into * nx, ty = y - into * ny, t = root(tx * tx + ty * ty), left = t + into * GRIP;
        left = t > 1e-6f && left > 0 ? left / t : 0;
        *vx = wx + tx * left;
        *vy = wy + ty * left;
    } else if (into < PULL) {
        *vx = wx;
        *vy = wy;
    }
    return into;
}

static void on_grid(ClaySolid *solids, int count) {
    int n, k;
    for (n = 0; n < s_usedCount; n++) {
        int at = s_used[n], i = at % s_w, j = at / s_w;
        Node *g = &s_nodes[at];
        const Wall *w;
        float x = i * CELL, y = j * CELL, fast;
        g->vx /= g->m;
        g->vy = g->vy / g->m + GRAVITY * DT;
        fast = g->vx * g->vx + g->vy * g->vy;
        if (fast > FASTEST * FASTEST) { fast = FASTEST / root(fast); g->vx *= fast; g->vy *= fast; }
        for (k = 0; k < count; k++) {
            ClaySolid *s = &solids[k];
            float nx = 0, ny = -1, into, l, r, t;
            if (x < s->l || x > s->r || y < s->t || y > (s->platform ? s->t + 14 : s->b)) continue;
            if (!s->platform) {
                l = x - s->l; r = s->r - x; t = y - s->t;
                if (l < t || r < t) { nx = l < r ? -1 : 1; ny = 0; }
            }
            l = g->vx;
            into = against(&g->vx, &g->vy, nx, ny, s->vx, s->vy);
            if (into < -FAST_HIT) { s->hit += -into * g->m; s->hitX += (l - s->vx) * g->m; }
        }
        w = wall_at(i, j);
        if (w->kind == 2) {
            if (w->nx || w->ny) against(&g->vx, &g->vy, w->nx / 100.0f, w->ny / 100.0f, 0, 0);
            else g->vx = g->vy = 0;
        }
        if (s_held[at] == s_frame) g->vx = g->vy = 0;
    }
}

static void from_grid(void) {
    int n, i, j;
    for (n = 0; n < s_active; n++) {
        Bit *b = &s_bits[s_list[n]];
        float wx[3], wy[3], fx, fy, vx = 0, vy = 0, b00 = 0, b01 = 0, b10 = 0, b11 = 0, f00, f01, f10, f11, k = DAMP * 4 / CELL;
        int at = weights(b, wx, wy, &fx, &fy);
        if (at < 0) { b->vy += GRAVITY * DT; b->x += DT * b->vx; b->y += DT * b->vy; continue; }
        for (j = 0; j < 3; j++) for (i = 0; i < 3; i++) {
            const Node *g = &s_nodes[at + j * s_w + i];
            float w = wx[i] * wy[j], dx = i - fx, dy = j - fy;
            vx += w * g->vx; vy += w * g->vy;
            b00 += w * g->vx * dx; b01 += w * g->vx * dy;
            b10 += w * g->vy * dx; b11 += w * g->vy * dy;
        }
        b->vx = vx; b->vy = vy;
        b->c00 = k * b00; b->c01 = k * b01; b->c10 = k * b10; b->c11 = k * b11;
        b->x += DT * vx;
        b->y += DT * vy;
        f00 = b->f00; f01 = b->f01; f10 = b->f10; f11 = b->f11;
        b->f00 = f00 + DT * (b->c00 * f00 + b->c01 * f10);
        b->f01 = f01 + DT * (b->c00 * f01 + b->c01 * f11);
        b->f10 = f10 + DT * (b->c10 * f00 + b->c11 * f10);
        b->f11 = f11 + DT * (b->c10 * f01 + b->c11 * f11);
    }
}

/* ---- a frame -------------------------------------------------------------- */

void clay_sim_step(ClaySolid *solids, int count) {
    int n, i, j, x, y;
    if (!s_count) { s_active = 0; return; }
    s_frame++;
    if (s_frame % 64 == 0) memset(s_walls, 0, s_w * s_h * sizeof(Wall));    /* walls can break */
    for (n = 0; n < count; n++) if (size(solids[n].vx) + size(solids[n].vy) > 0.02f)
        wake(solids[n].l - 6, solids[n].t - 6, solids[n].r + 6, solids[n].b + 6);
    /* Blocks that move, those next to them, and those next to these, which only hold them. */
    for (i = 0; i < s_bw * s_bh; i++) s_blocks[i].active = s_blocks[i].near_ = s_blocks[i].moving = 0, s_blocks[i].speed = 0, s_blocks[i].bits = 0;
    for (y = 0; y < s_bh; y++) for (x = 0; x < s_bw; x++) {
        if (s_blocks[y * s_bw + x].quiet >= QUIET) continue;
        for (j = -2; j <= 2; j++) for (i = -2; i <= 2; i++) {
            Block *k;
            if (x + i < 0 || y + j < 0 || x + i >= s_bw || y + j >= s_bh) continue;
            k = &s_blocks[(y + j) * s_bw + x + i];
            if (i >= -1 && i <= 1 && j >= -1 && j <= 1) k->active = 1;
            else k->near_ = 1;
        }
    }
    s_active = 0;
    for (n = 0; n < s_count; n++) {
        Bit *b = &s_bits[n];
        int whole = is_number(b->x) && is_number(b->y) && is_number(b->vx) && is_number(b->vy) && is_number(b->f00 + b->f01 + b->f10 + b->f11);
        Block *k = whole ? block_at(b->x, b->y) : NULL;
        if (b->wait) b->wait--;
        if (!k) {
            if (!whole || b->y > s_bh * BLOCK || b->x < -200 || b->x > s_right + 200) {
                if (!whole) s_broken++;
                s_bits[n--] = s_bits[--s_count];
                s_lost++;
                continue;
            }
            s_list[s_active++] = n;             /* above the level */
        } else if (k->active) {
            s_list[s_active++] = n;
        } else if (k->near_) {
            i = (int)(b->x / CELL);
            j = (int)(b->y / CELL);
            if (i < s_w - 1 && j < s_h - 1) s_held[j * s_w + i] = s_held[j * s_w + i + 1] = s_held[(j + 1) * s_w + i] = s_held[(j + 1) * s_w + i + 1] = s_frame;
        }
    }
    for (n = 0; n < STEPS && s_active; n++) {
        to_grid();
        on_grid(solids, count);
        from_grid();
    }
    for (n = 0; n < s_active; n++) {
        Bit *b = &s_bits[s_list[n]];
        Block *k = block_at(b->x, b->y);
        if (!k) continue;
        k->speed += size(b->vx) + size(b->vy);
        k->bits++;
        if (size(b->vx) + size(b->vy) > JUMP) k->moving = 1;
    }
    for (i = 0; i < s_bw * s_bh; i++) {
        Block *k = &s_blocks[i];
        if (k->active) k->moved = s_frame;
        if (k->moving || k->speed > CREEP * k->bits) k->quiet = 0;
        else if (k->quiet < QUIET) k->quiet++;
    }
}

int clay_sim_take(float l, float t, float r, float b) {
    int n, taken = 0;
    for (n = 0; n < s_count; n++) {
        Bit *p = &s_bits[n];
        Block *k;
        if (p->x < l || p->x > r || p->y < t || p->y > b || p->wait) continue;
        k = block_at(p->x, p->y);
        if (k) { k->quiet = 0; k->moved = s_frame + 1; }
        s_bits[n--] = s_bits[--s_count];
        taken++;
    }
    return taken;
}
float clay_sim_speed(float l, float t, float r, float b, float *vx, float *vy) {
    int n, in = 0;
    Block *k = block_at((l + r) / 2, (t + b) / 2);
    *vx = *vy = 0;
    if (!k || !(k->active || k->quiet < QUIET)) return 0;
    for (n = 0; n < s_active; n++) {
        Bit *p = &s_bits[s_list[n]];
        if (s_list[n] >= s_count || p->x < l || p->x > r || p->y < t || p->y > b) continue;
        *vx += p->vx;
        *vy += p->vy;
        in++;
    }
    if (in < 4) return 0;
    *vx /= in;
    *vy /= in;
    return root(*vx * *vx + *vy * *vy) + 0.001f;
}
void clay_sim_blast(float x, float y, float reach, float speed) {
    int n;
    for (n = 0; n < s_count; n++) {
        Bit *b = &s_bits[n];
        float dx = b->x - x, dy = b->y - y, far = root(dx * dx + dy * dy) + 1, push;
        if (far >= reach) continue;
        push = (1 - far / reach) * speed;
        b->vx += dx / far * push;
        b->vy += dy / far * push - push * 0.3f;
        wake(b->x, b->y, b->x, b->y);
    }
}

/* ---- the picture ---------------------------------------------------------- */

typedef float Field[FULL][FULL];
static Field s_mass, s_round, s_fine, s_red, s_green, s_blue, s_part, s_tmp;

static void blur(Field f, int times, int reach) {
    int x, y, o;
    float part = 1.0f / (2 * reach + 1);
    while (times--) {
        for (y = 0; y < FULL; y++) {
            float sum = 0;
            for (o = 0; o < reach; o++) sum += f[y][o];
            for (x = 0; x < FULL; x++) {
                if (x + reach < FULL) sum += f[y][x + reach];
                if (x - reach - 1 >= 0) sum -= f[y][x - reach - 1];
                s_tmp[y][x] = sum * part;
            }
        }
        memset(f, 0, sizeof(Field));
        for (o = -reach; o <= reach; o++) for (y = o < 0 ? -o : 0; y < FULL && y + o < FULL; y++)
            for (x = 0; x < FULL; x++) f[y][x] += s_tmp[y + o][x] * part;
    }
}

static int s_first[8192], s_next[MOST * 4], s_who[MOST * 4], s_nexts;

static void paint(Tile *t, int number, int left, int top) {
    unsigned char *out = (unsigned char *)t->picture.rgba;
    int n, x, y;
    memset(s_mass, 0, sizeof(Field)); memset(s_part, 0, sizeof(Field));
    memset(s_red, 0, sizeof(Field)); memset(s_green, 0, sizeof(Field)); memset(s_blue, 0, sizeof(Field));
    for (n = s_first[number]; n >= 0; n = s_next[n]) {
        const Bit *b = &s_bits[s_who[n]];
        float px = b->x - left + EDGE, py = b->y - top + EDGE;
        int x0 = (int)(px - 4.2f), x1 = (int)(px + 4.2f), y0 = (int)(py - 4.2f), y1 = (int)(py + 4.2f);
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 >= FULL) x1 = FULL - 1;
        if (y1 >= FULL) y1 = FULL - 1;
        for (y = y0; y <= y1; y++) for (x = x0; x <= x1; x++) {
            float dx = x + 0.5f - px, dy = y + 0.5f - py, r = 1 - (dx * dx + dy * dy) / (4.2f * 4.2f), c;
            if (r <= 0) continue;
            r *= r;
            s_mass[y][x] += r;
            c = r * r;                          /* the colour of the nearest */
            c *= c;
            s_part[y][x] += c;
            s_red[y][x] += c * b->r;
            s_green[y][x] += c * b->g;
            s_blue[y][x] += c * b->b;
        }
    }
    for (y = 0; y < FULL; y++) for (x = 0; x < FULL; x++) {
        float v = (s_mass[y][x] - 1.0f) / 1.2f;
        s_round[y][x] = s_fine[y][x] = v < 0 ? 0 : v > 1 ? 1 : v;
    }
    blur(s_round, 3, 3);
    blur(s_fine, 2, 1);
    for (y = 0; y < TILE; y++) for (x = 0; x < TILE; x++, out += 4) {
        int u = x + EDGE, v = y + EDGE, i;
        float nx, ny, n, light, shade, shine, c[3];
        if (s_mass[v][u] <= 1.5f) { memset(out, 0, 4); continue; }
        /* As if it was as thick as there is clay around it. */
        nx = -(s_round[v][u + 1] - s_round[v][u - 1]) * 8 - (s_fine[v][u + 1] - s_fine[v][u - 1]) * 0.8f;
        ny = -(s_round[v + 1][u] - s_round[v - 1][u]) * 8 - (s_fine[v + 1][u] - s_fine[v - 1][u]) * 0.8f;
        n = 1 / root(nx * nx + ny * ny + 1);
        light = (-0.4f * nx - 0.7f * ny + 0.6f) * n;
        shade = (0.38f + 0.72f * (light > 0 ? light : 0)) * 1.25f / (s_part[v][u] + 1e-9f);
        shine = light > 0.93f ? (light - 0.93f) * 640 : 0;
        c[0] = s_red[v][u]; c[1] = s_green[v][u]; c[2] = s_blue[v][u];
        for (i = 0; i < 3; i++) {
            float w = c[i] * shade + shine;
            out[i] = w > 255 ? 255 : (unsigned char)w;
        }
        out[3] = 255;
    }
    t->picture.changed = 1;
}

void clay_sim_draw(int left, int top, int right, int bottom) {
    int l = left / TILE, t = top / TILE, r = right / TILE, b = bottom / TILE, x, y, n, w, i, j;
    if (!s_count || !s_tiles) return;
    if (l < 0) l = 0;
    if (t < 0) t = 0;
    if (r >= s_tw) r = s_tw - 1;
    if (b >= s_th) b = s_th - 1;
    w = r - l + 1;
    if (w <= 0 || b < t || w * (b - t + 1) > 8192) return;
    /* Which particles each picture needs. */
    memset(s_first, -1, w * (b - t + 1) * sizeof(int));
    s_nexts = 0;
    for (n = 0; n < s_count; n++) {
        const Bit *p = &s_bits[n];
        int x0 = ((int)p->x - EDGE) / TILE, x1 = ((int)p->x + EDGE) / TILE, y0 = ((int)p->y - EDGE) / TILE, y1 = ((int)p->y + EDGE) / TILE;
        if (x1 < l || x0 > r || y1 < t || y0 > b) continue;
        for (y = y0 < t ? t : y0; y <= y1 && y <= b; y++) for (x = x0 < l ? l : x0; x <= x1 && x <= r; x++) {
            int at = (y - t) * w + x - l;
            s_who[s_nexts] = n;
            s_next[s_nexts] = s_first[at];
            s_first[at] = s_nexts++;
        }
    }
    for (y = t; y <= b; y++) for (x = l; x <= r; x++) {
        int number = (y - t) * w + x - l;
        Tile *tile = s_tiles[y * s_tw + x];
        unsigned moved = 0;
        if (s_first[number] < 0) continue;
        if (!tile) {
            tile = s_tiles[y * s_tw + x] = calloc(1, sizeof(Tile));
            tile->picture.w = tile->picture.h = TILE;
            tile->picture.rgba = malloc(TILE * TILE * 4);
        }
        /* Only again if something moved. */
        for (j = (y * TILE - EDGE) / BLOCK; j <= ((y + 1) * TILE + EDGE) / BLOCK; j++)
            for (i = (x * TILE - EDGE) / BLOCK; i <= ((x + 1) * TILE + EDGE) / BLOCK; i++)
                if (i >= 0 && j >= 0 && i < s_bw && j < s_bh && s_blocks[j * s_bw + i].moved > moved) moved = s_blocks[j * s_bw + i].moved;
        if (!tile->made || moved >= tile->made) {
            paint(tile, number, x * TILE, y * TILE);
            tile->made = s_frame + 1;
        }
        clay_show(&tile->picture, x * TILE, y * TILE);
    }
}
