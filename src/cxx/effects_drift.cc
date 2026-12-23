/*
 * Two small effects: one that rides on a layer, and one that keeps changing
 * another effect at random.
 */
#include "game.hh"

struct Backdrop { u8 p00[0x2C]; s16 x, y; s32 parallaxX, parallaxY; };
struct Scrolled { u8 p00[0x44]; s16 x, y; };
/* Stays on a place in one of the level's layers. */
struct LayerRider : Entity {
    Backdrop *layer; u8 p104[4], fixed;     /* 100, 108 */
    void Place() asm("CalculateChildEntityRenderPos");
    void Flush() asm("EntityTick_UploadTextureWithCallback");
};
void LayerRider::Place() {
    box.l = 0;
    box.t = 0;
    Entity::Place();
    s16 sx, sy;
    if (layer->parallaxX == 0x10000) sx = g_pGameState->camX;
    else sx = (g_pGameState->camX * layer->parallaxX) >> 16;
    if (layer->parallaxY == 0x10000) sy = g_pGameState->camY;
    else sy = (g_pGameState->camY * layer->parallaxX) >> 16;
    if (fixed) {
        ((Scrolled *)ctx)->x = ToWorldX(layer->x) - sx;
        ((Scrolled *)ctx)->y = ToWorldY(layer->y) - sy;
    } else {
        ((Scrolled *)ctx)->x = ToWorldX(layer->x) - sx;
        ((Scrolled *)ctx)->y = ToWorldY(layer->y) - sy;
    }
}

struct Wobble { u8 p00[0x10], colour[3], shade; u16 turn; u8 patternW, patternH, stretchX, stretchY; };
/* Drifts an effect's settings about at random, one of each group at a time. */
struct Drifter : EntityBase {
    Wobble *effect; u8 p20[4], shape, look; s16 step, lookStep, goal, lookGoal; u8 channel; /* 1C, 24 .. 2E */
    void Tick() asm("RandomizedEntityBehaviorTick");
};
void Drifter::Tick() {
    u8 done = 0;
    if (shape == 1) {
        if (effect->turn == (u16)goal) done = 1;
        else effect->turn += step;
    } else {
        if (effect->stretchX == goal) done = 1;
        else {
            effect->stretchX += step;
            effect->stretchY += step;
        }
    }
    if (done) {
        shape = rand() & 1;
        if (shape == 1) {
            goal = rand() & 0x1FF;
            if (effect->turn < goal) step = 1;
            else step = -1;
        } else {
            goal = (rand() & 0x1F) + 200;
            if (effect->stretchX < goal) step = 1;
            else step = -1;
        }
    }
    done = 0;
    if (look == 3) {
        if (effect->shade == lookGoal) done = 1;
        else effect->shade += lookStep;
    } else if (look == 2) {
        if (effect->colour[channel] == lookGoal) done = 1;
        else effect->colour[channel] += lookStep;
    } else if (look == 1) {
        if (effect->patternW == lookGoal) done = 1;
        else effect->patternW += lookStep;
    } else {
        if (effect->patternH == lookGoal) done = 1;
        else effect->patternH += lookStep;
    }
    if (done) {
        look = rand() & 3;
        if (look == 3) {
            lookGoal = (rand() & 0x3F) + 0x20;
            if (effect->shade < lookGoal) lookStep = 1;
            else lookStep = -1;
        } else if (look == 2) {
            channel = rand() % 3;
            lookGoal = rand() & 0x3F;
            if (effect->colour[channel] < lookGoal) lookStep = 1;
            else lookStep = -1;
        } else if (look == 1) {
            lookGoal = rand() & 0x3F;
            if (effect->patternW < lookGoal) lookStep = 1;
            else lookStep = -1;
        } else {
            lookGoal = rand() & 0x1F;
            if (effect->patternH < lookGoal) lookStep = 1;
            else lookStep = -1;
        }
    }
}
