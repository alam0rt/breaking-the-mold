/* =============================================================================
 * port_hooks.h  --  where something else can take part in the port
 * =============================================================================
 * All of these are empty in the plain port, which knows nothing about who fills
 * them. mods/evil-engine does, and passes them on to the mods.
 * ========================================================================== */
#ifndef PORT_HOOKS_H
#define PORT_HOOKS_H

#include "host_options.h"

#ifdef __cplusplus
extern "C" {
#endif

/* How far a packet is to be moved when the last picture is drawn again. */
typedef struct PacketMove {
    float x, y;                         /* the whole packet                         */
    int   points;                       /* a polygon that changes shape: how many   */
    float px[4], py[4];                 /* ... and each point, instead of x and y   */
} PacketMove;

typedef struct PortHooks {
    const PortSetting *(*setting)(int i);   /* more settings; 0 after the last      */
    int  (*key)(int sym);               /* an SDL key went down; 1 = it was for us  */
    void (*loop)(void);                 /* before each step, outside of the game    */
    void (*frame)(void);                /* at the start of each step                */
    int  (*show)(void);                 /* shows the step and waits; 0 = the port is to */
    void (*draw_over)(void);            /* over the finished picture                */
    void (*quit)(void);
    int  (*song)(int level, int stage); /* 1 = music for the first level is started */
    /* A game was saved (1), or goes on from there or begins (0). slot: port_saves.h; -1 = a new game. */
    void (*game)(int saved, int slot);
    unsigned char (*mode)(void);        /* SavedGame::mode of the game that is played */
    int  (*kept)(const PortSetting *s, int *value);     /* 1 = this is what goes into the file */
    /* The renderer: a packet was queued, the list is complete, and where a packet
     * goes when `back` (1 to 0) of the last step is still to come (0 = with its layer). */
    void (*packet)(void *packet);
    void (*packets_ready)(void);
    int  (*packet_move)(void *packet, float back, PacketMove *out);
    void (*layer_made)(void *grid);     /* a tile layer, maybe where an old one was */
    /* A shaded and textured quad whose first two corners are further from the eye:
     * how big things are there, compared with the other two (0.5 = twice as far).
     * It is drawn as such, without the console's bends. 0 = as the console does. */
    float (*quad_depth)(void *packet);
    /* On the sound thread, 44100 Hz, left and right in turn: what the game's voices sound
     * like, and then the music by itself (music = 1). It may be changed. */
    void (*sound)(short *lr, int frames, int music);
    /* 1 = where the game draws its last picture again, all of it is drawn. The console
     * leaves out what is to the right of its 256th pixel. */
    int  (*whole_echo)(void);
} PortHooks;
extern PortHooks g_portHooks;

#ifdef __cplusplus
}
#endif
#endif
