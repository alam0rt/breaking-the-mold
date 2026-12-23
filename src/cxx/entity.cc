#include "game.hh"

extern "C" void TickEntityAnimation(Entity *e);
extern "C" void ApplyPendingSpriteState(Entity *e);
extern "C" void UpdateSpriteFrameData(Entity *e);

void Entity::Update() {
    TickEntityAnimation(this);
    Render();
    u16 flags = animFlags;
    boundsValid = 0;
    if ((flags & 3) == 1) {
        u8 refresh = (flags >> 3) & 1;
        ApplyPendingSpriteState(this);
        if (refresh) UpdateSpriteFrameData(this);
    }
}

extern "C" void SetupEntityScaleCallbacks(Entity *e) {
    s32 s = g_pGameState->worldScale;
    if (s == 0x10000) {
        e->SetXform(0);
        e->SetYform(0);
    } else {
        e->SetXform(&Entity::ScaleX);
        e->SetYform(&Entity::ScaleY);
        e->SetScale(s);
    }
}
