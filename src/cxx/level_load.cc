/*
 * Loading a level, putting the player in it, and the tick of the game itself.
 *
 * @symbol __4FinnP3Padss            CreateFinnPlayerEntity
 * @symbol __4RunnP3Padss            CreateRunnPlayerEntity
 * @symbol __4SoarP3Padss            CreateSoarPlayerEntity
 * @symbol __5GlideP3Padss           CreateGlidePlayerEntity
 * @symbol __11OptionsMenuP3PadPUcUc InitMenuEntity
 * @symbol __13ResultsScreenP3PadUc  CreateResultsScreenEntity
 * @symbol __6PlayerP3PadssUc        CreatePlayerEntity
 * @symbol __13TeleporterOutssi      CreateCameraEntity
 * @symbol __10FrameDrift            InitMenuSpriteEntity
 * @symbol __3HudP3Pad               CreateMenuEntities
 * @symbol __6EntityUisssUc          InitEntitySprite
 * @switch InitializeAndLoadLevel jtbl_80012140
 */
#include "menu.hh"
#include "asset_names.hh"
#include "events.hh"
#include "screen.hh"
#include "effects.hh"
#include "object.hh"
#include "vehicle.hh"
#include "results.hh"
#include "hud.hh"


extern "C" {
extern Pad *D_800A5964;
extern void *D_800A595C;
extern u16 D_800A596C[], D_800A596E[], D_800A5970[];
extern char D_800A608C[], D_800A6094[], D_800A609C[];
extern u8 D_8009D5F8[];
s32 D_800A60A4 = 0;                         /* which menu background comes next */
s32 strcmp(const char *a, const char *b);
void srand(u32 seed);
void FntLoad(s32 x, s32 y);
s32 FntOpen(s32 x, s32 y, s32 w, s32 h, s32 clear, s32 n);
void SetDumpFnt(s32 id);
u8 DisplayLoadingScreen(u16 sector, u16 count, u8 *buffer, u8 least, u8 most);
u8 PlayMovieFromCD(char *name, s32 frames, s32 sectors, u8 *buffer);
u8 PlayMovieFromBLBSectors(u16 sector, u16 count, u8 *buffer);
void UploadAudioToSPU(void *samples, void *table, u32 size);
void StartCDAudioForLevel(u8 level, u8 stage);
void PopSPUUploadBlock();
void StopAllSPUVoices();
void StopCDStreaming();
void InitializePlayerState(PlayerState *s);
void ResetPlayerCollectibles(PlayerState *s);
void ClearSwirlyQCount(PlayerState *s);
void ResetPlayerUnlocksByLevel(PlayerState *s, u8 level);
void FreeAllLayerRenderSlots(void *slots);
void InitEntityDataPointers(Pad *pad, void *data);
void EnableDemoPlaybackMode(Pad *pad, s32 on);
void LoadTileDataToVRAM(GameState *gs);
void InitPlayerSpawnPosition(GameState *gs);
void LoadBGColorFromTileHeader(GameState *gs);
void LoadSecondaryColorFromTileHeader(GameState *gs);
void AddPreInitEntitiesToList(GameState *gs);
void InitTileAttributeState(GameState *gs);
void LoadEntitiesFromAsset501(GameState *gs);
void InitAnimatedTileEntities(GameState *gs);
void InitLayersAndTileState(GameState *gs);
void DisplayTransitionSprite(GameState *gs);
void RestoreCheckpointEntities(GameState *gs);
void SaveCheckpointState(GameState *gs);
void ClearAlternateEntitySpawnFlags(GameState *gs);
void RemapEntityTypesForLevel(GameState *gs);
void SpawnPlayerAndEntities(GameState *gs);
void ClearEntityPoolArray(GameState *gs);
void LoadLevelSpriteAssets(GameState *gs);
void SetCameraPositionDirect(GameState *gs, s16 dx, s16 dy);
u8 GetTileAttributeAtPosition(GameState *gs, s16 x, s16 y);
u8 GetSlopeHeightAtSubpixel(GameState *gs, u8 tile, s16 x);
u8 CheckCheatCodeInput(GameState *gs);
void UnpauseGameAndRestoreEntities(GameState *gs);
void PauseGameAndShowMenu(GameState *gs);
void PauseGameWithFadeOut(GameState *gs);
void SetNextLevelFlagWithFade(GameState *gs);
u8 ToggleMenuOptionState(Entity *hud);
void ToggleMenuSelectionHighlight(Entity *hud);
void RespawnAfterDeath(GameState *gs);
void ClearEntitiesAndFadeToBlack(GameState *gs);
void SpawnEntitiesAlternateSystem(GameState *gs);
void SpawnOnScreenEntities(GameState *gs);
void EntityTickLoopWithCamera(GameState *gs);
u8 SetupAndStartLevel(GameState *gs, u8 which);
}

static inline void UploadSounds(LevelData *level) {
    UploadAudioToSPU(level->Sounds(), level->SoundPalette(), level->SoundsSize());
}
static inline u8 ShowLoading(GameState *gs) {
    return DisplayLoadingScreen(gs->level.Sector(), gs->level.Sectors(), gs->buffer,
        gs->level.MinSeconds(), gs->level.MaxSeconds());
}

/* Load a stage. 99 goes on with the running order of the disc: films, loading
 * screens and then the next level. */
extern "C" u8 InitializeAndLoadLevel(GameState *gs, u8 stage) {
    SCREEN->SetBackground(0, 0, 0);
    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
    WaitForVBlankIfNeeded(g_pBlbHeapBase);
    u8 skipped = 0;
    gs->FreeTiles();
    gs->FreePalettes();
    gs->ClearDefs();
    PopSPUUploadBlock();
    if (stage == 99) {
        PopSPUUploadBlock();
        stage = 1;
        u8 mode;
        do {
            mode = gs->level.Advance();
            switch (mode) {
            case 0:
                gs->level.SeekLevel(0, 1, 0);
                break;
            case 4:
            case 5:
                FlushDebugFontAndEndFrame(g_pBlbHeapBase);
                WaitForVBlankIfNeeded(g_pBlbHeapBase);
                skipped = !ShowLoading(gs);
                if (skipped) {
                    gs->level.SeekLevel(0, 1, 0);
                    mode = gs->level.Advance();
                    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
                    WaitForVBlankIfNeeded(g_pBlbHeapBase);
                    ShowLoading(gs);
                    gs->level.SeekLevel(g_pPlayerState->p00[0], 0, 0);
                    stage = g_pPlayerState->p00[1];
                    InitializePlayerState(g_pPlayerState);
                }
                break;
            case 1:
                if (strcmp(gs->level.Movie(), D_800A608C) == 0 && g_pPlayerState->swirlyQTotal < 48) break;
                if (PlayMovieFromCD(gs->level.MoviePath(), gs->level.MovieReserved(), gs->level.MovieSectors(), gs->buffer)) break;
                if (strcmp(gs->level.StepId(), D_800A6094) != 0) break;
                gs->level.Advance();
                gs->level.Advance();
                gs->level.Advance();
                break;
            case 2:
                if (PlayMovieFromBLBSectors(gs->level.Sector(), gs->level.Sectors(), gs->buffer)) break;
                if (strcmp(gs->level.StepId(), D_800A609C) != 0) break;
                gs->level.Advance();
                break;
            }
        } while (mode != 3 && mode != 6);
        gs->level.LoadLevel(gs->buffer);
        UploadSounds(&gs->level);
    }
    /* The menu's title page takes turns between three backgrounds. */
    if (gs->level.Level() == 0 && stage == 1) {
        s32 turn = D_800A60A4;
        if (turn == 4) {
            stage = 5;
            D_800A60A4 = 0;
        } else {
            if (turn == 0 || turn == 2) stage = 1;
            else stage = 6;
            D_800A60A4 = turn + 1;
        }
    }
    gs->level.LoadStage(stage, 1);
    UploadSounds(&gs->level);
    s32 whole = gs->level.LevelSize();
    s32 kept = (gs->level.StageSize() + 15) & ~15;
    if (kept == 0) kept = whole;
    s32 spare = whole - kept;
    u8 *start = gs->buffer + kept;
    InitHeapConfig(g_pBlbHeapBase, start, 0x801FC000 - (s32)start);
    InitHeapFreeList(g_pBlbHeapBase);
    void *hold = 0;
    if (spare) hold = AllocateFromHeap(g_pBlbHeapBase, 1, spare, 1);
    ClearHeapBlocks(g_pBlbHeapBase, 0xEEEEEEEE);
    s32 a = gs->level.TexturePages(0);
    s32 b = gs->level.TexturePages(1);
    if (!a && !b) b = 2;
    InitVRAMSlotTable(g_pBlbHeapBase, a, b);
    gs->tileCount = 0;
    gs->tiles = 0;
    gs->SetTick((TickFn)&GameState::Tick);
    gs->SetEvent((EventFn)&GameState::Event);
    gs->ticking = 0;
    gs->drawing = 0;
    gs->solids = 0;
    gs->defs = 0;
    gs->subject = 0;
    gs->player = 0;
    gs->camVelX = 0;
    gs->camVelY = 0;
    gs->limitLeft = 0;
    gs->limitTop = 0;
    gs->limitRight = 0;
    gs->limitBottom = 0;
    gs->bouncing = 0;
    gs->camSubX = 0;
    gs->camSubY = 0;
    gs->camLow = 0;
    gs->lookBehind = 0;
    gs->shake = 0;
    gs->lastSeen.x = 0;
    gs->lastSeen.y = 0;
    gs->removing = 0;
    gs->removingShape = 0;
    gs->zones = 0;
    gs->zoneCount = 0;
    gs->makers = 0;
    gs->makerCount = 0;
    gs->camX = 0;
    gs->camY = 0;
    gs->frame = 0;
    gs->palettes = 0;
    gs->paletteCount = 0;
    gs->camFrozen = 0;
    gs->lead.x = 0;
    gs->lead.y = 0;
    gs->lookAhead = 40;
    LoadTileDataToVRAM(gs);
    gs->level.LoadStage(stage, 0);
    if (hold) FreeFromHeap(g_pBlbHeapBase, hold, spare, 1);
    ClearHeapBlocks(g_pBlbHeapBase, 0xEEEEEEEE);
    SCREEN->lowest = SCREEN->unitsLeft;
    InitPlayerSpawnPosition(gs);
    LoadBGColorFromTileHeader(gs);
    LoadSecondaryColorFromTileHeader(gs);
    AddPreInitEntitiesToList(gs);
    InitTileAttributeState(gs);
    LoadEntitiesFromAsset501(gs);
    InitAnimatedTileEntities(gs);
    InitLayersAndTileState(gs);
    return skipped;
}

/* End the running level and start another. */
extern "C" u8 SetupAndStartLevel(GameState *gs, u8 stage) {
    StopAllSPUVoices();
    StopCDStreaming();
    ClearOrderingTables(g_pBlbHeapBase);
    DrawSync(0);
    if (stage == 98) {
        gs->level.Advance();
        gs->level.Advance();
        stage = 99;
    }
    if (stage < 98 || (stage == 99 && gs->level.NextKind() == 6)) DisplayTransitionSprite(gs);
    FntLoad(0x3C0, 0x100);
    SetDumpFnt(FntOpen(16, 32, 288, 200, 0, 512));
    if (gs->worldFrozen) {
        RestoreCheckpointEntities(gs);
        gs->freezeWorld = 0;
    }
    if (gs->savedDefs) {
        gs->defs = gs->savedDefs;
        gs->savedDefs = 0;
    }
    if (gs->pool) {
        FreeFromHeap(g_pBlbHeapBase, gs->pool, 0, 0);
        gs->pool = 0;
    }
    gs->resumed = 0;
    gs->resumeMode = 0;
    gs->SetResumeTint(0x40, 0x40, 0x40);
    gs->resumeSmall = 0;
    gs->levelOver = 0;
    gs->quit = 0;
    gs->nextLevel = 0;
    gs->playerDead = 0;
    gs->deathShown = 0;
    gs->worldFrozen = 0;
    gs->frame = 0;
    gs->FreeLists();
    FreeAllLayerRenderSlots(D_800A595C);
    SCREEN->nextCell = 0;
    ResetPlayerCollectibles(g_pPlayerState);
    if (stage >= 98) ClearSwirlyQCount(g_pPlayerState);
    u8 skipped = InitializeAndLoadLevel(gs, stage);
    u8 level = g_pGameState->level.Level();
    if (level) {
        g_pPlayerState->p00[0] = level;
        g_pPlayerState->p00[1] = gs->level.Stage();
    }
    gs->paths = gs->level.Paths();
    gs->pathCount = gs->level.PathCount();
    ClearAlternateEntitySpawnFlags(gs);
    gs->SetTick((TickFn)&GameState::Tick);
    RemapEntityTypesForLevel(gs);
    gs->makers = (MakeFn *)D_8009D5F8;
    gs->makerCount = 121;
    StartCDAudioForLevel(gs->level.Level(), gs->level.Stage());
    if (gs->demo) {
        D_800A596C[0] = 0x40;
        D_800A596E[0] = 0x20;
        D_800A5970[0] = 0x80;
        srand(1);
        InitEntityDataPointers(gs->pad, gs->level.Demo());
        EnableDemoPlaybackMode(gs->pad, 1);
        Entity *sign = new Entity(SPR_OPTION_DEMO_TEXT, 30000, 160, 32, 0);
        sign->SetXform(&Placed::FixedX);
        sign->SetYform(&Placed::FixedY);
        sign->ctx->SetBlend(1);
        gs->Add(sign);
    }
    g_pPlayerState->secrets += gs->level.Secrets();
    bool normal = !(gs->level.Flags() & LEVEL_MENU) && !(gs->level.Flags() & LEVEL_RESULTS);
    if (normal) ResetPlayerUnlocksByLevel(g_pPlayerState, g_pGameState->level.Level());
    SpawnPlayerAndEntities(gs);
    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
    return skipped;
}

/* The level's flags say what sort of player it has. */
extern "C" void SpawnPlayerAndEntities(GameState *gs) {
    gs->bonusLevel = (gs->level.Flags() & LEVEL_BONUS) != 0;
    gs->bonusTarget = gs->level.BonusTarget();
    gs->canPause = 1;
    if (gs->level.Level() == 0) gs->canPause = 0;
    if (gs->level.Flags() & LEVEL_TINY) gs->worldScale = 0x8000;
    else if (gs->level.Flags() & LEVEL_SMALL) gs->worldScale = 0xC000;
    else gs->worldScale = 0x10000;
    u8 tile = GetTileAttributeAtPosition(gs, gs->spawnPoint.x, gs->spawnPoint.y + 1);
    if (tile != 0x65 && tile && tile < 0x3C)
        gs->spawnPoint.y = ((gs->spawnPoint.y + 1) & ~0xF) - (GetSlopeHeightAtSubpixel(gs, tile, gs->spawnPoint.x) - 15);
    bool needsPool = (gs->level.Flags() & LEVEL_POLYGONS) || (gs->level.Flags() & LEVEL_GLIDE);
    if (needsPool) {
        if (!gs->pool) gs->pool = AllocateFromHeap(g_pBlbHeapBase, 4, 0x100, 0);
        ClearEntityPoolArray(gs);
    }
    Entity *e;
    if (gs->level.Flags() & LEVEL_FINN) {
        gs->look.x = 0;
        gs->look.y = -80;
        e = new Finn(D_800A5964, gs->spawnPoint.x, gs->spawnPoint.y);
        ((Finn *)e)->input = gs->pad;
        gs->lead.x = 0;
        gs->lead.y = 0;
        gs->lookAhead = 0;
        gs->player = e;
        SetCameraPositionDirect(gs, 0, 0);
    } else if (gs->level.Flags() & LEVEL_MENU) {
        gs->look.x = 0;
        gs->look.y = 0;
        e = new OptionsMenu(D_800A5964, gs->password, gs->menuStage);
        ((OptionsMenu *)e)->pad = gs->pad;
        gs->player = e;
        SetCameraPositionDirect(gs, 0, 0);
    } else if (gs->level.Flags() & LEVEL_RESULTS) {
        gs->look.x = 0;
        gs->look.y = 0;
        e = new ResultsScreen(D_800A5964, gs->bossPlayer);
        ((ResultsScreen *)e)->pad = gs->pad;
        gs->lead.x = 0;
        gs->lead.y = 0;
        gs->lookAhead = 0;
        gs->player = e;
        SetCameraPositionDirect(gs, 0, 0);
    } else if (gs->level.Flags() & LEVEL_RUNN) {
        gs->look.x = 40;
        gs->look.y = -48;
        e = new Runn(D_800A5964, gs->spawnPoint.x, gs->spawnPoint.y);
        ((Runn *)e)->input = gs->pad;
        gs->player = e;
        SetCameraPositionDirect(gs, 0, 0);
    } else if (gs->level.Flags() & LEVEL_SOAR) {
        gs->look.x = 40;
        gs->look.y = -96;
        e = new Soar(D_800A5964, gs->spawnPoint.x, gs->spawnPoint.y - 0x80);
        ((Soar *)e)->input = gs->pad;
        gs->player = e;
        gs->Add(new TeleporterOut(gs->spawnPoint.x, gs->spawnPoint.y - 0x80, 0xA000));
        SetCameraPositionDirect(gs, 0, 0x80);
    } else if (gs->level.Flags() & LEVEL_GLIDE) {
        gs->look.x = 0;
        gs->look.y = 0;
        e = new Glide(D_800A5964, gs->spawnPoint.x, gs->spawnPoint.y);
        ((Glide *)e)->input = gs->pad;
        gs->lead.x = 0;
        gs->lead.y = 0;
        gs->lookAhead = 0;
        gs->player = e;
        SetCameraPositionDirect(gs, 0, 0);
    } else {
        gs->look.x = 40;
        gs->look.y = -48;
        e = new Player(D_800A5964, gs->spawnPoint.x, gs->spawnPoint.y, (gs->level.Flags() & LEVEL_NO_TELEPORTER) == 0);
        ((Player *)e)->pInput = gs->pad;
        gs->player = e;
        if (!gs->resumed && !(gs->level.Flags() & LEVEL_NO_TELEPORTER)) {
            gs->Add(new TeleporterOut(gs->spawnPoint.x, gs->spawnPoint.y, 0));
            SetCameraPositionDirect(gs, 0, 0x60);
        } else {
            SetCameraPositionDirect(gs, 0, 0);
        }
    }
    gs->Add(e);
    gs->subject = e;
    LoadLevelSpriteAssets(gs);
    if (gs->level.Flags() & LEVEL_FRAME_DRIFT) {
        FrameDrift *m = new FrameDrift;
        gs->AddTicking(m);
        gs->AddDrawing(m->effect);
    }
    gs->hud = (Entity *)new Hud(gs->pad);
    gs->AddTicking(gs->hud);
    if (gs->level.Level()) gs->hud->Send(EV_COUNTER, 2, 0);
}

static inline void BackToTitle(GameState *gs) {
    if (!SetupAndStartLevel(gs, 99)) initPlayerState(g_pPlayerState);
}

/* The tick of the game itself: pausing, the codes, and leaving the level. */
void GameState::Tick() {
    if (pauseTimer) {
        if (--pauseTimer == 0 && unpauseAtZero) UnpauseGameAndRestoreEntities(this);
    } else if (pad->pressed & 0x800) {
        if (paused) {
            u8 choice = ToggleMenuOptionState(hud);
            if (choice == 1) PauseGameWithFadeOut(this);
            else if (choice == 2) SetNextLevelFlagWithFade(this);
        } else if (frameStep) {
            frozen = !frozen;
        } else if (canPause) {
            PauseGameAndShowMenu(this);
        }
    } else if (paused) {
        if ((pad->pressed & 0x1000) || (pad->pressed & 0x4000)) {
            ToggleMenuSelectionHighlight(hud);
        } else if (pad->pressed & 0x40) {
            u8 choice = ToggleMenuOptionState(hud);
            if (choice == 1) PauseGameWithFadeOut(this);
            else if (choice == 2) SetNextLevelFlagWithFade(this);
        }
        if (!(pad->pressed & 0x40) && CheckCheatCodeInput(this)) PauseGameWithFadeOut(this);
    }
    if (frozen && !(pad->pressed & 0x800) && CheckCheatCodeInput(this)) {
        if (frozen) frozen = 0;
        else PauseGameWithFadeOut(this);
    }
    if (!paused) {
        if (levelOver) {
            if (bonusLevel) {
                SetupAndStartLevel(this, bonusTarget);
            } else if (!g_pPlayerState->lives) {
                level.SeekLast();
                BackToTitle(this);
            } else {
                RespawnAfterDeath(this);
            }
        } else if (quit) {
            level.SeekLevel(0, 1, 0);
            BackToTitle(this);
        }
        if (nextLevel) SetupAndStartLevel(this, nextLevel);
        if (freezeWorld && !worldFrozen) SaveCheckpointState(this);
        if (!freezeWorld && worldFrozen) RestoreCheckpointEntities(this);
        if (playerDead && !deathShown) ClearEntitiesAndFadeToBlack(this);
    }
    if (demo && !pad->playing) {
        demo = 0;
        level.SeekLevel(0, 1, 0);
        BackToTitle(this);
    }
    if (!paused && !worldFrozen) {
        SpawnEntitiesAlternateSystem(this);
        SpawnOnScreenEntities(this);
    }
    if (!frozen) EntityTickLoopWithCamera(this);
    if (!paused && playerDead && !deathShown) ClearEntitiesAndFadeToBlack(this);
}
