/*
 * The ending's scrolling credits, and the destructors and small functions the
 * ending's classes share.
 *
 * @symbol _vt.7Credits             D_80011E54
 * @symbol _._7Credits              EndingEntityDestroyCallback_1E54
 * @symbol _vt.5Extra               D_80011E74
 * @symbol _._5Extra                EndingEntityDestroyCallback_1E74
 * @symbol _vt.6Finale             D_80011EB4
 * @symbol _._6Finale              EndingEntityDestroyCallback
 * @symbol _._6Entity               DestroyEntityAndFreeMemory
 * @symbol _vt.5Plain               D_800120CC
 * @symbol _._5Plain                EndingEntityDestroyCallback_20CC
 * @symbol __dl__5PlainPvUi         FreeEntityNoTeardown_8007a120
 */
#include "game.hh"
#include "asset_names.hh"

extern "C" s32 PlaySoundEffect(u32 id, s32 pan, s32 flag);
extern "C" u8 fadeSteps[] asm("D_8009CBBC");

struct Credits : Entity {
    u8 p100[0x36]; u16 lines1; u8 p138[8]; u16 lines3, lines2, scroll; u8 p146[2]; /* 136, 140 */
    u8 delay, done, step, p14B, stay, p14D[3]; s32 sound; /* 148, 150 */
    ~Credits();
    void Tick() asm("EndingTickCallback");
    void Scroll1() asm("EndingCreditsScrollTick");
    void Scroll2() asm("EndingCreditsScrollTick2");
    void Scroll3() asm("EndingCreditsCompleteTick");
    void SlideOut() asm("EndingCreditsFadeOutTick");
};

extern "C" void EndingTickCallback(Credits *e);

extern "C" void EndingCreditsDelayTick(Credits *e) {
    if (--e->delay == 0) {
        e->SetTick((TickFn)&Credits::Scroll1);
        e->sound = PlaySoundEffect(0x121941C4, 0xA0, 0);
    }
    EndingTickCallback(e);
}
/* Three stretches, one line every four frames. */
void Credits::Scroll1() {
    if (!(g_pGameState->frame & 3)) {
        if (lines1) { lines1--; scroll++; }
        else SetTick((TickFn)&Credits::Scroll2);
    }
    Tick();
}
void Credits::Scroll2() {
    if (!(g_pGameState->frame & 3)) {
        if (lines2) { lines2--; scroll++; }
        else SetTick((TickFn)&Credits::Scroll3);
    }
    Tick();
}
void Credits::Scroll3() {
    if (!(g_pGameState->frame & 3)) {
        if (lines3) { lines3--; scroll++; }
        else {
            StopSPUVoice(sound);
            sound = -1;
            PlaySoundEffect(FX_PICKUP_PRESENT_BALL, 0xA0, 0);
            done = 1;
            if (!stay) {
                SetTick((TickFn)&Credits::SlideOut);
                PlaySoundEffect(0x02990901, 0xA0, 0);
            } else SetTick((TickFn)&Credits::Tick);
        }
    }
    Tick();
}
void Credits::SlideOut() {
    x += fadeSteps[step];
    step++;
    if (step >= 32) {
        done = 1;
        SetTick((TickFn)&Credits::Tick);
    }
    Tick();
}

/* The destructors and leftovers, in ROM order. */
struct Extra : Entity { ~Extra(); };
struct Finale : Entity { ~Finale(); };
struct WithState : Entity { u32 value; };
Credits::~Credits() { }
Extra::~Extra() { }
extern "C" u32 GetEndingEntityStateValue_80079d74(WithState *e) { return e->value; }
extern "C" void SetEndingEntityStateValue_80079d80(WithState *e, u32 value) { e->value = value; }
Finale::~Finale() { }
extern "C" void EndingNoopCallback_80079dec(void) { }
extern "C" u32 GetEndingEntityStateValue_80079f84(WithState *e) { return e->value; }
extern "C" void EndingNoopCallback_80079f90(void) { }
extern "C" void EndingNoopCallback_80079f98(void) { }
extern "C" void EndingNoopCallback_80079fa0(void) { }
extern "C" void EndingNoopCallback_80079fa8(void) { }
extern "C" void EndingNoopCallback_8007a0dc(void) { }
extern "C" void EndingNoopCallback_8007a0e4(void) { }

/* EntityBase with its delete operator called, not inlined. */
struct Plain {
    u8 p00[0x18];
    void operator delete(void *p, unsigned n);
    virtual ~Plain();
};
Plain::~Plain() { }
void Plain::operator delete(void *p, unsigned n) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }
