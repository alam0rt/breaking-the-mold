/* phantom_draw.c  --  draws Klaymen, and what marks a message, as white phantoms: pale, seen through, with
 * light around them. And the slab of clay with a message, as it is on the disc. */
#include <stdlib.h>
#include <string.h>

#include "Game/asset_ids.h"
#include "native_art.h"
#include "phantoms.h"
#include "port_hal.h"
#include "title.h"
#include "view.h"

#if defined(PORT_HAVE_SDL2)
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>

enum { PICTURES = 1024, GLOW = 7 };         /* how far the light goes, in his pixels */
typedef struct Picture { unsigned sprite; int frame, white, w, h, left, top; GLuint tex; } Picture;
static Picture s_pictures[PICTURES];

/* What a message is made of is not in every level, and the cursor in none. So these come from the disc,
 * from the first place that has them, and are kept. */
static const unsigned char *own_file(unsigned id) {
    static struct { unsigned id; int tried; U8 *file; } k[] = { { PHANTOM_CURSOR }, { PHANTOM_BOX }, { PHANTOM_MARK } };
    const U8 *disc = art_disc_header();
    int i, level, stage;
    for (i = 0; i < 3 && k[i].id != id; i++) { }
    if (i == 3) return 0;
    if (!k[i].tried && disc) {
        k[i].tried = 1;
        for (level = 0; level < LEVEL_COUNT && !k[i].file; level++) {
            const U8 *l = disc + level * LEVEL_BYTES;
            /* Klaymen's are with the level, the others with its stages. */
            if (id == PHANTOM_MARK) {
                if (get16(l) && get16(l + 2)) k[i].file = art_copy_sprite(get16(l), get16(l + 2), id, id);
                continue;
            }
            for (stage = 0; stage < 7 && !k[i].file; stage++) {
                unsigned from = get16(l + LEVEL_MAP_SECTOR + 2 * stage), count = get16(l + LEVEL_MAP_SECTORS + 2 * stage);
                if (from && count) k[i].file = art_copy_sprite(from, count, id, id);
            }
            if (id == PHANTOM_CURSOR) break;        /* the menu has it or nothing does */
        }
    }
    return k[i].file;
}

/* The light: his outline, blurred. Three passes each way with a box come close to a round one. */
static void blur(float *a, float *b, int w, int h) {
    int pass, x, y, i;
    for (pass = 0; pass < 6; pass++) {
        int across = pass & 1, r = GLOW / 3;
        for (y = 0; y < h; y++) for (x = 0; x < w; x++) {
            float sum = 0;
            for (i = -r; i <= r; i++) {
                int u = across ? x + i : x, v = across ? y : y + i;
                if (u >= 0 && u < w && v >= 0 && v < h) sum += a[v * w + u];
            }
            b[y * w + x] = sum / (2 * r + 1);
        }
        memcpy(a, b, (size_t)w * h * sizeof(*a));
    }
}
static unsigned char *whitened(const unsigned char *px, int w, int h) {
    int W = w + 2 * GLOW, H = h + 2 * GLOW, x, y, most = 1;
    unsigned char *out = calloc((size_t)W * H, 4);
    float *light = calloc((size_t)W * H, sizeof(float)), *other = calloc((size_t)W * H, sizeof(float));
    if (!out || !light || !other) {
        free(out);
        out = 0;
    } else {
#define INK(x, y) ((x) >= 0 && (y) >= 0 && (x) < w && (y) < h && px[((y) * w + (x)) * 4 + 3])
#define GREY(p) ((p)[0] * 3 + (p)[1] * 6 + (p)[2])
        for (y = 0; y < h; y++) for (x = 0; x < w; x++) if (INK(x, y)) {
            const unsigned char *p = px + (y * w + x) * 4;
            light[(y + GLOW) * W + x + GLOW] = 1;
            if (GREY(p) > most) most = GREY(p);
        }
        blur(light, other, W, H);
        for (y = 0; y < H; y++) for (x = 0; x < W; x++) {
            int u = x - GLOW, v = y - GLOW;
            unsigned char *o = out + (y * W + x) * 4;
            float a = light[y * W + x] * 0.8f, grey = 0;
            if (INK(u, v)) {
                int rim = !INK(u - 1, v) || !INK(u + 1, v) || !INK(u, v - 1) || !INK(u, v + 1);
                grey = (float)GREY(px + (v * w + u) * 4) / most;
                a = rim ? 0.95f : 0.35f + 0.55f * grey;     /* the dark parts are seen through most */
                if (rim) grey = 1;
            }
            o[0] = (unsigned char)(205 + 50 * grey);
            o[1] = (unsigned char)(225 + 30 * grey);
            o[2] = 255;
            o[3] = (unsigned char)(255 * a);
        }
    }
    free(light);
    free(other);
    return out;
}

/* A pool and a few drops beside it, in perspective on the ground, with a faint red light around them. */
static unsigned char *stain(int shape, int *w, int *h, int *left, int *top) {
    enum { W = 52, H = 17, MIDDLE = 11, SQUASH = 4, BLOBS = 6 };
    static const signed char k[STAIN_SHAPES][BLOBS][3] = {      /* from the middle: x, y, how large */
        { { 0, 0, 11 }, { 9, 0, 6 }, { -10, 1, 5 }, { 18, -1, 2 }, { -19, 0, 2 }, { -15, -2, 1 } },
        { { -3, 0, 10 }, { 7, 1, 8 }, { -13, -1, 4 }, { -20, 1, 2 }, { 17, -1, 3 }, { 21, 1, 1 } },
        { { 2, 0, 12 }, { -9, -1, 5 }, { -17, 1, 3 }, { 14, 1, 4 }, { 20, -1, 1 }, { -21, -1, 1 } },
        { { -6, 0, 8 }, { 5, 0, 9 }, { 14, -1, 4 }, { -15, 1, 4 }, { 21, 0, 2 }, { -21, 0, 1 } },
    };
    unsigned char *px = shape >= 0 && shape < STAIN_SHAPES ? calloc(W * H, 4) : 0;
    int x, y, i;
    if (!px) return 0;
    for (y = 0; y < H; y++) for (x = 0; x < W; x++) {
        unsigned char *p = px + (y * W + x) * 4;
        float in = 0, over = 0;
        for (i = 0; i < BLOBS; i++) {
            float dx = (float)(x - W / 2 - k[shape][i][0]), dy = (float)((y - MIDDLE - k[shape][i][1]) * SQUASH), r = k[shape][i][2];
            in += r * r / (dx * dx + dy * dy + 1);
            dy -= SQUASH;                   /* the same, a line higher: is the edge above it? */
            over += r * r / (dx * dx + dy * dy + 1);
        }
        if (in >= 1) {
            int wet = over < 1 && (x + shape) % 5 < 3;
            p[0] = wet ? 214 : in > 3 ? 96 : 138;
            p[1] = wet ? 52 : 4;
            p[2] = wet ? 44 : 8;
            p[3] = 235;
        } else {
            p[0] = 255;
            p[1] = p[2] = 24;
            p[3] = (unsigned char)(in > 0.12f ? (in - 0.12f) * 105 : 0);
        }
    }
    *w = W;
    *h = H;
    *left = -W / 2;
    *top = -MIDDLE;
    return px;
}

static const Picture *picture_of(unsigned sprite, int frame, int white) {
    unsigned at = (sprite ^ sprite >> 13 ^ (unsigned)frame * 31) % PICTURES, n;
    const unsigned char *file = 0;
    unsigned char *px;
    Picture *p = 0;
    for (n = 0; n < PICTURES; n++) {
        p = &s_pictures[(at + n) % PICTURES];
        if (!p->sprite || (p->sprite == sprite && p->frame == frame && p->white == white)) break;
    }
    if (n == PICTURES) return 0;
    if (p->sprite) return p;
    /* All of them say 0 to what is not there: a friend's file may name anything. */
    if (sprite == PHANTOM_STAIN) px = stain(frame, &p->w, &p->h, &p->left, &p->top);
    else {
        if (!(file = own_file(sprite))) file = replay_sprite(sprite);
        px = file ? port_art_picture(file, frame, &p->w, &p->h, &p->left, &p->top) : 0;
    }
    if (!px) return 0;
    if (white) {
        unsigned char *w = whitened(px, p->w, p->h);
        free(px);
        if (!(px = w)) return 0;
        p->w += 2 * GLOW;
        p->h += 2 * GLOW;
        p->left -= GLOW;
        p->top -= GLOW;
    }
    glGenTextures(1, &p->tex);
    glBindTexture(GL_TEXTURE_2D, p->tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, p->w, p->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    free(px);
    p->sprite = sprite;
    p->frame = frame;
    p->white = white;
    return p;
}

int phantom_frame(unsigned sprite, unsigned clock) {
    const unsigned char *file = own_file(sprite), *frames;
    unsigned all = 0, i, n;
    if (!file) return 0;
    n = get16(file + 16);
    frames = file + get16(file + 2);
    for (i = 0; i < n; i++) all += get16(frames + 36 * i + 4);
    if (!all) return 0;
    for (clock %= all, i = 0; i + 1 < n && clock >= get16(frames + 36 * i + 4); i++) clock -= get16(frames + 36 * i + 4);
    return (int)i;
}

void phantom_put(unsigned sprite, int frame, int white, int flip, double x, double y, double unit, float strength) {
    int mirror = flip & 1, over = flip >> 1 & 1;
    const Picture *p = picture_of(sprite, frame, white);
    double x1, y1;
    if (!p) return;
    x += (mirror ? -p->left - p->w : p->left) * unit;
    y += (over ? -p->top - p->h : p->top) * unit;
    x1 = x + p->w * unit;
    y1 = y + p->h * unit;
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, p->tex);
    glColor4f(1, 1, 1, strength > 1 ? 1 : strength);
    glBegin(GL_QUADS);
    glTexCoord2i(mirror, over); glVertex2d(x, y);
    glTexCoord2i(!mirror, over); glVertex2d(x1, y);
    glTexCoord2i(!mirror, !over); glVertex2d(x1, y1);
    glTexCoord2i(mirror, !over); glVertex2d(x, y1);
    glEnd();
}

int phantom_place(double x, double y, PhantomPlace *to) {
    int w, h, viewX, viewY, viewW, viewH, camX, camY;
    if (!port_gpu_view(&viewX, &viewY, &viewW, &viewH) || !port_gpu_direct_begin(&w, &h)) return 0;
    port_gpu_direct_end();
    to->unit = (double)viewW / (VIEW_W + 2 * g_viewMargin);
    replay_camera(&camX, &camY);
    to->x = viewX + (x - camX + g_viewMargin) * to->unit;
    to->y = viewY + (y - camY + g_viewMarginY) * to->unit;
    to->left = viewX;
    to->top = viewY;
    to->right = viewX + viewW;
    to->bottom = viewY + viewH;
    return 1;
}
static void draw_at(const ReplayLook *look, float strength, int stained) {
    int w, h;
    PhantomPlace at;
    if (!look->sprite || (look->sprite == PHANTOM_STAIN) != stained || strength <= 0 || !phantom_place(look->x, look->y, &at) || !port_gpu_direct_begin(&w, &h)) return;
    glEnable(GL_SCISSOR_TEST);
    glScissor((int)at.left, h - (int)at.bottom, (int)(at.right - at.left), (int)(at.bottom - at.top));
    phantom_put(look->sprite, look->frame, !stained, look->flip, at.x, at.y, at.unit * look->scale / 65536.0, strength);
    port_gpu_direct_end();
}
/* A friend's file cannot ask for a stain as his picture, so the two are apart. */
void phantom_draw(const ReplayLook *look, float strength) { draw_at(look, strength, 0); }
void stain_draw(int x, int y, int shape, float strength) {
    ReplayLook l = { .x = (short)x, .y = (short)y, .sprite = PHANTOM_STAIN, .frame = shape, .scale = 0x10000 };
    draw_at(&l, strength, 1);
}
#else
void stain_draw(int x, int y, int shape, float strength) { (void)x; (void)y; (void)shape; (void)strength; }
int  phantom_frame(unsigned sprite, unsigned clock) { (void)sprite; (void)clock; return 0; }
void phantom_put(unsigned sprite, int frame, int white, int flip, double x, double y, double unit, float strength) {
    (void)sprite; (void)frame; (void)white; (void)flip; (void)x; (void)y; (void)unit; (void)strength;
}
int  phantom_place(double x, double y, PhantomPlace *to) { (void)x; (void)y; (void)to; return 0; }
void phantom_draw(const ReplayLook *look, float strength) { (void)look; (void)strength; }
#endif
