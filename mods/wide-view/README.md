# Wide view

A window wider than 4:3 shows more of the level, up to a little over 32:9. Resize
the window or go fullscreen; `wide = 0` in the settings (or F10) keeps to 4:3.

- The game goes on working with 320 pixels, and up to 272 more are shown on each side
  (`g_viewMargin`, see `include/view.h`). So menus, bosses and effects keep their
  places. The corner counters move out to the sides.
- Things are made, and kept, as far out as they can be seen. Timing can differ a
  little from 4:3: a fire that is seen earlier also starts earlier.
- The menus, results pages and recorded demos stay 4:3. Levels narrower than the
  view, such as some boss fights, are shown no wider than they are.
- Fixed backdrops are only 320 pixels wide. They continue as mirror images, unless
  zoomed out.
- `PORT_EDIT=60` opens the level editor at that frame, `PORT_EDIT_SCRIPT` is a file of mouse and
  key input for it (see `read_script` in `editor/editor.c`), and `PORT_STAGES` is the folder of
  stage files. Tests use no stage files unless it is set.
- `PORT_VIEW=568` opens a window that wide (times 240), also in tests.

## Zoom

`zoom` in the settings (or F6) is how many pixels of the window one pixel of the game takes. 1 shows
the most, 1920x1080 pixels of the level on a screen of that size; 0 is the original's height.

- There is more above and below as well then (`g_viewMarginY`), and things are made and kept that far
  out. So many more enemies are awake at once, and the game plays differently.
- It stops where the level would no longer fill the window. Menus, results and demos are not zoomed.
- What lies behind the level is made bigger, so that it covers the whole picture as the original's
  did: backdrops most, hills and pillars nearer by less. It moves as fast as ever. A wall just behind
  the level stays as it is, and pieces of scenery in front are cut off where the original's picture
  ended. `PORT_LOG_LAYERS=1` lists the layers of a stage.
- Sounds are heard from left to right over the whole picture, and fade out beyond its edges.
- `PORT_LOG_MEMORY=1` logs how much of the game's memory is left, and what it had no room for.
- Sprites that do not fit in the original's texture memory go to a second half that only the port has
  (`mods/evil-engine/include/memory.h`). With `wide = 0` and `zoom = 0` such a sprite is left out, as on the console.

What this changes in the game's own C++ is listed in `patches.py`.

The picture is drawn off-screen at a whole multiple of its size (320x240, or wider) and then scaled to
the window: drawn at any other size, sprites and tiles show thin lines at their edges.
