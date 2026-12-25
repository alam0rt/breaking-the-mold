/* =============================================================================
 * host_options.h  --  the player's settings for the PC port
 * =============================================================================
 * Kept in an .ini file (see host_options.c). These are about
 * the window, the sound level, the speed the frames are shown at and which key
 * means which button. None of them reaches the game.
 * ========================================================================== */
#ifndef HOST_OPTIONS_H
#define HOST_OPTIONS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct HostOptions {
    int fullscreen;         /* start in fullscreen                             */
    int window_scale;       /* window size, in multiples of 320x240            */
    int integer_scale;      /* only whole multiples: even pixels, wider bars   */
    int vsync;
    int pause_unfocused;    /* freeze while another window has the focus       */
    int films;              /* show the films and the pages before the menu    */
    int volume;             /* 0..100                                          */
    char game[1024];        /* the player's copy of the game: game_files.c, library.c */
} HostOptions;

extern HostOptions g_host_options;

/* A setting: a line in the file, and for a menu that wants to show it, a name
 * and what it does. The port has its own; g_portHooks.setting gives more. */
enum { SETTING_FILE_ONLY, SETTING_PICTURE, SETTING_GAME, SETTING_SOUND, SETTING_CONTROLS, SETTING_UI, SETTING_GROUPS };
typedef struct PortSetting {
    const char *name;                       /* in the file                     */
    int  *value;
    int   min, max;                         /* 0 and 1: on or off              */
    const char *help;                       /* in the file                     */
    int   group;
    const char *label, *hint;               /* in capitals                     */
    const char *key;                        /* that changes it at any time     */
    int   step;                             /* 0 = 1                           */
    int  (*move)(int by);                   /* instead of adding; 0 = no further */
    void (*changed)(void);
    void (*text)(char *out, unsigned size);     /* instead of the number       */
    void (*describe)(char *out, unsigned size); /* instead of hint             */
    int  (*locked)(void);                   /* 1 = counts as off for now, 2 = as it is; cannot be changed */
    int   looks;                            /* 1 = promises that it never changes how the game plays */
    int   play;                             /* not for the port: mods/evil-engine/include/play.h */
} PortSetting;
const PortSetting *host_setting(int i);     /* 0 after the last                */
int  host_setting_move(const PortSetting *s, int by);   /* 1 = it changed      */
void host_setting_text(const PortSetting *s, char *out, unsigned size);

/* 1 when a test drives the port (PORT_MAX_FRAMES, PORT_AUTOINPUT, a capture or
 * a trace). Such a run ignores the settings file, so that it gives the same
 * result on every machine, and never stops for a lost focus. */
int  host_options_scripted(void);
/* 0 in a test, and when there is something to do without a player (g_portJob): saves, records and
 * replays are left alone then. */
int  host_options_keeps(void);

void host_options_load(void);        /* reads the file, or writes a new one    */
void host_options_changed(void);     /* a setting was changed while playing    */
int  host_options_save(void);        /* writes the file if one was changed. 0 = it cannot */
const char *host_options_dir(void);  /* with a trailing separator, or ""       */

/* ---- pad_sdl.c: which key and which pad button is which PSX button -------- */
const char *port_pad_binding_name(int i);              /* NULL after the last  */
int  port_pad_bind(const char *name, char *value);     /* 0 = no such binding  */
void port_pad_binding_text(int i, char *buf, int size);

enum { MENU_KEY_BACK = 1, MENU_KEY_DELETE = 2 };
int  port_pad_take_menu_keys(void);
int  port_pad_has_controller(void);
/* While this is set the keyboard writes: each letter goes there, and 8 = Backspace, 13 = Enter, 27 = Escape.
 * No key is a button or a quick key then, nor afterwards until it has been let go. */
extern void (*g_portTyping)(int c);
void port_pad_button_name(unsigned mask, char *out, int size);     /* for the player to read */

/* ---- what the quick keys ask for ------------------------------------------ */
int  port_pad_paused(void);          /* frozen by the player or a lost focus   */
int  port_pad_fast_forward(void);
int  port_pad_take_redraw(void);     /* the window needs its picture again     */
void port_gpu_redraw(void);          /* draw the last frame once more          */
void port_gpu_request_screenshot(void);
void port_gpu_set_vsync(int on);
int  port_window_refresh(void);      /* pictures a second the monitor shows    */
void port_window_toggle_fullscreen(void);
void port_window_show_paused(int paused);
void port_spu_set_paused(int paused);
void port_spu_set_volume(int percent);

#ifdef __cplusplus
}
#endif

#endif /* HOST_OPTIONS_H */
