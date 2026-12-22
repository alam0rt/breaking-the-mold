/*
 * Loading a level, putting the player in it, and the tick of the game itself.
 *
 * @symbol __4FinnP3Padss         CreateFinnPlayerEntity
 * @symbol __4RunnP3Padss         CreateRunnPlayerEntity
 * @symbol __4SoarP3Padss         CreateSoarPlayerEntity
 * @symbol __5GlideP3Padss        CreateGlidePlayerEntity
 * @symbol __4MenuP3PadPUcUc      InitMenuEntity
 * @symbol __13ResultsScreenP3PadUc CreateResultsScreenEntity
 * @symbol __6PlayerP3PadssUc     CreatePlayerEntity
 * @symbol __10Teleporterssi      CreateCameraEntity
 * @symbol __10MenuSprite         InitMenuSpriteEntity
 * @symbol __3HudP3Pad            CreateMenuEntities
 * @symbol __6EntityUisssUc       InitEntitySprite
 * @switch InitializeAndLoadLevel jtbl_80012140
 */
#include "game.hh"

/* The parts of the main block used here. */
struct Heap { s16 w, h; u8 p04[0x19], r0, g0, b0; u8 p20[0x503D], r1, g1, b1; u8 p5060[0xA08A - 0x5060]; u16 fA08A; u8 pA08C[0xA64C - 0xA08C]; u16 fA64C, fA64E;
    void SetBackground(u8 r, u8 g, u8 b) { r0 = r; g0 = g; b0 = b; r1 = r; g1 = g; b1 = b; }
};
#define HEAP ((Heap *)g_pBlbHeapBase)

extern "C" {
extern Pad *D_800A5964;
extern void *D_800A595C;
extern u16 D_800A596C[], D_800A596E[], D_800A5970[];
extern char D_800A608C[], D_800A6094[], D_800A609C[];
extern u8 D_8009D5F8[];
s32 D_800A60A4 = 0;                         /* which menu background comes next */
s32 strcmp(const char *a, const char *b);
void srand(u32 seed);
void DrawSync(s32 mode);
void FntLoad(s32 x, s32 y);
s32 FntOpen(s32 x, s32 y, s32 w, s32 h, s32 clear, s32 n);
void SetDumpFnt(s32 id);
u16 GetLevelFlags(u8 *level);
u16 GetTileHeaderField1A(u8 *level);
u16 GetTileHeaderField16(u8 *level);
u8 GetTileHeaderWorldIndex(u8 *level);
u8 GetCurrentLevelAssetIndex(u8 *level);
u8 AdvancePlaybackSequence(u8 *level);
u8 PeekNextPlaybackMode(u8 *level);
void SeekToLevelInSequence(u8 *level, u8 which, u8 stage, u8 last);
u16 GetCurrentSectorOffset(u8 *level);
u16 GetCurrentSectorCount(u8 *level);
u8 GetLoadingScreenMinDisplayTime(u8 *level);
u8 GetLoadingScreenMaxDisplayTime(u8 *level);
u8 DisplayLoadingScreen(u16 sector, u16 count, u8 *buffer, u8 least, u8 most);
char *GetCurrentMovieReserved(u8 *level);
char *GetCurrentModeReservedData(u8 *level);
char *GetCurrentMovieFilename(u8 *level);
s32 GetMovieFrameField00(u8 *level);
s32 GetMovieSectorCount(u8 *level);
u8 PlayMovieFromCD(char *name, s32 frames, s32 sectors, u8 *buffer);
u8 PlayMovieFromBLBSectors(u16 sector, u16 count, u8 *buffer);
void LevelDataParser(u8 *level, u8 *buffer);
void LoadAssetContainer(u8 *level, u8 stage, u8 first);
void *GetAsset601Ptr(u8 *level);
void *GetAsset602Ptr(u8 *level);
u32 GetAsset601Size(u8 *level);
void UploadAudioToSPU(void *samples, void *table, u32 size);
s32 GetPrimaryBufferSize(u8 *level);
s32 GetCurrentTertiaryDataSize(u8 *level);
s32 GetAsset101Entry(u8 *level, s32 i);
void *GetVehicleDataPtr(u8 *level);
void *GetDemoDataPtr(u8 *level);
void StartCDAudioForLevel(u8 level, u8 stage);
void InitHeapConfig(u8 *heap, u8 *start, s32 size);
void InitHeapFreeList(u8 *heap);
void ClearHeapBlocks(u8 *heap, u32 fill);
void InitVRAMSlotTable(u8 *heap, u8 a, u8 b);
void FlushDebugFontAndEndFrame(u8 *heap);
void WaitForVBlankIfNeeded(u8 *heap);
void ClearOrderingTables(u8 *heap);
void PopSPUUploadBlock();
void StopAllSPUVoices();
void StopCDStreaming();
void InitializePlayerState(PlayerState *s);
void initPlayerState(PlayerState *s);
void ResetPlayerCollectibles(PlayerState *s);
void ClearSwirlyQCount(PlayerState *s);
void ResetPlayerUnlocksByLevel(PlayerState *s, u8 level);
void FreeAllLayerRenderSlots(void *slots);
void InitEntityDataPointers(Pad *pad, void *data);
void EnableDemoPlaybackMode(Pad *pad, s32 on);
void RemoveFromUpdateQueue(GameState *gs);
void RemoveFromZOrderList(GameState *gs);
void ClearEntityDefList(GameState *gs);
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
void FreeEntityLists(GameState *gs);
void ClearAlternateEntitySpawnFlags(GameState *gs);
void RemapEntityTypesForLevel(GameState *gs);
void SpawnPlayerAndEntities(GameState *gs);
void ClearEntityPoolArray(GameState *gs);
void LoadLevelSpriteAssets(GameState *gs);
void SetCameraPositionDirect(GameState *gs, s16 dx, s16 dy);
void AddToXPositionList(GameState *gs, Drawable *d);
u8 GetTileAttributeAtPosition(GameState *gs, s16 x, s16 y);
u8 GetSlopeHeightAtSubpixel(GameState *gs, u8 tile, s16 x);
u8 CheckCheatCodeInput(GameState *gs);
void UnpauseGameAndRestoreEntities(GameState *gs);
void PauseGameAndShowMenu(GameState *gs);
void PauseGameWithFadeOut(GameState *gs);
void SetNextLevelFlagWithFade(GameState *gs);
u8 ToggleMenuOptionState(Entity *hud);
void ToggleMenuSelectionHighlight(Entity *hud);
void AdvanceLevelSequence(u8 *level);
void RespawnAfterDeath(GameState *gs);
void ClearEntitiesAndFadeToBlack(GameState *gs);
void SpawnEntitiesAlternateSystem(GameState *gs);
void SpawnOnScreenEntities(GameState *gs);
void EntityTickLoopWithCamera(GameState *gs);
u8 SetupAndStartLevel(GameState *gs, u8 which);
}

struct GameTick : EntityBase {
    void Tick() asm("GameModeCallback");
    s32 Event(u16 ev, s32 arg, Entity *from) asm("EntityDestructCallback");
};
#define MODE(gs) ((GameTick *)gs)

struct Controlled : Entity { Pad *pad; };
struct Finn : Controlled { u8 p104[0x10]; Finn(Pad *pad, s16 x, s16 y); };
struct Menu : Controlled { u8 p104[0x3C]; Menu(Pad *pad, u8 *password, u8 stage); };
struct ResultsScreen : Controlled { u8 p104[0x54]; ResultsScreen(Pad *pad, u8 last); };
struct Runn : Controlled { u8 p104[0xC]; Runn(Pad *pad, s16 x, s16 y); };
struct Soar : Controlled { u8 p104[0x24]; Soar(Pad *pad, s16 x, s16 y); };
struct Glide : Controlled { u8 p104[0x18]; Glide(Pad *pad, s16 x, s16 y); };
struct Teleporter : Entity { u8 p100[0xC]; Teleporter(s16 x, s16 y, s32 scale); };
struct MenuSprite : EntityBase { Drawable *icon; u8 p20[0x10]; MenuSprite(); };
struct Hud : EntityBase { u8 p1C[0x94]; Hud(Pad *pad); };
struct ScreenPicture : Entity { s16 WorldX(s16 v) asm("GetWorldPositionX"); s16 WorldY(s16 v) asm("GetWorldPositionY"); };

static inline void UploadSounds(u8 *level) {
    UploadAudioToSPU(GetAsset601Ptr(level), GetAsset602Ptr(level), GetAsset601Size(level));
}
static inline u8 ShowLoading(GameState *gs) {
    return DisplayLoadingScreen(GetCurrentSectorOffset(gs->level), GetCurrentSectorCount(gs->level), gs->buffer,
        GetLoadingScreenMinDisplayTime(gs->level), GetLoadingScreenMaxDisplayTime(gs->level));
}

/* Load a stage. 99 goes on with the running order of the disc: films, loading
 * screens and then the next level. */
extern "C" u8 InitializeAndLoadLevel(GameState *gs, u8 stage) {
    HEAP->SetBackground(0, 0, 0);
    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
    WaitForVBlankIfNeeded(g_pBlbHeapBase);
    u8 skipped = 0;
    RemoveFromUpdateQueue(gs);
    RemoveFromZOrderList(gs);
    ClearEntityDefList(gs);
    PopSPUUploadBlock();
    if (stage == 99) {
        PopSPUUploadBlock();
        stage = 1;
        u8 mode;
        do {
            mode = AdvancePlaybackSequence(gs->level);
            switch (mode) {
            case 0:
                SeekToLevelInSequence(gs->level, 0, 1, 0);
                break;
            case 4:
            case 5:
                FlushDebugFontAndEndFrame(g_pBlbHeapBase);
                WaitForVBlankIfNeeded(g_pBlbHeapBase);
                skipped = !ShowLoading(gs);
                if (skipped) {
                    SeekToLevelInSequence(gs->level, 0, 1, 0);
                    mode = AdvancePlaybackSequence(gs->level);
                    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
                    WaitForVBlankIfNeeded(g_pBlbHeapBase);
                    ShowLoading(gs);
                    SeekToLevelInSequence(gs->level, g_pPlayerState->p00[0], 0, 0);
                    stage = g_pPlayerState->p00[1];
                    InitializePlayerState(g_pPlayerState);
                }
                break;
            case 1:
                if (strcmp(GetCurrentMovieReserved(gs->level), D_800A608C) == 0 && g_pPlayerState->swirlyQTotal < 48) break;
                if (PlayMovieFromCD(GetCurrentMovieFilename(gs->level), GetMovieFrameField00(gs->level), GetMovieSectorCount(gs->level), gs->buffer)) break;
                if (strcmp(GetCurrentModeReservedData(gs->level), D_800A6094) != 0) break;
                AdvancePlaybackSequence(gs->level);
                AdvancePlaybackSequence(gs->level);
                AdvancePlaybackSequence(gs->level);
                break;
            case 2:
                if (PlayMovieFromBLBSectors(GetCurrentSectorOffset(gs->level), GetCurrentSectorCount(gs->level), gs->buffer)) break;
                if (strcmp(GetCurrentModeReservedData(gs->level), D_800A609C) != 0) break;
                AdvancePlaybackSequence(gs->level);
                break;
            }
        } while (mode != 3 && mode != 6);
        LevelDataParser(gs->level, gs->buffer);
        UploadSounds(gs->level);
    }
    /* The menu's title page takes turns between three backgrounds. */
    if (GetCurrentLevelAssetIndex(gs->level) == 0 && stage == 1) {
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
    LoadAssetContainer(gs->level, stage, 1);
    UploadSounds(gs->level);
    s32 whole = GetPrimaryBufferSize(gs->level);
    s32 kept = (GetCurrentTertiaryDataSize(gs->level) + 15) & ~15;
    if (kept == 0) kept = whole;
    s32 spare = whole - kept;
    u8 *start = gs->buffer + kept;
    InitHeapConfig(g_pBlbHeapBase, start, 0x801FC000 - (s32)start);
    InitHeapFreeList(g_pBlbHeapBase);
    void *hold = 0;
    if (spare) hold = AllocateFromHeap(g_pBlbHeapBase, 1, spare, 1);
    ClearHeapBlocks(g_pBlbHeapBase, 0xEEEEEEEE);
    s32 a = GetAsset101Entry(gs->level, 0);
    s32 b = GetAsset101Entry(gs->level, 1);
    if (!a && !b) b = 2;
    InitVRAMSlotTable(g_pBlbHeapBase, a, b);
    gs->f104 = 0;
    gs->tiles = 0;
    MODE(gs)->SetTick((TickFn)&GameTick::Tick);
    MODE(gs)->SetEvent((EventFn)&GameTick::Event);
    *(s32 *)&gs->p10[0xC] = 0;
    *(s32 *)&gs->p10[0x10] = 0;
    gs->updateList = 0;
    gs->defs = 0;
    gs->subject = 0;
    gs->player = 0;
    gs->camVelX = 0;
    gs->camVelY = 0;
    gs->limitLeft = 0;
    gs->limitTop = 0;
    gs->limitRight = 0;
    gs->limitBottom = 0;
    gs->f60 = 0;
    gs->camSubX = 0;
    gs->camSubY = 0;
    gs->f61 = 0;
    gs->f62 = 0;
    gs->f11A = 0;
    gs->lastSeen.x = 0;
    gs->lastSeen.y = 0;
    *(s32 *)&gs->p34[0] = 0;
    *(s32 *)&gs->p34[4] = 0;
    gs->f74 = 0;
    gs->f78 = 0;
    gs->makers = 0;
    gs->makerCount = 0;
    gs->camX = 0;
    gs->camY = 0;
    gs->frame = 0;
    gs->f110 = 0;
    gs->f114 = 0;
    gs->camFrozen = 0;
    gs->lead.x = 0;
    gs->lead.y = 0;
    gs->lookAhead = 40;
    LoadTileDataToVRAM(gs);
    LoadAssetContainer(gs->level, stage, 0);
    if (hold) FreeFromHeap(g_pBlbHeapBase, hold, spare, 1);
    ClearHeapBlocks(g_pBlbHeapBase, 0xEEEEEEEE);
    HEAP->fA64E = HEAP->fA64C;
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
        AdvancePlaybackSequence(gs->level);
        AdvancePlaybackSequence(gs->level);
        stage = 99;
    }
    if (stage < 98 || (stage == 99 && PeekNextPlaybackMode(gs->level) == 6)) DisplayTransitionSprite(gs);
    FntLoad(0x3C0, 0x100);
    SetDumpFnt(FntOpen(16, 32, 288, 200, 0, 512));
    if (gs->f14A) {
        RestoreCheckpointEntities(gs);
        gs->f149 = 0;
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
    gs->f14B = 0;
    gs->f146 = 0;
    gs->f147 = 0;
    gs->f148 = 0;
    gs->f144 = 0;
    gs->f145 = 0;
    gs->f14A = 0;
    gs->frame = 0;
    FreeEntityLists(gs);
    FreeAllLayerRenderSlots(D_800A595C);
    HEAP->fA08A = 0;
    ResetPlayerCollectibles(g_pPlayerState);
    if (stage >= 98) ClearSwirlyQCount(g_pPlayerState);
    u8 skipped = InitializeAndLoadLevel(gs, stage);
    u8 level = GetCurrentLevelAssetIndex(g_pGameState->level);
    if (level) {
        g_pPlayerState->p00[0] = level;
        g_pPlayerState->p00[1] = GetCurrentStageIndex(gs->level);
    }
    gs->vehicleData = GetVehicleDataPtr(gs->level);
    gs->f168 = GetTileHeaderField16(gs->level);
    ClearAlternateEntitySpawnFlags(gs);
    MODE(gs)->SetTick((TickFn)&GameTick::Tick);
    RemapEntityTypesForLevel(gs);
    gs->makers = D_8009D5F8;
    gs->makerCount = 121;
    StartCDAudioForLevel(GetCurrentLevelAssetIndex(gs->level), GetCurrentStageIndex(gs->level));
    if (gs->demo) {
        D_800A596C[0] = 0x40;
        D_800A596E[0] = 0x20;
        D_800A5970[0] = 0x80;
        srand(1);
        InitEntityDataPointers(gs->pad, GetDemoDataPtr(gs->level));
        EnableDemoPlaybackMode(gs->pad, 1);
        Entity *sign = new Entity(0x28C080DF, 30000, 160, 32, 0);
        sign->SetXform((CoordFn)&ScreenPicture::WorldX);
        sign->SetYform((CoordFn)&ScreenPicture::WorldY);
        sign->ctx->SetBlend(1);
        AddEntityToSortedRenderList(gs, sign);
    }
    g_pPlayerState->p04 += GetTileHeaderWorldIndex(gs->level);
    bool normal = !(GetLevelFlags(gs->level) & 0x200) && !(GetLevelFlags(gs->level) & 0x2000);
    if (normal) ResetPlayerUnlocksByLevel(g_pPlayerState, GetCurrentLevelAssetIndex(g_pGameState->level));
    SpawnPlayerAndEntities(gs);
    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
    return skipped;
}

/* The level's flags say what sort of player it has. */
extern "C" void SpawnPlayerAndEntities(GameState *gs) {
    gs->bonusLevel = (GetLevelFlags(gs->level) >> 1) & 1;
    gs->bonusTarget = GetTileHeaderField1A(gs->level);
    gs->canPause = 1;
    if (GetCurrentLevelAssetIndex(gs->level) == 0) gs->canPause = 0;
    if (GetLevelFlags(gs->level) & 0x80) gs->worldScale = 0x8000;
    else if (GetLevelFlags(gs->level) & 8) gs->worldScale = 0xC000;
    else gs->worldScale = 0x10000;
    u8 tile = GetTileAttributeAtPosition(gs, gs->checkpoint.x, gs->checkpoint.y + 1);
    if (tile != 0x65 && tile && tile < 0x3C)
        gs->checkpoint.y = ((gs->checkpoint.y + 1) & ~0xF) - (GetSlopeHeightAtSubpixel(gs, tile, gs->checkpoint.x) - 15);
    bool needsPool = (GetLevelFlags(gs->level) & 0x20) || (GetLevelFlags(gs->level) & 4);
    if (needsPool) {
        if (!gs->pool) gs->pool = AllocateFromHeap(g_pBlbHeapBase, 4, 0x100, 0);
        ClearEntityPoolArray(gs);
    }
    Controlled *e;
    if (GetLevelFlags(gs->level) & 0x400) {
        gs->look.x = 0;
        gs->look.y = -80;
        e = new Finn(D_800A5964, gs->checkpoint.x, gs->checkpoint.y);
        e->pad = gs->pad;
        gs->lead.x = 0;
        gs->lead.y = 0;
        gs->lookAhead = 0;
        gs->player = e;
        SetCameraPositionDirect(gs, 0, 0);
    } else if (GetLevelFlags(gs->level) & 0x200) {
        gs->look.x = 0;
        gs->look.y = 0;
        e = new Menu(D_800A5964, gs->password, gs->menuStage);
        e->pad = gs->pad;
        gs->player = e;
        SetCameraPositionDirect(gs, 0, 0);
    } else if (GetLevelFlags(gs->level) & 0x2000) {
        gs->look.x = 0;
        gs->look.y = 0;
        e = new ResultsScreen(D_800A5964, gs->bossPlayer);
        e->pad = gs->pad;
        gs->lead.x = 0;
        gs->lead.y = 0;
        gs->lookAhead = 0;
        gs->player = e;
        SetCameraPositionDirect(gs, 0, 0);
    } else if (GetLevelFlags(gs->level) & 0x100) {
        gs->look.x = 40;
        gs->look.y = -48;
        e = new Runn(D_800A5964, gs->checkpoint.x, gs->checkpoint.y);
        e->pad = gs->pad;
        gs->player = e;
        SetCameraPositionDirect(gs, 0, 0);
    } else if (GetLevelFlags(gs->level) & 0x10) {
        gs->look.x = 40;
        gs->look.y = -96;
        e = new Soar(D_800A5964, gs->checkpoint.x, gs->checkpoint.y - 0x80);
        e->pad = gs->pad;
        gs->player = e;
        AddEntityToSortedRenderList(gs, new Teleporter(gs->checkpoint.x, gs->checkpoint.y - 0x80, 0xA000));
        SetCameraPositionDirect(gs, 0, 0x80);
    } else if (GetLevelFlags(gs->level) & 4) {
        gs->look.x = 0;
        gs->look.y = 0;
        e = new Glide(D_800A5964, gs->checkpoint.x, gs->checkpoint.y);
        e->pad = gs->pad;
        gs->lead.x = 0;
        gs->lead.y = 0;
        gs->lookAhead = 0;
        gs->player = e;
        SetCameraPositionDirect(gs, 0, 0);
    } else {
        gs->look.x = 40;
        gs->look.y = -48;
        e = (Controlled *)new Player(D_800A5964, gs->checkpoint.x, gs->checkpoint.y, !((GetLevelFlags(gs->level) >> 12) & 1));
        e->pad = gs->pad;
        gs->player = e;
        if (!gs->resumed && !(GetLevelFlags(gs->level) & 0x1000)) {
            AddEntityToSortedRenderList(gs, new Teleporter(gs->checkpoint.x, gs->checkpoint.y, 0));
            SetCameraPositionDirect(gs, 0, 0x60);
        } else {
            SetCameraPositionDirect(gs, 0, 0);
        }
    }
    AddEntityToSortedRenderList(gs, e);
    gs->subject = e;
    LoadLevelSpriteAssets(gs);
    if (GetLevelFlags(gs->level) & 1) {
        MenuSprite *m = new MenuSprite;
        AddToZOrderList(gs, m);
        AddToXPositionList(gs, m->icon);
    }
    gs->hud = (Entity *)new Hud(gs->pad);
    AddToZOrderList(gs, gs->hud);
    if (GetCurrentLevelAssetIndex(gs->level)) gs->hud->Send(0x1013, 2, 0);
}

static inline void BackToTitle(GameState *gs) {
    if (!SetupAndStartLevel(gs, 99)) initPlayerState(g_pPlayerState);
}

/* The tick of the game itself: pausing, the codes, and leaving the level. */
extern "C" void GameModeCallback(GameState *gs) {
    if (gs->pauseTimer) {
        if (--gs->pauseTimer == 0 && gs->unpauseAtZero) UnpauseGameAndRestoreEntities(gs);
    } else if (gs->pad->pressed & 0x800) {
        if (gs->paused) {
            u8 choice = ToggleMenuOptionState(gs->hud);
            if (choice == 1) PauseGameWithFadeOut(gs);
            else if (choice == 2) SetNextLevelFlagWithFade(gs);
        } else if (gs->frameStep) {
            gs->frozen = !gs->frozen;
        } else if (gs->canPause) {
            PauseGameAndShowMenu(gs);
        }
    } else if (gs->paused) {
        if ((gs->pad->pressed & 0x1000) || (gs->pad->pressed & 0x4000)) {
            ToggleMenuSelectionHighlight(gs->hud);
        } else if (gs->pad->pressed & 0x40) {
            u8 choice = ToggleMenuOptionState(gs->hud);
            if (choice == 1) PauseGameWithFadeOut(gs);
            else if (choice == 2) SetNextLevelFlagWithFade(gs);
        }
        if (!(gs->pad->pressed & 0x40) && CheckCheatCodeInput(gs)) PauseGameWithFadeOut(gs);
    }
    if (gs->frozen && !(gs->pad->pressed & 0x800) && CheckCheatCodeInput(gs)) {
        if (gs->frozen) gs->frozen = 0;
        else PauseGameWithFadeOut(gs);
    }
    if (!gs->paused) {
        if (gs->f146) {
            if (gs->bonusLevel) {
                SetupAndStartLevel(gs, gs->bonusTarget);
            } else if (!g_pPlayerState->lives) {
                AdvanceLevelSequence(gs->level);
                BackToTitle(gs);
            } else {
                RespawnAfterDeath(gs);
            }
        } else if (gs->f147) {
            SeekToLevelInSequence(gs->level, 0, 1, 0);
            BackToTitle(gs);
        }
        if (gs->f148) SetupAndStartLevel(gs, gs->f148);
        if (gs->f149 && !gs->f14A) SaveCheckpointState(gs);
        if (!gs->f149 && gs->f14A) RestoreCheckpointEntities(gs);
        if (gs->f144 && !gs->f145) ClearEntitiesAndFadeToBlack(gs);
    }
    if (gs->demo && !gs->pad->playing) {
        gs->demo = 0;
        SeekToLevelInSequence(gs->level, 0, 1, 0);
        BackToTitle(gs);
    }
    if (!gs->paused && !gs->f14A) {
        SpawnEntitiesAlternateSystem(gs);
        SpawnOnScreenEntities(gs);
    }
    if (!gs->frozen) EntityTickLoopWithCamera(gs);
    if (!gs->paused && gs->f144 && !gs->f145) ClearEntitiesAndFadeToBlack(gs);
}
