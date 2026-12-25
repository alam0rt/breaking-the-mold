/*
 * The port's page for saved games, and saving on the results screen.
 *
 * It is written like src/cxx and built the same way, with the menu's own
 * buttons, but none of it is in the original. The definitions here of functions
 * that src/cxx/menu.cc and hud.cc also have replace theirs.
 *
 * Compiler names of the classes below, for port/cxx/translate.py:
 * @symbol _vt.10LoadButton LoadButton_vtable
 * @symbol _._10LoadButton LoadButton_dtor
 * @symbol _vt.11EraseButton EraseButton_vtable
 * @symbol _._11EraseButton EraseButton_dtor
 * @symbol __11OptionsMenuP3PadPUcUc OptionsMenu_ctor
 */
#include "menu.hh"
#include "asset_names.hh"
#include "cues.hh"
#include "port_saves.h"
#include "port_hooks.h"

extern u8 levelChosen;

/* The slot this game was loaded from or saved to; -1 until it is saved. */
static s16 slotPlayed = -1;
static u8 savedNow;                         /* the results screen could save */

/* Where things go on the page. */
enum { PLATES_X = 90, BOARD_X = 182, BOARD_Y = 73, NUMBER_X = 222, NUMBER_Y = 174 };

/* Left and right go through the saved games. */
struct LoadButton : MenuButton {
    Entity *picture, *notUsed, *tens, *ones;
    s16 slot;                               /* -1: nothing has been saved */
    u8 asking, blink;                       /* it is about to be erased */
    LoadButton(s16 px, s16 py);
    void Select();
    void Deselect();
    void Confirm(u8 start);
    void Right();
    void Left();
    void Tick();
    void Step(s16 by);
    void Show();
};
/* Erases the game that is shown, if it is pressed twice. */
struct EraseButton : MenuButton {
    LoadButton *games;
    EraseButton(s16 px, s16 py, LoadButton *g);
    void Select();
    void Deselect();
    void Confirm(u8 start);
    void Right();
    void Left();
};

extern "C" {
void LoadButton_dtor(LoadButton *, int); void EraseButton_dtor(EraseButton *, int);
void Entity_Place(void *); void Entity_Flush(void *);
void LoadButton_Select(void *); void LoadButton_Deselect(void *); void LoadButton_Confirm(void *, u8);
void LoadButton_Right(void *); void LoadButton_Left(void *);
void EraseButton_Select(void *); void EraseButton_Deselect(void *); void EraseButton_Confirm(void *, u8);
void EraseButton_Right(void *); void EraseButton_Left(void *);
void MenuButton_Cancel(void *); void MenuButton_Press(void *, u8);

PsxVtableEntry LoadButton_vtable[] = {
    { 0, 0, 0 }, { 0, 0, (void *)LoadButton_dtor }, { 0, 0, (void *)Entity_Place }, { 0, 0, (void *)Entity_Flush },
    { 0, 0, (void *)LoadButton_Select }, { 0, 0, (void *)LoadButton_Deselect }, { 0, 0, (void *)LoadButton_Confirm },
    { 0, 0, (void *)MenuButton_Cancel }, { 0, 0, (void *)LoadButton_Right }, { 0, 0, (void *)LoadButton_Left },
    { 0, 0, (void *)MenuButton_Press },
};
PsxVtableEntry EraseButton_vtable[] = {
    { 0, 0, 0 }, { 0, 0, (void *)EraseButton_dtor }, { 0, 0, (void *)Entity_Place }, { 0, 0, (void *)Entity_Flush },
    { 0, 0, (void *)EraseButton_Select }, { 0, 0, (void *)EraseButton_Deselect }, { 0, 0, (void *)EraseButton_Confirm },
    { 0, 0, (void *)MenuButton_Cancel }, { 0, 0, (void *)EraseButton_Right }, { 0, 0, (void *)EraseButton_Left },
    { 0, 0, (void *)MenuButton_Press },
};
}

static Entity *AddSprite(u32 id, s16 z, s16 x, s16 y) {
    port_art_make(id);
    Entity *e = new Entity(id, z, x, y, 0);
    g_pGameState->Add(e);
    return e;
}
/* Pen lettering darkens what is behind it. */
static Entity *AddLettering(u32 id, s16 z, s16 middle, s16 y) {
    Entity *e = AddSprite(id, z, middle, y);
    e->ctx->SetBlend(2);
    e->x -= e->sprite.Size().x / 2;
    return e;
}
static u32 WorldPicture(s16 slot) { return PORT_SPR_WORLD + port_saves_get(slot)->level; }

/* Goes on with a saved game; -1: a new one, which has no slot yet. */
extern "C" void port_saves_start(int slot) {
    slotPlayed = slot;
    if (g_portHooks.game) g_portHooks.game(0, slot);
    const SavedGame *game = port_saves_get(slot);
    if (!game) return;
    PlayerState *p = g_pPlayerState;
    p->Reset();
    p->total = game->total;
    p->lives = game->lives;
    p->orbs = game->orbs;
    p->bullets = game->bullets;
    p->phoenixHands = game->phoenixHands;
    p->phartHeads = game->phartHeads;
    p->universeEnemas = game->universeEnemas;
    p->superWillies = game->superWillies;
    p->powerups = game->powerups;
    p->icons1970 = game->icons1970;
    p->swirlyQTotal = game->swirlyQTotal;
    p->bossHP = game->bossHP;
    p->levelsDone = game->levelsDone;
    g_pGameState->level.SeekLevel(game->level, 1, 1);
}

LoadButton::LoadButton(s16 px, s16 py) : MenuButton(SPR_MENU_BUTTON_NAV, px, py) {
    slot = port_saves_newest();
    asking = 0;
    blink = 0;
    picture = AddSprite(slot < 0 ? PORT_SPR_WORLD + 1 : WorldPicture(slot), 1200, BOARD_X, BOARD_Y);
    notUsed = AddLettering(PORT_SPR_NOT_USED, 1200, BOARD_X + 48, BOARD_Y + 15);
    tens = AddSprite(PORT_SPR_DIGITS, 1200, NUMBER_X, NUMBER_Y);
    ones = AddSprite(PORT_SPR_DIGITS, 1200, NUMBER_X + 9, NUMBER_Y);
    tens->ctx->SetBlend(2);
    ones->ctx->SetBlend(2);
    tens->SetAnimating(0);
    ones->SetAnimating(0);
    SetTick((TickFn)&LoadButton::Tick);
    Show();
}
void LoadButton::Show() {
    u8 any = slot >= 0;
    if (any) {
        port_art_make(WorldPicture(slot));
        picture->SetSprite(WorldPicture(slot), 1);
        tens->SetFrame((slot + 1) / 10);
        ones->SetFrame((slot + 1) % 10);
    }
    picture->ctx->visible = any;
    notUsed->ctx->visible = !any;
    ones->ctx->visible = any;
    tens->ctx->visible = slot + 1 >= 10;
}
void LoadButton::Step(s16 by) {
    s16 next = port_saves_step(slot, by);
    asking = 0;
    if (slot < 0 || next == slot) return;
    slot = next;
    PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0);
    Show();
}
void LoadButton::Tick() {
    if (slot >= 0) picture->ctx->visible = !(asking && (++blink & 8));
    Update();
}
void LoadButton::Select() {
    MenuButton::Select();
    ctx->visible = 0;
}
void LoadButton::Deselect() {
    MenuButton::Deselect();
    ctx->visible = 1;
}
void LoadButton::Right() { Step(1); }
void LoadButton::Left() { Step(-1); }
void LoadButton::Confirm(u8 start) {
    const SavedGame *game = port_saves_get(slot);
    if (!game) {
        PlaySoundEffect(FX_BUTTON_BUZZER, 0xA0, 0);
        return;
    }
    port_saves_start(slot);
    PlaySoundEffect(FX_PICKUP_CURLY, 0xA0, 0);
    levelChosen = 99;
}

EraseButton::EraseButton(s16 px, s16 py, LoadButton *g) : MenuButton(SPR_MENU_BUTTON_NAV, px, py) { games = g; }
void EraseButton::Select() {
    MenuButton::Select();
    ctx->visible = 0;
}
void EraseButton::Deselect() {
    MenuButton::Deselect();
    ctx->visible = 1;
    games->asking = 0;
}
void EraseButton::Right() { games->Step(1); }
void EraseButton::Left() { games->Step(-1); }
void EraseButton::Confirm(u8 start) {
    if (games->slot < 0) {
        PlaySoundEffect(FX_BUTTON_BUZZER, 0xA0, 0);
    } else if (!games->asking) {
        games->asking = 1;
        games->blink = 0;
        PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0);
    } else {
        games->asking = 0;
        if (!port_saves_erase(games->slot)) {
            PlaySoundEffect(FX_BUTTON_BUZZER, 0xA0, 0);
            return;
        }
        PlaySoundEffect(FX_UNNAMED_MENU_KEY, 0xA0, 0);
        games->slot = port_saves_step(games->slot, 1);
        games->Show();
    }
}

static void AddItem(OptionsMenu *menu, MenuButton *b) {
    menu->items[menu->count] = b;
    g_pGameState->Add(b);
    menu->count++;
}
/* The sound page with other lettering, so the plates are in the same places. */
static void LoadPage(OptionsMenu *menu) {
    AddSprite(PORT_SPR_LOAD_GAME_TITLE, 1250, 48, 0);
    AddLettering(PORT_SPR_LOAD, 1150, PLATES_X, 74);
    AddLettering(PORT_SPR_ERASE, 1150, PLATES_X, 101);
    if (port_passwords()) AddLettering(PORT_SPR_PASSWORD, 1150, PLATES_X, 130);
    LoadButton *games = new LoadButton(0x29, 0x41);
    AddItem(menu, games);
    AddItem(menu, new EraseButton(0x2B, 0x5E, games));
    PageButton *password = new PageButton(0x29, 0x7F, 2, 1);
    if (port_passwords()) AddItem(menu, password);
    else g_pGameState->Add(password);       /* only there to be dark: it cannot be chosen */
    AddItem(menu, new PageButton(0x29, 0xA2, 1, 1));
    menu->demoCount = 0;
}

/* As in menu.cc, with one page more. On the title page the button for passwords
 * leads to it instead. */
OptionsMenu::OptionsMenu(Pad *p, u8 *levels, u8 n) : Entity(SPR_OBJECT_BALL_COLLECT_ONE, 0x3E8, 0, 0, 1) {
    levelChosen = 0;
    idleFrames = 0;
    ctx->visible = 0;
    count = 0;
    current = 0;
    allocSize = 0x3E8;
    pad = p;
    demos = levels;
    demoCount = n;
    SetTick((TickFn)&OptionsMenu::Tick);
    ApplyControls();
    switch (StageIndex(g_pGameState)) {
    case 2: Password(); break;
    case 3: Controls(); break;
    case 4: Sound(); break;
    case PORT_LOAD_PAGE: LoadPage(this); break;
    default:
        port_saves_start(-1);
        Title();
        if (port_saves_on()) {
            ((PageButton *)items[3])->page = PORT_LOAD_PAGE;
            AddLettering(PORT_SPR_LOAD_GAME, 1250, 88, 190);
        }
        break;
    }
    if (count) items[current]->Select();
}

/* The level a password would lead to (PlayerState::MakePassword). */
static u8 NextWorld(u8 level) {
    u8 next = level + 1;
    if (next == 5 || next == 17) next++;
    return next;
}
/* If saving failed, the password is shown after all. */
extern "C" int port_saved_instead() { return savedNow && !port_passwords(); }
/* Called when the results screen has been made, so this is where it saves. */
void PlayerState::LevelDone() {
    savedNow = 0;
    secretsFound = 0;
    secrets = 0;
    levelsDone++;
    for (s16 i = 0; i < 10; i++) secretSeen[i] = 0;
    if (!port_saves_on() || g_pGameState->demo) return;
    SavedGame game = { 0 };
    game.level = NextWorld(level);
    if (g_portHooks.mode) game.mode = g_portHooks.mode();
    game.total = total;
    game.lives = lives;
    game.orbs = orbs;
    game.bullets = bullets;
    game.phoenixHands = phoenixHands;
    game.phartHeads = phartHeads;
    game.universeEnemas = universeEnemas;
    game.superWillies = superWillies;
    game.powerups = powerups;
    game.icons1970 = icons1970;
    game.swirlyQTotal = swirlyQTotal;
    game.bossHP = bossHP;
    game.levelsDone = levelsDone;
    s16 slot = port_saves_put(slotPlayed, &game);
    if (slot < 0) return;
    slotPlayed = slot;
    savedNow = 1;
    if (g_portHooks.game) g_portHooks.game(1, slot);
    Entity *sign = AddLettering(PORT_SPR_SAVED, 2000, 160, 219);
    sign->SetXform(&Placed::FixedX);
    sign->SetYform(&Placed::FixedY);
}
