/*
 * The two pads, constructed before main. gcc 2.7.2 generates the function that
 * runs file-scope constructors, _GLOBAL_.I.<first symbol of the file>. Pad has
 * no destructor, so there is no matching _GLOBAL_.D.
 *
 * @symbol __3Pad           InitHUDEntity
 * @symbol _GLOBAL_.I.__3Pad CRT_InitStaticData1
 */
#include "game.hh"

extern "C" void InitEntityDataPointers(Pad *p, void *data);

Pad::Pad() {
    held = 0;
    pressed = 0;
    recordActive = 0;
    playing = 0;
    InitEntityDataPointers(this, (void *)0x80780000);
}

Pad firstPad asm("D_8009B14C"), secondPad asm("D_8009B160");
