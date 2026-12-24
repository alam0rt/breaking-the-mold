/* =============================================================================
 * smooth.c  --  where everything was one step of the game ago (see smooth.h)
 * ========================================================================== */
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "port_hal.h"
#include "port_runtime.h"
#include "host_options.h"
#include "smooth.h"
#include "view.h"

#define MAX_OWNERS  4096
#define MAX_PACKETS 16384
#define HASH_SIZE   65536           /* a power of two, over twice MAX_PACKETS */
#define JUMP        40              /* pixels in a step: it did not move, it was put there */
#define PAST        3               /* steps that have to agree before a movement is carried on */
#define BEND        24              /* a point further off than this from the rest */

/* A layer that moves slower or faster than the camera is not where the game puts it:
 * the game cuts its place to whole pixels, and far layers stand still and then jump. */
typedef struct { int on; float rest, least, most; } Part;   /* what was cut off; not on: moves with the camera */

typedef struct {
    void *drawable;
    int   x, y;
    int   first;                    /* its packets: a list through Packet.next */
    int   count;
    int   dx, dy;                   /* from here to where it was; 0, 0 = stay */
    Part  partX, partY;
    float stepX, stepY;             /* a layer: from here to where it was, exactly */
    float layerX[PAST], layerY[PAST];
    int   known;                    /* it was there a step ago, and near */
    int   pastX[PAST], pastY[PAST]; /* dx, dy of the steps before */
    int   onX, onY;                 /* smooth_ahead: how far it is trusted to go on, as dx, dy */
} Owner;

typedef struct {
    unsigned char *at;
    int   owner, order, next;
    int   points;                   /* 0 = moves as a whole */
    short x[4], y[4];
    unsigned uv[4];
    short dx[4], dy[4];
    int   bends;
} Packet;

typedef struct {
    Owner    owners[MAX_OWNERS];
    Packet   packets[MAX_PACKETS];
    int      ownerCount, packetCount;
    unsigned frame;
} Step;

typedef struct { void *drawable; int x, y; } Anchor;

typedef struct { void *drawable; Part x, y; } Layer;
#define MAX_LAYERS 64
static Layer  s_layers[MAX_LAYERS];
static int    s_layerCount;

static Step   s_steps[2];
static Step  *s_now = &s_steps[0], *s_before = &s_steps[1];
static short  s_hash[HASH_SIZE];    /* packet address -> its number + 1, for s_now */
static Anchor s_anchors[MAX_OWNERS * 2];
static int    s_anchorCount;
static int    s_owner = -1;
static int    s_open, s_usable, s_placed;
static PlayerRoom s_player;
static int    s_player_known;
static int    s_camera_dx, s_camera_dy;

int port_smooth_forced(void) {
    static int n = -1;
    if (n < 0) {
        const char *env = getenv("PORT_SMOOTH");
        n = env ? atoi(env) : 0;
        if (n < 0) n = 0;
    }
    return n;
}

static unsigned hash(const void *p) {
    return ((unsigned)(uintptr_t)p * 2654435761u) >> 19;     /* 13 bits */
}

static int find_packet(const void *at) {
    unsigned h = hash(at);
    while (s_hash[h]) {
        if (s_now->packets[s_hash[h] - 1].at == at) return s_hash[h] - 1;
        h = (h + 1) & (HASH_SIZE - 1);
    }
    return -1;
}

/* ---- the game's side ----------------------------------------------------- */
void port_smooth_begin(void) {
    Step *old = s_before;
    s_open = s_usable = s_placed = 0;
    g_viewAround = port_smooth_on() ? 48 : 0;       /* more than JUMP, in whole tiles */
    if (!port_smooth_on()) return;
    s_before = s_now;
    s_now = old;
    s_now->ownerCount = s_now->packetCount = 0;
    s_now->frame = port_bios_vblank_count();
    memset(s_hash, 0, sizeof(s_hash));
    s_owner = -1;
    s_open = 1;
}

void port_smooth_owner(void *drawable) {
    Owner *o;
    const short *corner = (const short *)drawable;      /* drawX, drawY come first */
    int i;
    s_owner = -1;
    if (!drawable) {
        s_anchorCount = 0;
        return;
    }
    if (!s_open || s_now->ownerCount == MAX_OWNERS) return;
    s_owner = s_now->ownerCount++;
    o = &s_now->owners[s_owner];
    memset(o, 0, sizeof(*o));
    o->drawable = drawable;
    o->first = -1;
    o->x = corner[0];
    o->y = corner[1];
    for (i = 0; i < s_layerCount && port_smooth_layers(); i++) {
        if (s_layers[i].drawable != drawable) continue;
        o->partX = s_layers[i].x;
        o->partY = s_layers[i].y;
    }
    for (i = s_anchorCount - 1; i >= 0; i--) {
        if (s_anchors[i].drawable == drawable) {
            o->x = s_anchors[i].x;
            o->y = s_anchors[i].y;
            break;
        }
    }
}

void port_smooth_anchor(void *drawable, int x, int y) {
    Anchor *a;
    if (!port_smooth_on() || s_anchorCount == (int)(sizeof(s_anchors) / sizeof(s_anchors[0]))) return;
    a = &s_anchors[s_anchorCount++];
    a->drawable = drawable;
    a->x = (short)x;
    a->y = (short)y;
}

/* The pictures of the game cover the screen where the camera can go, but only at whole
 * pixels: some end just there. So the way of a layer begins and ends where the game's
 * does, and in between it goes evenly. */
static Part part_of(const LayerWay *w, int before) {
    Part p = { 0, 0, -JUMP, JUMP };
    int cam = w->cam < w->first ? w->first : w->cam > w->last ? w->last : w->cam;
    double k = w->scroll / 65536.0, at = w->cam * k, first = w->first * k, last = w->last * k, way = 0;
    p.on = w->scroll != 0x10000 || w->speed;
    if (!p.on) return p;
    if (!w->speed && w->last <= w->first) return p;
    if (!w->speed) {
        way = (floor(last) - floor(first)) / (w->last - w->first);
        at += floor(first) + (cam - w->first) * way - cam * k;
    }
    p.rest = (float)(at - floor(w->cam * k));
    if (!w->speed && cam == w->cam) {           /* no further than the ends */
        p.least = p.rest - (float)((cam - w->first) * way);
        p.most = p.rest + (float)((w->last - cam) * way);
    }
    if (!w->fromEnd) {                          /* the place is the camera's, turned round */
        float least = p.least;
        p.rest = -p.rest;
        p.least = -p.most;
        p.most = -least;
    }
    if (w->speed) p.rest -= ((before ? w->drift : w->drift - w->speed) & 7) / 8.0f;
    return p;
}

void port_smooth_layer(void *drawable, const LayerWay *x, const LayerWay *y, int before) {
    int i;
    for (i = 0; i < s_layerCount && s_layers[i].drawable != drawable; i++) ;
    if (i == MAX_LAYERS) return;
    if (i == s_layerCount) s_layerCount++;
    s_layers[i].drawable = drawable;
    s_layers[i].x = part_of(x, before);
    s_layers[i].y = part_of(y, before);
}

void port_smooth_forget(void *drawable) {
    int s, i;
    for (i = 0; i < s_layerCount; i++) {
        if (s_layers[i].drawable == drawable) s_layers[i--] = s_layers[--s_layerCount];
    }
    for (s = 0; s < 2; s++) {
        for (i = 0; i < s_steps[s].ownerCount; i++) {
            if (s_steps[s].owners[i].drawable == drawable) s_steps[s].owners[i].drawable = NULL;
        }
    }
}

void port_smooth_note(void *packet) {
    Packet *p;
    unsigned h;
    if (!s_open || s_now->packetCount == MAX_PACKETS || find_packet(packet) >= 0) return;
    p = &s_now->packets[s_now->packetCount];
    p->at = (unsigned char *)packet;
    p->owner = s_owner;
    p->points = p->bends = 0;
    p->order = p->next = -1;
    if (s_owner >= 0) {
        Owner *o = &s_now->owners[s_owner];
        p->order = o->count++;
        p->next = o->first;
        o->first = s_now->packetCount;
    }
    for (h = hash(packet); s_hash[h]; h = (h + 1) & (HASH_SIZE - 1)) ;
    s_hash[h] = (short)++s_now->packetCount;
}

void port_smooth_tag(void *packet) { port_smooth_note(packet); }

/* ---- the renderer's side ------------------------------------------------- */
static void read_points(Packet *p) {
    int i, n, at = 8, stride, uv = 0;
    switch (p->at[7] & 0xFC) {
    case 0x28: n = 4; stride = 4;  break;               /* F4 */
    case 0x2C: n = 4; stride = 8;  uv = 4; break;       /* FT4 */
    case 0x30: n = 3; stride = 8;  break;               /* G3 */
    case 0x38: n = 4; stride = 8;  break;               /* G4 */
    case 0x3C: n = 4; stride = 12; uv = 4; break;       /* GT4 */
    default: return;
    }
    p->points = n;
    for (i = 0; i < n; i++, at += stride) {
        p->x[i] = *(short *)(p->at + at);
        p->y[i] = *(short *)(p->at + at + 2);
        p->uv[i] = uv ? *(unsigned short *)(p->at + at + uv) : 0;
    }
}

static int far_off(int a, int b, int limit) {
    return a - b > limit || b - a > limit;
}

/* The nearest way round for a layer that repeats. */
static int nearest(int d, int size) {
    if (size <= 0) return d;
    d %= size;
    if (d > size / 2) d -= size;
    if (d < -size / 2) d += size;
    return d;
}

static void match_points(Packet *p, const Packet *old, const Owner *o) {
    int i, same = 1;
    if (p->points != old->points) return;
    for (i = 0; i < p->points; i++) {
        if (p->uv[i] != old->uv[i]) return;             /* another picture */
        p->dx[i] = (short)(old->x[i] - p->x[i]);
        p->dy[i] = (short)(old->y[i] - p->y[i]);
        if (far_off(p->dx[i], o->dx, BEND) || far_off(p->dy[i], o->dy, BEND)) return;
        if (p->dx[i] != p->dx[0] || p->dy[i] != p->dy[0]) same = 0;
    }
    p->bends = !same;
}

static void read_player(void) {
    PlayerRoom was = s_player;
    int before = s_player_known;
    s_player_known = 0;
    if (!port_smooth_player(&s_player)) return;
    s_player_known = 1;
    s_camera_dx = s_player.cameraX - was.cameraX;
    s_camera_dy = s_player.cameraY - was.cameraY;
    if (!before || far_off(s_camera_dx, 0, JUMP) || far_off(s_camera_dy, 0, JUMP)) s_camera_dx = s_camera_dy = 0;
}

static float at_most(float v, int least, int most) {
    return v < least ? least : v > most ? most : v;
}

/* What does not fit in front of him is given back: he does not go into a wall or the floor.
 * His way in the level is that on the screen and the camera's. */
static void keep_out(float on, const Owner *o, PacketMove *out) {
    float x = (s_camera_dx - o->onX) * on, y = (s_camera_dy - o->onY) * on;
    out->x += at_most(x, -s_player.left, s_player.right) - x;
    out->y += at_most(y, -SMOOTH_FAR, s_player.down) - y;
}

/* The least of the last steps, if all go the same way: what speeds up, slows down, turns or
 * creeps a pixel now and then is not carried on further than it goes. */
static int steady(int d, const int *past) {
    int i, least = d;
    for (i = 0; i < PAST; i++) {
        if ((d > 0) != (past[i] > 0) || !past[i]) return 0;
        if (d > 0 ? past[i] < least : past[i] > least) least = past[i];
    }
    return least == 1 || least == -1 ? 0 : least;
}

static float steady_part(float d, const float *past) {
    float least = d;
    int i;
    for (i = 0; i < PAST; i++) {
        if (d * past[i] <= 0) return 0;
        if (d > 0 ? past[i] < least : past[i] > least) least = past[i];
    }
    return least;
}

/* From the exact places of both steps. */
static void layer_step(Owner *o, const Owner *was) {
    int i;
    for (i = PAST - 1; i > 0; i--) {
        o->layerX[i] = was->layerX[i - 1];
        o->layerY[i] = was->layerY[i - 1];
    }
    o->layerX[0] = was->stepX;
    o->layerY[0] = was->stepY;
    if (o->partX.on) o->stepX = o->dx + was->partX.rest - o->partX.rest;
    if (o->partY.on) o->stepY = o->dy + was->partY.rest - o->partY.rest;
}

void port_smooth_ready(void) {
    int i, j;
    if (port_smooth_ahead()) read_player();
    else s_player_known = 0;
    s_usable = 0;
    if (!s_open) return;
    s_open = 0;
    s_owner = -1;
    for (i = 0; i < s_now->packetCount; i++) read_points(&s_now->packets[i]);
    if (s_now->frame - s_before->frame != 1) s_before->ownerCount = 0;
    for (i = 0; i < s_now->ownerCount; i++) {
        Owner *o = &s_now->owners[i], *was = NULL;
        int stepX, stepY, p, q, fixed = 0;
        for (j = 0; o->drawable && j < s_before->ownerCount && !was; j++) {
            /* Mostly in the same order as before. */
            Owner *c = &s_before->owners[(i + j) % s_before->ownerCount];
            if (c->drawable == o->drawable) was = c;
        }
        if (!was || !was->count) continue;      /* not there, or not to be seen */
        /* One that copies from the picture has to stay on what it copied. */
        for (p = o->first; p >= 0; p = s_now->packets[p].next) {
            if (s_now->packets[p].at[7] == 0xE3) fixed = 1;
        }
        if (fixed) {
            o->partX.on = o->partY.on = 0;
            continue;
        }
        port_view_layer_size(o->drawable, &stepX, &stepY);
        o->dx = nearest(was->x - o->x, stepX);
        o->dy = nearest(was->y - o->y, stepY);
        if (far_off(o->dx, 0, JUMP) || far_off(o->dy, 0, JUMP)) {
            o->dx = o->dy = 0;
            continue;
        }
        o->known = 1;
        layer_step(o, was);
        for (p = PAST - 1; p > 0; p--) {
            o->pastX[p] = was->pastX[p - 1];
            o->pastY[p] = was->pastY[p - 1];
        }
        o->pastX[0] = was->dx;
        o->pastY[0] = was->dy;
        o->onX = steady(o->dx, o->pastX);
        o->onY = steady(o->dy, o->pastY);
        /* Both lists run from the last packet to the first. */
        for (p = o->first, q = was->first; p >= 0; p = s_now->packets[p].next) {
            while (q >= 0 && s_before->packets[q].order > s_now->packets[p].order) q = s_before->packets[q].next;
            if (q < 0) break;
            if (s_now->packets[p].points && s_before->packets[q].order == s_now->packets[p].order) {
                match_points(&s_now->packets[p], &s_before->packets[q], o);
            }
        }
    }
    s_usable = s_placed = 1;
}

int port_smooth_usable(void) { return s_usable; }

/* Where a layer really is: `move` is what the whole pixels would do. */
static float place(const Part *p, float move, float step, const float *past, float back) {
    if (!p->on) return move;
    if (back < 0) return p->rest;
    move = p->rest + (port_smooth_ahead() ? steady_part(step, past) * (back - 1) : step * back);
    return move < p->least ? p->least : move > p->most ? p->most : move;
}

static int move_of(void *packet, float back, PacketMove *out);

/* PORT_LOG_LAYERS=1: where each layer is in each picture. */
static void log_layer(const Owner *o, float back, const PacketMove *m) {
    static int on = -1;
    int i;
    if (on < 0) on = getenv("PORT_LOG_LAYERS") != NULL;
    if (!on || back < 0) return;
    for (i = 0; i < s_layerCount; i++) {
        if (s_layers[i].drawable == o->drawable) {
            port_log("layer %d step %u back %.2f at %.3f %.3f", i, s_now->frame, back, o->x + m->x, o->y + m->y);
        }
    }
}

int port_smooth_move(void *packet, float back, PacketMove *out) {
    int n = s_placed ? find_packet(packet) : -1;
    const Owner *o;
    if (n < 0) return 0;
    if (back >= 0) move_of(packet, back, out);
    else memset(out, 0, sizeof(*out));
    if (s_now->packets[n].owner < 0) return 1;
    o = &s_now->owners[s_now->packets[n].owner];
    out->x = place(&o->partX, out->x, o->stepX, o->layerX, back);
    out->y = place(&o->partY, out->y, o->stepY, o->layerY, back);
    if (packet == s_now->packets[o->first].at) log_layer(o, back, out);
    return 1;
}

static int move_of(void *packet, float back, PacketMove *out) {
    int n = find_packet(packet), i;
    const Packet *p;
    const Owner *o;
    if (n < 0) return 0;
    memset(out, 0, sizeof(*out));
    p = &s_now->packets[n];
    if (p->owner < 0) return 1;
    o = &s_now->owners[p->owner];
    if (!o->known) return 1;
    if (port_smooth_ahead()) {                  /* on from here, in one piece */
        out->x = o->onX * (back - 1);
        out->y = o->onY * (back - 1);
        if (s_player_known && o->drawable == s_player.drawable) keep_out(1 - back, o, out);
        return 1;
    }
    out->x = o->dx * back;
    out->y = o->dy * back;
    if (p->bends) {
        out->points = p->points;
        for (i = 0; i < p->points; i++) {
            out->px[i] = p->dx[i] * back;
            out->py[i] = p->dy[i] * back;
        }
    }
    return 1;
}
