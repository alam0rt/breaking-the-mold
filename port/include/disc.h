/* The player's copy of the disc, for the films and the music (port/spec/disc.c). */
#ifndef PORT_DISC_H
#define PORT_DISC_H

#include <stdio.h>
#include "game_files.h"

/* What is known of one sector. A raw image (2352 bytes a sector, .bin) has all
 * of it. A plain one (2048 bytes, .iso) has cut the end off every sound sector,
 * and does not say which song a sector belongs to: bytes is 2048, channel -1. */
typedef struct DiscSector {
    unsigned char data[2328];
    int bytes, channel, sound;      /* sound: -1 = not known */
} DiscSector;

/* Root directory files in physical order. Sizes in logical 2048-byte sectors. */
enum { DISC_FILES = 64 };
typedef struct DiscFile { char name[32]; int sector, count; } DiscFile;
typedef struct DiscImage {
    int stride, count;
    DiscFile files[DISC_FILES];
} DiscImage;
GameCheck disc_inspect(FILE *file, DiscImage *image, unsigned char header[4096]);

GameCheck disc_use(const char *path);       /* plays from this image, if it is a good one */
const char *disc_path(void);                /* or "" */
int  disc_open(void);                       /* 0 = there is none; it is looked for once */
int  disc_find(const char *name, int *sector, int *count);  /* "MUSIC1.XA" */
int  disc_read(int sector, DiscSector *to);
int  disc_is_raw(void);

/* ---- cd_files.c: GAME.BLB as a file of its own ------------------------------ */
GameCheck port_cd_use(const char *path);
int  port_cd_find(void);                    /* where the repository has it */
const char *port_cd_path(void);             /* or "" */
int  port_cd_blb_sectors(void);             /* of the GAME.BLB in use, or 0 */

/* ---- mdec.c: PlayStation pictures ----------------------------------------- */
/* data starts with the 8-byte header; rgba has w * h * 4 bytes. 0 = damaged. */
int  mdec_picture(const unsigned char *data, unsigned size, int w, int h, unsigned char *rgba);

/* ---- xa.c: the sound of films and songs ------------------------------------ */
#define XA_RATE     37800
#define XA_FRAMES   2016                    /* sound in one sector, per side */
void xa_begin(void);
void xa_sector(const DiscSector *sector);   /* decodes, and queues it for playing */

/* ---- cd_music.c ------------------------------------------------------------- */
int  music_command(int command, const unsigned char *param);    /* the drive's commands */
void music_where(unsigned char msf[3]);
void music_pump(void);                      /* once a frame: keep the queue filled */

/* ---- spu_sdl.c: one stereo stream at XA_RATE beside the voices -------------- */
void port_spu_stream_push(const short *lr, int frames);
int  port_spu_stream_queued(void);
void port_spu_stream_clear(void);
void port_spu_stream_hold(int hold);
int  port_spu_on(void);

/* ---- gpu_gl.c --------------------------------------------------------------- */
void port_gpu_show_picture(const unsigned char *rgba, int w, int h);

#endif /* PORT_DISC_H */
