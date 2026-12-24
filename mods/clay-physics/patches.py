"""Clay as things in the world, see include/clay.h. All of these do nothing when it is off.
"""
HEADERS = ['clay.h']
ORBS = 'g_pPlayerState->orbs'
COUNT = f'clay_count({ORBS})'
PATCHES = [
    # The balls.
    ('gamestate.cc', '    ClayPickup *e = new ClayPickup(s);\n',
     '    Entity *e = (Entity *)clay_make(s, 0);\n    if (!e) e = new ClayPickup(s);\n', 1),
    ('pickups.cc', '            Entity *e = new ClayPickup(d);\n',
     '            Entity *e = (Entity *)clay_make(d, 1);\n            if (!e) e = new ClayPickup(d);\n', 1),
    ('sprite_ref.cc', '    u8 *file = (u8 *)LookupSpriteById(id);\n', '    u8 *file = (u8 *)clay_sprite(id, LookupSpriteById(id));\n', 1),
    ('world.cc', '            n->item->flags = 0;\n', '            n->item->flags = 0;\n            clay_forget(n->item);\n', 1),
    ('world.cc', 'void World::PlaceEntities() {\n', 'void World::PlaceEntities() {\n    clay_place();\n', 1),
    ('drawable.cc', 'void SpriteContext::Draw() {\n', 'void SpriteContext::Draw() {\n    if (clay_draw(this)) return;\n', 1),
    # Throwing them.
    ('player.cc', 'g_pPlayerState->bullets && (pInput->pressed & shootButton)',
     '(g_pPlayerState->bullets || clay_ready()) && (pInput->pressed & shootButton)', 8),
    ('player.cc', 'void Player::Shoot() {\n', 'void Player::Shoot() {\n    if (clay_throw(this)) return;\n', 1),
    ('player.cc', 'if (shotQueued) {', 'if (shotQueued || clay_again(this)) {', 2),
    ('player.cc', 'static inline void MuzzleFlash(Player *const player) {\n',
     'static inline void MuzzleFlash(Player *const player) {\n    if (clay_ready()) return;\n', 1),
    ('player.cc', '        case CUE_MUZZLE_FLASH: {\n', '        case CUE_MUZZLE_FLASH: {\n            if (clay_ready()) break;\n', 1),
    # The counter.
    ('hud.cc', 'void PlayerState::AddOrbs(u8 n) { ', 'void PlayerState::AddOrbs(u8 n) { if (clay_add(n)) return; ', 1),
    ('hud.cc', f'    clayTens = new HudDigit(37, 32, -32, {ORBS}, 10, 0);\n    clayOnes = new HudDigit(49, 32, -32, {ORBS}, 0, 12);\n',
     f'    clayTens = new HudDigit(37, 32, -32, {COUNT}, 10, 0);\n    clayOnes = new HudDigit(49, 32, -32, {COUNT}, 0, 12);\n'
     '    clay_hud(CLAY_HUD_NEW);\n', 1),
    ('hud.cc', '            Hide(clayTens);\n', '            Hide(clayTens);\n            clay_hud(CLAY_HUD_HIDE);\n', 1),
    ('hud.cc', f'            clayTens->CountTo({ORBS});\n            clayOnes->CountTo({ORBS});\n',
     f'            clayTens->CountTo({COUNT});\n            clayOnes->CountTo({COUNT});\n            clay_hud(CLAY_HUD_COUNT);\n', 1),
    ('hud.cc', 'g_pGameState->Add(clayTens);\n', 'g_pGameState->Add(clayTens);\n        clay_hud(CLAY_HUD_ADD);\n', 2),
    ('hud.cc', '            clayTens->Wake();\n', '            clayTens->Wake();\n            clay_hud(CLAY_HUD_WAKE);\n', 1),
    ('hud.cc', f'        clayTens->SetNow({ORBS});\n        clayOnes->SetNow({ORBS});\n',
     f'        clayTens->SetNow({COUNT});\n        clayOnes->SetNow({COUNT});\n        clay_hud(CLAY_HUD_SET);\n', 1),
    ('hud.cc', '        g_pGameState->AddTicking(clayTens);\n', '        g_pGameState->AddTicking(clayTens);\n        clay_hud(CLAY_HUD_TICK);\n', 1),
    ('hud.cc', '    clayTens->Hold();\n', '    clayTens->Hold();\n    clay_hud(CLAY_HUD_HOLD);\n', 1),
    ('hud.cc', '    clayTens->Release();\n', '    clayTens->Release();\n    clay_hud(CLAY_HUD_RELEASE);\n', 1),
    ('hud.cc', '    delete clayTens;\n', '    delete clayTens;\n    clay_hud(CLAY_HUD_DELETE);\n', 1),
    ('hud.cc', '        else x = baseX;\n    }\n    Update();\n', '        else x = baseX;\n    }\n    clay_digit(this);\n    Update();\n', 1),
]
