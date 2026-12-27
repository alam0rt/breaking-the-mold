# Clayworks

Run from the btm root with Python 3 and Pillow installed.

    python3 tools/concept/factory.py

Open http://127.0.0.1:8765/ and choose a sketch. Drag to select a single design.
Change the prompt when switching subjects. The three presets replace the prompt.
The default scan directory is ~/Downloads/Skullmonkeys + Boombots. Set BTM_ART to
change it. COMFY_URL defaults to http://127.0.0.1:8188.
Rendering uploads the selected design and lighting reference to that server.
ComfyUI retains inputs and outputs. The scan browser and re-export run locally.

## Art direction

The factory uses FLUX.2 Klein 4B FP8, Qwen 3 4B, the FLUX.2 VAE and two
ReferenceLatent nodes. Image 1 supplies the composition. Image 2 supplies a
finished material and lighting example. Each run uses Euler with four steps.
The optional 4× branch uses 4xNomos8kHAT-L_otf.pth. The two .api.json files
drive the factory. Import the corresponding plain .json files in ComfyUI and
choose the inputs manually to work in the node editor. The server copies
already point at the first test inputs.

Each run under output/concept contains 1.png and 2.png, the settings,
the submitted graph and the master. Backdrops have a 320×256 ungraded
version and a game version with an 85% channel histogram match to image 2.
This can shift colours on scenes with very different proportions of sky and land.
Sprite exports key green and can lose green details. Review cutout.png before
using the sheet. A higher key retains more green. The eight frames bob or fade
procedurally. Use sheet.png and frames.json for alpha and timing. GIF previews
use binary transparency. No collision, tile packing or engine registration
is inferred.

## Review 01

    python3 tools/concept/references.py
    python3 tools/concept/audition.py
    python3 tools/concept/sheet.py

The first command reads ../evil-engine-new/build/asset-gallery/index.js and
the linked unpacked disc files. It produces layers.json and references.png
under output/concept. Screen-sized layers include overlays and menus. Inspect
the contact sheet before selecting a reference. Repeated layers, animation
frames and scrambled tile atlases should not be treated as independent examples.

The second command submits eight renders to COMFY_URL, skipping scans with
review-*.txt pointers. The third builds output/concept/review/index.html and
sheet.png. Open http://127.0.0.1:8765/review/ or the local HTML file. Decisions
are stored in browser local storage. Save feedback exports a text file.
The PNG links provide the game versions. Click the result for its larger view.
This round uses reference conditioning only. No model weights have been trained.

## Optional silhouette proof

Use the sibling port's own-files mod loader and SLES-01090 data. From btm run

    export SKULLMONKEYS_BLB="$PWD/disks/blb/sles-01090.blb"
    export XDG_DATA_HOME="$PWD/output/concept/testhome"
    mkdir -p "$XDG_DATA_HOME/skullmonkeys" output/concept/disc
    ../evil-engine-new/build/skullmonkeys --export "$PWD/output/concept/disc/assets"
    python3 tools/concept/silhouettes.py
    PORT_ASSETS="$PWD/output/concept/proof" PORT_LEVEL=7 ../evil-engine-new/build/skullmonkeys

The mod retains alpha, flattens sprites and static tile colours, and leaves
the first tile layer intact for contrast. Shared tiles, palette animations,
renderer tints and effects may keep colour. Use the port without PORT_ASSETS
to leave proof mode. Local exports contain game art and should stay local.

## Existing artwork

Choose a file under Upscale existing art or use Upscale game.png on the shelf.
Restore disc art first enables 1xSkullmonkeys-restore-art before 4xNomos8kHAT-L.
For 10×, the factory saves the HAT output and resamples that RGB result by 2.5×
with Lanczos. Both sizes take their alpha from the original canvas using bicubic
interpolation. Split tightly packed sheets before processing if adjacent frames
bleed into each other. The output shelf stores the original as game.png.
The playtest still uses the native-size tiles.

## IMG_6351 foreground test

    tools/concept/play.sh

This starts a private EGGS-1 test using the sibling port, with its own settings,
assets and save directory. Use the right direction and jump to reach both shelves.
For a recorded two-jump demonstration run

    tools/concept/play.sh capture
    python3 tools/concept/capture.py

Open output/concept/playtest/play.gif. To rebuild, first do the disc export
above, then run python3 tools/concept/ledges.py and python3 tools/concept/playtest.py.
Existing ledge-*.txt files point to the selected renders. The builder measures
the upper opaque edge in each walkable column and writes collision kinds 2–17.
The test borrows the foreground tile slots of the SLES-01090 version of EGGS-1
and removes the original objects. It is a test room only. Keep the mod isolated.
The vent is a static prop with a landable rim, with no wind or launch behaviour.

## Moonrise · IMG_6332

Run `tools/concept/moon.sh` for the isolated playable room. See
http://127.0.0.1:8765/moon/ or open output/concept/moon/index.html locally.
The room uses the SNOW-1 terrain slots from the SLES-01090 export above,
with its original objects removed. It has no exit or scripted encounters.
The current room has two walk-through chambers on one continuous collision
surface. The central posts are drawn on layer 5 in front of the player.
The thin banks are visually broken but have continuous ground. The older
three-tier test can be rebuilt using moon_stage.py in place of moon_crossing.py.

To build from the scans, run the following after the disc export. The first
command sends up to 14 jobs to COMFY_URL and saves job IDs before collection.
Use `python3 tools/concept/moon.py collect` to download existing jobs only.

    python3 tools/concept/moon.py
    python3 tools/concept/moon_key.py
    python3 tools/concept/moon_gate.py /path/to/bridge-screenshot.png
    python3 tools/concept/moon_crossing.py eclipse
    tools/concept/moon.sh capture
    python3 tools/concept/moon_capture.py

moon_gate.py queues four more jobs using the supplied 1919×1024 screenshot.
Replace eclipse with nocturne or umbra and rerun the last three commands to
switch the live sky and record another test. The contact sheet and ratings
page can be rebuilt separately with `python3 tools/concept/moon_review.py`.
The keyed masks and collision heights are fitted to this batch. Check them
again after changing seeds, model versions or prompts. Generated art, local
game exports and the test mod stay in the ignored output directory.

## Upscale comparisons

Go to http://127.0.0.1:8765/compare or use **Batch & compare** in the factory.
Select multiple native frames, choose Test both methods and start the batch.
Keep the page open while it submits each file. Identical source PNGs share a
comparison row. Switch to Output pixels to scroll the three views together.
The 10× option adds resampling, so judge model detail using the 4× comparison.
For the nine local examples, first make the disc export, then run

    python3 tools/concept/upscale_samples.py
    python3 tools/concept/upscale_sheet.py

The first command sends missing samples to COMFY_URL. The second generates
output/concept/upscales.png locally using the same crop for all three columns.
