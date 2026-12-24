# Smooth motion

The game works in 50 steps a second. On a monitor that shows more than 55 pictures a
second, the port draws pictures between two steps, so that things glide instead of
stepping. `smooth = 0` in the settings (or F7) turns it off.

- Everything is shown up to 1/50 of a second later than without it, because the way to a
  step can only be drawn once the step is known.
- `smooth_ahead = 1` (SMOOTH WITHOUT DELAY) is a trial: everything is drawn moved on by its
  speed from the last step, instead of on the way to it. Only a movement that went the same
  way for four steps is carried on, and only as far as the least of them. Klaymen stops at walls and the
  floor; other things that stop or turn suddenly go too far for a picture or two.
  `PORT_SMOOTH_AHEAD=1` does it in tests.
- Only places are worked out in between: sprites, layers, and the corners of ropes and
  turning things. Animations still change their pictures 50 times a second or less.
- Something that moves more than 40 pixels in a step was put there, and is not moved.
- The game itself is not touched (`include/smooth.h`). If the computer cannot keep up, or
  while fast-forwarding, the steps are shown as they are.
- `PORT_SMOOTH=2` shows 2 pictures a step in tests, the last being the step itself.
  `PORT_LOG_PACE=1` logs how regular they are, and `PORT_REFRESH=144` pretends to have such
  a monitor.
