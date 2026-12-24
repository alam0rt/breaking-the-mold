""""Super Clay Boy", see include/super.h. All of these do nothing when it is off.
"""
HEADERS = ['super.h']
PATCHES = [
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
]
