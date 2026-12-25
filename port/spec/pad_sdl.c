/* =============================================================================
 * pad_sdl.c  --  PC-port controller replacement: SDL input -> PSX pad (TARGET_PC)
 * =============================================================================
 * Replaces the PlayStation controller. Drains the SDL event queue (keyboard +
 * game controller), packs the state into the 16-bit PSX digital-pad button
 * mask, and exposes it through PadRead(). Also owns the window-close quit signal
 * and the quick keys (pause, fast-forward, fullscreen, volume, screenshot). See docs/plans/pc-port.md CP-1.5.
 *
 * Button-bit layout: the game consumes the word PadRead returns DIRECTLY
 * (main loop: Pad_Update(pad, PadRead(1)); no remap), and its layout is
 * BYTE-SWAPPED relative to the textbook PSX pad word -- ~PAD_DATA_WORD on the
 * PS1 puts the direction byte HIGH and the action byte LOW. Evidence: air
 * steering tests held & 0x2000/0x8000 (right/left), the default action masks
 * are D_800A596C=0x40 (jump=X) / 596E=0x20 (Circle) / 5970=0x80 (run=Square),
 * and the demo replay stream holds 0x80 for run. So:
 *   0x1000 Up     0x2000 Right   0x4000 Down    0x8000 Left
 *   0x0100 Select 0x0800 Start
 *   0x0001 L2     0x0002 R2      0x0004 L1      0x0008 R1
 *   0x0010 /\     0x0020 O       0x0040 X       0x0080 |_|
 * (The standard-layout version of this table shipped first and made live
 * input press the wrong buttons -- keyboard "right" read as Circle etc.)
 * ========================================================================== */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "psyq_pc.h"
#include "port_runtime.h"
#include "port_hal.h"
#include "game_files.h"
#include "host_options.h"
#include "port_hooks.h"
#include "lag.h"
#include "pad_taps.h"

#if defined(PORT_HAVE_SDL2)
#  include <SDL2/SDL.h>
#  define PAD_USE_SDL 1
#else
#  define PAD_USE_SDL 0
#endif

/* Game-logical button bits (byte-swapped PSX word; see header comment). */
#define PAD_SELECT 0x0100
#define PAD_START  0x0800
#define PAD_UP     0x1000
#define PAD_RIGHT  0x2000
#define PAD_DOWN   0x4000
#define PAD_LEFT   0x8000
#define PAD_L2     0x0001
#define PAD_R2     0x0002
#define PAD_L1     0x0004
#define PAD_R1     0x0008
#define PAD_TRI    0x0010
#define PAD_CIRCLE 0x0020
#define PAD_CROSS  0x0040
#define PAD_SQUARE 0x0080

static unsigned s_buttons;      /* 1 = pressed (post-invert convention)      */
static int      s_quit;
#if PAD_USE_SDL
static SDL_GameController *s_controller;
static PadTaps  s_taps;
#endif

void port_pad_init(void) {
    s_buttons = 0;
    s_quit = 0;
#if PAD_USE_SDL
    if (SDL_NumJoysticks() > 0 && SDL_IsGameController(0)) {
        s_controller = SDL_GameControllerOpen(0);
        if (s_controller) {
            port_log("pad: gamepad 0 = %s", SDL_GameControllerName(s_controller));
        }
    }
#endif
}

/* ---- bindings ------------------------------------------------------------- *
 * Up to four keys and four pad buttons for each PSX button. The names are the
 * ones in the settings file, after "key_" and "pad_". */
#define BIND_MAX 4
#define AXIS_BIT 0x100          /* a trigger: SDL has these as axes, not buttons */
#define UNBOUND  (-1)

#if PAD_USE_SDL
typedef struct PadBinding {
    const char *key_name;
    const char *pad_name;
    unsigned    mask;
    int         key[BIND_MAX];
    int         pad[BIND_MAX];
} PadBinding;

#define NO UNBOUND
#define KEY(k) SDL_SCANCODE_##k
#define BTN(b) SDL_CONTROLLER_BUTTON_##b
static PadBinding s_bind[] = {
    { "key_up",       "pad_up",       PAD_UP,     { KEY(UP), KEY(W), NO, NO },             { BTN(DPAD_UP), NO, NO, NO } },
    { "key_down",     "pad_down",     PAD_DOWN,   { KEY(DOWN), KEY(S), NO, NO },           { BTN(DPAD_DOWN), NO, NO, NO } },
    { "key_left",     "pad_left",     PAD_LEFT,   { KEY(LEFT), KEY(A), NO, NO },           { BTN(DPAD_LEFT), NO, NO, NO } },
    { "key_right",    "pad_right",    PAD_RIGHT,  { KEY(RIGHT), KEY(D), NO, NO },          { BTN(DPAD_RIGHT), NO, NO, NO } },
    { "key_cross",    "pad_cross",    PAD_CROSS,  { KEY(SPACE), KEY(K), NO, NO },          { BTN(A), NO, NO, NO } },
    { "key_circle",   "pad_circle",   PAD_CIRCLE, { KEY(LCTRL), KEY(L), NO, NO },          { BTN(B), NO, NO, NO } },
    { "key_square",   "pad_square",   PAD_SQUARE, { KEY(LSHIFT), KEY(J), NO, NO },         { BTN(X), NO, NO, NO } },
    { "key_triangle", "pad_triangle", PAD_TRI,    { KEY(I), NO, NO, NO },                  { BTN(Y), NO, NO, NO } },
    { "key_l1",       "pad_l1",       PAD_L1,     { KEY(Q), NO, NO, NO },                  { BTN(LEFTSHOULDER), NO, NO, NO } },
    { "key_r1",       "pad_r1",       PAD_R1,     { KEY(E), NO, NO, NO },                  { BTN(RIGHTSHOULDER), NO, NO, NO } },
    { "key_l2",       "pad_l2",       PAD_L2,     { KEY(1), NO, NO, NO },                  { AXIS_BIT | SDL_CONTROLLER_AXIS_TRIGGERLEFT, NO, NO, NO } },
    { "key_r2",       "pad_r2",       PAD_R2,     { KEY(3), NO, NO, NO },                  { AXIS_BIT | SDL_CONTROLLER_AXIS_TRIGGERRIGHT, NO, NO, NO } },
    { "key_start",    "pad_start",    PAD_START,  { KEY(RETURN), KEY(ESCAPE), NO, NO },    { BTN(START), NO, NO, NO } },
    { "key_select",   "pad_select",   PAD_SELECT, { KEY(RSHIFT), KEY(TAB), NO, NO },       { BTN(BACK), NO, NO, NO } },
};
#undef NO
#undef KEY
#undef BTN
#define BIND_COUNT ((int)(sizeof(s_bind) / sizeof(s_bind[0])))
#define BINDINGS (sizeof(s_bind) / sizeof(s_bind[0]))

static int button_from_name(const char *name) {
    int b = SDL_GameControllerGetButtonFromString(name);
    if (b != SDL_CONTROLLER_BUTTON_INVALID) return b;
    b = SDL_GameControllerGetAxisFromString(name);
    if (b == SDL_CONTROLLER_AXIS_TRIGGERLEFT || b == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) return AXIS_BIT | b;
    return UNBOUND;
}

/* The settings file lists all the keys first, then all the pad buttons. */
const char *port_pad_binding_name(int i) {
    if (i < BIND_COUNT) return s_bind[i].key_name;
    if (i < BIND_COUNT * 2) return s_bind[i - BIND_COUNT].pad_name;
    return NULL;
}

void port_pad_binding_text(int i, char *buf, int size) {
    int is_pad = i >= BIND_COUNT;
    PadBinding *b = &s_bind[i % BIND_COUNT];
    int n, len = 0;
    buf[0] = 0;
    for (n = 0; n < BIND_MAX; n++) {
        int code = is_pad ? b->pad[n] : b->key[n];
        const char *name;
        if (code == UNBOUND) continue;
        if (!is_pad) name = SDL_GetScancodeName((SDL_Scancode)code);
        else if (code & AXIS_BIT) name = SDL_GameControllerGetStringForAxis((SDL_GameControllerAxis)(code & ~AXIS_BIT));
        else name = SDL_GameControllerGetStringForButton((SDL_GameControllerButton)code);
        len += snprintf(buf + len, (size_t)(size - len), "%s%s", len ? ", " : "", name ? name : "");
        if (len >= size) return;
    }
}

int port_pad_bind(const char *name, char *value) {
    int i, n = 0, is_pad;
    int *slot;
    char *item, *next;

    for (i = 0; port_pad_binding_name(i); i++) {
        if (strcmp(name, port_pad_binding_name(i)) == 0) break;
    }
    if (!port_pad_binding_name(i)) return 0;
    is_pad = i >= BIND_COUNT;
    slot = is_pad ? s_bind[i - BIND_COUNT].pad : s_bind[i].key;

    for (i = 0; i < BIND_MAX; i++) slot[i] = UNBOUND;
    for (item = value; item; item = next) {
        char *end;
        int code;
        next = strchr(item, ',');
        if (next) *next++ = 0;
        while (*item == ' ' || *item == '\t') item++;
        for (end = item + strlen(item); end > item && (end[-1] == ' ' || end[-1] == '\t'); end--) {}
        *end = 0;
        if (!*item) continue;
        if (is_pad) {
            code = button_from_name(item);
        } else {
            code = SDL_GetScancodeFromName(item);
            if (code == SDL_SCANCODE_UNKNOWN) code = UNBOUND;
        }
        if (code == UNBOUND) port_log("options: %s: there is no '%s'", name, item);
        else if (n == BIND_MAX) port_log("options: %s takes only %d", name, BIND_MAX);
        else slot[n++] = code;
    }
    return 1;
}

static unsigned pad_from_controller(void) {
    unsigned b = 0;
    int i, n;
    SDL_GameController *c = s_controller;
    if (!c) {
        return 0;
    }
    for (i = 0; i < BIND_COUNT; i++) {
        for (n = 0; n < BIND_MAX; n++) {
            int code = s_bind[i].pad[n];
            int down;
            if (code == UNBOUND) continue;
            if (code & AXIS_BIT) {      /* triggers are analog: past halfway counts */
                down = SDL_GameControllerGetAxis(c, (SDL_GameControllerAxis)(code & ~AXIS_BIT)) > 0x4000;
            } else {
                down = SDL_GameControllerGetButton(c, (SDL_GameControllerButton)code);
            }
            if (down) b |= s_bind[i].mask;
        }
    }
    /* Left stick as a d-pad fallback. */
    if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTX) < -0x4000) b |= PAD_LEFT;
    if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTX) >  0x4000) b |= PAD_RIGHT;
    if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTY) < -0x4000) b |= PAD_UP;
    if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTY) >  0x4000) b |= PAD_DOWN;
    return b;
}

static unsigned pad_from_keyboard(void) {
    const Uint8 *k = SDL_GetKeyboardState(NULL);
    unsigned b = 0;
    int i, n;
    /* Alt+Enter and Alt+Tab are for the window, not for Start and Select. */
    if (SDL_GetModState() & KMOD_ALT) return 0;
    for (i = 0; i < BIND_COUNT; i++) {
        for (n = 0; n < BIND_MAX; n++) {
            if (s_bind[i].key[n] != UNBOUND && k[s_bind[i].key[n]]) b |= s_bind[i].mask;
        }
    }
    return b;
}

/* ---- presses between two steps -------------------------------------------- *
 * SDL's own state is what is down once all events are read; what happened on the
 * way there is followed here, one event at a time. */
static unsigned char s_key_down[BINDINGS][BIND_MAX], s_pad_down[BINDINGS][BIND_MAX];
static unsigned s_stick;
static unsigned s_event_time;

static void follow_change(void) {
    unsigned b = s_stick;
    int i, n;
    for (i = 0; i < BIND_COUNT; i++) {
        for (n = 0; n < BIND_MAX; n++) {
            if (s_key_down[i][n] || s_pad_down[i][n]) b |= s_bind[i].mask;
        }
    }
    if (b & ~s_taps.live) lag_pressed(s_event_time);
    pad_taps_change(&s_taps, b);
}

static void follow_key(const SDL_KeyboardEvent *key) {
    int i, n, down = key->type == SDL_KEYDOWN;
    if (key->repeat || (down && (key->keysym.mod & KMOD_ALT))) return;
    for (i = 0; i < BIND_COUNT; i++) {
        for (n = 0; n < BIND_MAX; n++) {
            if (s_bind[i].key[n] == (int)key->keysym.scancode) s_key_down[i][n] = down;
        }
    }
    follow_change();
}

static void follow_pad(int code, int down) {
    int i, n;
    for (i = 0; i < BIND_COUNT; i++) {
        for (n = 0; n < BIND_MAX; n++) if (s_bind[i].pad[n] == code) s_pad_down[i][n] = down;
    }
    follow_change();
}

static void follow_axis(const SDL_ControllerAxisEvent *axis) {
    unsigned less = 0, more = 0;
    switch (axis->axis) {
    case SDL_CONTROLLER_AXIS_LEFTX: less = PAD_LEFT; more = PAD_RIGHT; break;
    case SDL_CONTROLLER_AXIS_LEFTY: less = PAD_UP; more = PAD_DOWN; break;
    default:
        follow_pad(AXIS_BIT | axis->axis, axis->value > 0x4000);
        return;
    }
    s_stick &= ~(less | more);
    if (axis->value < -0x4000) s_stick |= less;
    if (axis->value > 0x4000) s_stick |= more;
    follow_change();
}

/* ---- writing ---------------------------------------------------------------- */
void (*g_portTyping)(int c);
static int s_mute;              /* the key that ended it may still be down */

static unsigned keyboard_buttons(void) {
    unsigned b = pad_from_keyboard();
    if (g_portTyping) s_mute = 1;
    else if (!b) s_mute = 0;
    return s_mute ? 0 : b;
}
static void typing_key(const SDL_KeyboardEvent *key) {
    switch (key->keysym.sym) {
    case SDLK_BACKSPACE: g_portTyping(8); break;
    case SDLK_RETURN:
    case SDLK_KP_ENTER:  if (!key->repeat) g_portTyping(13); break;
    case SDLK_ESCAPE:    if (!key->repeat) g_portTyping(27); break;
    }
}

/* All events are read: start the next step from what SDL says is down. */
static void follow_state(void) {
    const Uint8 *k = SDL_GetKeyboardState(NULL);
    int i, n, alt = (SDL_GetModState() & KMOD_ALT) != 0;
    for (i = 0; i < BIND_COUNT; i++) {
        for (n = 0; n < BIND_MAX; n++) {
            s_key_down[i][n] = !alt && s_bind[i].key[n] != UNBOUND && k[s_bind[i].key[n]];
            if (!s_controller) s_pad_down[i][n] = 0;
        }
    }
    if (!s_controller) s_stick = 0;
}

/* ---- quick keys ------------------------------------------------------------ */
static int s_pause_key;         /* frozen by the player */
static int s_unfocused;         /* frozen because another window has the focus */
static int s_redraw;

static void apply_pause(void) {
    int paused = port_pad_paused();
    port_spu_set_paused(paused);
    port_window_show_paused(paused);
}

static void change_volume(int by) {
    int v = g_host_options.volume + by;
    g_host_options.volume = v < 0 ? 0 : v > 100 ? 100 : v;
    port_spu_set_volume(g_host_options.volume);
    host_options_changed();
    port_log("volume %d", g_host_options.volume);
}

/* Keys that mean something else in the title menu than in the game (Escape is Start there),
 * since the last call. */
static int s_menu_keys;
int port_pad_take_menu_keys(void) {
    int was = s_menu_keys;
    s_menu_keys = 0;
    return was;
}

/* PORT_PAD_NAMES=1: as if a controller were plugged in, for tests. */
int port_pad_has_controller(void) {
    return s_controller != NULL || getenv("PORT_PAD_NAMES") != NULL;
}

/* What the player calls a button of the PlayStation pad: the first key that is bound to it,
 * or the button of the controller if one is plugged in. In capitals. */
void port_pad_button_name(unsigned mask, char *out, int size) {
    int pad = port_pad_has_controller(), i, n;
    const char *name = "";
    for (i = 0; i < BIND_COUNT && s_bind[i].mask != mask; i++) { }
    for (n = 0; i < BIND_COUNT && n < BIND_MAX && !*name; n++) {
        int code = pad ? s_bind[i].pad[n] : s_bind[i].key[n];
        if (code == UNBOUND) continue;
        if (!pad) {
            name = SDL_GetKeyName(SDL_GetKeyFromScancode((SDL_Scancode)code));
            if (!*name) name = SDL_GetScancodeName((SDL_Scancode)code);
        } else if (code & AXIS_BIT) {
            name = (code & ~AXIS_BIT) == SDL_CONTROLLER_AXIS_TRIGGERLEFT ? "LEFT TRIGGER" : "RIGHT TRIGGER";
        } else {
            static const char *const k_sony[] = { "CROSS", "CIRCLE", "SQUARE", "TRIANGLE" };
            SDL_GameControllerType type = s_controller ? SDL_GameControllerGetType(s_controller) : SDL_CONTROLLER_TYPE_UNKNOWN;
            int sony = type == SDL_CONTROLLER_TYPE_PS3 || type == SDL_CONTROLLER_TYPE_PS4 || type == SDL_CONTROLLER_TYPE_PS5;
            if (sony && code >= SDL_CONTROLLER_BUTTON_A && code <= SDL_CONTROLLER_BUTTON_Y) name = k_sony[code - SDL_CONTROLLER_BUTTON_A];
            else name = SDL_GameControllerGetStringForButton((SDL_GameControllerButton)code);
        }
    }
    snprintf(out, (size_t)size, "%s", name && *name ? name : "NOTHING");
    for (; *out; out++) if (*out >= 'a' && *out <= 'z') *out -= 'a' - 'A';
}

static void quick_key(const SDL_KeyboardEvent *key) {
    int alt = (key->keysym.mod & KMOD_ALT) != 0;
    int ctrl = (key->keysym.mod & KMOD_CTRL) != 0;

    switch (key->keysym.sym) {      /* these two repeat while held */
    case SDLK_MINUS:  change_volume(-5); return;
    case SDLK_EQUALS: change_volume(5);  return;
    }
    if (key->repeat) return;
    switch (key->keysym.sym) {
    case SDLK_q:      if (ctrl) s_quit = 1; break;
    case SDLK_ESCAPE: s_menu_keys |= MENU_KEY_BACK; break;
    case SDLK_DELETE: s_menu_keys |= MENU_KEY_DELETE; break;
    case SDLK_RETURN: if (alt) port_window_toggle_fullscreen(); break;
    case SDLK_F11:    port_window_toggle_fullscreen(); break;
    case SDLK_F12:    port_gpu_request_screenshot(); s_redraw = 1; break;
    case SDLK_PAUSE:
    case SDLK_p:      s_pause_key = !s_pause_key; apply_pause(); break;
    default:
        if (g_portHooks.key && g_portHooks.key(key->keysym.sym)) s_redraw = 1;
        break;
    }
}

static void open_controller(int device) {
    s_controller = SDL_GameControllerOpen(device);
    if (s_controller) port_log("pad: gamepad = %s", SDL_GameControllerName(s_controller));
}

int port_pad_fast_forward(void) {
    static int typed;           /* until Backspace has been let go */
    int down = SDL_GetKeyboardState(NULL)[SDL_SCANCODE_BACKSPACE];
    typed = g_portTyping || (typed && down);
    return down && !typed;
}

int port_pad_paused(void) {
    return s_pause_key || s_unfocused;
}

int port_pad_take_redraw(void) {
    int r = s_redraw;
    s_redraw = 0;
    return r;
}
#else
const char *port_pad_binding_name(int i) { (void)i; return NULL; }
int  port_pad_bind(const char *name, char *value) { (void)name; (void)value; return 0; }
void port_pad_binding_text(int i, char *buf, int size) { (void)i; (void)size; buf[0] = 0; }
int  port_pad_take_menu_keys(void) { return 0; }
void (*g_portTyping)(int c);
int  port_pad_has_controller(void) { return 0; }
void port_pad_button_name(unsigned mask, char *out, int size) { (void)mask; (void)size; out[0] = 0; }
int  port_pad_fast_forward(void) { return 0; }
int  port_pad_paused(void) { return 0; }
int  port_pad_take_redraw(void) { return 0; }
#endif

void port_pad_poll(void) {
#if PAD_USE_SDL
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        s_event_time = ev.common.timestamp;
        switch (ev.type) {
        case SDL_QUIT:
            s_quit = 1;
            break;
        case SDL_TEXTINPUT: {
            const char *c;
            for (c = ev.text.text; *c && g_portTyping; c++) if (*c >= ' ' && *c < 127) g_portTyping(*c);
            break;
        }
        case SDL_KEYDOWN:
            if (g_portTyping) {
                typing_key(&ev.key);
                break;
            }
            quick_key(&ev.key);
            follow_key(&ev.key);
            break;
        case SDL_KEYUP:
            follow_key(&ev.key);
            break;
        case SDL_DROPFILE:
            game_files_dropped(ev.drop.file);
            SDL_free(ev.drop.file);
            break;
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_CONTROLLERBUTTONUP:
            follow_pad(ev.cbutton.button, ev.type == SDL_CONTROLLERBUTTONDOWN);
            break;
        case SDL_CONTROLLERAXISMOTION:
            follow_axis(&ev.caxis);
            break;
        case SDL_WINDOWEVENT:
            switch (ev.window.event) {
            case SDL_WINDOWEVENT_FOCUS_LOST:
                if (g_host_options.pause_unfocused && !host_options_scripted()) {
                    s_unfocused = 1;
                    apply_pause();
                }
                break;
            case SDL_WINDOWEVENT_FOCUS_GAINED:
                if (s_unfocused) {
                    s_unfocused = 0;
                    apply_pause();
                }
                break;
            case SDL_WINDOWEVENT_EXPOSED:
            case SDL_WINDOWEVENT_SIZE_CHANGED:
                s_redraw = 1;
                break;
            }
            break;
        case SDL_CONTROLLERDEVICEADDED:
            if (!s_controller && SDL_IsGameController(ev.cdevice.which)) {
                open_controller(ev.cdevice.which);
            }
            break;
        case SDL_CONTROLLERDEVICEREMOVED:
            if (s_controller && ev.cdevice.which ==
                SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(s_controller))) {
                int i;
                port_log("pad: gamepad disconnected");
                SDL_GameControllerClose(s_controller);
                s_controller = NULL;
                for (i = 0; i < SDL_NumJoysticks() && !s_controller; i++) {
                    if (SDL_IsGameController(i)) open_controller(i);
                }
            }
            break;
        default:
            break;
        }
    }
    if (port_pad_paused()) pad_taps_forget(&s_taps);
    s_buttons = pad_taps_step(&s_taps, keyboard_buttons() | pad_from_controller());
    lag_step();
    follow_state();
#endif
}

void port_pad_request_quit(void) { s_quit = 1; }

int port_pad_quit_requested(void) {
    return s_quit;
}

/* ---- PSY-Q pad surface --------------------------------------------------- *
 * The game reads pad 1/2 via PadRead(id) -> packed button mask. Bit 16..31 of
 * the return is pad 2; pad 1 in the low 16 bits. Only pad 1 (keyboard) is wired
 * for now; pad 2 reports "nothing pressed". */
/* PORT_AUTOINPUT="frame:mask,frame-frame:mask,..." (mask hex, frames
 * decimal): hold the button mask for the frame range (a bare frame holds 4
 * frames). Headless test driver, game-logical bits (e.g. "200-260:2000"
 * walks right, "230:40" jumps). The boot frame loop calls PadRead ONCE per
 * frame (both pads' halves come from the same word), so every call advances
 * the frame counter. */
u_long PadRead(int id) {
    static long s_calls = 0;
    unsigned inject = 0;
    long frame;
    const char *ai = getenv("PORT_AUTOINPUT");

    frame = s_calls;
    s_calls++;
    if (ai) {
        const char *p = ai;
        while (*p) {
            long f = strtol(p, (char **)&p, 10);
            long g = f + 4;
            unsigned m = 0;
            if (*p == '-') {
                g = strtol(p + 1, (char **)&p, 10) + 1;
            }
            if (*p == ':') {
                m = (unsigned)strtoul(p + 1, (char **)&p, 16);
            }
            if (frame >= f && frame < g) {
                inject |= m;
            }
            if (*p == ',') p++; else break;
        }
    }
    (void)id;
    return (u_long)((s_buttons | inject) & 0xFFFF);
}

void PadInit(int mode)               { (void)mode; }
void InitPAD(char *a, int la, char *b, int lb) { (void)a; (void)la; (void)b; (void)lb; }
void StartPAD(void)                  {}
void StopPAD(void)                   {}
void ChangeClearPAD(int val)         { (void)val; }
