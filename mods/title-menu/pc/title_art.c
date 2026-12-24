/* title_art.c  --  the title menu's letters and logo, cut from the disc. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "game_files.h"
#include "native_art.h"
#include "title.h"

/* All of the alphabet is somewhere on the menu's and the results' pages, except Z
 * (make_z).
 * stage 0: the results page after the world-th one. */
typedef struct PenLetter { char c; signed char stage, layer; unsigned char world; Box box; double scale; } PenLetter;
static const PenLetter k_pen[] = {
    { 'A', 0, 4, 4, { 126, 18, 135, 33 }, 1 }, { 'B', 0, 4, 4, { 183, 1, 194, 16 }, 1 },
    { 'C', 0, 4, 4, { 135, 18, 143, 33 }, 1 }, { 'D', 0, 4, 4, { 81, 18, 91, 33 }, 1 },
    { 'E', 0, 4, 4, { 236, 18, 244, 33 }, 1 }, { 'F', 0, 4, 4, { 117, 18, 126, 33 }, 1 },
    { 'G', 0, 4, 4, { 101, 18, 109, 33 }, 1 }, { 'H', 0, 4, 4, { 48, 18, 58, 33 }, 1 },
    { 'I', 4, 2, 0, { 226, 33, 228, 47 }, 1.15 }, { 'J', 4, 2, 0, { 193, 107, 200, 121 }, 1.15 },
    { 'K', 0, 4, 4, { 85, 1, 92, 16 }, 1 }, { 'L', 0, 4, 4, { 102, 1, 110, 16 }, 1 },
    { 'M', 0, 4, 4, { 120, 1, 130, 16 }, 1 }, { 'N', 0, 4, 4, { 140, 1, 149, 16 }, 1 },
    { 'O', 0, 4, 4, { 198, 18, 205, 33 }, 1 }, { 'P', 0, 4, 4, { 219, 18, 226, 33 }, 1 },
    { 'R', 0, 4, 4, { 162, 18, 173, 33 }, 1 }, { 'S', 0, 4, 4, { 74, 1, 84, 16 }, 1 },
    { 'T', 0, 4, 4, { 143, 18, 152, 33 }, 1 }, { 'U', 0, 4, 4, { 94, 1, 101, 16 }, 1 },
    { 'V', 0, 4, 0, { 39, 78, 47, 92 }, 1.25 }, { 'W', 2, 2, 0, { 120, 163, 132, 179 }, 0.92 },
    { 'X', 3, 2, 0, { 59, 65, 64, 79 }, 1.1 }, { 'Y', 0, 4, 4, { 173, 18, 183, 33 }, 1 },
};

static struct { int w; U8 *ink; } s_letters[128];

/* What is left of the letters beside it: small spots, most of them at the edge. */
static void clean_letter(Image *image) {
    enum { DARK = 45, MOST = 32 * 32 };
    static const int k_x[] = { 1, 1, 1, 0, 0, -1, -1, -1 }, k_y[] = { 1, 0, -1, 1, -1, 1, 0, -1 };
    int spot[MOST], stack[MOST], size[MOST + 1] = { 0 }, edge[MOST + 1] = { 0 }, spots = 0, biggest = 0, i, k, n;
    n = image->w * image->h;
    if (n > MOST) return;
    memset(spot, 0, sizeof(spot));
    for (i = 0; i < n; i++) {
        int top = 0;
        if (spot[i] || image->px[i * 4] <= DARK) continue;
        spot[i] = ++spots;
        stack[top++] = i;
        while (top) {
            int j = stack[--top], x = j % image->w, y = j / image->w;
            size[spots]++;
            if (x == 0 || x == image->w - 1) edge[spots] = 1;
            for (k = 0; k < 8; k++) {
                int to = (y + k_y[k]) * image->w + x + k_x[k];
                if (!inside(image, x + k_x[k], y + k_y[k]) || spot[to] || image->px[to * 4] <= DARK) continue;
                spot[to] = spots;
                stack[top++] = to;
            }
        }
        if (size[spots] > biggest) biggest = size[spots];
    }
    for (i = 0; i < n; i++) {
        int x = i % image->w, y = i / image->w, keep = 0;
        for (k = -1; k < 8 && !keep; k++) {
            int tx = k < 0 ? x : x + k_x[k], ty = k < 0 ? y : y + k_y[k], s;
            if (!inside(image, tx, ty)) continue;
            s = spot[ty * image->w + tx];
            keep = s && size[s] >= 4 && !(edge[s] && size[s] * 100 < biggest * 35);
        }
        if (!keep) memset(image->px + i * 4, 0, 3);
    }
}

/* The box in which anything is darker than `dark`. */
static Box dark_box(const Image *image, int dark) {
    Box b = { image->w, image->h, 0, 0 };
    int x, y;
    for (y = 0; y < image->h; y++) for (x = 0; x < image->w; x++) {
        if (at(image, x, y)[0] <= dark) continue;
        if (x < b.l) b.l = x;
        if (y < b.t) b.t = y;
        if (x >= b.r) b.r = x + 1;
        if (y >= b.b) b.b = y + 1;
    }
    return b;
}

/* Keeps a letter, standing on the line. */
static void keep_letter(int c, const Image *from, Box box, double scale) {
    Image cut = art_new_image(box.r - box.l, box.b - box.t), sized;
    Box dark;
    int x, y, w, h;
    for (y = 0; y < cut.h; y++) for (x = 0; x < cut.w; x++) {
        const U8 *p;
        at(&cut, x, y)[3] = 255;
        if (!inside(from, box.l + x, box.t + y)) continue;
        p = at(from, box.l + x, box.t + y);
        if (p[3] && p[0] >= 14) memset(at(&cut, x, y), p[0], 3);
    }
    clean_letter(&cut);
    dark = dark_box(&cut, 60);
    if (dark.r > dark.l) {
        w = (int)((dark.r - dark.l) * scale + 0.5);
        h = (int)((dark.b - dark.t) * scale + 0.5);
        sized = art_new_image(w, h);
        art_paste(&sized, 0, 0, &cut, dark, scale, scale);
        s_letters[c].ink = calloc((size_t)w * TITLE_LETTER_H, 1);
        s_letters[c].w = w;
        for (y = 0; s_letters[c].ink && y < h; y++) for (x = 0; x < w; x++) {
            int ty = TITLE_LINE - h + y;
            if (ty >= 0) s_letters[c].ink[ty * w + x] = at(&sized, x, y)[0];
        }
        art_drop_image(&sized);
    }
    art_drop_image(&cut);
}

/* One picture of a sprite file, and where its corner is from the sprite's own place. */
static Image sprite_picture(const U8 *file, int number, int *left, int *top) {
    const U8 *frame = file + get16(file + 2) + number * 36, *runs, *pixels, *palette;
    Image image = art_new_image(get16(frame + 10), get16(frame + 12));
    int x = 0, y = 0, n;
    *left = (short)get16(frame + 6);
    *top = (short)get16(frame + 8);
    runs = file + get32(file + 4) + get32(frame + 32);
    pixels = runs + 2 + 2 * get16(runs);
    palette = file + get32(file + 8);
    for (n = 0; n < get16(runs); n++) {
        unsigned run = get16(runs + 2 + 2 * n), k;
        if (run & 0x8000) { x = 0; y++; }
        x += run >> 8 & 127;
        for (k = 0; k < (run & 255); k++, x++, pixels++) {
            int colour = get16(palette + *pixels * 2);
            U8 *q;
            if (!inside(&image, x, y) || !*pixels || !colour) continue;
            q = at(&image, x, y);
            q[0] = (U8)((colour & 31) * 255 / 31);
            q[1] = (U8)((colour >> 5 & 31) * 255 / 31);
            q[2] = (U8)((colour >> 10 & 31) * 255 / 31);
            q[3] = 255;
        }
    }
    return image;
}

static void make_letters(void) {
    enum { RESULT_DIGITS = (int)0xE4AC9451, QUIT = (int)0x68C0F413, FIRST_LEVEL = 1 };
    const U8 *header = art_disc_header(), *level;
    Image page[2] = { { 0, 0, NULL }, { 0, 0, NULL } };
    static const int k_world[2] = { 0, 4 };
    U8 *file;
    int i, x, y;

    if (!header) return;
    for (i = 0; i < 2; i++) {
        const U8 *entry = header + HEADER_RESULTS + k_world[i] * 4;
        U8 *block = art_read_sectors(get16(entry), get16(entry + 2));
        if (block) page[i] = art_draw_layer(block, block, 4);
        free(block);
    }
    for (i = 0; i < (int)(sizeof(k_pen) / sizeof(k_pen[0])); i++) {
        const PenLetter *l = &k_pen[i];
        keep_letter(l->c, l->stage ? art_menu_layer(l->stage, l->layer) : &page[l->world == k_world[1]], l->box, l->scale);
    }
    art_drop_layers();
    art_drop_image(&page[0]);
    art_drop_image(&page[1]);
    file = art_copy_sprite(get16(header + HEADER_RESULTS), get16(header + HEADER_RESULTS + 2), RESULT_DIGITS, 0);
    for (i = 0; file && i < 10; i++) {
        Image digit = sprite_picture(file, i, &x, &y);
        keep_letter('0' + i, &digit, (Box){ 0, 0, digit.w, digit.h }, 1);
        art_drop_image(&digit);
    }
    free(file);
    /* The only Q is that of QUIT in the pause menu, which every level has. */
    level = header + FIRST_LEVEL * LEVEL_BYTES;
    file = art_copy_sprite(get16(level), get16(level + 2), QUIT, 0);
    if (file) {
        Image quit = sprite_picture(file, 0, &x, &y);
        keep_letter('Q', &quit, (Box){ 0, 0, 9, quit.h }, 1);
        art_drop_image(&quit);
        free(file);
    }
}

/* An N on its side. */
static void make_z(void) {
    enum { WIDTH = 9, HEIGHT = 13 };
    Image n = art_new_image(TITLE_LINE, s_letters['N'].w);
    Box dark;
    int x, y;
    for (y = 0; y < n.h; y++) for (x = 0; x < n.w; x++) {
        memset(at(&n, x, y), s_letters['N'].ink[(TITLE_LINE - 1 - x) * n.h + y], 3);
        at(&n, x, y)[3] = 255;
    }
    dark = dark_box(&n, 60);
    if (dark.r > dark.l) {
        Image z = art_new_image(WIDTH, HEIGHT);
        art_paste(&z, 0, 0, &n, dark, (double)WIDTH / (dark.r - dark.l), (double)HEIGHT / (dark.b - dark.t));
        keep_letter('Z', &z, (Box){ 0, 0, WIDTH, HEIGHT }, 1);
        art_drop_image(&z);
    }
    art_drop_image(&n);
}

const unsigned char *port_art_letter(int c, int *w) {
    static int made;
    if (!made) {
        made = 1;
        make_letters();
        if (s_letters['N'].ink) make_z();
    }
    if (c < 0 || c >= 128 || !s_letters[c].ink) return NULL;
    *w = s_letters[c].w;
    return s_letters[c].ink;
}

/* The font that the game's debug menu prints with (FntLoad): 16 letters in a row, 8x8, four
 * bits to a point, after a palette of 512 bytes. It is part of the program itself, so with GAME.BLB
 * alone, or a disc whose program is another one, the port's own letters stand in. */
static int has_debug_font(const U8 *pixels) {
    enum { BYTES = 2048 };
    static int has = -1;
    if (has < 0) {
        unsigned sum = 0;
        int i;
        for (i = 0; i < BYTES; i++) sum = sum * 31 + pixels[i];
        has = sum == 0x73FC9674u;
    }
    return has;
}

const unsigned char *port_art_debug_letter(int c) {
    enum { FONT = 0x8009F630, ACROSS = 16 };
    static unsigned char ink[64];
    const U8 *pixels = (const U8 *)(uintptr_t)FONT + 512;
    int x, y;
    if (c <= ' ' || c >= 96) return NULL;
    if (!has_debug_font(pixels)) {
        const unsigned char *plain = port_plain_letter(c);
        for (y = 0; y < 64; y++) ink[y] = plain[y / 8] >> (7 - y % 8) & 1 ? 255 : 0;
        return ink;
    }
    c -= ' ';
    for (y = 0; y < 8; y++) {
        const U8 *row = pixels + (c / ACROSS * 8 + y) * ACROSS * 4 + c % ACROSS * 4;
        for (x = 0; x < 8; x++) ink[y * 8 + x] = (row[x / 2] >> (x & 1) * 4) & 15 ? 255 : 0;
    }
    return ink;
}

/* SKULLMONKEYS in clay, without the words on the same page, and with the skull that
 * is its O: a sprite, which the title page puts at 159, 168. */
unsigned char *port_art_logo(int *w, int *h) {
    enum { STAGE = 1, LETTERING = 4, BOTTOM = 64, LAYER_X = 48, LAYER_Y = 32, SKULL_X = 159, SKULL_Y = 168,
           LOGO_SKULL = 0x0005C699 };
    const Image *page = art_menu_layer(STAGE, LETTERING);
    const U8 *level = art_disc_header();
    Image logo;
    U8 *file;
    int left, top;
    if (!page->px) return NULL;
    logo = art_new_image(page->w, BOTTOM);
    art_paste(&logo, 0, 0, page, (Box){ 0, 0, page->w, BOTTOM }, 1, 1);
    art_drop_layers();
    file = art_copy_sprite(get16(level + LEVEL_MAP_SECTOR), get16(level + LEVEL_MAP_SECTORS), LOGO_SKULL, 0);
    if (file) {
        Image skull = sprite_picture(file, 0, &left, &top);
        art_paste(&logo, SKULL_X + left - LAYER_X, SKULL_Y + top - LAYER_Y, &skull, (Box){ 0, 0, skull.w, skull.h }, 1, 1);
        art_drop_image(&skull);
        free(file);
    }
    *w = logo.w;
    *h = logo.h;
    return logo.px;
}
