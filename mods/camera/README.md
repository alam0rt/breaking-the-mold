# Camera

A calmer camera while Klaymen is on foot. `camera = 1` in the settings or CALM
CAMERA in the menu turns it on; `PORT_CAMERA=1` does in a test.

- Turning round does not swing the picture. It looks the other way once he has gone
  40 pixels that way, or faced it for 30 steps (0.6 seconds).
- Jumps do not move it up and down, unless he gets near the edge of the picture. It
  follows the ground he stands on, and looks further down when he falls.
- It speeds up and slows down smoothly.

What the level asks for (look up, look down, its edges) is kept, and so are the wide
view and the zoom. The original's camera is used in the vehicles, the menus, the
demos and while he dies. With it off the game plays as before.

`python3 tools/camera_runs.py --level 2` plays the same input with both cameras and
measures them.
