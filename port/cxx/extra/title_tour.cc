/*
 * The levels behind the port's title menu, and what the menu starts.
 * See port/include/title.h; patches.py says where the game calls this.
 */
#include "game.hh"
#include "screen.hh"
#include "asset_names.hh"
#include "cues.hh"
#include "title.h"
#include "view.h"
#include "host_options.h"

extern u8 layout;
extern "C" {
extern u8 stereo, effectVolume, musicVolume;
void StopCDStreaming();
void StartCDAudioForLevel(u8 level, s32 stage);
void SetAudioVolume(u8 level); void SetReverbLevel(u8 level); void SetStereoMode(u8 mode);
void port_saves_start(int slot);
void port_pad_request_quit(void);
int g_titleTouring;
}

static s16 songLevel = -1, songStage;       /* what is being played; -1: not by the menu */
static u8 movingOn;                         /* to the next scene */
static u8 pageWanted, partWanted;           /* the original's page, or the part of a level */
static s8 dirX, dirY;
static s16 middleX, middleY;

/* As OptionsMenu::ApplyControls. */
static void ApplyLayout() {
    static const u8 run[] = { PADRleft, PADRup, PADRdown, PADRright, PADRright };
    static const u8 jump[] = { PADRdown, PADRright, PADRleft, PADRup, PADRdown };
    static const u8 shoot[] = { PADRright, PADRleft, PADRright, PADRleft, PADRleft };
    runButton = run[layout];
    jumpButton = jump[layout];
    shootButton = shoot[layout];
}

/* ---- songs ---- */

struct Song { u8 track, channel; };         /* as in sound.cc: six for each level */
extern Song songs[26 * 6];
enum { MOST_SONGS = 48 };
static u8 songFrom[MOST_SONGS][2], songCount;

/* Every song once, where it is first heard; the title song has a choice of its own. */
static void AddSong(s32 level, s32 stage) {
    const Song &song = songs[level * 6 + stage - 1], &title = songs[0];
    if (song.track >= 5 || (song.track == title.track && song.channel == title.channel)) return;
    for (s32 i = 0; i < songCount; i++) {
        const Song &other = songs[songFrom[i][0] * 6 + songFrom[i][1] - 1];
        if (other.track == song.track && other.channel == song.channel) return;
    }
    if (songCount == MOST_SONGS) return;
    songFrom[songCount][0] = level;
    songFrom[songCount++][1] = stage;
}
extern "C" int port_title_songs(void) {
    if (!songCount) {
        for (s32 i = 0; i < g_titleLevelCount; i++) {
            for (s32 part = 1; part <= g_titleLevels[i].parts; part++) AddSong(g_titleLevels[i].number, part);
        }
        AddSong(5, 6);                      /* the pages before the menu */
    }
    return SONG_FIRST + songCount;
}
extern "C" void port_title_song_from(int choice, int *level, int *stage) {
    *level = 0;
    *stage = 1;
    if (choice < SONG_FIRST || choice >= port_title_songs()) return;
    *level = songFrom[choice - SONG_FIRST][0];
    *stage = songFrom[choice - SONG_FIRST][1];
}

/* level, stage: what is shown. */
static void PlaySong(int level, int stage) {
    int choice = g_host_options.menu_song;
    if (!port_title_own_song() && choice != SONG_SCENERY) port_title_song_from(choice, &level, &stage);
    if (level == songLevel && stage == songStage) return;
    StopCDStreaming();
    StartCDAudioForLevel(level, stage);
    songLevel = level;
    songStage = stage;
}
static u8 songWait;                         /* steps until a new choice is heard */

/* ---- loading ---- */

static void ApplySettings() {
    static u8 done;
    if (done) return;
    done = 1;
    for (s32 i = 0; i < 4; i++) port_title_set(i, port_title_get(i));
}

/* At the start of StartLevel. The title page of the original leads here. */
extern "C" int port_title_start(int stage) {
    GameState *g = g_pGameState;
    if (!movingOn) g_titleTouring = 0;
    ApplyLayout();
    if (stage == 1 && port_title_wanted() && g->level.Level() == 0 && (g->level.Flags() & LEVEL_MENU)) {
        g->level.SeekLevel(0, 0, 0);
        return 99;
    }
    return stage;
}

/* The next level of the running order has been found, but not loaded. */
extern "C" int port_title_find(int stage) {
    GameState *g = g_pGameState;
    ApplySettings();
    g_titleTouring = 0;
    u8 part = partWanted, page = pageWanted;
    partWanted = pageWanted = 0;
    if (g->level.Level()) return part ? part : stage;
    if (g->level.header->stepKind[g->level.step] != STEP_LEVEL || !port_title_wanted()) return stage;
    if (page) return page;
    const TitleScene *s = port_title_scene();
    g->level.SeekLevel(s->level, 0, 0);
    g->level.Advance();
    g_titleTouring = 1;
    return s->stage;
}

extern "C" void port_title_stop_song() { if (!movingOn) StopCDStreaming(); }

extern "C" void port_title_song(int level, int stage) {
    movingOn = 0;
    if (!g_titleTouring) {
        songLevel = -1;
        StartCDAudioForLevel(level, stage);
        return;
    }
    PlaySong(level, stage);
}

/* Which of World's makers are left alone: scenery, platforms and birds. Not
 * enemies, pickups, what harms, makes a noise, or waits for a player. */
extern "C" int port_title_leaves_out(int kind) {
    static const u8 shown[] = {
        1, 5, 6,                            /* platforms */
        12, 17, 18, 19, 20, 21, 49, 50, 51, 57, 58, 59, 62, 63, 64, 90, 91, 92,
        39, 40, 52, 75,                     /* birds */
        45, 94,                             /* bubbles, decorations */
        89, 97, 98, 110, 111,               /* parts of the level itself */
    };
    if (!g_titleTouring) return 0;
    for (u32 i = 0; i < sizeof(shown); i++) if (shown[i] == kind) return 0;
    return 1;
}

/* ---- the camera ---- */

/* Stands in for the player. It is far outside the level, so nothing touches it. */
struct TourCamera : Entity {
    void Tick();
};
static s16 Limit(s32 v, s32 least, s32 most) {
    if (most < least) return (least + most) / 2;
    return v < least ? least : v > most ? most : v;
}
/* 1 if it has to stop where it is. */
static u8 PlaceView() {
    GameState *g = g_pGameState;
    s32 x = middleX - VIEW_W / 2, y = middleY - VIEW_H / 2;
    s16 cx = Limit(x, g_viewMargin, g->levelRight - VIEW_W - g_viewMargin);
    s16 cy = Limit(y, 5 + g_viewMarginY, g->levelBottom - VIEW_H - 5 - g_viewMarginY);
    u8 stuckX = !dirX || (cx - x) * dirX < 0, stuckY = !dirY || (cy - y) * dirY < 0;
    g->camX = cx;
    g->camY = cy;
    return stuckX && stuckY;
}

extern "C" void *port_title_make_player(void *state) {
    GameState *g = (GameState *)state;
    const TitleScene *s = port_title_scene();
    dirX = s->dx;
    dirY = s->dy;
    middleX = s->x < 0 ? g->spawnPoint.x : s->x;
    middleY = s->y;
    if (s->y < 0) {                         /* some start in the air: look at the ground below */
        middleY = g->spawnPoint.y;
        while (middleY < g->levelBottom && !IsSolid(g->TileAt(middleX, middleY))) middleY += 16;
        if (middleY >= g->levelBottom) middleY = g->spawnPoint.y;
        middleY -= 70;
    }
    if (!dirX && !dirY) {                   /* along the longer side, away from the nearer end */
        if (g->levelRight >= g->levelBottom) dirX = middleX * 2 < g->levelRight ? 2 : -2;
        else dirY = middleY * 2 < g->levelBottom ? 2 : -2;
    }
    Entity *e = new Entity(SPR_OBJECT_BALL_COLLECT_ONE, 1000, -8000, -8000, 1);
    e->ctx->visible = 0;
    e->allocSize = 1000;
    e->SetTick((TickFn)&TourCamera::Tick);
    g->camFrozen = 1;
    g->canPause = 0;
    port_view_update();
    PlaceView();
    port_title_shown();
    return e;
}

static u32 since;
void TourCamera::Tick() {
    GameState *g = g_pGameState;
    int a = 0, b = 0;
    if (g->frame == 0) since = 0;
    middleX += dirX;
    middleY += dirY;
    u8 ended = PlaceView();
    if (++since < 250) ended = 0;           /* a level no larger than the picture */
    if (songWait && --songWait == 0) PlaySong(g->level.Level(), g->level.Stage());
    int what = port_title_step(g->pad->pressed, g->pad->held, ended, &a, &b);
    if (what == TITLE_NOTHING) return;
    PlayerState *p = g_pPlayerState;
    g->nextLevel = 99;
    switch (what) {
    case TITLE_SCENE:
        movingOn = 1;
        g->level.SeekLevel(0, 0, 0);
        break;
    case TITLE_NEW_GAME:
        p->Reset();
        port_saves_start(-1);
        g->level.SeekLevel(0, 0, 0);        /* on from the title page, as its button does: */
        g->level.Advance();
        g->nextLevel = 98;                  /* that leaves out Skullmonkey Gate */
        break;
    case TITLE_LOAD:
        port_saves_start(a);
        break;
    case TITLE_LEVEL:
        p->Reset();
        port_saves_start(-1);
        g->level.SeekLevel(a, 1, 1);
        partWanted = b;
        break;
    case TITLE_PASSWORD:
        p->Reset();
        pageWanted = 2;
        g->level.SeekLevel(0, 0, 0);
        break;
    case TITLE_QUIT:
        g->nextLevel = 0;
        port_pad_request_quit();
        break;
    }
}

/* ---- for the menu ---- */

/* Only sounds that are forced are heard while touring; these are in every level. */
extern "C" void port_title_sound(int which) {
    static const u32 sounds[] = { FX_MENU_TOGGLE_UP_DOWN, FX_BUTTON_UNPAUSE, FX_BUTTON_BUZZER };
    PlaySoundEffect(sounds[which], 0xA0, 1);
}
extern "C" int port_title_hush(int force) { return g_titleTouring && !force; }

static int *Kept(int what) {
    static int *const kept[] = { &g_host_options.music, &g_host_options.effects, &g_host_options.stereo, &g_host_options.layout,
                                  &g_host_options.menu_song };
    return kept[what];
}
extern "C" int port_title_get(int what) { return *Kept(what); }
extern "C" void port_title_set(int what, int value) {
    if (*Kept(what) != value) {
        *Kept(what) = value;
        host_options_changed();
    }
    switch (what) {
    case TITLE_MUSIC: if (musicVolume != value) SetAudioVolume(value); break;
    case TITLE_EFFECTS: if (effectVolume != value) SetReverbLevel(value); break;
    case TITLE_STEREO: if (stereo != value + 1) SetStereoMode(value + 1); break;
    case TITLE_LAYOUT:
        layout = value;
        ApplyLayout();
        break;
    case TITLE_SONG: songWait = 15; break;
    }
}
