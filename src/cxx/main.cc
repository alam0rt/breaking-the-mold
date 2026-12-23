/*
 * Starting up, and the loop that runs once a frame.
 *
 * @symbol __main main_8008E6E0
 * @symbol __9GameState InitEntityWithTableAndSprite
 * @symbol _._9GameState DestroyEntityAndFreeResources
 * @symbol _GLOBAL_.I.g_GameStateBase ConstructStaticGameState
 * @symbol _GLOBAL_.D.g_GameStateBase DestroyStaticGameState
 */
#include "game.hh"

extern "C" {
#ifdef TARGET_PC
extern GameState g_GameStateBase;
#else
GameState g_GameStateBase;
#endif
u16 g_DebugMenuScrollTop = 0, g_DebugMenuCursor = 0;
u8 g_TotalMenuItems = 0;
u16 levelItems asm("D_800A60BC") = 0;
u16 movieItems asm("D_800A60BE") = 0;
Pad *g_pCurrentInputState = 0;
extern Pad *pad1 asm("D_800A5964"), *pad2 asm("D_800A5968");
extern u16 shootButton asm("D_800A596E"), runButton asm("D_800A5970");
extern u16 g_GameFlags;
extern char *levelNames[] asm("D_8009DE08"), *g_DebugMenuItemNames[];
extern char g_DebugMenuSentinelStr[], g_DebugMenuArrowStr[], g_DebugMenuIndentStr[], g_DebugMenuNewlineStr[];
void FntPrint(char *fmt, ...);
s32 strcmp(const char *a, const char *b);
void SetSequenceIndexByMode(u8 *data, u8 mode, u8 n);
void SsUtReverbOn(void *heap);
void ResetCallback();
void LoadGameAssetLocations();
void InitGraphicsSystem(void *heap);
void PadInit(s32 mode);
void InitGeom();
void SetDispMask(s32 on);
void FntLoad(s32 x, s32 y);
s32 FntOpen(s32 x, s32 y, s32 w, s32 h, s32 back, s32 n);
void SetDumpFnt(s32 id);
void initPlayerState(PlayerState *p);
void InitGameState(GameState *gs, Pad *p);
u8 GetLevelCount(u8 *data);
char *getLevelName(u8 *data, u8 i);
u8 GetAssetCount(u8 *data);
char *GetMovieEntryByIndex(u8 *data, u8 i);
void TickCDStreamBuffer();
u32 PadRead(s32 id);
void UpdateInputState(Pad *p, u16 buttons);
void WaitForVBlankIfNeeded(void *heap);
void RenderEntities(GameState *gs);
void DrawSync(s32 mode);
s32 VSync(s32 mode);
void ProcessDebugMenuInput();
void FlushDebugFontAndEndFrame(void *heap);
}

static inline void RunMode(GameState *gs) { if (gs->tick) (gs->*(gs->tick))(); }

int main() {
    SsUtReverbOn(g_pBlbHeapBase);
    ResetCallback();
    LoadGameAssetLocations();
    InitGraphicsSystem(g_pBlbHeapBase);
    g_pGameState = &g_GameStateBase;
    PadInit(0);
    InitGeom();
    SetDispMask(1);
    FntLoad(0x3C0, 0x100);
    SetDumpFnt(FntOpen(16, 32, 288, 200, 0, 512));
    initPlayerState(g_pPlayerState);
    InitGameState(&g_GameStateBase, pad1);
    u8 *data = g_pGameState->level;
    for (u8 i = 0; i < GetLevelCount(data); i++) {
        levelNames[i] = getLevelName(data, i);
        g_TotalMenuItems++;
        levelItems++;
    }
    for (u8 i = 0; i < GetAssetCount(data); i++) {
        g_DebugMenuItemNames[g_TotalMenuItems] = GetMovieEntryByIndex(data, i);
        g_TotalMenuItems++;
        movieItems++;
    }
    u8 skip = 0;
    jumpButton = 0x40;
    shootButton = 0x20;
    runButton = 0x80;
    g_pCurrentInputState = pad1;
    for (;;) {
        TickCDStreamBuffer();
        if (!skip) {
            u32 pads = PadRead(1);
            UpdateInputState(pad1, pads);
            UpdateInputState(pad2, pads >> 16);
        }
        RunMode(g_pGameState);
        g_pGameState->PlaceEntities();
        WaitForVBlankIfNeeded(g_pBlbHeapBase);
        RenderEntities(g_pGameState);
        DrawSync(0);
        g_pGameState->Flush();
        DrawSync(0);
        if (g_GameFlags & 6) {
            u32 until = VSync(-1) + 2;
            while ((u32)VSync(-1) < until) ;
        }
        ProcessDebugMenuInput();
        skip = 0;
        FlushDebugFontAndEndFrame(g_pBlbHeapBase);
    }
}

/* The list of levels and movies, twenty at a time, and choosing one. */
void ProcessDebugMenuInput() {
    if (!(g_GameFlags & 0x80)) return;
    u16 end = g_DebugMenuScrollTop + 20;
    if (end > g_TotalMenuItems) end = g_TotalMenuItems;
    for (u16 i = g_DebugMenuScrollTop; i < end; i++) {
        if (i == g_DebugMenuCursor) FntPrint(g_DebugMenuArrowStr);
        else FntPrint(g_DebugMenuIndentStr);
        FntPrint(g_DebugMenuItemNames[i]);
        FntPrint(g_DebugMenuNewlineStr);
    }
    if (!(g_pGameState->frame & 3)) {
        if (g_pCurrentInputState->held & 0x1000) {
            if (g_DebugMenuCursor) g_DebugMenuCursor--;
            if (g_DebugMenuCursor < g_DebugMenuScrollTop) g_DebugMenuScrollTop = g_DebugMenuCursor;
        }
        if (g_pCurrentInputState->held & 0x4000) {
            if (g_DebugMenuCursor < g_TotalMenuItems - 1) g_DebugMenuCursor++;
            if (g_DebugMenuScrollTop < g_DebugMenuCursor - 19) g_DebugMenuScrollTop = g_DebugMenuCursor - 19;
        }
    }
    if (g_pCurrentInputState->pressed & 0x40) {
        u16 cur = g_DebugMenuCursor;
        u8 pick = cur;
        g_GameFlags &= ~0x80;
        if (cur >= levelItems + 10) {
            if (strcmp(g_DebugMenuItemNames[cur], g_DebugMenuSentinelStr) == 0) return;
            SetSequenceIndexByMode(g_pGameState->level, 1, (u8)(pick - 10) - (u8)levelItems);
            pick = 99;
        } else if (cur >= 10) {
            SetSequenceIndexByMode(g_pGameState->level, 4, pick - 10);
            pick = 99;
        } else pick++;
        g_pGameState->nextLevel = pick;
    }
}
