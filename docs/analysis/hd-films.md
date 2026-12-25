# Restoring and upscaling the films and art

**What each try looked like**, with pictures and verdicts: `btm-hd-texture/journal/README.md` on the
share (`/mnt/share/sam`). Pictures are not kept in git.

Status on 2026-12-24: work in progress. The aim is the game's films at 1440x1080
(4:3), from the 320x240, 15 fps files on the disc. The measurements below are of
`MVWIN`, and mostly of its frames 60-136.

**Best upscaling so far:** the baseline model below, shrunk to 640x480, then SeedVR2 on one frame
at a time, then smoothed. The whole of `MVWIN` is done: see "Stills and MVWIN in HD".

## Preferred approach for now: restore first, do not upscale

Decided 2026-12-24: for now **nothing is upscaled**, neither films, game art nor stills.
Only full 24-bit colour and clean-up, at the original size. Both restorers, for films and for
game art, work. Undo the damage done to fit the art on a
PS1, at the art's own size: what the game would look like with full colour and no
compression. The upscaling below remains as a separate, later step; a clean picture also
gives an upscaler less damage to exaggerate.

What was lost:

| Art | Damage | Recoverable |
|---|---|---|
| Sprites, backgrounds | 15-bit colour (32 levels a channel); palettes of 256 colours, or 16 for some tiles | Gradients and banding: well. Texture flattened to one colour: a guess |
| Films | MDEC block compression; colour at half resolution | Blocks and colour smearing: well. Discarded detail: a guess |

Method:

1. Put clean pictures through the same damage and train a small same-size (1x) model to
   undo it. For the films, `film_hd.py` already simulates the compression, and the 64
   matched stills, shrunk to 320x240, show the frames before it.
2. Keep the result consistent with the disc. A stored 5-bit value stands for about 8 of
   256 levels, so a restored colour stays near that range, with more slack where the
   palette was tight. For films, each block coefficient has a similar range, from its
   quantizer. This limits what a model can invent.
3. Check: put the result through the damage again. It should give the disc's data back.
   For films, also measure against the stills kept out of training.

Start with `MVWIN`, because the stills can show whether it works. In the port, showing
this needs drawing in 24-bit colour.

Expect smoother skies and glows and cleaner film colour, with the same pixels and the
same softness.

### Films at their own size: works (2026-12-24)

`tools/restore.py`: the baseline model below with its 4x4 output dots averaged into one,
then 5000 steps (13 minutes on an RTX A1000) for this size alone. Mean over the seven
stills kept out of training, each shrunk to 320x240:

| | Disc | Baseline, shrunk | `restore.py` |
|---|---|---|---|
| PSNR | 38.29 dB | 40.27 dB | **40.59 dB** |
| Brightness only | 41.45 dB | 42.33 dB | 42.82 dB |
| Colour only | 41.23 dB | 44.37 dB | 44.63 dB |
| Error in flat areas (levels of 256) | 2.25 | 1.78 | 1.74 |

Better than both on all seven. The whole of `MVWIN`, which was not trained on:

| | Disc | Restored |
|---|---|---|
| Flicker in still, lit areas | 1.14 | 0.85 |
| Ghosted moving blocks | - | 0 of 24336 |
| Steps at 8-dot block edges, relative to inside blocks | 1.166 | 1.049 |

It takes 0.06 seconds a frame on that card. Not done yet: holding the result to the ranges
that the disc's quantizers allow. The weights learned from the promo stills and are not in
git; whether to publish them is not decided.

### Game art at its own size: works (2026-12-24)

What the art went through: each of ten backgrounds has one palette of 16 to 251 15-bit
colours, and is dithered (dots of two colours mixed for those between).
`restore.py train-art` does the same to clean stills and photographs of the puppets and
learns the way back: 4000 steps, 9 minutes on an RTX A1000. PSNR on the seven stills kept
out of training, squeezed the same way:

| Squeezed to | Art | Restored | Restored, at most 12 levels | HAT, shrunk (at most 12) |
|---|---|---|---|---|
| 40 colours, dither | 30.92 | **36.31** | 34.85 | |
| 150 colours, dither | 33.89 | **39.17** | 38.19 | 33.45 (34.17) |
| 250 colours, dither | 35.34 | **40.38** | 39.75 | |
| 150 colours, no dither | 35.82 | **38.44** | 38.42 | |

There is no clean original of the game's own art to measure against. By eye, speckle is
gone from the moon (`WEED`), furnace (`EVIL`), sky (`SCIE`) and clay (`BRG1`), and shapes
are the same. The pink and green round the furnace light stay: they are broad areas, and
may be in the photograph. In four backgrounds 0.3-2.1% of dots move by more than 12 levels.

Motion: 16 frames of `MVWIN` (as restored, standing in for clean ones), squeezed to one
palette of 150 dithered colours, change by 1.98 levels a frame where the scene is still.
Restored one by one they change by 0.88; before squeezing it was 0.87. So the restorer
removes the dither's shimmer and adds none. Klaymen's run (`88B9833C`) looks steady too.

### First look at game art (2026-12-24)

A quick stand-in for the trained restorer: HAT (`4xNomos8kHAT-L_otf`) at 4x, shrunk back
to the original size with a box filter, and no channel moved more than 12 of 256 levels.
Sprites keep their exact outline. Transparent areas are first filled with the nearest edge
colours, so that no backdrop colour bleeds into the art.

Tried on a mock-up of the boiler room (`BOIL`, first stage). Each layer is restored on its
own and without its tint, then tinted and stacked in 24-bit colour, as the port could do.
Colour speckle is mostly gone and shading is smoother; the change is subtle. A 2x version
is clearer, but reinterprets faces slightly and leaves jagged outlines. **Decision: keep
the original size for now.**

Strong damage survives: the speckled highlight on the moon (`WEED`) and the colour patches
round the furnace light (`EVIL`). This stand-in is replaced by the restorer above.
SeedVR2 is not suitable for still art: it wrinkled stone and roughened Klaymen.

## Stills and MVWIN in HD (2026-12-25)

Asked for on that day, so upscaling these is allowed again. Everything runs through
`tools/hd_comfy.py`, on the computer with ComfyUI (0.45.4, no extra nodes). The results are not in git.

The tool was checked against the first results: one still and three film frames came out
identical, dot for dot.

**Stills.** `hd_comfy.py still OUTDIR promo_cd/MovieStills/intro25.bmp ...` makes 2880x2160 and
1440x1080. Done: intro07, 09, 11, 25, 30, in `output/stills-hd/intro/`. HAT at 4x, about
35 seconds each on an RTX A1000, then the original's broad colour is put back.

Each still was shrunk to 320x240, rebuilt, and compared with itself at 640x480 (PSNR, dB):

| Still | Bicubic | HAT | DAT2 | HAT, every dot matched | HAT, matched within 4 levels |
|---|---|---|---|---|---|
| intro07 | 34.43 | 31.20 | 34.03 | **36.60** | 35.02 |
| intro09 | 37.16 | 34.40 | 36.93 | **39.92** | 37.52 |
| intro11 | 36.13 | 33.11 | 35.34 | **37.92** | 36.03 |
| intro25 | **39.65** | 34.52 | 37.08 | 38.90 | 37.25 |
| intro30 | **39.65** | 35.17 | 37.13 | 39.15 | 37.34 |

**The best figure is not the best picture.** Matching the dots, even within 4 levels, puts the
original's jagged, dark-fringed edges back; the user saw it at once. So only the error blurred by
6 dots is corrected. That version was not measured in this test; it was chosen by eye.

**MVWIN**, the secret ending, 1440x1080: `output/films-hd/MVWIN-1080p.mp4`. To make it again:

    film_hd.py extract --disc 'Skullmonkeys (Europe).bin'
    film_hd.py render --model base-heldout --out CLIPS MVWIN
    hd_comfy.py film CLIPS/MVWIN.mp4 .cache/hd-films/frames/MVWIN.npy .cache/hd-films/sound/MVWIN.wav OUT.mp4

About 5 seconds a frame. With brightness matched: flicker 0.97 (disc 1.94), and 37 of 29414 moving
blocks flagged as ghosted. It is 3-4 levels darker than the disc. The softer places are
where the disc is compressed hardest: quantizer 5-6 at frames 151-192 and 544-574, and on every
fourth frame of 215-291 and 423-447.

Kept outside git, on the share: `base-heldout.pth` in `btm-hd-films/trained` (sha256 `c897ef9c...`).
Public models: `4xNomos8kHAT-L_otf.pth` (`16c10572...`), `seedvr2_3b_int8_convrot` (`c3dec8bc...`),
`seedvr2_ema_vae_fp16` (`20678548...`).

## The intro film at 1440x1080 (2026-12-25)

`tools/film_hat.py OUTDIR MVINTRO2 MVINTRO1`: `film_hd.py`'s model, shrunk to 320x240, HAT at 4x,
broad colour put back, enlarged to 1440x1080. No invented texture and no smoothing.

- `promo_cd/Movies/intro.avi` is a worse source than the disc: 80-100 colours a frame, and 31-35 dB
  against the stills where the disc has 37-41.
- HAT's input, on the frame of still `intro09`, against the still (each colour's mean matched):

| Input | PSNR | Seconds a frame (A1000) |
|---|---|---|
| 320x240 (used) | 33.2 dB | 5.3 |
| 480x360 | 34.2 dB | 18 |
| 640x480 | 35.0 dB | 27 |

- RealPLKSR (`4xNomosWebPhoto_RealPLKSR`) takes 1.25 seconds from 640x480 to 4K, but looks harder
  and keeps dark outlines.
- `MVINTRO2`, 156 frames: flicker in still areas 2.20 (disc 2.34), about 2 levels darker than the disc,
  no jump between pieces.
- `MVINTRO1`, 3091 frames: flicker 1.56 (disc 1.89), about 1 level darker, no jump between pieces;
  4.6 hours on the A1000. Neither film has been smoothed.

## Source material

- `promo_cd/MovieStills`: 64 of the 86 stills are exact film frames from before Sony's
  compression, with no offset. But they are only 640x480 and soft. A model trained on
  them comes closer to the originals; it cannot look like real 1080p.
- The large promo photographs of the puppets have real detail, but match no film frame.
- The sound needs a raw disc image (2352 bytes a sector).

## Baseline model (`tools/film_hd.py`)

A small Real-ESRGAN video model that sees 5 frames, trained on the stills through a
simulation of the disc's compression (40.6-44.6 dB against real frames).
Seven stills from two films, `MVWIN` and `MVYNT`, were kept out of training:

| Method | Mean PSNR |
|---|---|
| Plain enlargement (bicubic) | 34.70 dB |
| Same model, untrained on the stills | 33.49 dB |
| **Trained on the stills** | **36.59 dB** |
| Also trained on the photographs, with a critic | 36.34 dB |

Faithful, but it still looks like SD. The photographs made almost no visible difference.

## Comparison on MVWIN

Sharpness: mean difference between neighbouring pixels, film frame 77, at 1440x1080.
Flicker: mean change between frames in still, lit areas, at 960x720. PSNR: film frame
77 against the still `secret09`.

| Method | Sharpness | Flicker | PSNR |
|---|---|---|---|
| Plain enlargement | 1.41 | 1.08 | 33.7 dB |
| Baseline | 1.85 | 1.11 | 35.2 dB |
| Texture model, stage 1 | 2.41 | 1.69 | 33.4 dB |
| SeedVR2 3B, whole clip | 1.87 | 0.60 | 30.8 dB |

**Low flicker can be smearing.** SeedVR2 on the whole clip has the best flicker figure
and visible ghosting. So measure ghosting too: the share of a neighbouring frame that is
present in small moving blocks (24x32 at 320x240).

| Method | Ghosted blocks, whole clip | Clip frames 49-61 |
|---|---|---|
| Baseline | 0 of 3631 | 0 of 896 |
| SeedVR2, whole clip | 29 of 3631 | 3 of 896 |
| SeedVR2, one frame at a time | not measured | **0 of 896** |

The check finds only strong cases; the eye finds more.

## SeedVR2, one frame at a time

- No ghosting or colour fringes, and in the five frames compared by eye the skull keeps
  its shape. On the whole clip, eye sockets changed and cracks appeared.
- A probable cause of the ghosting: the model packs four frames together, and stop
  motion jumps between frames. Not proved.
- Flicker rises from 1.39 to 2.14. Averaging neighbours only where the disc's picture
  stands still gives 0.83, with sharpness 2.44 against 2.14. These figures come from the
  session that made it, on its own scale: do not compare them with the table above.
- Some fine detail, such as small creases in the curtain, is invented.
- About 5 seconds a frame on an 8 GB RTX A1000, so about 70 minutes for `MVWIN`.

Settings (ComfyUI nodes): `seedvr2_3b_int8_convrot`, VAE `seedvr2_ema_vae_fp16`; input
640x480 enlarged to 1440x1080 with lanczos; tiled VAE 512, overlap 128; 1 step, cfg 1,
euler, simple, denoise 1, seed 1; `lab` colour correction.

## Tried and dropped

- **HAT and similar upscalers on the stills, as training targets.** HAT was the best of
  them. It cleans edges but adds little real detail. Never used for training.
- **Stable Diffusion 1.5 with a tile ControlNet.** Changed the puppets (nostril, teeth,
  brow) and was softer on 2 of 3 pictures.
- **SeedVR2 on whole clips.** Ghosting, as above.

GTX 16xx and T1000 cards give NaN or garbage in half precision. Use another card.

## Next

0. Restored art in the port: whole background layers, and sprites in motion. This comes first.
1. Watch the finished `MVWIN` in motion for shimmer (curtain, sequins, creases on the skull).
2. If it holds up in motion, do the other 12 films the same way.
3. Not tested: RelayVSR, SeedVR2 7B.
