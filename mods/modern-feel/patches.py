"""The modern feel, see include/feel.h. All of these do nothing when it is off.
"""
HEADERS = ['feel.h']
PATCHES = [
    ('sprite_lookup.cc', 'LookupSpriteById(u32 id) {\n', 'LookupSpriteById(u32 id) {\n    if (id == FEEL_DUST) return feel_dust();\n', 1),
    ('player.cc', '    if (input) (this->*(input))();\n    Update();', '    feel_tick(this);\n    if (input) (this->*(input))();\n    Update();', 1),
    ('player.cc', '            if (CanMove(0)) {\n',
     '            if (CanMove(0) && !isShooting && feel_on()) { flipX = 0; SetState((TickFn)&Player::Run); }\n'
     '            else if (CanMove(0)) {\n', 1),
    ('player.cc', '            if (CanMove(1)) {\n',
     '            if (CanMove(1) && !isShooting && feel_on()) { flipX = 1; SetState((TickFn)&Player::Run); }\n'
     '            else if (CanMove(1)) {\n', 1),
    ('player.cc', 'void Player::RunStartInput() {\n', 'void Player::RunStartInput() {\n    feel_turn(this);\n', 1),
    ('player.cc', 'void Player::RunInput() {\n', 'void Player::RunInput() {\n    feel_turn(this);\n', 1),
    ('player.cc', 'void Player::RunFastInput() {\n', 'void Player::RunFastInput() {\n    feel_turn(this);\n', 1),
    ('player.cc', 's16 oldX = x;\n    s32 fx = (x << 16) + xf, fy = (y << 16) + yf;\n    if (flipX) fx -= stepX; else fx += stepX;',
     's16 oldX = x;\n    s32 fx = (x << 16) + xf, fy = (y << 16) + yf;\n    s32 along = feel_ground_step(this);\n    fx += along;', 1),
    ('player.cc', 's16 oldX = x;\n    s32 fx = (x << 16) + xf;\n    s32 fy = (y << 16) + yf;\n    if (flipX) fx -= stepX; else fx += stepX;',
     's16 oldX = x;\n    s32 fx = (x << 16) + xf;\n    s32 fy = (y << 16) + yf;\n    s32 along = feel_ground_step(this);\n    fx += along;', 1),
    ('player.cc', 'carryX = (push << 16) - stepX;\n    else carryX = stepX + (push << 16);',
     'carryX = (push << 16) + (feel_on() ? along : -stepX);\n    else carryX = (feel_on() ? along : stepX) + (push << 16);', 1),
    ('player.cc', 'if (flipX) carryX = (dx << 16) - stepX; else carryX = stepX + (dx << 16);', 'carryX = along + (dx << 16);', 1),
    ('player.cc', 'void Player::Jump() {\n',
     'void Player::Jump() {\n    if (feel_on()) {\n        s32 v = velY - 0x60000;\n        LandFromRide();\n'
     '        velY = v < -0x90000 ? -0x90000 : v;\n        return;\n    }\n', 1),
    ('player.cc', 'void Player::LandFromRide() {\n', 'void Player::LandFromRide() {\n    feel_jumped(this);\n', 1),
    ('player.cc', 'void Player::ContinueShootJumping() {\n', 'void Player::ContinueShootJumping() {\n    feel_jumped(this);\n', 1),
    # Weight.
    ('player.cc', '    s16 step = 1;\n    x += push;\n    if (push < 0) step = -1;\n    t0 = TileAt(x + step, y - 0xF);', '    s16 step = 1;\n    push += feel_slide(this);\n    x += push;\n    if (push < 0) step = -1;\n    t0 = TileAt(x + step, y - 0xF);', 1),
    ('player.cc', 'void Player::Idle() {\n', 'void Player::Idle() {\n    if (feel_skids(this)) { SetState((TickFn)&Player::RunStop); return; }\n', 1),
    ('entity.cc', '    if (sharedPixels) {\n        if (!changed) return;\n', '    feel_shape(this, WorldX() - cx, WorldY() - cy);\n    if (sharedPixels) {\n        if (!changed) return;\n', 1),
    ('world.cc', 'camY += shakeOffsets[shake];', 'camY += shakeOffsets[shake] + feel_camera();', 2),
    ('player.cc', 'void Player::AirInput() {\n', 'void Player::AirInput() {\n    if (feel_air_jump(this)) return;\n', 1),
    ('player.cc', 'void Player::JumpInput() {\n', 'void Player::JumpInput() {\n    if (feel_air_jump(this)) return;\n', 1),
    ('player.cc', '    if (carryX > 0) {\n        carryX -= 0x4000;', '    feel_air_speed(this);\n    if (carryX > 0) {\n        carryX -= 0x4000;', 1),
    ('player.cc', '    if (cushion) {\n        velY += cushion;\n        fy += velY;', '    feel_rise(this);\n    if (cushion) {\n        velY += cushion;\n        fy += velY;', 1),
    ('player.cc', '        velY += 0x5000;\n        if (velY > 0x80000) velY = 0x80000;', '        velY += feel_gravity(this);\n        if (velY > 0x80000) velY = 0x80000;', 1),
    ('player.cc', 'if (jumpBuffer && (pInput->held & jumpButton)) {', 'if (jumpBuffer && feel_early_jump(this)) {', 1),
]
