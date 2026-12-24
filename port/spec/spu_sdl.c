/* =============================================================================
 * spu_sdl.c  --  PC-port SPU replacement: PSX SPU -> SDL audio (TARGET_PC)
 * =============================================================================
 * Replaces the PlayStation SPU with a software implementation:
 *
 *   - 512 KB of "SPU RAM" that SpuSetTransferStartAddr / SpuWrite fill with
 *     the level's ADPCM sample banks (UploadAudioToSPU drives this);
 *   - the voice-control surface the game programs (SpuSetKey, SpuSetVoiceAttr,
 *     SpuSetVoicePitch/Volume, SpuGetKeyStatus, ...);
 *   - a 24-voice PSX-ADPCM decoder + mixer feeding an SDL audio device.
 *
 * PSX audio facts this relies on:
 *   - Samples are 16-byte ADPCM blocks: byte 0 = shift (low nibble) / filter
 *     (high nibble), byte 1 = flags, bytes 2..15 = 28 signed 4-bit samples.
 *     Flag bit0 = block is the end of the sample, bit1 = loop rather than stop,
 *     bit2 = this block is the loop point.
 *   - Decoding is a 2-tap IIR: out = nibble<<12>>shift + (f0*prev1 + f1*prev2)/64.
 *   - Voice pitch 0x1000 == 44100 Hz, so the sample step is pitch/4096 and the
 *     device runs at 44100 Hz to make that exact.
 *   - Voice volumes are s16 with 0x3FFF as unity.
 *
 * The mixer runs on SDL's audio thread; every entry point that mutates voice
 * state takes the device lock, so a key-on cannot be observed half-programmed.
 *
 * The matched PSY-Q libvoice.c is excluded from the port build, so these are the
 * strong definitions; the weak aborting stubs in hal_stubs.c are shadowed.
 * ========================================================================== */
#include "psyq_pc.h"
#include "host_options.h"
#include "port_runtime.h"
#include "port_hal.h"
#include "disc.h"

#include <math.h>
#include <string.h>
#include <stdlib.h>

#if defined(PORT_HAVE_SDL2)
#include <SDL2/SDL.h>
#endif

#define SPU_NUM_VOICES 24
#define SPU_RAM_SIZE   0x80000      /* 512 KB, as on hardware */
#define SPU_RATE       44100        /* makes pitch 0x1000 exactly 1.0 */
#define SPU_BLOCK      16           /* bytes per ADPCM block */
#define SPU_BLOCK_SAMPLES 28

/* ADPCM predictor coefficients, scaled by 64. */
static const int s_adpcm_f0[5] = { 0, 60, 115, 98, 122 };
static const int s_adpcm_f1[5] = { 0,  0, -52, -55, -60 };

typedef struct {
    unsigned int   start_addr;      /* SPU RAM address programmed by attr.addr */
    unsigned int   cur_addr;        /* next block to decode                    */
    unsigned int   repeat_addr;     /* loop point (flag bit2)                  */
    short          buf[SPU_BLOCK_SAMPLES];
    int            pos;             /* sample index within buf                 */
    unsigned int   frac;            /* 1/4096ths of a sample                   */
    int            prev1, prev2;    /* ADPCM history                           */
    unsigned short pitch;
    short          vol_l, vol_r;
    unsigned char  keyed;           /* voice is producing output               */
    unsigned char  last;            /* buf holds the end of the sample         */
    unsigned char  ending;          /* the sample is over; this many still ring */
    short          past[32];        /* the last 16 samples, twice in a row     */
    int            past_at;
} PortVoice;

static PortVoice     s_voice[SPU_NUM_VOICES];
static unsigned char s_spu_ram[SPU_RAM_SIZE];
static unsigned int  s_xfer_addr;
static short         s_cd_vol_l = 0x7FFF, s_cd_vol_r = 0x7FFF;
static int           s_master_vol = 0x3FFF;
static int           s_host_vol = 100;      /* the player's volume, 0..100 */

/* PORT_AUDIO_DUMP=path.wav records the mixed output, so the audio path can be
 * verified without a speaker (and the result listened to later). */
#include <stdio.h>
static FILE *s_dump;
static unsigned int s_dump_bytes;

static void spu_dump_open(void) {
    const char *p = getenv("PORT_AUDIO_DUMP");
    unsigned char hdr[44];
    if (!p) return;
    s_dump = fopen(p, "wb");
    if (!s_dump) return;
    memset(hdr, 0, sizeof(hdr));       /* patched with real sizes on close */
    memcpy(hdr, "RIFF", 4);
    memcpy(hdr + 8, "WAVEfmt ", 8);
    hdr[16] = 16; hdr[20] = 1; hdr[22] = 2;
    hdr[24] = (unsigned char)(SPU_RATE & 0xFF);
    hdr[25] = (unsigned char)((SPU_RATE >> 8) & 0xFF);
    hdr[28] = (unsigned char)((SPU_RATE * 4) & 0xFF);
    hdr[29] = (unsigned char)(((SPU_RATE * 4) >> 8) & 0xFF);
    hdr[30] = (unsigned char)(((SPU_RATE * 4) >> 16) & 0xFF);
    hdr[32] = 4; hdr[34] = 16;
    memcpy(hdr + 36, "data", 4);
    fwrite(hdr, 1, sizeof(hdr), s_dump);
}

static void spu_dump_close(void) {
    unsigned int riff;
    if (!s_dump) return;
    riff = s_dump_bytes + 36;
    fseek(s_dump, 4, SEEK_SET);  fwrite(&riff, 4, 1, s_dump);
    fseek(s_dump, 40, SEEK_SET); fwrite(&s_dump_bytes, 4, 1, s_dump);
    fclose(s_dump);
    s_dump = NULL;
    port_log("spu: wrote %u bytes of audio to PORT_AUDIO_DUMP", s_dump_bytes);
}

#if defined(PORT_HAVE_SDL2)
static SDL_AudioDeviceID s_dev;
#define SPU_LOCK()   do { if (s_dev) SDL_LockAudioDevice(s_dev); } while (0)
#define SPU_UNLOCK() do { if (s_dev) SDL_UnlockAudioDevice(s_dev); } while (0)
#else
#define SPU_LOCK()   do { } while (0)
#define SPU_UNLOCK() do { } while (0)
#endif

/* ---- ADPCM ---------------------------------------------------------------
 * Decode the 16-byte block at v->cur_addr into v->buf and advance cur_addr,
 * honouring the loop-point / end / repeat flags. Returns 0 when the voice ran
 * off the end of a non-looping sample (caller keys it off). */
static int spu_decode_block(PortVoice *v) {
    const unsigned char *b;
    int shift, filter, i, f0, f1;

    if (v->cur_addr + SPU_BLOCK > SPU_RAM_SIZE) {
        return 0;
    }
    b = s_spu_ram + v->cur_addr;

    shift  = b[0] & 0x0F;
    filter = (b[0] >> 4) & 0x0F;
    if (filter > 4) filter = 4;         /* hardware clamps unknown filters */
    if (shift > 12) shift = 9;          /* and treats oversized shifts as 9 */
    f0 = s_adpcm_f0[filter];
    f1 = s_adpcm_f1[filter];

    if (b[1] & 0x04) {                  /* loop point */
        v->repeat_addr = v->cur_addr;
    }

    for (i = 0; i < SPU_BLOCK_SAMPLES; i++) {
        int nib = (b[2 + (i >> 1)] >> ((i & 1) ? 4 : 0)) & 0x0F;
        int s   = (int)(short)(nib << 12) >> shift;
        int out = s + ((f0 * v->prev1 + f1 * v->prev2) >> 6);
        if (out >  32767) out =  32767;
        if (out < -32768) out = -32768;
        v->buf[i] = (short)out;
        v->prev2 = v->prev1;
        v->prev1 = out;
    }

    if (b[1] & 0x01) {                  /* end of sample */
        if (b[1] & 0x02) {
            v->cur_addr = v->repeat_addr;   /* loop back */
        } else {
            v->cur_addr += SPU_BLOCK;
            return 2;                       /* play this block out, then stop */
        }
    } else {
        v->cur_addr += SPU_BLOCK;
    }
    return 1;
}

static void spu_key_on(PortVoice *v) {
    int first;
    v->cur_addr    = v->start_addr;
    v->repeat_addr = v->start_addr;
    v->prev1 = v->prev2 = 0;
    v->pos   = 0;
    v->frac  = 0;
    v->last  = v->ending = 0;
    memset(v->past, 0, sizeof(v->past));
    memset(v->buf, 0, sizeof(v->buf));
    first = spu_decode_block(v);
    if (first == 0) {
        v->keyed = 0;
        return;
    }
    v->last = first == 2;
    v->keyed = 1;
}

/* ---- the sound of the disc: music and films ------------------------------- *
 * A queue of stereo samples at XA_RATE. The game's thread fills it. */
enum { STREAM_FRAMES = 1 << 17 };               /* 3.5 seconds */
static short        s_stream[STREAM_FRAMES][2];
static unsigned int s_stream_in, s_stream_out;  /* they only grow; the difference is what is queued */
static unsigned int s_stream_frac;              /* 1/65536ths between two samples */
static int          s_stream_hold;

void port_spu_stream_push(const short *lr, int frames) {
    int i;
    SPU_LOCK();
    for (i = 0; i < frames && s_stream_in - s_stream_out < STREAM_FRAMES - 16; i++, s_stream_in++) {
        s_stream[s_stream_in % STREAM_FRAMES][0] = lr[i * 2];
        s_stream[s_stream_in % STREAM_FRAMES][1] = lr[i * 2 + 1];
    }
    SPU_UNLOCK();
}
int port_spu_stream_queued(void) {
    int n;
    SPU_LOCK();
    n = (int)(s_stream_in - s_stream_out);
    SPU_UNLOCK();
    return n;
}
void port_spu_stream_clear(void) {
    unsigned i;
    SPU_LOCK();
    s_stream_out = s_stream_in;
    s_stream_frac = 0;
    for (i = 1; i <= 16; i++) memset(s_stream[(s_stream_in - i) % STREAM_FRAMES], 0, sizeof(s_stream[0]));
    SPU_UNLOCK();
}
void port_spu_stream_hold(int hold) { s_stream_hold = hold; }

int port_spu_on(void) {
#if defined(PORT_HAVE_SDL2)
    return s_dev != 0;
#else
    return 0;
#endif
}

#if defined(PORT_HAVE_SDL2)
/* Between the samples: 16 of them, weighted by sinc(x) under a Kaiser window. The
 * effects are at 11 or 22 kHz and the music at 37.8, so this decides how they
 * sound. The console weights 4 samples, which also takes some of the treble. */
enum { TAPS = 16, PHASES = 1024 };
static float s_taps[PHASES + 1][TAPS];

static double bessel0(double x) {
    double sum = 1, term = 1;
    int k;
    for (k = 1; k < 30; k++) {
        term *= (x / 2 / k) * (x / 2 / k);
        sum += term;
    }
    return sum;
}
static void make_taps(void) {
    int phase, i;
    for (phase = 0; phase <= PHASES; phase++) {
        double sum = 0;
        for (i = 0; i < TAPS; i++) {
            double x = i - (TAPS / 2 - 1) - (double)phase / PHASES, w = x / (TAPS / 2), y = 3.14159265358979 * x * 0.95;
            double value = w <= -1 || w >= 1 ? 0 : bessel0(7 * sqrt(1 - w * w)) * (fabs(y) < 1e-9 ? 1 : sin(y) / y);
            s_taps[phase][i] = (float)value;
            sum += value;
        }
        for (i = 0; i < TAPS; i++) s_taps[phase][i] /= (float)sum;
    }
}

static void mix_stream(int *out, int frames) {
    int i, k, side;
    if (s_stream_hold) return;
    for (i = 0; i < frames && s_stream_in - s_stream_out > TAPS / 2; i++) {
        const float *taps = s_taps[s_stream_frac * PHASES >> 16];
        int vol[2] = { s_cd_vol_l, s_cd_vol_r };
        for (side = 0; side < 2; side++) {
            float v = 0;
            for (k = 0; k < TAPS; k++) v += taps[k] * s_stream[(s_stream_out + k - (TAPS / 2 - 1)) % STREAM_FRAMES][side];
            out[i * 2 + side] += (((int)v * vol[side]) >> 15) * s_master_vol >> 14;
        }
        s_stream_frac += (unsigned)((65536ull * XA_RATE + SPU_RATE / 2) / SPU_RATE);
        s_stream_out += s_stream_frac >> 16;
        s_stream_frac &= 0xFFFF;
    }
}

/* ---- mixer (SDL audio thread) ------------------------------------------- */
static void SDLCALL spu_mix(void *ud, Uint8 *stream, int len) {
    short *out = (short *)stream;
    int frames = len / (int)(2 * sizeof(short));
    int i, k, vi;
    static int sum[2 * 4096];
    (void)ud;
    if (frames > 4096) frames = 4096;
    memset(sum, 0, sizeof(sum));

    memset(stream, 0, (size_t)len);

    for (vi = 0; vi < SPU_NUM_VOICES; vi++) {
        PortVoice *v = &s_voice[vi];
        if (!v->keyed || v->pitch == 0) {
            continue;
        }
        for (i = 0; i < frames; i++) {
            const float *taps = s_taps[v->frac >> 2];
            const short *past = v->past + v->past_at;
            float s = 0;

            for (k = 0; k < TAPS; k++) s += taps[k] * past[k];
            sum[i * 2 + 0] += ((((int)s * v->vol_l) >> 15) * s_master_vol) >> 14;
            sum[i * 2 + 1] += ((((int)s * v->vol_r) >> 15) * s_master_vol) >> 14;

            for (v->frac += v->pitch; v->frac >= 0x1000; v->frac -= 0x1000) {
                short next = 0;
                if (!v->ending && v->pos >= SPU_BLOCK_SAMPLES) {
                    int st = v->last ? 0 : spu_decode_block(v);
                    v->pos = 0;
                    if (st == 0) v->ending = TAPS + 1;
                    if (st == 2) v->last = 1;
                }
                if (!v->ending) next = v->buf[v->pos++];
                else if (--v->ending == 0) {
                    v->keyed = 0;
                    break;
                }
                v->past[v->past_at] = v->past[v->past_at + TAPS] = next;
                v->past_at = (v->past_at + 1) % TAPS;
            }
            if (!v->keyed) break;
        }
    }

    mix_stream(sum, frames);
    for (i = 0; i < frames * 2; i++) {
        int v = sum[i] > 32767 ? 32767 : sum[i] < -32768 ? -32768 : sum[i];
        out[i] = (short)(v * s_host_vol / 100);
    }

    if (s_dump) {
        fwrite(stream, 1, (size_t)len, s_dump);
        s_dump_bytes += (unsigned int)len;
    }
}
#endif

int port_spu_init(void) {
    int i;
    for (i = 0; i < SPU_NUM_VOICES; i++) {
        memset(&s_voice[i], 0, sizeof(s_voice[i]));
    }
    memset(s_spu_ram, 0, sizeof(s_spu_ram));
    s_xfer_addr = 0;
    s_host_vol = g_host_options.volume;
    spu_dump_open();
#if defined(PORT_HAVE_SDL2)
    make_taps();
#endif

#if defined(PORT_HAVE_SDL2)
    if (getenv("PORT_NO_AUDIO")) {
        port_log("spu: audio disabled (PORT_NO_AUDIO)");
        return 0;
    }
    {
        SDL_AudioSpec want, have;
        SDL_zero(want);
        want.freq     = SPU_RATE;
        want.format   = AUDIO_S16SYS;
        want.channels = 2;
        want.samples  = 1024;
        want.callback = spu_mix;
        s_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
        if (!s_dev) {
            port_log("spu: SDL_OpenAudioDevice failed (%s); running silent",
                     SDL_GetError());
            return 0;
        }
        SDL_PauseAudioDevice(s_dev, 0);
        port_log("spu: SDL audio up (%d Hz, %d ch, %d-frame buffer)",
                 have.freq, have.channels, have.samples);
    }
#endif
    return 0;
}

void port_spu_set_volume(int percent) {
    s_host_vol = percent;
}

void port_spu_set_paused(int paused) {
#if defined(PORT_HAVE_SDL2)
    if (s_dev) SDL_PauseAudioDevice(s_dev, paused);
#else
    (void)paused;
#endif
}

void port_spu_shutdown(void) {
#if defined(PORT_HAVE_SDL2)
    if (s_dev) {
        SDL_CloseAudioDevice(s_dev);
        s_dev = 0;
    }
#endif
    spu_dump_close();
}

/* ---- PSY-Q voice-control surface (matches src/sound.c externs) ----------- *
 * SpuSetKey(on_off, voice_bits): key voices on (1) or off (0) by bitmask. */
void SpuSetKey(int on_off, int voice_bits) {
    int v;
    SPU_LOCK();
    for (v = 0; v < SPU_NUM_VOICES; v++) {
        if (voice_bits & (1 << v)) {
            if (on_off) {
                spu_key_on(&s_voice[v]);
            } else {
                s_voice[v].keyed = 0;
            }
        }
    }
    SPU_UNLOCK();
}

/* SPU_OFF(0) / SPU_ON(1). PlaySoundEffect treats 0 and 3 as "voice is free". */
long SpuGetKeyStatus(unsigned long voice_bits) {
    int v;
    long st = 0;
    SPU_LOCK();
    for (v = 0; v < SPU_NUM_VOICES; v++) {
        if ((voice_bits & (1u << v)) && s_voice[v].keyed) {
            st = 1;
            break;
        }
    }
    SPU_UNLOCK();
    return st;
}

/* The game builds a full PSY-Q SpuVoiceAttr and programs one voice at a time.
 * Field offsets are the real libspu ones (pitch @+0x14, addr @+0x1C), not the
 * cut-down SpuVoiceAttr in psyq_pc.h, so read them positionally.
 *
 * attr->mask is ignored: PlaySoundEffect fills volume, pitch and addr on every
 * call, which is the only shape this game uses. */
long SpuSetVoiceAttr(void *attr) {
    const unsigned char *a = (const unsigned char *)attr;
    unsigned int   voices;
    short          vol_l, vol_r;
    unsigned short pitch;
    unsigned int   addr;
    int v;

    if (!a) return 0;
    voices = *(const unsigned int *)(a + 0x00);
    vol_l  = *(const short *)(a + 0x08);
    vol_r  = *(const short *)(a + 0x0A);
    pitch  = *(const unsigned short *)(a + 0x14);
    addr   = *(const unsigned int *)(a + 0x1C);

    SPU_LOCK();
    for (v = 0; v < SPU_NUM_VOICES; v++) {
        if (voices & (1u << v)) {
            s_voice[v].vol_l      = vol_l;
            s_voice[v].vol_r      = vol_r;
            s_voice[v].pitch      = pitch;
            s_voice[v].start_addr = addr & (SPU_RAM_SIZE - 1);
        }
    }
    SPU_UNLOCK();
    return 0;
}

void SpuSetVoicePitch(int voice, unsigned short pitch) {
    if (voice >= 0 && voice < SPU_NUM_VOICES) {
        SPU_LOCK();
        s_voice[voice].pitch = pitch;
        SPU_UNLOCK();
    }
}

void SpuGetVoicePitch(int voice, unsigned short *out) {
    if (out && voice >= 0 && voice < SPU_NUM_VOICES) {
        *out = s_voice[voice].pitch;
    }
}

void SpuSetVoiceVolume(int voice, short l, short r) {
    if (voice >= 0 && voice < SPU_NUM_VOICES) {
        SPU_LOCK();
        s_voice[voice].vol_l = l;
        s_voice[voice].vol_r = r;
        SPU_UNLOCK();
    }
}

void SpuSetCommonCDVolume(short l, short r) {
    s_cd_vol_l = l;
    s_cd_vol_r = r;
}

/* SpuSetCommonAttr: only the master volume matters to the mixer. The PSY-Q
 * SpuCommonAttr has mvol at +0x04/+0x06 (left/right); average them. */
long SpuSetCommonAttr(void *attr) {
    const unsigned char *a = (const unsigned char *)attr;
    if (a) {
        int l = *(const short *)(a + 0x04);
        int r = *(const short *)(a + 0x06);
        int m = (l + r) / 2;
        if (m > 0) {
            s_master_vol = m > 0x3FFF ? 0x3FFF : m;
        }
    }
    return 0;
}

/* ---- SPU RAM transfer ---------------------------------------------------- *
 * UploadAudioToSPU programs a start address then pushes the level's ADPCM
 * blob across. (The transfer entry point is named SpuRead in symbol_addrs, but
 * the direction is main RAM -> SPU RAM, i.e. PSY-Q's SpuWrite.) */
long SpuSetTransferMode(long mode) { (void)mode; return 0; }

unsigned long SpuSetTransferStartAddr(unsigned long addr) {
    s_xfer_addr = (unsigned int)addr & (SPU_RAM_SIZE - 1);
    return addr;
}

unsigned long SpuWrite(const unsigned char *src, unsigned long size) {
    unsigned long n = size;
    if (!src) return 0;
    if (s_xfer_addr + n > SPU_RAM_SIZE) {
        n = SPU_RAM_SIZE - s_xfer_addr;
    }
    SPU_LOCK();
    memcpy(s_spu_ram + s_xfer_addr, src, (size_t)n);
    SPU_UNLOCK();
    s_xfer_addr += (unsigned int)n;
    return n;
}

/* symbol_addrs names the upload entry SpuRead; same transfer, same direction. */
unsigned long SpuRead(const unsigned char *src, unsigned long size) {
    return SpuWrite(src, size);
}

long SpuIsTransferCompleted(long mode) { (void)mode; return 1; }

/* The mixer has no reverb unit, so turning it off is a no-op -- but it needs a
 * definition: with none, the name resolves to a weak-zero blob in
 * _autoglobals.c and InitSPUDefaults faults trying to call it. */
void SsUtReverbOff(void) { }

void SpuQuit(void) {
    port_spu_shutdown();
}
