/*
 * More texture memory: a wider view has more sprites in it than the original's memory was
 * planned for, and so has a level that is not the original's. The game's own allocator goes
 * first and is unchanged; only what it refuses comes here, to the rows below the console's
 * 512. If no mod asks for it (memory.h) nothing does: the original leaves such a sprite out.
 *
 * A cell is 8 pixels by 16, as in the original. Rows 960 on are for palettes.
 */
#include "memory.h"
#include <string.h>

enum { TOP = 512, COLS = 128, ROWS = 28, PAL_TOP = TOP + ROWS * 16, PAL_ROWS = 1024 - PAL_TOP, PAL_COLS = 64 };

static unsigned char s_taken[ROWS][COLS];
static struct { unsigned char w, h; } s_at[ROWS][COLS];     /* the size, at the first cell of each picture */
static unsigned char s_palette[PAL_ROWS][PAL_COLS];         /* 16 colours each; the length is at the first */
static int s_now, s_most;

void port_more_reset(void) {
    memset(s_taken, 0, sizeof s_taken);
    memset(s_at, 0, sizeof s_at);
    memset(s_palette, 0, sizeof s_palette);
    s_now = s_most = 0;
}

static int is_free(int col, int row, int w, int h) {
    int i;
    for (i = 0; i < h; i++)
        if (memchr(s_taken[row + i] + col, 1, (size_t)w)) return 0;
    return 1;
}

int port_more_take(short *x, short *y, int w, int h, int depth) {
    int cols = (w + 7) / 8, rows = (h + 15) / 16, col, row, i;
    int reach = depth == 0 ? 8 : depth == 1 ? 16 : 32;      /* 256 pixels from the start of the page */
    if (!evil_more_memory() || cols < 1 || rows < 1 || cols > reach || rows > 16) return 0;
    for (row = 0; row + rows <= ROWS; row++) {
        if (row % 16 + rows > 16) continue;                 /* a page is 256 high */
        for (col = 0; col + cols <= COLS; col++) {
            if (col % 8 + cols > reach || !is_free(col, row, cols, rows)) continue;
            for (i = 0; i < rows; i++) memset(s_taken[row + i] + col, 1, (size_t)cols);
            s_at[row][col].w = (unsigned char)cols;
            s_at[row][col].h = (unsigned char)rows;
            s_now += cols * rows;
            if (s_now > s_most) s_most = s_now;
            *x = (short)(col * 8);
            *y = (short)(TOP + row * 16);
            return 1;
        }
    }
    return 0;
}

int port_more_free(int x, int y) {
    int col = x / 8, row = (y - TOP) / 16, w, h, i;
    if (y < TOP) return 0;
    if (y >= PAL_TOP || x < 0 || col >= COLS) return 1;
    w = s_at[row][col].w;
    h = s_at[row][col].h;
    for (i = 0; i < h; i++) memset(s_taken[row + i] + col, 0, (size_t)w);
    s_at[row][col].w = s_at[row][col].h = 0;
    s_now -= w * h;
    return 1;
}

int port_more_take_palette(short *x, short *y, int deep) {
    int n = deep ? 16 : 1, row, col;
    if (!evil_more_memory()) return 0;
    for (row = 0; row < PAL_ROWS; row++) {
        for (col = 0; col < PAL_COLS; col += s_palette[row][col] ? s_palette[row][col] : 1) {
            int i = 0;
            while (i < n && col + i < PAL_COLS && !s_palette[row][col + i]) i++;
            if (i < n) continue;
            s_palette[row][col] = (unsigned char)n;
            *x = (short)(col * 16);
            *y = (short)(PAL_TOP + row);
            return 1;
        }
    }
    return 0;
}

int port_more_free_palette(int x, int y) {
    if (y < PAL_TOP) return 0;
    s_palette[y - PAL_TOP][x / 16] = 0;
    return 1;
}

/* The game leaves small effects out when little memory is left. Unless a mod asks for more of
 * them that stays as it is, so what was lent does not count. */
int port_more_has_room(int original, int unitsLeft) {
    if (evil_more_memory() >= EVIL_MORE_EFFECTS) return original || (unitsLeft >= 0xA00 && s_now < ROWS * COLS / 2);
    return original && unitsLeft - g_evilLent >= 0xA00;
}

void port_more_used(int *now, int *most, int *all) {
    *now = s_now;
    *most = s_most;
    *all = ROWS * COLS;
}
