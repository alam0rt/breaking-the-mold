/* =============================================================================
 * films.c  --  films, credits and the still pictures between the levels
 * =============================================================================
 * Replaces the functions of src/cxx/movie.cc, which drive the PlayStation's
 * drive and picture decoder, with the same results for GameState::LoadLevel:
 *
 *   PlayMovieFromCD          a film from the disc; 0 = the player pressed Start
 *   PlayMovieFromBLBSectors  the credits: twenty pages, about 7 seconds each
 *   DisplayLoadingScreen     one picture, for at least and at most so long;
 *                            0 = Triangle at Game Over, which goes on playing
 *
 * They wait inside, like the originals, so they also look after the window.
 *
 * Tests want none of it (host_options_scripted): then the films are skipped as
 * before, unless PORT_FILMS=1.
 *
 * PORT_LEVEL starts in a level: DisplayLoadingScreen then says 0 at first, and
 * LoadLevel takes the way it takes after "go on" at Game Over: to the level and
 * stage in the player's state, which game_boot.c has set.
 * ========================================================================== */
#include <stdlib.h>
#include <string.h>

#include "disc.h"
#include "hd_pack.h"
#include "host_options.h"
#include "port_hal.h"
#include "port_runtime.h"
#include "view.h"

typedef unsigned char U8;

static int films_on(void) {
    const char *env = getenv("PORT_FILMS");
    if (env && *env) return atoi(env) != 0;
    return !host_options_scripted();
}

#if defined(PORT_HAVE_SDL2)
#include <SDL2/SDL.h>

enum { START = 0x800, TRIANGLE = 0x10 };
enum { FILM_W = 320, FILM_H = 240, PAGE_W = 320, PAGE_H = 256, FILM_RATE = 15, FRAME_MS = 20 };

extern unsigned long PadRead(int id);
extern int  CdBLB_ReadSectors(unsigned short sector, unsigned short count, U8 *to);
extern void StartCDAudioForLevel(U8 level, int stage);
extern void StopCDStreaming(void);
extern void SetAudioVolume(U8 level);
extern U8   musicVolume asm("D_800A6080");

static unsigned s_frozen;               /* how long it has been, in milliseconds */

/* Call this often. Returns 0 when the window was closed. */
static int look_after(void) {
    port_pad_poll();
    if (port_pad_paused()) {
        unsigned from = SDL_GetTicks();
        while (port_pad_paused() && !port_pad_quit_requested()) {
            SDL_Delay(FRAME_MS);
            port_pad_poll();
        }
        s_frozen += SDL_GetTicks() - from;
    }
    return !port_pad_quit_requested();
}
static unsigned clock_ms(void) { return SDL_GetTicks() - s_frozen; }

/* What is newly pressed: a button held since before does not count until it was
 * let go. */
static unsigned pressed(int *held) {
    unsigned pad = (unsigned)PadRead(1) & 0xFFFF;
    if (!pad) *held = 0;
    return *held ? 0 : pad;
}

/* ---- films ---------------------------------------------------------------- */

/* A frame comes in up to ten sectors, with a sound sector after every seven. The
 * sound for a moment is stored close to its picture, so sectors are read some way
 * ahead and the frames wait here. */
enum { WAITING = 12, FRAME_BYTES = 16 * 2016 };
typedef struct Frame { int number; unsigned size; U8 data[FRAME_BYTES]; } Frame;

typedef struct Film {
    int next, end;                      /* sectors */
    int last;                           /* the number of the last frame */
    int first, count;                   /* what is waiting */
    Frame frames[WAITING];
} Film;

static int get16(const U8 *p) { return p[0] | p[1] << 8; }
static int get32(const U8 *p) { return get16(p) | get16(p + 2) << 16; }

static int is_picture(const DiscSector *s) {
    return s->sound != 1 && get16(s->data) == 0x0160 && get16(s->data + 2) == 0x8001;
}
static int is_empty(const DiscSector *s) {
    int i;
    for (i = 0; i < s->bytes; i++) if (s->data[i]) return 0;
    return 1;
}

/* Reads until enough frames are waiting. */
static void read_ahead(Film *film) {
    static DiscSector s;
    while (film->next < film->end && film->count < WAITING - 1) {
        if (!disc_read(film->next++, &s)) {
            film->next = film->end;
            return;
        }
        if (is_picture(&s)) {
            Frame *f = &film->frames[(film->first + film->count) % WAITING];
            int part = get16(s.data + 4), parts = get16(s.data + 6), number = get32(s.data + 8);
            if (part == 0) {
                f->number = number;
                f->size = 0;
            }
            if (f->number != number || (part + 1) * 2016 > FRAME_BYTES) continue;
            memcpy(f->data + part * 2016, s.data + 32, 2016);
            f->size += 2016;
            if (part == parts - 1 && f->size == (unsigned)parts * 2016) film->count++;
        } else if (port_spu_on() && (s.sound == 1 || (s.sound < 0 && !is_empty(&s)))) {
            xa_sector(&s);
        }
    }
}

U8 PlayMovieFromCD(char *path, int sector, int frames, U8 *memory) {
    static U8 picture[FILM_W * FILM_H * 4];
    char name[16];
    Film *film;
    U8 completed = 1, volume = musicVolume;
    int held = 1, count;
    unsigned start;
    (void)memory;

    if (!films_on()) return 0;
    if (!g_host_options.films || port_pad_quit_requested() || !disc_open()) return 1;
    /* "\MVINTRO1.STR;1" */
    strncpy(name, path + (path[0] == '\\'), sizeof(name) - 1);
    name[sizeof(name) - 1] = 0;
    if (strchr(name, ';')) *strchr(name, ';') = 0;
    if (!disc_find(name, &sector, &count) || !(film = calloc(1, sizeof(*film)))) return 1;
    port_log("film: %s", name);
    hd_film_open(name);

    film->next = sector;
    film->end = sector + count;
    film->last = frames - 1;
    SetAudioVolume(4);
    xa_begin();
    port_spu_stream_hold(1);
    read_ahead(film);
    port_spu_stream_hold(0);
    start = clock_ms();
    while (look_after()) {
        unsigned pad = pressed(&held) & 0xFFFF;
        unsigned due = (clock_ms() - start) * FILM_RATE / 1000 + 1;     /* frames count from 1 */
        Frame *show = NULL;
        if (pad) {
            if (pad & START) completed = 0;
            break;
        }
        read_ahead(film);
        if (!film->count) break;
        while (film->count && (unsigned)film->frames[film->first].number <= due) {
            show = &film->frames[film->first];
            film->first = (film->first + 1) % WAITING;
            film->count--;
        }
        if (show) {
            int w, h;
            const U8 *better = hd_film_frame(show->number, show->data, show->size, &w, &h);
            if (better) port_gpu_show_picture(better, w, h);
            else if (mdec_picture(show->data, show->size, FILM_W, FILM_H, picture)) port_gpu_show_picture(picture, FILM_W, FILM_H);
            if (show->number >= film->last) break;
        } else {
            SDL_Delay(5);
        }
    }
    xa_begin();
    hd_film_close();
    SetAudioVolume(volume);
    free(film);
    return completed;
}

/* ---- stills --------------------------------------------------------------- */

static int show_page(const U8 *data, unsigned size) {
    static U8 picture[PAGE_W * PAGE_H * 4];
    int w, h;
    U8 *better = hd_picture(data, size, &w, &h);
    if (better) {
        port_gpu_show_picture(better, w, h);
        free(better);
        return 1;
    }
    if (!mdec_picture(data, size, PAGE_W, PAGE_H, picture)) return 0;
    port_gpu_show_picture(picture, PAGE_W, PAGE_H);
    return 1;
}

static U8 *read_blb(int sector, int count) {
    U8 *data = malloc((size_t)count * 2048 + 4);
    if (data && !CdBLB_ReadSectors((unsigned short)sector, (unsigned short)count, data)) {
        free(data);
        data = NULL;
    }
    return data;
}

/* The original leaves out the last of the twenty pages by mistake. */
U8 PlayMovieFromBLBSectors(int sector, int count, U8 *memory) {
    U8 *data, completed = 1, volume = musicVolume;
    int page, held = 1, over = 0;
    (void)memory;

    if (!films_on()) return 0;
    sector &= 0xFFFF;
    count &= 0xFFFF;
    if (port_pad_quit_requested() || !(data = read_blb(sector, count))) return 1;
    SetAudioVolume(4);
    StartCDAudioForLevel(5, 6);
    for (page = 0; page < data[0] && !over; page++) {
        const U8 *entry = data + 4 + page * 12;
        unsigned at = (unsigned)get32(entry + 8), size = (unsigned)get32(entry + 4), start;
        if (at + size > (unsigned)count * 2048 || !show_page(data + at, size)) continue;
        start = clock_ms();
        while (!over && clock_ms() - start < 0x150 * FRAME_MS) {
            unsigned pad;
            if (!look_after()) over = 1;
            pad = pressed(&held);
            if (pad) {
                if (pad & START) completed = 0;
                over = 1;
            }
            music_pump();
            SDL_Delay(FRAME_MS);
        }
    }
    StopCDStreaming();
    SetAudioVolume(volume);
    free(data);
    return completed;
}

/* Times are in seconds of 60 pictures; there are 50 in a second. 99 at most is
 * Game Over, which waits for as long as it takes. */
U8 DisplayLoadingScreen(int sector, int count, U8 *memory, int least, int most) {
    static int calls;
    int choice, held = 1, shown;
    unsigned start;
    U8 *data;
    (void)memory;

    if (getenv("PORT_LEVEL") && (calls++ < 2 || !films_on())) return 0;     /* LoadLevel asks twice */
    if (!films_on()) return 1;
    least &= 0xFFFF;
    most &= 0xFFFF;
    choice = most == 99;
    if (port_pad_quit_requested() || (least && !choice && !g_host_options.films)) return 1;
    if (!(data = read_blb(sector & 0xFFFF, count & 0xFFFF))) return 1;
    shown = show_page(data, (unsigned)(count & 0xFFFF) * 2048);
    free(data);
    if (!shown || !most) return 1;
    start = clock_ms();
    while (look_after()) {
        unsigned waited = (clock_ms() - start) / FRAME_MS, pad = pressed(&held);
        if (choice) {
            if (waited >= (unsigned)least * 60) {
                if (pad & TRIANGLE) return 0;
                if (pad & START) break;
            }
        } else if (waited >= (unsigned)most * 60 || (waited >= (unsigned)least * 60 && pad)) {
            break;
        }
        SDL_Delay(FRAME_MS);
    }
    return 1;
}

#else  /* no window, no films */

U8 PlayMovieFromCD(char *path, int sector, int frames, U8 *memory) {
    (void)path; (void)sector; (void)frames; (void)memory;
    return 0;
}
U8 PlayMovieFromBLBSectors(int sector, int count, U8 *memory) {
    (void)sector; (void)count; (void)memory;
    return 0;
}
U8 DisplayLoadingScreen(int sector, int count, U8 *memory, int least, int most) {
    (void)sector; (void)count; (void)memory; (void)least; (void)most;
    return getenv("PORT_LEVEL") == NULL;
}
#endif
