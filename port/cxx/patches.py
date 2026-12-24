"""What the port changes in the game's own C++ while translating it.

src/cxx stays as the original was. Each entry is (file, old text, new text,
how often the old text occurs); translate.py stops if a count is wrong, so an
edit in src/cxx cannot silently undo a change here.

A wider picture (see port/include/view.h): the game keeps its 320 pixels, and
g_viewMargin more are shown on each side, and g_viewMarginY above and below. With
margins of 0 every line below does what the original does.
"""
M = 'g_viewMargin'
MY = 'g_viewMarginY'
PATCHES = [
    # The camera stays that much further from the ends of the level.
    ('world.cc', 'if (limitLeft && toX < 0) toX = 0;', f'if (limitLeft && toX < {M}) toX = {M};', 1),
    ('world.cc', 'if (toX > levelRight - SCREEN->w) toX = levelRight - SCREEN->w;\n        if (toX < 0) toX = 0;',
     f'if (toX > levelRight - SCREEN->w - {M}) toX = levelRight - SCREEN->w - {M};\n        if (toX < {M}) toX = {M};', 1),
    ('world.cc', 'if (limitLeft && camX < 0) camX = 0;', f'if (limitLeft && camX < {M}) camX = {M};', 2),
    ('world.cc', 'if (camX > levelRight - SCREEN->w) camX = levelRight - SCREEN->w;\n        if (camX < 0) camX = 0;',
     f'if (camX > levelRight - SCREEN->w - {M}) camX = levelRight - SCREEN->w - {M};\n        if (camX < {M}) camX = {M};', 2),
    ('world.cc', 'if (limitTop && toY < 5) toY = 5;', f'if (limitTop && toY < 5 + {MY}) toY = 5 + {MY};', 1),
    ('world.cc', 'if (toY > levelBottom - SCREEN->h - 5) toY = levelBottom - SCREEN->h - 5;\n        if (toY < 0) toY = 0;',
     f'if (toY > levelBottom - SCREEN->h - 5 - {MY}) toY = levelBottom - SCREEN->h - 5 - {MY};\n        if (toY < {MY}) toY = {MY};', 1),
    ('world.cc', 'if (limitTop && camY < 5) camY = 5;', f'if (limitTop && camY < 5 + {MY}) camY = 5 + {MY};', 2),
    ('world.cc', 'if (camY > levelBottom - SCREEN->h - 5) camY = levelBottom - SCREEN->h - 5;\n        if (camY < 0) camY = 0;',
     f'if (camY > levelBottom - SCREEN->h - 5 - {MY}) camY = levelBottom - SCREEN->h - 5 - {MY};\n        if (camY < {MY}) camY = {MY};', 2),
    # Things are made, kept and drawn as far as the picture goes.
    ('world.cc', 'SetRect(&r, camX - 16, camY - 16, camX + SCREEN->w + 16, camY + SCREEN->h + 16);',
     f'SetRect(&r, camX - 16 - {M}, camY - 16 - {MY}, camX + SCREEN->w + 16 + {M}, camY + SCREEN->h + 16 + {MY});', 1),
    ('world.cc', 'if (box->r < camX - 16 || camX + SCREEN->w + 16 < box->l',
     f'if (box->r < camX - 16 - {M} || camX + SCREEN->w + 16 + {M} < box->l', 1),
    ('world.cc', 'box->b < camY - 16 || camY + SCREEN->h + 16 < box->t', f'box->b < camY - 16 - {MY} || camY + SCREEN->h + 16 + {MY} < box->t', 1),
    ('entity.cc', 'TransformY(r.b) - cy < -0x10 || TransformY(r.t) - cy > SCREEN->h + 0x10',
     f'TransformY(r.b) - cy < -0x10 - {MY} || TransformY(r.t) - cy > SCREEN->h + 0x10 + {MY}', 1),
    ('entity.cc', 'return TransformY(r.t) - cam > SCREEN->h + 0x10;', f'return TransformY(r.t) - cam > SCREEN->h + 0x10 + {MY};', 1),
    ('gamestate.cc', 'r.t = sy - 16;', f'r.t = sy - 16 - {MY};', 1),
    ('gamestate.cc', 'r.b = h + sy + 16;', f'r.b = h + sy + 16 + {MY};', 1),
    ('effects.cc', 'def->area.b < sy - 16 || sy + SCREEN->h + 16 < def->area.t', f'def->area.b < sy - 16 - {MY} || sy + SCREEN->h + 16 + {MY} < def->area.t', 1),
    ('drawable.cc', 'if (drawY > SCREEN->h) return;', f'if (drawY > SCREEN->h + {MY}) return;', 1),
    ('drawable.cc', 'if (drawY + height < 0) return;', f'if (drawY + height < -{MY}) return;', 1),
    ('drawable.cc', 'if (drawY - 0x200 > SCREEN->h) return;', f'if (drawY - 0x200 > SCREEN->h + {MY}) return;', 1),
    ('drawable.cc', 'if (drawY + h + 0x200 < 0) return;', f'if (drawY + h + 0x200 < -{MY}) return;', 1),
    # More sprites than the game has packets for.
    ('screen.cc', 'if (n == size) return 0; \\', 'if (n == size) return (T *)port_view_packet(sizeof(T)); \\', 1),
    ('entity.cc', 'TransformX(r.r) - cx < -0x10 || TransformX(r.l) - cx > SCREEN->w + 0x10',
     f'TransformX(r.r) - cx < -0x10 - {M} || TransformX(r.l) - cx > SCREEN->w + 0x10 + {M}', 1),
    ('entity.cc', 'return TransformX(r.r) - cam < -0x10;', f'return TransformX(r.r) - cam < -0x10 - {M};', 1),
    ('entity.cc', 'return TransformX(r.l) - cam > SCREEN->w + 0x10;',
     f'return TransformX(r.l) - cam > SCREEN->w + 0x10 + {M};', 1),
    ('enemies.cc', 'return TransformX(r.r) - cam < -0x140;', f'return TransformX(r.r) - cam < -0x140 - {M};', 1),
    ('gamestate.cc', 'r.l = sx - 16;', f'r.l = sx - 16 - {M};', 1),
    ('gamestate.cc', 'r.r = w + sx + 16;', f'r.r = w + sx + 16 + {M};', 1),
    ('effects.cc', 'def->area.r < sx - 16 || sx + SCREEN->w + 16 < def->area.l',
     f'def->area.r < sx - 16 - {M} || sx + SCREEN->w + 16 + {M} < def->area.l', 1),
    ('drawable.cc', 'if (drawX > SCREEN->w) return;', f'if (drawX > SCREEN->w + {M}) return;', 1),
    ('drawable.cc', 'if (drawX + width < 0) return;', f'if (drawX + width < -{M}) return;', 1),
    ('drawable.cc', 'if (drawX - 0x200 > SCREEN->w) return;', f'if (drawX - 0x200 > SCREEN->w + {M}) return;', 1),
    ('drawable.cc', 'if (drawX + w + 0x200 < 0) return;', f'if (drawX + w + 0x200 < -{M}) return;', 1),
    ('screen.cc', '        return 1;\n    }\n    return 0;\n}\ns16 Screen::TakeTile' if 0 else '        r->y = (u16)at.y * 16 + 256;\n        return 1;\n    }\n    return 0;',
     '        r->y = (u16)at.y * 16 + 256;\n        return 1;\n    }\n    port_view_full(0);\n    return 0;', 1),
    ('screen.cc', '        at = heap->runs[at].next;\n    }\n    return 0;', '        at = heap->runs[at].next;\n    }\n    port_view_full(1);\n    return 0;', 1),
    # The counters keep to the sides of the picture; what is in the middle stays there.
    ('hud.cc', 'HudItem::HudItem(s16 px, s16 inY',
     'struct HudSide : Placed { s16 SideX(s16 v) { return v + g_pWorld->camX + (v < 120 ? -g_viewMargin : v > 200'
     ' ? g_viewMargin : 0); } s16 SideY(s16 v) { return v + g_pWorld->camY + (v < 120 ? -g_viewMarginY : g_viewMarginY); } }; HudItem::HudItem(s16 px, s16 inY', 1),
    ('hud.cc', 'SetTick((TickFn)&HudItem::Tick);\n    SetXform(&Placed::FixedX);\n    SetYform(&Placed::FixedY);',
     'SetTick((TickFn)&HudItem::Tick);\n    SetXform((CoordFn)&HudSide::SideX);\n    SetYform((CoordFn)&HudSide::SideY);', 1),
    # The layers tell the port how they repeat; see port_view_note_layer.
    ('world.cc', 'l->SetScrollX(def->scrollX);',
     'l->SetScrollX(def->scrollX); port_view_note_layer(l->grid, def->area.l, def->area.r, w, h, wrapX, wrapY,'
     ' def->scrollX, def->speedX, levelRight); port_view_note_rows(l->grid, def->area.t, def->area.b, wrapY,'
     ' def->scrollY, def->speedY, levelBottom);', 3),
    # A pixel read back from the picture: counted from the left edge that is shown.
    ('effects.cc', 'u8 u = px & 0x3F;', f'u8 u = (px + {M}) & 0x3F; if (!page) port_gpu_note_source(&sprt[page], px + {M}, py + {MY});', 1),
    ('effects.cc', 'if (px >= 0 && px < SCREEN->w && py >= 0 && py < SCREEN->h',
     f'if (px >= -{M} && px < SCREEN->w + {M} && py >= -{MY} && py < SCREEN->h + {MY}', 1),
    ('effects.cc', 'GetTPage(2, 0, Wide(px) & ~0x3F, Wide(sy) & ~0xFF)',
     f'GetTPage(2, 0, Wide(px + {M}) & ~0x3F, Wide(sy) & ~0xFF)', 1),
    # Reads through an empty pointer, which do no harm on a PlayStation: a rope that has just left
    # the picture, and a sprite that the level does not have.
    ('effects.cc', '    Entity::Place();\n    s16 sx, sy;\n    if (def->backParallaxX', '    Entity::Place();\n    if (!def) return;\n    s16 sx, sy;\n    if (def->backParallaxX', 1),
    ('entity.cc', '    if (!pixels) return;\n    if (!drawAlways && IsOffScreen()) return;', '    if (!pixels || !sprite.frames) return;\n    if (!drawAlways && IsOffScreen()) return;', 1),
    # "Super Clay Boy", see port/include/super.h. All of these do nothing when it is off.
    ('player.cc', '    if (input) (this->*(input))();\n    Update();', '    super_tick(this);\n    if (input) (this->*(input))();\n    Update();', 1),
    ('player.cc', '            if (CanMove(0)) {\n',
     '            if (CanMove(0) && !isShooting && super_on()) { flipX = 0; SetState((TickFn)&Player::Run); }\n'
     '            else if (CanMove(0)) {\n', 1),
    ('player.cc', '            if (CanMove(1)) {\n',
     '            if (CanMove(1) && !isShooting && super_on()) { flipX = 1; SetState((TickFn)&Player::Run); }\n'
     '            else if (CanMove(1)) {\n', 1),
    ('player.cc', 'void Player::RunStartInput() {\n', 'void Player::RunStartInput() {\n    super_turn(this);\n', 1),
    ('player.cc', 'void Player::RunInput() {\n', 'void Player::RunInput() {\n    super_turn(this);\n', 1),
    ('player.cc', 'void Player::RunFastInput() {\n', 'void Player::RunFastInput() {\n    super_turn(this);\n', 1),
    ('player.cc', 's16 oldX = x;\n    s32 fx = (x << 16) + xf, fy = (y << 16) + yf;\n    if (flipX) fx -= stepX; else fx += stepX;',
     's16 oldX = x;\n    s32 fx = (x << 16) + xf, fy = (y << 16) + yf;\n    s32 along = super_ground_step(this);\n    fx += along;', 1),
    ('player.cc', 's16 oldX = x;\n    s32 fx = (x << 16) + xf;\n    s32 fy = (y << 16) + yf;\n    if (flipX) fx -= stepX; else fx += stepX;',
     's16 oldX = x;\n    s32 fx = (x << 16) + xf;\n    s32 fy = (y << 16) + yf;\n    s32 along = super_ground_step(this);\n    fx += along;', 1),
    ('player.cc', 'carryX = (push << 16) - stepX;\n    else carryX = stepX + (push << 16);',
     'carryX = (push << 16) + (super_on() ? along : -stepX);\n    else carryX = (super_on() ? along : stepX) + (push << 16);', 1),
    ('player.cc', 'if (flipX) carryX = (dx << 16) - stepX; else carryX = stepX + (dx << 16);', 'carryX = along + (dx << 16);', 1),
    ('player.cc', 'void Player::Jump() {\n',
     'void Player::Jump() {\n    if (super_on()) {\n        s32 v = velY - 0x60000;\n        LandFromRide();\n'
     '        velY = v < -0x90000 ? -0x90000 : v;\n        return;\n    }\n', 1),
    ('player.cc', 'void Player::LandFromRide() {\n', 'void Player::LandFromRide() {\n    super_jumped(this);\n', 1),
    ('player.cc', 'void Player::ContinueShootJumping() {\n', 'void Player::ContinueShootJumping() {\n    super_jumped(this);\n', 1),
    ('player.cc', 'void Player::AirInput() {\n', 'void Player::AirInput() {\n    if (super_air_input(this)) return;\n', 1),
    ('player.cc', 'void Player::JumpInput() {\n', 'void Player::JumpInput() {\n    if (super_air_input(this)) return;\n', 1),
    ('player.cc', '    if (carryX > 0) {\n        carryX -= 0x4000;', '    super_air_speed(this);\n    if (carryX > 0) {\n        carryX -= 0x4000;', 1),
    ('player.cc', '    if (cushion) {\n        velY += cushion;\n        fy += velY;', '    super_rise(this);\n    if (cushion) {\n        velY += cushion;\n        fy += velY;', 1),
    ('player.cc', '        if (velY > 0x80000) velY = 0x80000;\n        fy += velY;\n    } else {\n        fy += driftY',
     '        if (velY > 0x80000) velY = 0x80000;\n        super_fall(this);\n        fy += velY;\n    } else {\n        fy += driftY', 1),
    ('hud.cc', 'if (lives) lives--;', 'if (lives && !super_on()) lives--;', 1),
    # Pictures between two steps, see port/include/smooth.h.
    ('world.cc', 'for (DrawNode *l = drawing; l; l = l->next) l->item->Draw();',
     'port_smooth_begin();\n    for (DrawNode *l = drawing; l; l = l->next) { port_smooth_owner(l->item); l->item->Draw(); }\n'
     '    port_smooth_owner(0);', 1),
    ('drawable.cc', 'Drawable::Drawable(s16 depthKey) {\n', 'Drawable::Drawable(s16 depthKey) {\n    port_smooth_forget(this);\n', 1),
    ('entity.cc', '    if (!ctx) return;\n    s16 cx = ScrollX(this);\n    s16 cy = ScrollY(this);\n',
     '    if (!ctx) return;\n    s16 cx = ScrollX(this);\n    s16 cy = ScrollY(this);\n'
     '    port_smooth_anchor(ctx, WorldX() - cx, WorldY() - cy);\n', 1),
    ('entity.cc', '    s16 cx = ScrollX(this);\n    s16 cy = ScrollY(this);\n    if (!ctx) return;\n',
     '    s16 cx = ScrollX(this);\n    s16 cy = ScrollY(this);\n    if (!ctx) return;\n'
     '    port_smooth_anchor(ctx, WorldX() - cx, WorldY() - cy);\n', 1),
    ('entity.cc', '            ctx->drawX = x + box.l;\n', '            port_smooth_anchor(ctx, x, y);\n            ctx->drawX = x + box.l;\n', 1),
    ('entity.cc', '            ctx->drawY = box.t + (y - cy);\n',
     '            ctx->drawY = box.t + (y - cy);\n            port_smooth_anchor(ctx, x - cx, y - cy);\n', 1),
    ('gamestate.cc', 'void GameState::AddPolygon(PolyGT4 *p) {\n', 'void GameState::AddPolygon(PolyGT4 *p) {\n    port_smooth_tag(p);\n', 1),
    # A platform that follows a path, in a stage without any.
    ('clayball.cc', 'Point *path, s16 count, s16 ticks) {\n', 'Point *path, s16 count, s16 ticks) {\n    if (count <= 0) { out->x = 0; out->y = 0; return; }\n', 1),
    # The level editor, see port/editor: its stage instead of the one on the disc.
    ('level_data.cc', '        case 700: demo = data; demoSize = size; break;\n        }\n    }\n}',
     '        case 700: demo = data; demoSize = size; break;\n        }\n    }\n    port_stage_loaded(this);\n}', 1),
    ('entity.cc', 'void Entity::SetSprite(u32 sprite, u16 flags) {\n', 'extern "C" u32 g_lastSprite;\nvoid Entity::SetSprite(u32 sprite, u16 flags) {\n    if (!g_lastSprite) g_lastSprite = sprite;\n', 1),
    ('sprite_ref.cc', 's32 SpriteRef::Load(u32 id) {\n', 'extern "C" u32 g_lastSprite;\ns32 SpriteRef::Load(u32 id) {\n    if (!g_lastSprite) g_lastSprite = id;\n', 1),
    # The title menu over a tour of the levels, see port/include/title.h.
    ('gamestate.cc', 'u8 GameState::StartLevel(u8 stage) {\n    StopAllSPUVoices();\n    StopCDStreaming();',
     'u8 GameState::StartLevel(u8 stage) {\n    stage = port_title_start(stage);\n    StopAllSPUVoices();\n    port_title_stop_song();', 1),
    ('gamestate.cc', '        level.LoadLevel(buffer);', '        stage = port_title_find(stage);\n        level.LoadLevel(buffer);', 1),
    ('gamestate.cc', 'StartCDAudioForLevel(level.Level(), level.Stage());', 'port_title_song(level.Level(), level.Stage());', 1),
    ('gamestate.cc', 'StartCDAudioForLevel(this->level.Level(), this->level.Stage());',
     'port_title_song(this->level.Level(), this->level.Stage());', 1),
    ('gamestate.cc', '    Entity *e;\n    if (level.Flags() & LEVEL_FINN) {',
     '    Entity *e;\n    if (g_titleTouring) {\n        e = (Entity *)port_title_make_player(this);\n        player = e;\n'
     '    } else if (level.Flags() & LEVEL_FINN) {', 1),
    ('gamestate.cc', 'if (level.Level()) hud->Send(', 'if (level.Level() && !g_titleTouring) hud->Send(', 1),
    ('world.cc', '&& d->type < makerCount) {', '&& d->type < makerCount && !port_title_leaves_out(d->type)) {', 1),
    ('sound.cc', '    if (muted && !force) return -1;', '    if ((muted && !force) || port_title_hush(force)) return -1;', 1),
]


def apply(name, text):
    for file, old, new, count in PATCHES:
        if file != name:
            continue
        if text.count(old) != count:
            raise ValueError(f'port/cxx/patches.py: expected {count} of {old!r}, found {text.count(old)}')
        text = text.replace(old, new)
    return text
