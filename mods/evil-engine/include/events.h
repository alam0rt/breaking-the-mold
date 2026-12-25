/* =============================================================================
 * events.h  --  what happens in the game, for mods
 * =============================================================================
 * A mod sets EvilMod.event and is told of all of these. So it needs no change to
 * the game's text for them, and two mods can listen to the same thing.
 * Nothing is told in the recorded demos, the menus and the pages with results.
 * What counts leaves out those with `watched`; what belongs to how he moves does not.
 * PORT_LOG_EVENTS=1 logs them all.
 * ========================================================================== */
#ifndef EVIL_EVENTS_H
#define EVIL_EVENTS_H
#ifdef __cplusplus
extern "C" {
#endif

typedef enum EvilWhat {
    /*                     kind                     count                          */
    EVIL_STAGE_START,   /* level                    stage; after a death: `again`  */
    EVIL_STAGE_LEFT,    /* level                    stage; `again` = gave up       */
    EVIL_STEP,          /* -                        steps since the start          */
    EVIL_PICKUP,        /* EVIL_CLAYBALL ...        how many                       */
    EVIL_USED,          /* EVIL_BULLET ...          1                              */
    EVIL_JUMP,          /* 1 = shooting, 2 = after
                           a crouch, as in the original                        */
    EVIL_BOUNCE,        /* 1 = off a checkpoint     how many before it in a row    */
    EVIL_LAND,          /* -                        how fast, pixels a step        */
    EVIL_HURT,          /* 1 = the halo saved him   -                              */
    EVIL_DIED,          /* lives left               -                              */
    EVIL_SECRET,        /* which                    -                              */
    EVIL_ENEMY_BEATEN,  /* SpawnDef::type, or -1    -                              */
    EVIL_CODE,          /* which cheat code; -1 = the level editor went there      */
    EVIL_GAME_NEW,      /* -                        -                              */
    EVIL_GAME_LOADED,   /* the slot                 SavedGame::order               */
    EVIL_GAME_SAVED,    /* the slot                 the order that it has now      */
    EVIL_GAME_FINISHED  /* the score                -                              */
} EvilWhat;

enum {                  /* what he picks up, and uses */
    EVIL_CLAYBALL, EVIL_LIFE, EVIL_BULLET, EVIL_PHOENIX_HAND, EVIL_PHART_HEAD,
    EVIL_UNIVERSE_ENEMA, EVIL_ICON_1970, EVIL_SWIRLY_Q, EVIL_SUPER_WILLIE
};

typedef struct EvilEvent {
    EvilWhat what;
    int   kind, count, again;
    int   x, y;                 /* where in the level: the enemy, or else Klaymen */
    void *who;                  /* the enemy, or else the Player; may be 0 */
    int   watched;              /* 1 = a replay is shown: nothing that counts */
} EvilEvent;

const char *evil_event_name(EvilWhat what);

/* ---- for the calls that ../patches.py puts into the game ------------------ */
void evil_happened(int what, int kind, int count);
void evil_stage(int left);
void evil_game(int what, int kind, int count);
void evil_only_shown(void);     /* this stage is only scenery, until the next one */
void evil_gave_up(void);        /* what starts now is not what comes after this stage */
int  evil_holds(void);          /* 1 = the next stage has to wait */
int  evil_hold(unsigned pressed);           /* pc/evil_pc.c */
void evil_enemy_made(void *enemy, int type);
void evil_gone(void *entity);
void evil_pass_on(const EvilEvent *e);      /* pc/evil_pc.c */
#ifdef __cplusplus
}
#endif
#endif
