# Level editor

    make level-editor        # then open http://127.0.0.1:8078/hammer/
    make level-editor-test   # reader/writer checks over every shipped stage

Needs `disks/blb/GAME.BLB`, which is only read. Edits go to a working copy,
`disks/custom/GAME.BLB`, created on the first save.

There are two front ends on one server: **ClayHammer** (`/hammer/`, files in
`clayhammer/`) and the older single-view page (`/`, `app.html`).

## ClayHammer

Modelled on 1997 tools: Worldcraft for the layout, and The Neverhood's own
pipeline for the rest. Mike Dietz's "Our Animation Process" (Animation World
Magazine 2.9, December 1997, p. 11) describes building sequences in ToolX, an
in-house exposure sheet, from numbered drawings keyed off a green screen, and
trying pencil tests in the game engine before shooting. The article does not
describe a level editor, so the layout here is ours, not a reconstruction.

| View | What it is for |
|---|---|
| Camera | The 320x256 picture the game shows, with parallax, tints and PSX blending. Drag to move. |
| Multiplane | The layers side on. The green lines are what the camera sees of each. Click a label to work on that layer. |
| Map | Where you edit. Background layers show only inside the camera frame, where they line up, unless active. |

- **Tile stamp (B)**: right-drag picks up art and its collision from the map,
  left-drag stamps it. Save useful stamps as set pieces.
- **Collision (K)**: ramps carry on up or down as you drag.
- **Exposure Sheet (X)**: plays a sprite and lists how long each drawing is
  held. View only.
- **Check for Problems (Alt+P)**, **Run Map (F9)**: the PC port runs the stage
  unsaved, optionally from the camera position. PCSX-Redux saves first.
- The **Disc** gauge is the stage's fixed sector allotment. A stage that
  outgrows it cannot be saved.

## Limits

- No new tiles, sprites, stages or levels, and the level size is fixed.
- Object names, special collision names and preview sprites are best guesses
  from the decompilation. Objects are all previewed at depth 1000.
- The map view approximates subtractive blending. The camera view follows the
  game's own rules and was compared with PC port captures of PHRO and SCIE, not
  with real hardware.
- Palette animation and animated tiles are not previewed.
- Set pieces are kept in the browser, per stage.
