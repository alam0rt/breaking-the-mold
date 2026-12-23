#include "game.hh"


void Entity::Update() {
    StepAnimation();
    Render();
    u16 flags = animFlags;
    boundsValid = 0;
    if ((flags & 3) == 1) {
        u8 refresh = (flags >> 3) & 1;
        ApplyChanges();
        if (refresh) LoadFrame();
    }
}

void Entity::UseWorldScale() {
    s32 s = g_pGameState->worldScale;
    if (s == 0x10000) {
        SetXform(0);
        SetYform(0);
    } else {
        SetXform(&Entity::ScaleX);
        SetYform(&Entity::ScaleY);
        SetScale(s);
    }
}
