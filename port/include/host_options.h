/* =============================================================================
 * host_options.h  --  the player's settings for the PC port
 * =============================================================================
 * Kept in an .ini file (see host_options.c). These are about
 * the window, the sound level, the speed the frames are shown at and which key
 * means which button. Only "wide" reaches the game: things are made and kept
 * as far to the sides as the picture goes.
 * ========================================================================== */
#ifndef HOST_OPTIONS_H
#define HOST_OPTIONS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct HostOptions {
    int fullscreen;         /* start in fullscreen                             */
    int window_scale;       /* window size, in multiples of 320x240            */
    int wide;               /* show more of the level in a wide window         */
    int zoom;               /* window pixels to one of the game's; 0 = 240 high */
    int integer_scale;      /* only whole multiples: even pixels, wider bars   */
    int vsync;
    int smooth;             /* pictures between two steps, see smooth.h        */
    int pause_unfocused;    /* freeze while another window has the focus       */
    int super;              /* "Super Clay Boy", see super.h                  */
    int films;              /* show the films and the pages before the menu    */
    int volume;             /* 0..100                                          */
    int menu;               /* 1 = the port's title menu, see title.h          */
    int music, effects;     /* 0..4, as on the original's sound page           */
    int stereo;
    int layout;             /* 0..4, as on the original's controls page        */
    int menu_font;          /* 0 = the pen of the game's pages, 1 = the debug menu's */
    int menu_song;          /* what the title menu plays: TITLE_SONG in title.h */
} HostOptions;

extern HostOptions g_host_options;

/* 1 when a test drives the port (PORT_MAX_FRAMES, PORT_AUTOINPUT, a capture or
 * a trace). Such a run ignores the settings file, so that it gives the same
 * result on every machine, and never stops for a lost focus. */
int  host_options_scripted(void);

void host_options_load(void);        /* reads the file, or writes a new one    */
void host_options_changed(void);     /* a setting was changed while playing    */
void host_options_save(void);        /* writes the file if one was changed     */
const char *host_options_dir(void);  /* with a trailing separator, or ""       */

/* ---- pad_sdl.c: which key and which pad button is which PSX button -------- */
const char *port_pad_binding_name(int i);              /* NULL after the last  */
int  port_pad_bind(const char *name, char *value);     /* 0 = no such binding  */
void port_pad_binding_text(int i, char *buf, int size);

enum { MENU_KEY_BACK = 1, MENU_KEY_DELETE = 2 };
int  port_pad_take_menu_keys(void);
int  port_pad_has_controller(void);
void port_pad_button_name(unsigned mask, char *out, int size);     /* for the player to read */

/* ---- what the quick keys ask for ------------------------------------------ */
int  port_pad_paused(void);          /* frozen by the player or a lost focus   */
int  port_pad_fast_forward(void);
int  port_pad_take_redraw(void);     /* the window needs its picture again     */
void port_gpu_redraw(void);          /* draw the last frame once more          */
void port_gpu_request_screenshot(void);
void port_gpu_set_vsync(int on);
void port_gpu_next_zoom(void);
int  port_gpu_zoom_steps(void);      /* how many there are for this window      */
int  port_window_refresh(void);      /* pictures a second the monitor shows    */
void port_window_toggle_fullscreen(void);
void port_window_toggle_wide(void);
void port_window_show_paused(int paused);
void port_spu_set_paused(int paused);
void port_spu_set_volume(int percent);

#ifdef __cplusplus
}
#endif

#endif /* HOST_OPTIONS_H */
