/* =============================================================================
 * cd_music.c  --  the drive playing a song
 * =============================================================================
 * The game starts a song with "read from here" and a channel filter, and asks
 * where the drive is to know when to start again. A music file has eight songs,
 * one sector of each in turn. See src/cxx/cd.cc.
 * ========================================================================== */
#include "disc.h"

enum { SONGS = 8, AHEAD = XA_RATE * 5 / 4 };
enum { PAUSE = 9, STOP = 8, INIT = 10, FILTER = 13, READ = 27 };

static int s_start, s_next, s_channel, s_playing, s_paused;

static int from_bcd(int b) { return (b >> 4) * 10 + (b & 15); }
static int to_bcd(int v) { return v / 10 << 4 | v % 10; }

static void restart(void) {
    s_next = s_start;
    xa_begin();
}

int music_command(int command, const unsigned char *param) {
    switch (command) {
    case READ:
        if (param) {
            s_start = (from_bcd(param[0]) * 60 + from_bcd(param[1])) * 75 + from_bcd(param[2]) - 150;
            s_playing = 1;
            restart();
        }
        s_paused = 0;
        break;
    case FILTER:
        if (param && param[1] != s_channel) {
            s_channel = param[1];
            if (s_playing) restart();
        }
        break;
    case PAUSE:
        s_paused = 1;
        break;
    case STOP:
    case INIT:
        if (s_playing) xa_begin();
        s_playing = s_paused = 0;
        break;
    }
    if (s_playing || command == STOP) port_spu_stream_hold(s_paused);
    return 1;
}

/* Where the sound is that can be heard now, not how far has been read. */
void music_where(unsigned char msf[3]) {
    int at = s_next - port_spu_stream_queued() / XA_FRAMES * SONGS;
    if (at < s_start) at = s_start;
    at += 150;
    msf[0] = (unsigned char)to_bcd(at / 75 / 60);
    msf[1] = (unsigned char)to_bcd(at / 75 % 60);
    msf[2] = (unsigned char)to_bcd(at % 75);
}

void music_pump(void) {
    static DiscSector sector;
    if (!s_playing || s_paused || !port_spu_on()) return;
    while (port_spu_stream_queued() < AHEAD) {
        int channel = (s_next - s_start) % SONGS;
        if (!disc_read(s_next++, &sector)) {
            s_playing = 0;
            return;
        }
        if (sector.channel >= 0) channel = sector.channel;
        if (channel == s_channel && sector.sound) xa_sector(&sector);
    }
}
