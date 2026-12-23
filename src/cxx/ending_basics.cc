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
 * @symbol _vt.5Prop1               D_80012034
 * @symbol _._5Prop1                EndingEntityDestroyCallback_2034
 * @symbol _vt.5Prop2               D_80012034
 * @symbol _._5Prop2                EndingEntityDestroyCallback_2034_V2
 * @symbol _vt.5Prop3               D_80012034
 * @symbol _._5Prop3                EndingEntityDestroyCallback_2034_V3
 * @symbol _vt.5Prop4               D_80012034
 * @symbol _._5Prop4                EndingEntityDestroyCallback_2034_V4
 * @symbol _vt.5Prop5               D_80012034
 * @symbol _._5Prop5                EndingEntityDestroyCallback_2034_V5
 * @symbol _vt.6Actor1              D_8001208C
 * @symbol _._6Actor1               EndingEntityDestroyCallback_208C
 * @symbol _vt.6Actor2              D_800120AC
 * @symbol _._6Actor2               EndingEntityDestroyCallback_20AC
 * @symbol _._6Entity               DestroyEntityAndFreeMemory
 * @symbol _vt.5Plain               D_800120CC
 * @symbol _._5Plain                EndingEntityDestroyCallback_20CC
 * @symbol __dl__5PlainPvUi         FreeEntityNoTeardown_8007a120
 */
#include "game.hh"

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

extern "C" {
void EndingTickCallback(Credits *e);

void EndingCreditsDelayTick(Credits *e) {
    if (--e->delay == 0) {
        e->SetTick((TickFn)&Credits::Scroll1);
        e->sound = PlaySoundEffect(0x121941C4, 0xA0, 0);
    }
    EndingTickCallback(e);
}
/* Three stretches, one line every four frames. */
void EndingCreditsScrollTick(Credits *e) {
    if (!(g_pGameState->frame & 3)) {
        if (e->lines1) { e->lines1--; e->scroll++; }
        else e->SetTick((TickFn)&Credits::Scroll2);
    }
    EndingTickCallback(e);
}
void EndingCreditsScrollTick2(Credits *e) {
    if (!(g_pGameState->frame & 3)) {
        if (e->lines2) { e->lines2--; e->scroll++; }
        else e->SetTick((TickFn)&Credits::Scroll3);
    }
    EndingTickCallback(e);
}
void EndingCreditsCompleteTick(Credits *e) {
    if (!(g_pGameState->frame & 3)) {
        if (e->lines3) { e->lines3--; e->scroll++; }
        else {
            StopSPUVoice(e->sound);
            e->sound = -1;
            PlaySoundEffect(0x40023E30, 0xA0, 0);
            e->done = 1;
            if (!e->stay) {
                e->SetTick((TickFn)&Credits::SlideOut);
                PlaySoundEffect(0x02990901, 0xA0, 0);
            } else e->SetTick((TickFn)&Credits::Tick);
        }
    }
    EndingTickCallback(e);
}
void EndingCreditsFadeOutTick(Credits *e) {
    e->x += fadeSteps[e->step];
    e->step++;
    if (e->step >= 32) {
        e->done = 1;
        e->SetTick((TickFn)&Credits::Tick);
    }
    EndingTickCallback(e);
}
}

/* The destructors and leftovers, in ROM order. */
struct Extra : Entity { ~Extra(); };
struct Finale : Entity { ~Finale(); };
struct Prop1 : Entity { ~Prop1(); };
struct Prop2 : Entity { ~Prop2(); };
struct Prop3 : Entity { ~Prop3(); };
struct Prop4 : Entity { ~Prop4(); };
struct Prop5 : Entity { ~Prop5(); };
struct Actor1 : Entity { ~Actor1(); };
struct Actor2 : Entity { ~Actor2(); };
struct WithState : Entity { u32 value; };
Credits::~Credits() { }
Extra::~Extra() { }
extern "C" u32 GetEndingEntityStateValue_80079d74(WithState *e) { return e->value; }
extern "C" void SetEndingEntityStateValue_80079d80(WithState *e, u32 value) { e->value = value; }
Finale::~Finale() { }
extern "C" void EndingNoopCallback_80079dec(void) { }
Prop1::~Prop1() { }
Prop2::~Prop2() { }
Prop3::~Prop3() { }
Prop4::~Prop4() { }
extern "C" u32 GetEndingEntityStateValue_80079f84(WithState *e) { return e->value; }
extern "C" void EndingNoopCallback_80079f90(void) { }
extern "C" void EndingNoopCallback_80079f98(void) { }
extern "C" void EndingNoopCallback_80079fa0(void) { }
extern "C" void EndingNoopCallback_80079fa8(void) { }
Prop5::~Prop5() { }
Actor1::~Actor1() { }
Actor2::~Actor2() { }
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
