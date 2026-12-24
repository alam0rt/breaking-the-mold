# Clay physics

`clay_physics = 1` in the settings, or F4 while playing, makes clayballs things in the world
instead of points that hang in the air. It is for the levels on foot; in the others, and in
demos, they are as before. Balls that are already there when it is switched on change when they
are next made.

- They fall, roll down slopes, bounce off walls and floors, push each other and pile up. One
  that hangs over a bottomless hole stays there until something touches it.
- Touch one to collect it. The counter is what you have, and goes on past 100 (up to 999). Each
  new hundred is still an extra life, but not again for balls that were thrown and collected.
- Shoot throws one, as long as there are no green bullets, which go first. Hold it to go on
  throwing. Up throws high, ducking rolls it, and his own speed is added.
- A thrown ball hurts enemies like a bullet while it is fast, and can be collected again. Balls
  stay where they come to rest; dying puts back what the level had.
- They have all colours (`clay_colours = 0`: the original's).

A saved game keeps no more than 255 of them. The numbers are at the top of `game/clay.cc`.
For tests, `PORT_CLAY=1` turns it on and `PORT_CLAY=150` starts with 150 balls.
