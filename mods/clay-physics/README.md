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
- A ball that hits an enemy hard bursts, and throws the enemy back before it goes down. A slow
  one only gives it a shove. Bosses are hurt but stay where they are. A throw on the run, or one
  that comes down from high up, also bursts on walls and floors.
- No clay is made or lost: a ball is four bits, which fly about, bounce, and after a second roll
  to other bits near them and join them, with their colours mixed. Four are a ball again, and
  nothing gets bigger than that. A burst throws clay near it about.
- Collecting counts the bits: four are one on the counter, and the rest is kept for the next.
- Balls grip each other, so they lie in heaps, which slump, and collapse when one is taken out
  from below. They roll over edges, down slopes and spin. An enemy that a ball blows up throws the
  clay around it about.
- Platforms carry clay, up, down and sideways, and one that stops short throws it up. A ball over
  a hole waits for a platform to pass under it.
- Clay stays where it comes to rest, also when he dies; what fell out of the level is gone.
- They have all colours (`clay_colours = 0`: the original's).

A saved game keeps no more than 255 of them. The numbers are at the top of `game/clay.cc`.
For tests, `PORT_CLAY=1` turns it on and `PORT_CLAY=150` starts with 150 balls.

For tests: `PORT_CLAY=n` starts with n balls, `PORT_CLAY_RAIN=n` lets n fall next to him, and
`PORT_TRACE_PLAYER=1` logs how the heap lies and any change in how much clay there is in all.
