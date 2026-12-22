/*
 * @const PlatformShowAndActivate D_800A5AF0
 */
#include "game.hh"

struct Teleporter : Entity {
    s32 p100, savedScale;                   /* 104 */
    Entity *child;                          /* 108 */
    void Update() asm("EntityUpdateCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("TeleporterPortalEventHandler");
};

struct TimedPlatformDef { s32 p00[3], group; };             /* 0C */
struct TimedPlatform : Entity {
    u8 shown, expired, p102[2];             /* 100 */
    TimedPlatformDef *def;                  /* 104 */
    void ShowAndActivate() asm("PlatformShowAndActivate");
};
struct SoundInfo { u8 p00[0x16], flags; };
struct SoundEmitter : EntityBase { SoundInfo *info; s32 voice; s16 x; }; /* 1C, 20, 24 */

extern "C" {
void CheckAndDisableSpawnRefOffscreen(Entity *e);
void SetVoicePanning(s32 voice, s32 pan);
u8 IsEntityOffScreen_EntityLoop(GameState *gs, void *info);

void TeleporterExitState(Teleporter *e) {
    if (e->child) e->child->ctx->visible = 0;
    e->baseScaleX = e->savedScale;
    e->baseScaleY = e->savedScale;
    e->SetTick((TickFn)&Teleporter::Update);
    e->SetEvent((EventFn)&Teleporter::OnEvent);
    SetEntitySpriteId(e, 0x1A2AB594, 1);
    EntitySetRenderFlags(e, 0);
}

void PlatformTimerTickCallback(TimedPlatform *e) {
    if (e->shown) {
        if (e->expired) g_pGameState->Send(3, 0, e);
    } else if (g_pGameState->level[0x88] == e->def->group) EntitySetState(e, (TickFn)&TimedPlatform::ShowAndActivate);
    EntityUpdateCallback(e);
    CheckAndDisableSpawnRefOffscreen(e);
}

void SoundEmitterWithPanningTick(SoundEmitter *e) {
    s32 x = e->x;
    x -= g_pGameState->camX;
    SetVoicePanning(e->voice, x);
    if (e->info && IsEntityOffScreen_EntityLoop(g_pGameState, e->info)) {
        e->info->flags &= 0xFE;
        e->info = 0;
        g_pGameState->Send(3, 1, (Entity *)e);
    }
}
}
