/* =============================================================================
 * smooth.c  --  where everything was one step of the game ago (see smooth.h)
 * ========================================================================== */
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
#define BEND        24              /* a point further off than this from the rest */

typedef struct {
    void *drawable;
    int   x, y;
    int   first;                    /* its packets: a list through Packet.next */
    int   count;
    int   dx, dy;                   /* from here to where it was; 0, 0 = stay */
    int   known;                    /* it was there a step ago, and near */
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

static Step   s_steps[2];
static Step  *s_now = &s_steps[0], *s_before = &s_steps[1];
static short  s_hash[HASH_SIZE];    /* packet address -> its number + 1, for s_now */
static Anchor s_anchors[MAX_OWNERS * 2];
static int    s_anchorCount;
static int    s_owner = -1;
static int    s_open, s_usable;

int port_smooth_forced(void) {
    static int n = -1;
    if (n < 0) {
        const char *env = getenv("PORT_SMOOTH");
        n = env ? atoi(env) : 0;
        if (n < 0) n = 0;
    }
    return n;
}

int port_smooth_on(void) {
    if (port_smooth_forced()) return 1;
#if defined(PORT_HAVE_SDL2)
    return g_host_options.smooth && !host_options_scripted();
#else
    return 0;
#endif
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
    s_open = s_usable = 0;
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

void port_smooth_forget(void *drawable) {
    int s, i;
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

void port_smooth_ready(void) {
    int i, j;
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
        if (fixed) continue;
        port_view_layer_size(o->drawable, &stepX, &stepY);
        o->dx = nearest(was->x - o->x, stepX);
        o->dy = nearest(was->y - o->y, stepY);
        if (far_off(o->dx, 0, JUMP) || far_off(o->dy, 0, JUMP)) {
            o->dx = o->dy = 0;
            continue;
        }
        o->known = 1;
        /* Both lists run from the last packet to the first. */
        for (p = o->first, q = was->first; p >= 0; p = s_now->packets[p].next) {
            while (q >= 0 && s_before->packets[q].order > s_now->packets[p].order) q = s_before->packets[q].next;
            if (q < 0) break;
            if (s_now->packets[p].points && s_before->packets[q].order == s_now->packets[p].order) {
                match_points(&s_now->packets[p], &s_before->packets[q], o);
            }
        }
    }
    s_usable = 1;
}

int port_smooth_usable(void) { return s_usable; }

int port_smooth_move(void *packet, float back, SmoothMove *out) {
    int n = find_packet(packet), i;
    const Packet *p;
    const Owner *o;
    if (n < 0) return 0;
    memset(out, 0, sizeof(*out));
    p = &s_now->packets[n];
    if (p->owner < 0) return 1;
    o = &s_now->owners[p->owner];
    if (!o->known) return 1;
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
