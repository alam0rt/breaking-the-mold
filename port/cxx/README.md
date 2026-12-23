# Matched C++ in the PC port

The port compiles `src/cxx/*.cc`, the C++ that matches the ROM, without changing
those files. `translate.py` writes a host version of each file into the build
directory, because gcc 2.7.2 for MIPS and a current i386 compiler disagree about:

- member pointers: the game stores `{s16 delta, s16 index, function}`, 8 bytes;
- the vtable pointer, which old gcc puts at the end of the class that introduces
  the first virtual function, and the layout of the tables themselves;
- constructor and destructor names, and the flags argument destructors take;
- narrow results: C callers often declare a `u8` or `s16` function as `s32`.
  MIPS code extends the value; i386 leaves the rest of the register undefined, so
  such functions get a wrapper that returns `s32`.

Register pins are dropped. `psx_abi.hh` holds the types and calls the translated
code uses, `support.cc` the few functions it needs.

## Which body is used

C++ definitions are weak. A C function of the same name in `port/decomp`, or one
still in `src/*.c`, wins. Delete the C function to switch to the C++.

## Checks

- `check_layout.py`: every class size and field offset, cc1plus against the host.
- `compare_runs.py OLD NEW`: plays the demo of all 20 levels in two builds and
  compares RAM after each frame. Use the default 400 frames; crashes were missed
  at 40. Demos do not reach every function, bosses in particular.

## C that stays in port/decomp although C++ exists

| Function | Reason |
|---|---|
| `UpdateSpriteFrameData`, `CheckPointCollisionAndNotify`, `DispatchEventToCollidingEntity`, `SetupAlternateEntitySpriteContext` | Guards for null or bad pointers that are harmless on the PlayStation |
| `FreeTextureResource`, `InitGameState`, `LoadBLBHeader` | Call the port's own hooks |
| `gfx/render_core.c`, `sound/`, `gamecd/`, `lvlload/movie_stub.c`, `hud/UpdateInputState.c` | Replace console hardware: screen, sound, CD, movies, pads |
| `finn/finn_port.c`, `vram/vram_alloc.c` | Not compared with the C++ yet |
| `RenderGridDistortionEffect` | Framebuffer offset differs |
| `tilemap_scroll`, `RenderTilemapWithWrapAround`, `RenderTilemapPrimitivesWithBounds` | Output differed; probably the 24-bit ordering table links, not studied one by one |
| `tilemap_prims` | The `MidGrid` constructor relies on two stack arrays being adjacent |
| `tile_vram`, `layer_render_ctx` | A few bytes the C leaves alone are zeroed; not explained yet |
| `CreateMenuEntities` | Needs `HUD_UpdateVisibilityWrapper` as C++ first |
