/*
 * Starting up, the loop that runs once a frame, and the debug menu.
 */
#include "game.hh"
#include "screen.hh"

/* What the startup code sets up before main: 2 MB of memory and 16 KB of stack. */
extern "C" { s32 _ramsize asm("D_800A60B0") = 0x200000, _stacksize asm("D_800A60B4") = 0x4000; }

#ifdef TARGET_PC
extern "C" GameState g_GameStateBase;
#else
GameState g_GameStateBase;
#endif
/* The debug menu: where it is scrolled to, the chosen line, and what it lists. */
u16 g_DebugMenuScrollTop = 0, g_DebugMenuCursor = 0;
u16 levelItems asm("D_800A60BC") = 0;
u16 movieItems asm("D_800A60BE") = 0;
u8 g_TotalMenuItems = 10;
/* Room for 30 levels and films after the ten numbers. */
char *g_DebugMenuItemNames[40] = {
    "sub 01", "sub 02", "sub 03", "sub 04", "sub 05", "sub 06", "sub 07", "sub 08", "sub 09", "sub 10"
};
Pad *g_pCurrentInputState;
char chosen[] = "> ", notChosen[] = "  ", newLine[] = "\n";
#ifdef TARGET_PC
#define chosenCell chosen
#define notChosenCell notChosen
#define newLineCell newLine
#define endingCell "END2"
#else
/* The three above and the ending's name, by their full addresses. */
extern char chosenCell[], notChosenCell[], newLineCell[], endingCell[];
#endif
extern "C" {
extern Pad *pad1 asm("D_800A5964");
extern Pad *pad2 asm("D_800A5968");
extern "C" u16 g_GameFlags;
extern "C" char g_DebugMenuArrowStr[];
extern "C" char g_DebugMenuIndentStr[];
extern "C" char g_DebugMenuNewlineStr[];
void FntPrint(char *fmt, ...);
s32 strcmp(const char *a, const char *b);
void SsUtReverbOn(void *heap);
void ResetCallback();
void LoadGameAssetLocations();
void PadInit(s32 mode);
void InitGeom();
void SetDispMask(s32 on);
void FntLoad(s32 x, s32 y);
s32 FntOpen(s32 x, s32 y, s32 w, s32 h, s32 back, s32 n);
void SetDumpFnt(s32 id);
void TickCDStreamBuffer();
u32 PadRead(s32 id);
void ProcessDebugMenuInput();
}

static inline void RunMode(GameState *gs) { if (gs->tick) (gs->*(gs->tick))(); }

int main() {
    SsUtReverbOn(g_pBlbHeapBase);
    ResetCallback();
    LoadGameAssetLocations();
    g_pBlbHeapBase->Init();
    g_pGameState = &g_GameStateBase;
    PadInit(0);
    InitGeom();
    SetDispMask(1);
    FntLoad(0x3C0, 0x100);
    SetDumpFnt(FntOpen(16, 32, 288, 200, 0, 512));
    g_pPlayerState->Reset();
    g_GameStateBase.Start(pad1);
    LevelData *data = &g_pGameState->level;
    for (u8 i = 0; i < data->LevelCount(); i++) {
        g_DebugMenuItemNames[10 + i] = data->LevelName(i);
        g_TotalMenuItems++;
        levelItems++;
    }
    for (u8 i = 0; i < data->MovieCount(); i++) {
        g_DebugMenuItemNames[g_TotalMenuItems] = data->MovieId(i);
        g_TotalMenuItems++;
        movieItems++;
    }
    u8 skip = 0;
    jumpButton = PADRdown;
    shootButton = PADRright;
    runButton = PADRleft;
    g_pCurrentInputState = pad1;
    for (;;) {
        TickCDStreamBuffer();
        if (!skip) {
            u32 pads = PadRead(1);
            pad1->Update(pads);
            pad2->Update(pads >> 16);
        }
        RunMode(g_pGameState);
        g_pGameState->PlaceEntities();
        WaitForVBlankIfNeeded(g_pBlbHeapBase);
        g_pGameState->Render();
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
        if (i == g_DebugMenuCursor) FntPrint(chosenCell);
        else FntPrint(notChosenCell);
        FntPrint(g_DebugMenuItemNames[i]);
        FntPrint(newLineCell);
    }
    if (!(g_pGameState->frame & 3)) {
        if (g_pCurrentInputState->held & PADLup) {
            if (g_DebugMenuCursor) g_DebugMenuCursor--;
            if (g_DebugMenuCursor < g_DebugMenuScrollTop) g_DebugMenuScrollTop = g_DebugMenuCursor;
        }
        if (g_pCurrentInputState->held & PADLdown) {
            if (g_DebugMenuCursor < g_TotalMenuItems - 1) g_DebugMenuCursor++;
            if (g_DebugMenuScrollTop < g_DebugMenuCursor - 19) g_DebugMenuScrollTop = g_DebugMenuCursor - 19;
        }
    }
    if (g_pCurrentInputState->pressed & PADRdown) {
        u16 cur = g_DebugMenuCursor;
        u8 pick = cur;
        g_GameFlags &= ~0x80;
        if (cur >= levelItems + 10) {
            if (strcmp(g_DebugMenuItemNames[cur], endingCell) == 0) return;
            g_pGameState->level.SeekKind(1, (u8)(pick - 10) - (u8)levelItems);
            pick = 99;
        } else if (cur >= 10) {
            g_pGameState->level.SeekKind(4, pick - 10);
            pick = 99;
        } else pick++;
        g_pGameState->nextLevel = pick;
    }
}
