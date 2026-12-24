/* title_art.c  --  the title menu's letters and logo, cut from the disc. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "game_files.h"
#include "native_art.h"
#include "title.h"

/* Tight cuts from SKULLMONKEY BRAND HOT DOG FACTORY and the counters
 * underneath. The last number is the width at the menu's cap height. */
static const struct { char c; Box box; int width; } k_pen[] = {
    { 'A', { 125, 18, 135, 31 }, 9 }, { 'B', { 183, 2, 193, 15 }, 9 },
    { 'C', { 135, 20, 143, 30 }, 8 }, { 'D', { 81, 18, 91, 31 }, 9 },
    { 'E', { 236, 18, 244, 30 }, 8 }, { 'F', { 116, 17, 126, 31 }, 8 },
    { 'G', { 99, 18, 109, 32 }, 9 },  { 'H', { 48, 18, 57, 31 }, 9 },
    { 'I', { 37, 79, 39, 89 }, 2 },   { 'K', { 85, 5, 93, 16 }, 8 },
    { 'L', { 102, 5, 110, 16 }, 8 },  { 'M', { 120, 3, 131, 15 }, 11 },
    { 'N', { 140, 4, 149, 13 }, 9 },  { 'O', { 198, 18, 205, 29 }, 8 },
    { 'P', { 219, 17, 227, 29 }, 8 }, { 'R', { 162, 19, 173, 30 }, 10 },
    { 'S', { 74, 5, 84, 17 }, 10 },   { 'T', { 143, 19, 152, 30 }, 9 },
    { 'U', { 235, 119, 242, 128 }, 8 }, { 'V', { 40, 79, 48, 89 }, 8 },
    { 'Y', { 173, 18, 182, 32 }, 9 },
};

enum { CAP = 12, WIDEST = 11, DIGIT = 8 };
static struct { int w; U8 ink[WIDEST * TITLE_LETTER_H]; } s_letters['Z' + 1];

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

/* Scale the whole stroke to the same cap line, not by the size of the
 * surrounding tile. Only the tail of Q goes below the baseline. */
static void keep_letter(int c, const Image *from, Box box, int width) {
    U8 pixels[WIDEST * (CAP + 1) * 4];
    int height = CAP + (c == 'Q'), digit = c >= '0' && c <= '9';
    int w = digit ? DIGIT : width, left = (w - width) / 2, x, y;
    /* Z is the N turned clockwise. Scale before turning it. */
    Image scaled = { c == 'Z' ? height : width, c == 'Z' ? width : height, pixels };
    if (box.r <= box.l || box.b <= box.t || !from->px) return;
    memset(pixels, 0, sizeof(pixels));
    art_paste(&scaled, 0, 0, from, box, (double)scaled.w / (box.r - box.l), (double)scaled.h / (box.b - box.t));
    for (y = 0; y < height; y++) for (x = 0; x < width; x++) {
        int ink = c == 'Z' ? at(&scaled, y, width - 1 - x)[0] : at(&scaled, x, y)[0];
        /* In FACTORY the F and A share a corner and the T overhangs both neighbours. */
        if (c == 'F' && x >= 5 && y >= 6) continue;
        if (c == 'A' && !x && !y) continue;
        if (c == 'T' && y >= 3 && (x < 2 || x >= 7)) continue;
        /* Suppress the faint fringe but keep the pen's soft edges. */
        if (ink <= 32) continue;
        ink = (ink - 32) * 3 / 2;
        s_letters[c].ink[(TITLE_LINE - CAP + y) * w + left + x] = ink > 255 ? 255 : (U8)ink;
        s_letters[c].w = w;
    }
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
    enum { RESULT_DIGITS = (int)0xE4AC9451, QUIT = (int)0x68C0F413, FIRST_LEVEL = 1, HOT_DOG = 4 };
    const U8 *header = art_disc_header(), *level, *entry;
    U8 *file;
    Image page;
    int i, x, y;

    if (!header) return;
    entry = header + HEADER_RESULTS + HOT_DOG * 4;
    file = art_read_sectors(get16(entry), get16(entry + 2));
    if (!file) return;
    page = art_draw_layer(file, file, 4);
    free(file);
    /* The French and German pages are 288 pixels wide, with different words. */
    if (page.w != 320) {
        art_drop_image(&page);
        return;
    }
    for (i = 0; i < (int)(sizeof(k_pen) / sizeof(k_pen[0])); i++) {
        keep_letter(k_pen[i].c, &page, k_pen[i].box, k_pen[i].width);
        if (k_pen[i].c == 'N') keep_letter('Z', &page, k_pen[i].box, 9);
    }
    art_drop_image(&page);
    keep_letter('J', art_menu_layer(4, 2), (Box){ 193, 109, 200, 119 }, 7);   /* ADJUST */
    keep_letter('W', art_menu_layer(2, 2), (Box){ 120, 169, 132, 184 }, 11);  /* PASSWORD */
    keep_letter('X', art_menu_layer(3, 2), (Box){ 58, 66, 64, 79 }, 7);       /* PHOENIX */
    art_drop_layers();
    file = art_copy_sprite(get16(header + HEADER_RESULTS), get16(header + HEADER_RESULTS + 2), RESULT_DIGITS, 0);
    for (i = 0; file && i < 10; i++) {
        Image digit = sprite_picture(file, i, &x, &y);
        keep_letter('0' + i, &digit, dark_box(&digit, 60), i == 1 ? 5 : i == 4 ? 8 : 7);
        art_drop_image(&digit);
    }
    free(file);
    /* The only Q is that of QUIT in the pause menu, which every level has. */
    level = header + FIRST_LEVEL * LEVEL_BYTES;
    file = art_copy_sprite(get16(level), get16(level + 2), QUIT, 0);
    if (file) {
        Image quit = sprite_picture(file, 0, &x, &y);
        keep_letter('Q', &quit, (Box){ 0, 1, 9, quit.h }, 9);
        art_drop_image(&quit);
        free(file);
    }
}

const unsigned char *port_art_letter(int c, int *w) {
    static int made;
    if (!made) {
        made = 1;
        make_letters();
    }
    if (c < 0 || c > 'Z' || !s_letters[c].w) return NULL;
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
