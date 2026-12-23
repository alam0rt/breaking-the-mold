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
#include "pad.hh"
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
extern u16 jumpWith[] asm("D_800A596C"), shootWith[] asm("D_800A596E"), runWith[] asm("D_800A5970");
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
void AddPreInitEntitiesToList(GameState *gs);
void LoadEntitiesFromAsset501(GameState *gs);
void RemapEntityTypesForLevel(GameState *gs);
u8 ToggleMenuOptionState(Entity *hud);
void ToggleMenuSelectionHighlight(Entity *hud);
void EntityTickLoopWithCamera(GameState *gs);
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
u8 GameState::LoadLevel(u8 stage) {
    SCREEN->SetBackground(0, 0, 0);
    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
    WaitForVBlankIfNeeded(g_pBlbHeapBase);
    u8 skipped = 0;
    FreeTiles();
    FreePalettes();
    ClearDefs();
    PopSPUUploadBlock();
    if (stage == 99) {
        PopSPUUploadBlock();
        stage = 1;
        u8 mode;
        do {
            mode = level.Advance();
            switch (mode) {
            case 0:
                level.SeekLevel(0, 1, 0);
                break;
            case 4:
            case 5:
                FlushDebugFontAndEndFrame(g_pBlbHeapBase);
                WaitForVBlankIfNeeded(g_pBlbHeapBase);
                skipped = !ShowLoading(this);
                if (skipped) {
                    level.SeekLevel(0, 1, 0);
                    mode = level.Advance();
                    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
                    WaitForVBlankIfNeeded(g_pBlbHeapBase);
                    ShowLoading(this);
                    level.SeekLevel(g_pPlayerState->p00[0], 0, 0);
                    stage = g_pPlayerState->p00[1];
                    InitializePlayerState(g_pPlayerState);
                }
                break;
            case 1:
                if (strcmp(level.Movie(), D_800A608C) == 0 && g_pPlayerState->swirlyQTotal < 48) break;
                if (PlayMovieFromCD(level.MoviePath(), level.MovieReserved(), level.MovieSectors(), buffer)) break;
                if (strcmp(level.StepId(), D_800A6094) != 0) break;
                level.Advance();
                level.Advance();
                level.Advance();
                break;
            case 2:
                if (PlayMovieFromBLBSectors(level.Sector(), level.Sectors(), buffer)) break;
                if (strcmp(level.StepId(), D_800A609C) != 0) break;
                level.Advance();
                break;
            }
        } while (mode != 3 && mode != 6);
        level.LoadLevel(buffer);
        UploadSounds(&level);
    }
    /* The menu's title page takes turns between three backgrounds. */
    if (level.Level() == 0 && stage == 1) {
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
    level.LoadStage(stage, 1);
    UploadSounds(&level);
    s32 whole = level.LevelSize();
    s32 kept = (level.StageSize() + 15) & ~15;
    if (kept == 0) kept = whole;
    s32 spare = whole - kept;
    u8 *start = buffer + kept;
    InitHeapConfig(g_pBlbHeapBase, start, 0x801FC000 - (s32)start);
    InitHeapFreeList(g_pBlbHeapBase);
    void *hold = 0;
    if (spare) hold = AllocateFromHeap(g_pBlbHeapBase, 1, spare, 1);
    ClearHeapBlocks(g_pBlbHeapBase, 0xEEEEEEEE);
    s32 a = level.TexturePages(0);
    s32 b = level.TexturePages(1);
    if (!a && !b) b = 2;
    InitVRAMSlotTable(g_pBlbHeapBase, a, b);
    tileCount = 0;
    tiles = 0;
    SetTick((TickFn)&GameState::Tick);
    SetEvent((EventFn)&GameState::Event);
    ticking = 0;
    drawing = 0;
    solids = 0;
    defs = 0;
    subject = 0;
    player = 0;
    camVelX = 0;
    camVelY = 0;
    limitLeft = 0;
    limitTop = 0;
    limitRight = 0;
    limitBottom = 0;
    bouncing = 0;
    camSubX = 0;
    camSubY = 0;
    camLow = 0;
    lookBehind = 0;
    shake = 0;
    lastSeen.x = 0;
    lastSeen.y = 0;
    removing = 0;
    removingShape = 0;
    zones = 0;
    zoneCount = 0;
    makers = 0;
    makerCount = 0;
    camX = 0;
    camY = 0;
    frame = 0;
    palettes = 0;
    paletteCount = 0;
    camFrozen = 0;
    lead.x = 0;
    lead.y = 0;
    lookAhead = 40;
    LoadTiles();
    level.LoadStage(stage, 0);
    if (hold) FreeFromHeap(g_pBlbHeapBase, hold, spare, 1);
    ClearHeapBlocks(g_pBlbHeapBase, 0xEEEEEEEE);
    SCREEN->lowest = SCREEN->unitsLeft;
    LoadStart();
    LoadBackColour();
    LoadSecondColour();
    AddPreInitEntitiesToList(this);
    LoadTileKinds();
    LoadEntitiesFromAsset501(this);
    MakeMovingTiles();
    MakeLayers();
    return skipped;
}

/* End the running level and start another. */
u8 GameState::StartLevel(u8 stage) {
    StopAllSPUVoices();
    StopCDStreaming();
    ClearOrderingTables(g_pBlbHeapBase);
    DrawSync(0);
    if (stage == 98) {
        this->level.Advance();
        this->level.Advance();
        stage = 99;
    }
    if (stage < 98 || (stage == 99 && this->level.NextKind() == 6)) ShowLoadingPicture();
    FntLoad(0x3C0, 0x100);
    SetDumpFnt(FntOpen(16, 32, 288, 200, 0, 512));
    if (worldFrozen) {
        Unfreeze();
        freezeWorld = 0;
    }
    if (savedDefs) {
        defs = savedDefs;
        savedDefs = 0;
    }
    if (polygons) {
        FreeFromHeap(g_pBlbHeapBase, polygons, 0, 0);
        polygons = 0;
    }
    resumed = 0;
    resumeMode = 0;
    SetResumeTint(0x40, 0x40, 0x40);
    resumeSmall = 0;
    levelOver = 0;
    quit = 0;
    nextLevel = 0;
    playerDead = 0;
    deathShown = 0;
    worldFrozen = 0;
    frame = 0;
    FreeLists();
    FreeAllLayerRenderSlots(D_800A595C);
    SCREEN->nextCell = 0;
    ResetPlayerCollectibles(g_pPlayerState);
    if (stage >= 98) ClearSwirlyQCount(g_pPlayerState);
    u8 skipped = LoadLevel(stage);
    u8 level = g_pGameState->level.Level();
    if (level) {
        g_pPlayerState->p00[0] = level;
        g_pPlayerState->p00[1] = this->level.Stage();
    }
    paths = this->level.Paths();
    pathCount = this->level.PathCount();
    ForgetShownPaths();
    SetTick((TickFn)&GameState::Tick);
    RemapEntityTypesForLevel(this);
    makers = (MakeFn *)D_8009D5F8;
    makerCount = 121;
    StartCDAudioForLevel(this->level.Level(), this->level.Stage());
    if (demo) {
        jumpWith[0] = PADRdown;
        shootWith[0] = PADRright;
        runWith[0] = PADRleft;
        srand(1);
        InitEntityDataPointers(pad, this->level.Demo());
        EnableDemoPlaybackMode(pad, 1);
        Entity *sign = new Entity(SPR_OPTION_DEMO_TEXT, 30000, 160, 32, 0);
        sign->SetXform(&Placed::FixedX);
        sign->SetYform(&Placed::FixedY);
        sign->ctx->SetBlend(1);
        Add(sign);
    }
    g_pPlayerState->secrets += this->level.Secrets();
    bool normal = !(this->level.Flags() & LEVEL_MENU) && !(this->level.Flags() & LEVEL_RESULTS);
    if (normal) ResetPlayerUnlocksByLevel(g_pPlayerState, g_pGameState->level.Level());
    MakePlayer();
    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
    return skipped;
}

/* The level's flags say what sort of player it has. */
void GameState::MakePlayer() {
    bonusLevel = (level.Flags() & LEVEL_BONUS) != 0;
    bonusTarget = level.BonusTarget();
    canPause = 1;
    if (level.Level() == 0) canPause = 0;
    if (level.Flags() & LEVEL_TINY) worldScale = 0x8000;
    else if (level.Flags() & LEVEL_SMALL) worldScale = 0xC000;
    else worldScale = 0x10000;
    u8 tile = TileAt(spawnPoint.x, spawnPoint.y + 1);
    if (tile != 0x65 && tile && tile < 0x3C)
        spawnPoint.y = ((spawnPoint.y + 1) & ~0xF) - (SlopeHeight(tile, spawnPoint.x) - 15);
    bool needsPool = (level.Flags() & LEVEL_POLYGONS) || (level.Flags() & LEVEL_GLIDE);
    if (needsPool) {
        if (!polygons) polygons = (PolyGT4 **)AllocateFromHeap(g_pBlbHeapBase, 4, 0x100, 0);
        ClearPolygons();
    }
    Entity *e;
    if (level.Flags() & LEVEL_FINN) {
        look.x = 0;
        look.y = -80;
        e = new Finn(D_800A5964, spawnPoint.x, spawnPoint.y);
        ((Finn *)e)->input = pad;
        lead.x = 0;
        lead.y = 0;
        lookAhead = 0;
        player = e;
        PlaceCamera(0, 0);
    } else if (level.Flags() & LEVEL_MENU) {
        look.x = 0;
        look.y = 0;
        e = new OptionsMenu(D_800A5964, password, menuStage);
        ((OptionsMenu *)e)->pad = pad;
        player = e;
        PlaceCamera(0, 0);
    } else if (level.Flags() & LEVEL_RESULTS) {
        look.x = 0;
        look.y = 0;
        e = new ResultsScreen(D_800A5964, bossPlayer);
        ((ResultsScreen *)e)->pad = pad;
        lead.x = 0;
        lead.y = 0;
        lookAhead = 0;
        player = e;
        PlaceCamera(0, 0);
    } else if (level.Flags() & LEVEL_RUNN) {
        look.x = 40;
        look.y = -48;
        e = new Runn(D_800A5964, spawnPoint.x, spawnPoint.y);
        ((Runn *)e)->input = pad;
        player = e;
        PlaceCamera(0, 0);
    } else if (level.Flags() & LEVEL_SOAR) {
        look.x = 40;
        look.y = -96;
        e = new Soar(D_800A5964, spawnPoint.x, spawnPoint.y - 0x80);
        ((Soar *)e)->input = pad;
        player = e;
        Add(new TeleporterOut(spawnPoint.x, spawnPoint.y - 0x80, 0xA000));
        PlaceCamera(0, 0x80);
    } else if (level.Flags() & LEVEL_GLIDE) {
        look.x = 0;
        look.y = 0;
        e = new Glide(D_800A5964, spawnPoint.x, spawnPoint.y);
        ((Glide *)e)->input = pad;
        lead.x = 0;
        lead.y = 0;
        lookAhead = 0;
        player = e;
        PlaceCamera(0, 0);
    } else {
        look.x = 40;
        look.y = -48;
        e = new Player(D_800A5964, spawnPoint.x, spawnPoint.y, (level.Flags() & LEVEL_NO_TELEPORTER) == 0);
        ((Player *)e)->pInput = pad;
        player = e;
        if (!resumed && !(level.Flags() & LEVEL_NO_TELEPORTER)) {
            Add(new TeleporterOut(spawnPoint.x, spawnPoint.y, 0));
            PlaceCamera(0, 0x60);
        } else {
            PlaceCamera(0, 0);
        }
    }
    Add(e);
    subject = e;
    LoadSprites();
    if (level.Flags() & LEVEL_FRAME_DRIFT) {
        FrameDrift *m = new FrameDrift;
        AddTicking(m);
        AddDrawing(m->effect);
    }
    hud = (Entity *)new Hud(pad);
    AddTicking(hud);
    if (level.Level()) hud->Send(EV_COUNTER, 2, 0);
}

static inline void BackToTitle(GameState *gs) {
    if (!gs->StartLevel(99)) initPlayerState(g_pPlayerState);
}

/* The tick of the game itself: pausing, the codes, and leaving the level. */
void GameState::Tick() {
    if (pauseTimer) {
        if (--pauseTimer == 0 && unpauseAtZero) Unpause();
    } else if (pad->pressed & 0x800) {
        if (paused) {
            u8 choice = ToggleMenuOptionState(hud);
            if (choice == 1) StartUnpause();
            else if (choice == 2) QuitLevel();
        } else if (frameStep) {
            frozen = !frozen;
        } else if (canPause) {
            Pause();
        }
    } else if (paused) {
        if ((pad->pressed & 0x1000) || (pad->pressed & 0x4000)) {
            ToggleMenuSelectionHighlight(hud);
        } else if (pad->pressed & 0x40) {
            u8 choice = ToggleMenuOptionState(hud);
            if (choice == 1) StartUnpause();
            else if (choice == 2) QuitLevel();
        }
        if (!(pad->pressed & 0x40) && CheckCodes()) StartUnpause();
    }
    if (frozen && !(pad->pressed & 0x800) && CheckCodes()) {
        if (frozen) frozen = 0;
        else StartUnpause();
    }
    if (!paused) {
        if (levelOver) {
            if (bonusLevel) {
                StartLevel(bonusTarget);
            } else if (!g_pPlayerState->lives) {
                level.SeekLast();
                BackToTitle(this);
            } else {
                Respawn();
            }
        } else if (quit) {
            level.SeekLevel(0, 1, 0);
            BackToTitle(this);
        }
        if (nextLevel) StartLevel(nextLevel);
        if (freezeWorld && !worldFrozen) Freeze();
        if (!freezeWorld && worldFrozen) Unfreeze();
        if (playerDead && !deathShown) Clear();
    }
    if (demo && !pad->playing) {
        demo = 0;
        level.SeekLevel(0, 1, 0);
        BackToTitle(this);
    }
    if (!paused && !worldFrozen) {
        MakePathEntities();
        MakeNearObjects();
    }
    if (!frozen) EntityTickLoopWithCamera(this);
    if (!paused && playerDead && !deathShown) Clear();
}
