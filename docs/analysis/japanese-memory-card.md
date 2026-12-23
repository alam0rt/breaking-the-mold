---
title: "Memory card saves in the Japanese version"
category: analysis
tags: [analysis, japan, memory-card, save, port]
---

# Memory card saves in the Japanese version

The Japanese release, SLPS-01501 (クレイマン・クレイマン2 スカルモンキーのぎゃくしゅう,
published by Riverhillsoft), saves to a memory card. The PAL, US and prototype
builds only have passwords.

Read from the disassembly of `disks/slps_015.01.bin` and the unpacked data in
`disks/unpacked/slps-01501`. **Not checked by running the game**, and the names
of the `libmcrd` calls are inferred from how they are used.

The `.bin` has no PS-X header: file offset 0 is address `0x80010000`. (For
`bin/SLES_010.90` it is offset `0x800`.) Addresses below are the Japanese ones.
About 1850 of the 2232 PAL functions occur unchanged in it; the menu, the results
screen, `PlayerState` and level loading are where the game code differs.

## What the player sees

- The title menu has "Continue" (つづきから), and the menu level has a seventh stage.
- The results screen has a "Save" (セーブ) panel (`ResultsScreen` constructor, `0x8007D10C`).
- A save shows a picture of its world, the percentage counter and Normal or Easy.
- Finishing the game can be saved too, as level 98.

Sprites that only the Japanese data has: `204E0008` (18 world pictures and 15
messages), `204E100C` (button prompts), `81888010` (the two titles), `000A0201`
(Normal/Easy), `1C0D4019` and `E4AC9451` (digits), `384A8000` (back), `042CC314` (door).

## The save file

`BISLPS-01501NH00` in slot 1, one block. 0x580 bytes are written.

| Offset | Size | |
|---|---|---|
| 0x000 | 0x200 | standard header: `SC`, 0x11 (one icon picture), 1 block, title in Shift-JIS, palette at 0x60, icon at 0x80 |
| 0x200 | 32 x 6 | summaries, for the picture: u16 picture number, u16 `total`, u16 Easy |
| 0x2C0 | 32 x 20 | records |

A record is mostly a copy of fields of `PlayerState`:

| Offset | | `PlayerState` |
|---|---|---|
| 0x00 | u8 Easy | 0x1E == 1 |
| 0x01 | u8 level to start at (98: game finished) | from `level`: the next one, and 6 instead of 5 |
| 0x02 | u16 | `total` |
| 0x04 | u8 | `lives` |
| 0x05 | u8 | `orbs` |
| 0x06 | u8 | `bullets` |
| 0x07 | u8 | `phoenixHands` |
| 0x08 | u8 | `phartHeads` |
| 0x09 | u8 | `universeEnemas` |
| 0x0A | u8 | `superWillies` |
| 0x0B | u8 | `powerups` |
| 0x0C | u8 | `icons1970` |
| 0x0D | u8 | `swirlyQTotal` |
| 0x0E | u8 | 0x1D (`bossHP` in PAL) |
| 0x10 | u32 checksum | the sum of the fields above, plus 1 |

`secretsFound` is not saved. `levelsDone` is set to the picture number less one.

There is room for 32 saves, but nothing writes the slot number (gp+1812), so the
game appears to use only one.

## Code

| Address | |
|---|---|
| `0x800767D8` | look for the card and the file, read the summaries |
| `0x80076B44` | write one record; creates the file if needed |
| `0x800771D0` | read one record |
| `0x80077488` | format the card |
| `0x80077658` | constructor of the save panel; states up to `0x8007ACC0` |
| `0x80079928` | fill the record and save, or load and test the checksum |
| `0x80079FEC` | put a loaded record in `PlayerState` and go to its level |

gp+1866 is the panel's mode: 1 load, 2 save after the ending, 3 save after a world.

## Easy mode

`0x80027020(state, easy)` sets the difficulty. Easy starts with 10 lives instead of
5 and allows 99 of each power-up, where Normal allows 20 of one and 7 of the others.

## In the PC port

The port saves by the same rules and with the same record fields, plus `levelsDone`
and a number that says which save is newest (`port/include/port_saves.h`). It writes
an ordinary file, not a memory card image, and all 32 slots are in use. The screens
are in English and are put together from the PAL disc's own art when the game runs
(`port/spec/native_art.c`), so none of the Japanese data is needed. Not carried over:
Easy mode, and saving a finished game.
