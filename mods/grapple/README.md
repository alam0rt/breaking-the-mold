# grapple

A rope with a hook. Off unless `rope = 1`, or F3 while playing (it starts with
the next life or level, because Klaymen has to be made with room for the
climbing pictures).

For now it catches only on the curled hooks in the scenery of Science Center.

## Playing

- **Hook** (the one of the four buttons that does not jump, shoot or run:
  triangle by default): throws it at the hook with the marks round it. Hold a direction to
  choose another. While swinging: straight on to the next hook, or let go.
- **Left, right**: swing. **Up, down**: climb, or let out rope.
- **Jump**: let go, with the speed he has.
- Let go fast and he tumbles. Left and right steer a little, jump puts him back
  on his feet. Otherwise he bounces, rolls, and may end up on his head.
- Feet first and fast enough, he knocks enemies down. A slow one hurts him.

`rope_reach` is the longest rope, in pixels (260).

## How it works

- `include/hooks.inc`: where the hooks are, by stage (counted from 1). Found by
  the shape of the tiles, all looked at. Coordinates only.
- `game/rope.cc`: the rope is a pendulum for his hands, four steps a frame,
  that bends round corners of wall tiles. Two states of its own for tumbling and
  rolling; walking, falling and landing are the original's.
- Climbing pictures are only in the file of Ynt Eggs (EGGS). They are read from
  the player's own disc when the level starts; without them there is no rope.
- Nothing happens in demos.

## Tests

`PORT_ROPE=1` turns it on; `PORT_ROPE_AT=x,y` puts him there at the start, in
pixels of the level; `PORT_TRACE_PLAYER=1` logs throws, catches and landings.

    PORT_ROPE=1 PORT_LEVEL=2 PORT_STAGE=3 port/build-linux-debug/skullmonkeys
