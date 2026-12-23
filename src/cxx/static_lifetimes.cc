/*
 * The two pads, constructed before main. gcc 2.7.2 generates the function that
 * runs file-scope constructors, _GLOBAL_.I.<first symbol of the file>.
 *
 * @symbol __3Pad           InitHUDEntity
 * @symbol _GLOBAL_.I.__3Pad CRT_InitStaticData1
 */
typedef unsigned char u8; typedef unsigned short u16;
struct Pad { u16 held, pressed; u8 recording, playing, p06[2]; u16 *count; void *steps; u16 at, left; Pad(); };
extern "C" void InitEntityDataPointers(Pad *p, void *data);
Pad::Pad() {
    held = 0;
    pressed = 0;
    recording = 0;
    playing = 0;
    InitEntityDataPointers(this, (void *)0x80780000);
}
Pad firstPad asm("D_8009B14C"), secondPad asm("D_8009B160");
