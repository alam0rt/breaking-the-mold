/*
 * Two small effects: one that rides on a layer, and one that keeps changing
 * another effect at random.
 */
#include "game.hh"
#include "effects.hh"

void PathEntity::Place() {
    box.l = 0;
    box.t = 0;
    Entity::Place();
    s16 sx, sy;
    if (def->backParallaxX == 0x10000) sx = g_pGameState->camX;
    else sx = (g_pGameState->camX * def->backParallaxX) >> 16;
    if (def->backParallaxY == 0x10000) sy = g_pGameState->camY;
    else sy = (g_pGameState->camY * def->backParallaxX) >> 16;
    if (isRope) {
        ((Rope *)ctx)->backX = ToWorldX(def->backAt.x) - sx;
        ((Rope *)ctx)->backY = ToWorldY(def->backAt.y) - sy;
    } else {
        ((Ribbon *)ctx)->backX = ToWorldX(def->backAt.x) - sx;
        ((Ribbon *)ctx)->backY = ToWorldY(def->backAt.y) - sy;
    }
}

void FrameDrift::Tick() {
    u8 done = 0;
    if (shape == 1) {
        if (effect->turn == (u16)goal) done = 1;
        else effect->turn += step;
    } else {
        if (effect->w == goal) done = 1;
        else {
            effect->w += step;
            effect->h += step;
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
            if (effect->w < goal) step = 1;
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
        if (effect->dx == lookGoal) done = 1;
        else effect->dx += lookStep;
    } else {
        if (effect->dy == lookGoal) done = 1;
        else effect->dy += lookStep;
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
            if (effect->dx < lookGoal) lookStep = 1;
            else lookStep = -1;
        } else {
            lookGoal = rand() & 0x1F;
            if (effect->dy < lookGoal) lookStep = 1;
            else lookStep = -1;
        }
    }
}
