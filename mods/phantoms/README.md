# Phantoms

`phantoms = 1` (Options, White Phantoms; off at first):

- Where you died there is a red **bloodstain**. Walk up to it, and Klaymen's **white phantom** acts out his last
  four seconds. After a fall it is where he last stood. Every death is recorded; the latest 40 stains of a
  stage are shown, and three phantoms at a time.
- **Messages** lie on the ground as white bits of clay, hopping. Beside one, a card of clay says what it says and
  points to it. Pause and choose Leave a Message to write one: with your own words, up to 60 letters, or from
  the word lists. The same page erases your own message that you stand beside.
- Writing with a controller: up and down change the letter, right adds one, left takes it back.

It works in Klassic too, and runs stay official: nothing in the game changes.

## Why nothing changes

There is no `patches.py`: not a line of the game's code is different. The mod is told of each step, reads how
Klaymen looks (`replay_look`), keeps everything in memory of its own, and draws over the finished picture. It
takes no button of the game; a message is written while the game is paused, and pausing is the original's.

`tools/check_phantoms.py PORT` tries it, in about a minute: the same buttons in 13 levels, with and without phantoms, and
all 2 MB of the game's memory are the same after every step. `--klassic` does it in classic mode. The setting has `.looks = 1`, so Check
Mods tries it as well.

## Files

In `phantoms/` beside the settings. `own.phantoms` is yours. Put a friend's there under any other name that
ends in `.phantoms`, and theirs are in your levels too; it is only read. It is text (`pc/phantom_files.c`),
and what does not fit is left out.

A death takes 1.3 KB (0.3 compressed), so a thousand are little more than a megabyte. Only after 10000 do the oldest
go. For comparison, a minute of a whole replay is about 36 KB: 29 of it how he looked, 5 the buttons.

## Pictures

All from the disc: `SQ_OBJECT_TEXT_BOX` is the card, `SQ_OPTION_PASSWORD_CURSOR` the cursor while writing,
`SQ_KLAY_IDLE_NIPPLES` what hops on the ground. The blood is made in memory: the disc has none. Nothing is drawn
with larger pixels than the game's.

## Later

- Online (btm-7hc.5). Before that the player's own words have to go, so that nobody reads what a stranger typed:
  take out the row WITH in `pc/phantoms_pc.c`, and `say` in `pc/phantom_files.c` for files that are not `own`.
- For tests, `PORT_PHANTOMS=<folder>` turns it on.
