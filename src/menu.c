#include "common.h"
#include "Game/asset_ids.h"
#include "functions.h"
#include "Game/entity.h"
#include "Game/entity_events.h"
#include "Game/menu_entities.h"

extern void SetEntitySpriteId(Entity *entity, u32 spriteId, s32 flags);
extern void SetAnimationFrameIndex(Entity *animEntity, u32 value);
extern void ApplyAudioSettings(u8 *audioCtx);
extern void InitRunnLevelEntity(Entity *entity);
extern Entity *InitEntitySprite(Entity *entity, u32 spriteId, s32 z,
                                s16 x, s16 y, s32 flags);
extern Entity *InitEntityWithSprite(Entity *entity, u8 *spriteDef, s32 z,
                                    s16 x, s16 y);
extern void AttachCursorToButton(Entity *button);
extern void *g_pBlbHeapBase;
extern void *g_pGameState;
extern u8 MENU_BUTTON_VTABLE[] asm("D_80012034"); /* menu-button vtable, +0x18 install slot */
extern u8 MENU_HIGHLIGHT_VTABLE[] asm("D_8001208C"); /* menu-button-highlight vtable */
extern u8 PASSWORD_BUTTON_VTABLE[] asm("D_80011FDC"); /* password-button vtable (post-cursor override) */
extern u32 MENU_HIGHLIGHT_SPRITE_TABLE[] asm("D_8009CBE8"); /* menu-button-highlight sprite table */
extern s32 GetWorldPositionX(Entity *entity, s16 localX);
extern s32 GetWorldPositionY(Entity *entity, s16 localY);

/* GP-rel unlock: this small global lives in the shared .sdata blob
 * (96154.sdata.o) as a strong .globl definition. The ORIGINAL menu.o
 * referenced it via a single `sb $v0, %gp_rel(D_800A6045)($gp)`. cc1+maspsx
 * only emit %gp_rel for symbols seen as small-data IN THIS TU
 * (.comm/.sdata/.sbss); a plain `extern` leaves the bare symbol form, which
 * GNU as expands to a 2-instruction absolute lui+sb (shelving everything
 * that touches it). Declaring it as a tentative def here makes cc1 emit
 * `.comm D_800A6045,1`; with maspsx --use-comm-section (menu.o-only Makefile
 * override) that stays a GLOBAL common symbol, so the blob's strong def wins
 * at link time (no extra bytes allocated, value unchanged) while maspsx now
 * emits the matching %gp_rel store. See memories/repo/gp-rel-extern-blocker.md. */
u8 MENU_SELECT_SOUND_DEBOUNCE asm("D_800A6045"); /* menu select/confirm SFX debounce flag */

/* Same gp-rel unlock as D_800A6045: the cursor's idle FSM state pair
 * (marker 0xFFFF0000 + &SetupMenuIdleAnimation) lives in the .sdata blob;
 * tentative defs let maspsx emit the matching single-instruction gp_rel
 * loads in InitMenuCursorEntity. */
u32 MENU_CURSOR_IDLE_STATE_MARKER asm("D_800A6050"); /* FSM marker (0xFFFF0000 = direct call) */
EntityCallback MENU_CURSOR_IDLE_STATE_CALLBACK asm("D_800A6054"); /* FSM handler = &SetupMenuIdleAnimation */

/* Cursor entity vtable + sprite table -- both outside gp range, addressed
 * absolute (lui/lo), so plain externs are correct here. */
extern u8 MENU_CURSOR_VTABLE[] asm("D_800120AC");
extern u8 MENU_CURSOR_SPRITE_TABLE[] asm("D_8009CBDC");
extern void EntitySetState(Entity *entity, u32 marker, EntityCallback fn);

/* Forward decls for in-TU helpers used by Setup*Animation before their
 * own definitions appear below. */
void MenuSetEntityIdle2(Entity *entity);
void TimerEntityTick();
void SetupMenuIdleAnimation(Entity *entity);

/* Local 8-byte (markerLo, markerHi, fn) FSM callback-install slot used
 * by the menu set-idle helpers. Wrapped in a padded 2-element array to
 * reproduce the 4-byte stack hole + 8 bytes of trailing scratch in the
 * original codegen (cc1 Quirk 3 in docs/compiler-quirks.md). */
typedef struct {
    s16  markerLo;
    s16  markerHi;
    void (*fn)(Entity *);
} MenuCallbackSlot;

typedef struct {
    s32 pad;
    MenuCallbackSlot s[2];
} PaddedSlotPair;

/* Variant with trailing pad: used in activate-button helpers where 3
 * callee-saved regs are spilled. Sandwiches the slot between two pads so
 * cc1 puts the slot at sp+0x14 with frame 0x30, same as PaddedSlotPair
 * in the simpler set-idle helpers. */
typedef struct {
    s32 pad;
    MenuCallbackSlot s;
    s32 pad2;
} TripadSlot;

/* Allocates+inits the menu cursor SpriteEntity via InitEntityWithSprite
 * using the D_8009CBDC sprite table at z-order 0x7D0 (2000) and the
 * caller-supplied (x,y). Installs vtable D_800120AC, wires
 * GetWorldPositionX/Y as identity move-callbacks at +0x24/+0x2C (FSM
 * marker 0xFFFF0000 = direct call), then EntitySetState to the FSM
 * slot at D_800A6050/D_800A6054 to enter the cursor's idle tick state.
 *
 * Same slot-marshal match recipe as InitMenuButtonEntity (TripadSlot frame +
 * named fn/m1 locals for the fn->$v1 / -1->$v0 coloring + post-vtable-store
 * scheduling fence); the D_800A6050/6054 reads are gp_rel via the .comm
 * tentative defs above. */
Entity *InitMenuCursorEntity(Entity *entity, s16 x, s16 y) {
    TripadSlot u;
    s16 m1;
    void (*fn)(Entity *);
    InitEntityWithSprite(entity, MENU_CURSOR_SPRITE_TABLE, 0x7D0, x, y);
    entity->collisionVtable = MENU_CURSOR_VTABLE;
    do {} while (0);
    fn = (void (*)(Entity *))GetWorldPositionX;
    m1 = -1;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(MenuCallbackSlot *)&entity->moveMarkerX = u.s;
    fn = (void (*)(Entity *))GetWorldPositionY;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(MenuCallbackSlot *)&entity->moveMarkerY = u.s;
    EntitySetState(entity, MENU_CURSOR_IDLE_STATE_MARKER, MENU_CURSOR_IDLE_STATE_CALLBACK);
    return entity;
}

/* Generic tick callback that drives a countdown timer at entity+0x100:
 * if nonzero, decrements it and on reaching 0 fires
 * EntityProcessCallbackQueue to consume the queued next-state callback
 * (+0x98/+0x9C). Always falls through to EntityUpdateCallback for the
 * regular per-frame sprite/animation/render housekeeping. */
void TimerEntityTick(TimedMenuEntity *entity) {
    u16 v = entity->timer;
    if (v != 0) {
        v -= 1;
        entity->timer = v;
        if (v == 0) {
            EntityProcessCallbackQueue((Entity *)entity);
        }
    }
    EntityUpdateCallback((Entity *)entity);
}

/* Minimal event-callback for the Klaymen/runner-style idle helper
 * entities. Returns 0 for every event id except 2, which dispatches
 * EntityProcessCallbackQueue to fire the queued state transition
 * (typical "animation finished" hand-off). */
s32 MenuEntityCallback(Entity *entity, u32 event) {
    if ((event & 0xFFFF) == EVT_ANIM_END) {
        EntityProcessCallbackQueue(entity);
    }
    return 0;
}

/* Sets up the menu-character "idle then loop" state. Seeds entity+0x100
 * with a randomised hold timer (0xF0 + rand()&0x7F frames), installs
 * TimerEntityTick at the tick slot (+0x00/+0x04) and clears the event
 * pair (+0x08/+0x0C), switches sprite id to 0x0005C699 via
 * SetEntitySpriteId, and queues InitRunnLevelEntity at +0x98/+0x9C so
 * the run animation kicks in when the timer expires.
 *
 * Random hold timer at +0x100, TimerEntityTick tick slot, cleared event
 * slot, sprite 0x5C699, queues InitRunnLevelEntity at +0x98. */
void SetupMenuIdleAnimation(Entity *entity) {
    PaddedSlotPair u;
    register s16 m1 PSX_REG("$17"); /* $s1 (entity stays $s0) */
    void (*fn)(Entity *);

    *(s16 *)((u8 *)entity + 0x100) = (s16)((rand() & 0x7F) + 0xF0);
    do {
        fn = (void (*)(Entity *))TimerEntityTick;
        m1 = -1;
        u.s[0].markerLo = 0;
        u.s[0].markerHi = m1;
    } while (0);
    u.s[0].fn = fn;
    *(MenuCallbackSlot *)&entity->tickMarker = u.s[0];
    u.s[0].markerLo = 0;
    u.s[0].markerHi = 0;
    u.s[0].fn = NULL;
    *(MenuCallbackSlot *)&entity->eventMarker = u.s[0];
    SetEntitySpriteId(entity, SPR_OPTION_MONKEY_IDLE, 1);
    fn = (void (*)(Entity *))InitRunnLevelEntity;
    u.s[0].markerLo = 0;
    u.s[0].markerHi = m1;
    u.s[0].fn = fn;
    { SpriteEntity *se = (SpriteEntity *)entity; *(MenuCallbackSlot *)&se->queuedStateMarker = u.s[0]; }
}

/* Transition handler that swaps the menu character from idle to its
 * active running animation. Installs EntityUpdateCallback at the tick
 * slot and MenuEntityCallback as the event handler, switches sprite to
 * 0x0305A4F5, and queues SetupMenuIdleAnimation at +0x98/+0x9C so the
 * cycle re-enters idle once the run animation completes.
 *
 * SHELVED: 4-instruction scheduling diff. TripadSlot pins the 0x30
 * frame correctly but cc1 in the original places `sw $ra` between the
 * `sw $s0` save and `li s0, -1`, then schedules markerLo store before
 * markerHi. Modern cc1 does `sw s0; li s0, -1` immediately together
 * and stores markerHi first. Same diff class as SetupMenuIdleAnimation
 * (4-instr reorder). Permuter candidate. */
void InitRunnLevelEntity(Entity *entity) {
    TripadSlot u;
    s16 m1;
    void (*fn)(Entity *);

    /* do-while fences the fn-load/m1 setup after the reg saves, matching the
     * target's prologue schedule (sw ra; sw s0; lui fn; li s0,-1). */
    do {
        fn = (void (*)(Entity *))EntityUpdateCallback;
        m1 = -1;
        u.s.markerLo = 0;
        u.s.markerHi = m1;
    } while (0);
    u.s.fn = fn;
    *(MenuCallbackSlot *)&entity->tickMarker = u.s;
    fn = (void (*)(Entity *))MenuEntityCallback;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(MenuCallbackSlot *)&entity->eventMarker = u.s;
    SetEntitySpriteId(entity, SPR_OPTION_MONKEY_SCREECH, 1);
    fn = SetupMenuIdleAnimation;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    { SpriteEntity *se = (SpriteEntity *)entity; *(MenuCallbackSlot *)&se->queuedStateMarker = u.s; }
}

/* Allocates+inits a "button highlight" SpriteEntity from the D_8009CBE8
 * sprite table at z-order 0x7D0 (2000), with sign-extended s16 (x,y)
 * supplied by the caller. Installs vtable D_8001208C and the
 * GetWorldPositionX/Y identity move-callbacks at +0x24/+0x2C so the
 * sprite tracks its own world position. Returns the new entity.
 *
 * MATCH recipe for the GetWorldPositionX/Y slot-marshal family (also
 * applies to InitMenuCursorEntity / AttachCursorToButton):
 *  - TripadSlot pins the 0x30 frame with the slot at sp+0x1C.
 *  - A named `void (*fn)(Entity*)` local (assigned as its own statement,
 *    NOT inline in the struct init) flips the regalloc so the fn pointer
 *    lands in $v1 and the -1 marker in $v0 -- the documented "register
 *    allocation diff" that resisted plain statement reordering. The
 *    named `s16 m1` is also load-bearing (dropping it re-hoists the fn).
 *  - An `__asm__ volatile("":::"memory")` scheduling fence after the
 *    vtable store stops cc1 from hoisting the fn lui/addiu pair ABOVE the
 *    vtable store (the last remaining diff). Same zero-byte barrier idiom
 *    used in src/libs/libvoice.c. */
Entity *InitMenuButtonEntity(Entity *entity, s16 x, s16 y) {
    TripadSlot u;
    s16 m1;
    void (*fn)(Entity *);
    InitEntityWithSprite(entity, MENU_HIGHLIGHT_SPRITE_TABLE, 0x7D0, x, y);
    entity->collisionVtable = MENU_HIGHLIGHT_VTABLE;
    do {} while (0);
    fn = (void (*)(Entity *))GetWorldPositionX;
    m1 = -1;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(MenuCallbackSlot *)&entity->moveMarkerX = u.s;
    fn = (void (*)(Entity *))GetWorldPositionY;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(MenuCallbackSlot *)&entity->moveMarkerY = u.s;
    return entity;
}

/* Event-handler installed on the button-highlight child by
 * MenuActivate*Button helpers. Same body as MenuEntityCallback: only
 * event id 2 triggers EntityProcessCallbackQueue, which consumes the
 * queued MenuSetEntityIdle2 transition that returns the highlight to
 * its resting sprite after the activation flash. */
s32 MenuButtonCallback(Entity *entity, u32 event) {
    if ((event & 0xFFFF) == EVT_ANIM_END) {
        EntityProcessCallbackQueue(entity);
    }
    return 0;
}

/* Primes a freshly-built button highlight with the press-flash sequence.
 * Installs MenuButtonCallback at +0x08/+0x0C, sets the current sprite
 * id to SPR_MENU_HIGHLIGHT_ACTIVE (highlighted), and queues MenuSetEntityIdle2 at
 * +0x98/+0x9C so the next callback-queue dispatch settles back to the
 * idle sprite.
 *
 * MenuButtonCallback event slot, sprite 0x63848E59, queues
 * MenuSetEntityIdle2 at +0x98. */
void SetupMenuButtonAnimation(Entity *entity) {
    TripadSlot u;
    register s16 m1 PSX_REG("$17"); /* $s1 */
    void (*fn)(Entity *);

    do {
        fn = (void (*)(Entity *))MenuButtonCallback;
        m1 = -1;
        u.s.markerLo = 0;
        u.s.markerHi = m1;
    } while (0);
    u.s.fn = fn;
    *(MenuCallbackSlot *)&entity->eventMarker = u.s;
    SetEntitySpriteId(entity, SPR_MENU_HIGHLIGHT_ACTIVE, 1);
    fn = MenuSetEntityIdle2;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    { SpriteEntity *se = (SpriteEntity *)entity; *(MenuCallbackSlot *)&se->queuedStateMarker = u.s; }
}

/* Tail-call helper: clears the event-callback pair at +0x08/+0x0C and
 * switches the sprite id to SPR_MENU_HIGHLIGHT_IDLE (the primary "idle"
 * button-highlight sprite) via SetEntitySpriteId. */
void MenuSetEntityIdle(Entity *entity) {
    PaddedSlotPair u;
    u.s[0].markerLo = 0;
    u.s[0].markerHi = 0;
    u.s[0].fn = NULL;
    *(MenuCallbackSlot *)&entity->eventMarker = u.s[0];
    SetEntitySpriteId(entity, SPR_MENU_HIGHLIGHT_IDLE, 1);
}

/* Variant of MenuSetEntityIdle that switches to the alternate idle
 * sprite SPR_MENU_HIGHLIGHT_IDLE_ALT; otherwise identical (clears event pair, calls
 * SetEntitySpriteId). Used as the post-flash resting state queued by
 * MenuActivateButton-family helpers. */
void MenuSetEntityIdle2(Entity *entity) {
    PaddedSlotPair u;
    u.s[0].markerLo = 0;
    u.s[0].markerHi = 0;
    u.s[0].fn = NULL;
    *(MenuCallbackSlot *)&entity->eventMarker = u.s[0];
    SetEntitySpriteId(entity, SPR_MENU_HIGHLIGHT_IDLE_ALT, 1);
}

/* Allocates+inits a menu button with a caller-supplied direct sprite
 * hash via InitEntitySprite(entity, sprite_id, 0x3E8, x, y, 0). Installs
 * the temporary D_80012034 vtable, then calls AttachCursorToButton to
 * spawn the highlight sub-entity (stored at +0x100) and wire the shared
 * move-callbacks. Returns the button entity. */
Entity *InitMenuButtonWithSpriteId(Entity *entity, u32 spriteId, s16 x, s16 y) {
    InitEntitySprite(entity, spriteId, 0x3E8, x, y, 0);
    entity->collisionVtable = MENU_BUTTON_VTABLE;
    AttachCursorToButton(entity);
    return entity;
}

/* Same as InitMenuButtonWithSpriteId but passes a sprite-*table* pointer
 * to InitEntityWithSprite (so the underlying sprite is resolved through
 * a lookup table -- used when the button art is animated/multi-frame).
 * Sets vtable=D_80012034 then AttachCursorToButton. */
Entity *InitMenuButtonWithSpritePtr(Entity *entity, u8 *spriteDef, s16 x, s16 y) {
    InitEntityWithSprite(entity, spriteDef, 0x3E8, x, y);
    entity->collisionVtable = MENU_BUTTON_VTABLE;
    AttachCursorToButton(entity);
    return entity;
}

/* Builds the highlight child entity that follows a button. Allocates
 * 0x100 bytes from the BLB heap, inits via InitEntityWithSprite with
 * the D_8009CBE8 sprite table at z=0x7D0 and parent_(x,y)+(0x6A,0xE),
 * installs vtable D_8001208C and GetWorldPositionX/Y move-callbacks,
 * adds it to the sorted render list, and stores the child pointer at
 * parent+0x100 (with parent+0x104 cleared to "inactive"). Finally
 * installs matching GetWorldPositionX/Y move-callbacks on the parent.
 *
 * SHELVED: frame + regalloc SOLVED, only constant-load scheduling remains.
 * The draft below (#if 0) matches the original's frame (0x50, via the 32-byte
 * pad struct), register allocation ($s0=-1, $s1=child, $s2=parent, $s3=fnX,
 * $s4=fnY) and all four slot marshals. The only residual diff is *where* cc1
 * materialises the constant loads: the original front-loads fnX/fnY (and the
 * g_pBlbHeapBase pointer) into the prologue region BEFORE AllocateFromHeap,
 * while our cc1 defers fnX/fnY until just before the first install; plus the
 * `parent+0x100 = child` store lands as an early `sw $s1` instead of the
 * original's `sw $a1` in the AddEntityToSortedRenderList delay slot. Same
 * registers, same count -- pure instruction scheduling, same structural class
 * as the deactivate lui-hoist. decomp-permuter candidate (reorder-only). */
INCLUDE_ASM("asm/nonmatchings/menu", AttachCursorToButton);
#if 0
void AttachCursorToButton(MenuButtonEntity *parent) {
    Entity *child;
    struct { s32 pad; MenuCallbackSlot s; s32 pad2[5]; } u; /* 0x20: slot@sp+0x1C, frame 0x50 */
    s16 m1;
    void (*fnX)(Entity *);
    void (*fnY)(Entity *);
    fnX = (void (*)(Entity *))GetWorldPositionX;
    fnY = (void (*)(Entity *))GetWorldPositionY;
    child = AllocateFromHeap(g_pBlbHeapBase, 0x100, 1, 0);
    InitEntityWithSprite(child, MENU_HIGHLIGHT_SPRITE_TABLE, 0x7D0,
                         parent->sprite.base.worldX + 0x6A,
                         parent->sprite.base.worldY + 0xE);
    child->collisionVtable = MENU_HIGHLIGHT_VTABLE;
    m1 = -1;
    u.s.markerLo = 0; u.s.markerHi = m1; u.s.fn = fnX;
    *(MenuCallbackSlot *)&child->moveMarkerX = u.s;
    u.s.markerLo = 0; u.s.markerHi = m1; u.s.fn = fnY;
    *(MenuCallbackSlot *)&child->moveMarkerY = u.s;
    parent->highlight = child;
    AddEntityToSortedRenderList(g_pGameState, child);
    parent->active = 0;
    u.s.markerLo = 0; u.s.markerHi = m1; u.s.fn = fnX;
    *(MenuCallbackSlot *)&parent->sprite.base.moveMarkerX = u.s;
    u.s.markerLo = 0; u.s.markerHi = m1; u.s.fn = fnY;
    *(MenuCallbackSlot *)&parent->sprite.base.moveMarkerY = u.s;
}
#endif

/* Cursor-focus enter handler for a plain menu button. Loads the
 * highlight child at parent+0x100, sets parent+0x104=1 (active),
 * installs MenuButtonCallback as the child's event handler, switches
 * the child sprite to SPR_MENU_HIGHLIGHT_ACTIVE (highlight flash), and queues
 * MenuSetEntityIdle2 at +0x98/+0x9C so the highlight settles back to
 * idle on the next callback-queue dispatch. */
/* Cursor-focus enter handler for a plain menu button. Loads the
 * highlight child at parent+0x100, sets parent+0x104=1 (active),
 * installs MenuButtonCallback as the child's event handler, switches
 * the child sprite to SPR_MENU_HIGHLIGHT_ACTIVE (highlight flash), and queues
 * MenuSetEntityIdle2 at +0x98/+0x9C so the highlight settles back to
 * idle on the next callback-queue dispatch.
 *
 * Marks parent+0x104 active, installs MenuButtonCallback on the sub-entity
 * (parent+0x100) event slot, sets sprite 0x63848E59, queues MenuSetEntityIdle2
 * at +0x98. Instruction-perfect (recipe + m1 $s1); SHELVED on the sprite-id
 * lui/ori a1 scheduling — target materializes it BEFORE the slot block, cc1
 * after, and it resists source nudges (pin $a1 + assign-in-fence) and the
 * permuter (plateau 120, same as FINN_ClearSubentityState). This is the
 * lui-hoist dead-end family, NOT the crackable prologue-fence one. */
INCLUDE_ASM("asm/nonmatchings/menu", MenuActivateButton);
#if 0
/* See git log for the C draft (TripadSlot u; ...; SetEntitySpriteId(
 * child, SPR_MENU_HIGHLIGHT_ACTIVE, 1); ...). Frame matched at 0x30, all loads/stores
 * matched, only the constant-build hoist differs. */
#endif

/* Cursor-focus exit handler -- clears parent+0x104, zeroes the
 * highlight child's event-callback pair (+0x08/+0x0C), and switches
 * the child sprite to SPR_MENU_HIGHLIGHT_IDLE (idle) via SetEntitySpriteId.
 *
 * SHELVED: 2-instruction scheduling-only diff — original hoists the
 * `lui $a1` for the 0x39900619 constant ahead of the sb/lw, mine emits
 * it just before the `ori`. Same registers, same instruction count,
 * Quirk-5-shape (decomp-permuter territory). Closest C draft kept in
 * git history. */
INCLUDE_ASM("asm/nonmatchings/menu", MenuDeactivateButton);

/* Plays the confirm/select SFX (PlaySoundEffect(FX_MENU_SELECT, 0xA0, 0))
 * unconditionally and sets the gp-relative debounce byte D_800A6045 to
 * 1 so the *IfEnabled variants below know a sound has already been
 * issued this frame. (Unlocked: see the D_800A6045 .comm note above.) */
void Menu_PlayConfirmSound(void) {
    PlaySoundEffect(FX_MENU_SELECT, 0xA0, 0);
    MENU_SELECT_SOUND_DEBOUNCE = 1;
}

/* Builds a password-screen button via
 * InitEntitySprite(entity, SPR_MENU_BUTTON_NAV, 0x3E8, x, y, 0). Sets vtable
 * D_80012034, runs AttachCursorToButton for the highlight, then
 * overrides vtable to D_80011FDC (password-button vtable). Stores
 * caller's type byte at +0x108 and the back-flag byte (5th arg) at
 * +0x109 -- these gate which Menu_Play*SoundIfEnabled helpers fire. */
MenuButtonEntity *InitMenuPasswordButton(MenuButtonEntity *entity, s16 x, s16 y, u8 typeByte, u8 backFlag) {
    InitEntitySprite((Entity *)entity, SPR_MENU_BUTTON_NAV, 0x3E8, x, y, 0);
    entity->sprite.base.collisionVtable = MENU_BUTTON_VTABLE;
    AttachCursorToButton((Entity *)entity);
    entity->sprite.base.collisionVtable = PASSWORD_BUTTON_VTABLE;
    entity->typeByte = typeByte;
    entity->backFlag = backFlag;
    return entity;
}

/* MenuActivateButton variant for buttons that own a label/value
 * sub-entity at parent+0x34 (e.g. password symbols or option labels).
 * Performs the standard activate flow (highlight sprite SPR_MENU_HIGHLIGHT_ACTIVE,
 * queue MenuSetEntityIdle2), then HIDES the +0x34 sub-entity by
 * clearing its BasicEntity.active byte (+0x0A=0) while the flash
 * animation plays.
 *
 * SHELVED: Quirk-5 lui-hoist (same family as MenuActivateButton). */
INCLUDE_ASM("asm/nonmatchings/menu", MenuActivateButtonWithReset);

/* MISLABELED -- has nothing to do with the FINN vehicle. This is the
 * deactivate counterpart to MenuActivateButtonWithReset: clears
 * parent+0x104, zeroes the highlight child's event-callback pair,
 * switches the child back to idle sprite SPR_MENU_HIGHLIGHT_IDLE, then re-shows the
 * +0x34 sub-entity by setting its active byte (+0x0A=1). Likely real
 * name: MenuDeactivateButtonWithReset.
 *
 * SHELVED: same Quirk-5 lui-hoist scheduling diff as MenuDeactivateButton
 * — original schedules `lui a1` for the 0x39900619 constant immediately
 * after the prologue, mine after the byte/load pair. Closest C draft in
 * git history. */
/* FINN_ClearSubentityState @ 0x80075858 — clears sub-entity (parent+0x100)
 * event slot (block-copy idiom), zeros parent+0x104, sets the cleared sprite
 * 0x39900619, sets +0xA=1 on parent+0x34. Body is instruction-perfect; the
 * lone diff is cc1 hoisting the `lui/ori a1` sprite-id constant to the top of
 * the prologue, where the target keeps it after the entity field ops (sw ra;
 * lw sub; sb +0x104) and before the slot-clear block. Resisted do-while
 * barriers, a sid-local hoist, and the permuter (plateau 120) — a cc1 scheduler
 * heuristic. Siblings MenuDeactivateLevelSelectButton /
 * MenuDeactivateSkullIconButton share this exact body + blocker. */
/* SHELVED -- 20 of 25 instructions match; residual is a pure 5-instruction
 * rotation of the prologue window (target: sw ra / lw sub / sb +0x104 / lui a1 /
 * ori a1; cc1: lui a1 / sw ra / lw sub / ori a1 / sb).
 *
 * Mechanism (re-derived 2026-07-25, supersedes the old "cc1 scheduler
 * heuristic" note -- the body IS reproducible, the blocker is CFG shape):
 * reaching the target needs TWO barriers at once, and the two source levers
 * that provide them are mutually exclusive under this cc1.
 *   1. The sprite-id constant must survive as a free-floating pseudo instead of
 *      being folded into the call's arg setup. gcc's scheduler glues hard-reg
 *      arg setup to the jal, so a folded constant can never leave the call
 *      group -- it lands at position 15 (after the slot block), not 7. A
 *      `goto L; L:` label between `sid = SPR_...;` and the call DOES block that
 *      cse fold and floats the li -- a lever not previously recorded here.
 *   2. Once free-floating, the li outranks the ra-save in sched2's priority
 *      list and fills the `move s0,a0` -> `lw sub` latency gap, hoisting to
 *      position 4. Stopping that needs a basic-block boundary between the
 *      +0x104 store and the li. `do {} while (0)` is the only construct that
 *      survives as a sched barrier -- but introducing ANY do-while re-enables
 *      the cse fold from (1) (loop_optimize + -frerun-cse-after-loop drops the
 *      label before the second cse pass), so the li sinks back to the call.
 * Tried and rejected: fence before / after / around the assignment, assignment
 * inside the do-while body, $a1 register pin (dead -- arg setup overwrites it),
 * plain and doubled labels, an address-taken (`&&fence`) label to force label
 * survival, side effects embedded in the call's 3rd argument to exploit
 * arg-eval order, and both statement orders for the sub-load / +0x104 store.
 * Source order inside the block is provably irrelevant: all variants emit the
 * identical 5-instruction schedule.
 *
 * Instruction-perfect base (frame 0x30 via TripadSlot + an 8-byte dead
 * `MenuCallbackSlot` pad; stack slot offsets 0x14/0x16/0x18 all correct) is
 * parked in nonmatchings/FINN_ClearSubentityState/ for the permuter -- a far
 * better starting point than the old plateau-120 base. Siblings
 * MenuDeactivateButton / MenuDeactivateLevelSelectButton /
 * MenuDeactivateSkullIconButton share this body verbatim, and
 * MenuActivateButton{,WithReset} / MenuActivateLevelSelectButton the same
 * blocker, so one crack unshelves six functions. */
/* SHELVED at a 1-instruction residual (23 of 25 instructions match).
 * Recipe below is verified; only the sb/lw pair is still swapped:
 *   target: sw ra / lw sub,0x100 / sb 0,0x104 / lui a1 / ori a1
 *   cc1:    sw ra / sb 0,0x104   / lw sub,0x100 / lui a1 / ori a1
 *
 *   void FINN_ClearSubentityState(Entity *e) {
 *       Entity *sub; TripadSlot u; MenuCallbackSlot dead; u32 sid;
 *       do { *((u8 *)e + 0x104) = 0; } while (0);
 *       sub = *(Entity **)((u8 *)e + 0x100);
 *       sid = SPR_MENU_HIGHLIGHT_IDLE;
 *       goto fence;
 *   fence:
 *       u.s.markerLo = 0; u.s.markerHi = 0; u.s.fn = NULL;
 *       *(MenuCallbackSlot *)&sub->eventMarker = u.s;
 *       SetEntitySpriteId(sub, sid, 1);
 *       *((u8 *)(*(u8 **)((u8 *)e + 0x34)) + 0xA) = 1;
 *   }
 *
 * Mechanism (re-derived 2026-07-25; the old "cc1 scheduler heuristic" note was
 * wrong -- the body is fully reproducible, the blocker is CFG shape). Matching
 * needs TWO barriers at once:
 *   1. cse otherwise folds the sprite-id constant into the call's hard-register
 *      arg setup, and gcc's scheduler glues arg setup to the jal, so the
 *      lui/ori can never leave the call group (lands at position 15, not 7).
 *      `sid = SPR_...; goto fence; fence:` blocks that fold and floats the li.
 *   2. Once floating, the li outranks the ra-save in sched2 and fills the
 *      `move s0,a0` -> `lw sub` latency gap, hoisting to position 4. Only
 *      `do {} while (0)` survives as a scheduling barrier to stop that.
 * The two coexist ONLY in the exact form above: a single do-while, as the
 * function's FIRST statement, whose body does not assign a variable used later.
 * Every other arrangement re-enables the cse fold (loop_optimize plus
 * -frerun-cse-after-loop drops the label before the second cse pass) and the
 * constant sinks back to the jal: any statement before the fence (including a
 * declaration initialiser), an empty leading fence, two fences, the sub load
 * inside the fence body, or the sub load pinned to $a0.
 *
 * That last rule is exactly what blocks the final instruction: the fence body
 * (the +0x104 store) is its own basic block, so the sub load cannot precede it.
 * Also ruled out: an $a1 register pin (dead -- arg setup overwrites it),
 * doubled and address-taken (&&L) labels, and side effects embedded in a later
 * call argument to exploit arg-eval order. Source order inside a block is
 * provably irrelevant -- every variant emits the identical schedule.
 *
 * Permuter: base score 60 (was 120), 36k iterations without improvement; base
 * parked in nonmatchings/FINN_ClearSubentityState-2/. Siblings
 * MenuDeactivate{,LevelSelect,SkullIcon}Button share this body verbatim and
 * MenuActivateButton{,WithReset} / MenuActivateLevelSelectButton the same
 * blocker, so one crack unshelves six functions. */
INCLUDE_ASM("asm/nonmatchings/menu", FINN_ClearSubentityState);


/* Conditional select-SFX helper. If entity+0x108 (the type byte set by
 * InitMenuPasswordButton) is nonzero, calls
 * PlaySoundEffect(FX_MENU_SELECT, 0xA0, 0) and copies that type byte into
 * the gp-relative D_800A6045 debounce flag. Lets only "real" buttons
 * (non-zero type) emit the click sound. (Unlocked: D_800A6045 .comm.) */
void Menu_PlaySelectSoundIfEnabled(MenuButtonEntity *entity) {
    if (entity->typeByte != 0) {
        PlaySoundEffect(FX_MENU_SELECT, 0xA0, 0);
        MENU_SELECT_SOUND_DEBOUNCE = entity->typeByte;
    }
}

/* Conditional confirm-SFX helper. If entity+0x109 (the back-flag byte
 * set by InitMenuPasswordButton) is nonzero, calls
 * PlaySoundEffect(FX_MENU_SELECT, 0xA0, 0) and writes 1 to D_800A6045.
 * Used so only the password screen's "back/confirm" button actually
 * fires the confirm sound. (Unlocked: D_800A6045 .comm.) */
void Menu_PlayConfirmSoundIfEnabled(MenuButtonEntity *entity) {
    if (entity->backFlag != 0) {
        PlaySoundEffect(FX_MENU_SELECT, 0xA0, 0);
        MENU_SELECT_SOUND_DEBOUNCE = 1;
    }
}

/* Builds the level-picker button. Main body:
 * InitEntitySprite(SPR_MENU_BUTTON_NAV, z=0x3E8) -> vtable D_80012034 ->
 * AttachCursorToButton -> stash params (level-count byte at +0x10C,
 * position-table ptr at +0x108, current-index byte ptr at +0x110,
 * audio-settings ptr at +0x118) -> final vtable D_80011F84. Then
 * allocates a second child (the level-icon sprite) at the (x,y) read
 * from the position table for the currently-selected level, gives it
 * zOrder 0x4B0, stores it at +0x114 and pushes it onto the render list.
 *
 * Level-icon child read from the position table for the selected level.
 * m2c-clean structure (params/fields confirmed). SHELVED: residual is an
 * s0/s1 swap (entity wants $s0, levelCount $s1) plus the AllocateFromHeap
 * arg-scheduling — target sets a1/a2/a3 early and fills the jal delay slot
 * with `sw s4,0x118`, cc1 groups stores and lands `move a3,zero` there (1
 * instr longer). Structurally-complete base parked in nonmatchings/; permuter. */
INCLUDE_ASM("asm/nonmatchings/menu", InitMenuLevelSelectButton);

/* Level-select counterpart of MenuActivateButtonWithReset -- same body:
 * flashes the highlight child at +0x100 with sprite SPR_MENU_HIGHLIGHT_ACTIVE, queues
 * MenuSetEntityIdle2, and hides the level-icon sub-entity at parent
 * +0x34 by clearing its active byte (+0x0A=0). (The +0x34 entity is
 * separate from the +0x114 level-icon set up at init.)
 *
 * SHELVED: Quirk-5 lui-hoist (sprite-id constant). TripadSlot version
 * matches frame + body but the `lui a1, 0x6384` is hoisted to position
 * 1 by original cc1. Same as MenuActivateButton. */
INCLUDE_ASM("asm/nonmatchings/menu", MenuActivateLevelSelectButton);

/* Level-select deactivate -- byte-identical to FINN_ClearSubentityState:
 * clears parent+0x104, zeroes the highlight child's event-callback
 * pair, switches to idle sprite SPR_MENU_HIGHLIGHT_IDLE, and re-shows the +0x34
 * sub-entity (+0x0A=1).
 *
 * SHELVED: same Quirk-5 lui-hoist scheduling diff as the parent
 * FINN_ClearSubentityState body. */
INCLUDE_ASM("asm/nonmatchings/menu", MenuDeactivateLevelSelectButton);

/* No-op stub @ 0x80075B7C (8 bytes: jr $ra; nop). Empty C body already
 * present -- likely an unused callback slot in the level-select button's
 * MenuCallbackTable (e.g. onCancel/onShoulder/onDpad ignored). */
void func_80075B7C(void) {
}

/* Level-select "cycle up" handler. If *(u8*)(entity+0x110) <
 * entity+0x10C - 1, increments the current-level index, calls
 * ApplyAudioSettings(entity+0x118), and plays the menu-cycle SFX
 * (PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0)). Always recomputes the
 * level-icon entity (+0x114) worldX/worldY from the (x,y) table at
 * +0x108 indexed by new_index*4 so the icon slides to the next slot. */
void Menu_IncrementSelection(MenuLevelSelectEntity *entity) {
    u8 *slider = entity->currentIndex;
    u8 max = entity->levelCount;
    u8 cur = *slider;
    if ((s32)cur < (s32)(max - 1)) {
        *slider = cur + 1;
        ApplyAudioSettings(entity->audioSettings);
        PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0);
    }
    {
        u8 idx = *entity->currentIndex;
        MenuPoint *table = entity->positionTable;
        Entity *display = entity->levelIcon;
        display->worldX = table[idx].x;
    }
    {
        u8 idx = *entity->currentIndex;
        MenuPoint *table = entity->positionTable;
        Entity *display = entity->levelIcon;
        display->worldY = table[idx].y;
    }
}

/* Cycle-down counterpart of Menu_IncrementSelection. If
 * *(u8*)(entity+0x110) > 0, decrements, calls ApplyAudioSettings, and
 * plays the FX_MENU_CYCLE SFX. Always repositions the level-icon
 * entity at +0x114 using the (x,y) lookup at +0x108 + new_index*4. */
void Menu_DecrementAndPlaySound(MenuLevelSelectEntity *entity) {
    u8 *slider = entity->currentIndex;
    u8 cur = *slider;
    if (cur != 0) {
        *slider = cur - 1;
        ApplyAudioSettings(entity->audioSettings);
        PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0);
    }
    {
        u8 idx = *entity->currentIndex;
        MenuPoint *table = entity->positionTable;
        Entity *display = entity->levelIcon;
        display->worldX = table[idx].x;
    }
    {
        u8 idx = *entity->currentIndex;
        MenuPoint *table = entity->positionTable;
        Entity *display = entity->levelIcon;
        display->worldY = table[idx].y;
    }
}

/* Builds the skull-icon style multi-state button (used on the options
 * screen for difficulty/continues/sound-level selection). Scaffold
 * matches InitMenuLevelSelectButton: InitEntitySprite(SPR_MENU_BUTTON_NAV,0x3E8)
 * -> vtable D_80012034 -> AttachCursorToButton -> stash value-byte ptr
 * at +0x108 -> final vtable D_80011F2C. Then allocates a child via
 * InitEntitySprite(SPR_MENU_SKULL_ICON,z=0x7D0) at (-0x40,-0x100), resolves its
 * TPage via GetTPage, sets zOrder 0x4B0, stores it at +0x10C, adds it
 * to the render list, then SetAnimationActive(child,0) and
 * SetAnimationFrameIndex(child, *(u8*)(+0x108)) so the icon starts on
 * the current value frame.
 *
 * SHELVED: same jal-delay-slot scheduling diff as
 * InitMenuLevelSelectButton -- original puts +0x108 store in the
 * AllocateFromHeap delay slot, ours would group it with the vtable
 * store. Permuter candidate; same fix should work for both. */
INCLUDE_ASM("asm/nonmatchings/menu", InitMenuSkullIconButton);

/* Skull-icon counterpart of MenuActivateButtonWithReset -- same body:
 * flashes the +0x100 highlight with sprite SPR_MENU_HIGHLIGHT_ACTIVE, queues
 * MenuSetEntityIdle2, and hides the +0x34 sub-entity by clearing its
 * active byte.
 *
 * SHELVED: Quirk-5 lui-hoist (same family as MenuActivateButton). */
INCLUDE_ASM("asm/nonmatchings/menu", MenuActivateSkullIconButton);

/* Skull-icon deactivate -- byte-identical to MenuDeactivateLevelSelectButton
 * / FINN_ClearSubentityState: clears parent+0x104, zeros the highlight
 * child's event-callback pair, switches to idle sprite SPR_MENU_HIGHLIGHT_IDLE, and
 * re-shows the +0x34 sub-entity (+0x0A=1).
 *
 * SHELVED: same Quirk-5 lui-hoist scheduling diff as the parent
 * FINN_ClearSubentityState body. */
INCLUDE_ASM("asm/nonmatchings/menu", MenuDeactivateSkullIconButton);

/* No-op stub @ 0x80075F24 (8 bytes: jr $ra; nop). Empty C body already
 * present -- same role as func_80075B7C, an unused callback slot in the
 * skull-icon button's MenuCallbackTable. */
void func_80075F24(void) {
}

/* Skull-icon "cycle up" handler. Reads *(u8*)(entity+0x108),
 * increments it, wrapping to 0 if it was >= 4 (values cycle through
 * 0..4). Then SetAnimationFrameIndex(entity+0x10C, new_value) to update
 * the displayed icon frame and plays the menu-cycle SFX
 * (PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0)). */
void Menu_CycleOptionAndPlaySound(MenuSkullIconEntity *entity) {
    u8 *counter = entity->value;
    u8 v = *counter;
    if (v < 4) *counter = v + 1; else *counter = 0;
    SetAnimationFrameIndex(entity->icon, *entity->value);
    PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0);
}

/* Cycle-down counterpart of Menu_CycleOptionAndPlaySound. Decrements
 * *(u8*)(entity+0x108); if it was already 0, wraps back to 4 so the
 * range stays 0..4. Updates the icon via SetAnimationFrameIndex(
 * entity+0x10C, new_value) and plays the FX_MENU_CYCLE SFX. */
void Menu_DecrementCounter(MenuSkullIconEntity *entity) {
    u8 *counter = entity->value;
    u8 v = *counter;
    if (v == 0) v = 4; else v -= 1;
    *counter = v;
    SetAnimationFrameIndex(entity->icon, *entity->value);
    PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0);
}

/* .data island 0x8009CBE8..0x8009CBF8 (16B, menu highlight sprite table) migrated from asm. */
/* 3 packed 32-bit sprite ids followed by a null terminator word. */
u32 MENU_HIGHLIGHT_SPRITE_TABLE[4] asm("D_8009CBE8") = {
    SPR_MENU_HIGHLIGHT_IDLE, SPR_MENU_HIGHLIGHT_ACTIVE, SPR_MENU_HIGHLIGHT_IDLE_ALT, 0x00000000,
};
