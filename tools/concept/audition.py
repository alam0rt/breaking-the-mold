"""Run the first art-direction review against the port's level references."""

from factory import OUT, render, base64, json

jobs = [
    (
        6288,
        "Frost bridges",
        [0, 0, 1502, 816],
        "07_SNOW/stage1",
        "Ragged snow bridges between leaning spindly timber towers on crumbling cliffs. Jagged negative spaces under the arches, frost fog, blue and lilac shadows, a few streaks of ochre.",
    ),
    (
        6317,
        "Signal hill",
        [0, 68, 1182, 843],
        "02_SCIE/stage2",
        "A rusty swollen radio tower on skinny crooked supports with tiny antennae above a ramshackle village of dome huts. Brooding blue green twilight, pools of dull orange side light.",
    ),
    (
        6346,
        "Sulphur flats",
        None,
        "14_EGGS/stage4",
        "A receding alien plain of irregular clay puddles, lumps and single tooth shaped pillars, a flat mesa with a cluster of stone needles on the far horizon. Murky mustard yellow and rusty sienna, long dusty shadows.",
    ),
    (
        6282,
        "The tangle",
        None,
        "06_BOIL/stage1",
        "An impossibly tangled abandoned rollercoaster of slender bent rusty wire trestles and lumpy tracks disappearing in deep inky blue industrial haze. Overlapping silhouettes, stained copper rims.",
    ),
    (
        6324,
        "Chain bearer",
        [60, 64, 605, 678],
        None,
        "A squat hairy brown monster with huge drooping hands carries a flat studded dingy pewter slab above its head. One loop of chunky rusty chain on the left. Preserve the tiny feet, teeth and silhouette.",
    ),
    (
        6349,
        "Mint eggs",
        [945, 515, 1494, 956],
        None,
        "One pale ochre clay ledge, very thin, with hanging clusters of irregular little ivory eggs under both ends. A single twisted dark reddish vine curls down to a little bud.",
    ),
    (
        6301,
        "Socket slab",
        [490, 515, 1160, 968],
        None,
        "One floating battered rusty metal platform with two round inset clay pads and rough broken edges, mechanical guts, a dangling lever and torn wires below.",
    ),
    (
        6332,
        "Arch colony",
        [225, 26, 1548, 1117],
        None,
        "A single web of crooked bone coloured bridges with large uneven open holes and oozing buttresses. Two hollow pods with slit windows and long delicate stalks. Preserve irregular arch shapes.",
    ),
]
base = """Recreate image 1 as a real physical 1990s stop motion miniature photographed on the same set as image 2. Use image 2 only for surface and lighting. Retain the odd proportions, asymmetry and negative spaces of image 1. Crudely pinched, dented, slightly sagging plasticine. Broad thumb smears, scraped edges, seams and tiny nicks, dirty mottled pigments rubbed into crevices. Patches of dry brush paint. Uneven light from a single weak bulb at the side, deep coloured shadows. Soft analogue lens, grainy film. No glossy 3D render, perfect bevels, line drawing, lettering, paper or diagram. """
if __name__ == "__main__":
    for i, (scan, title, crop, ref, subject) in enumerate(jobs):
        key = OUT / f"review-{scan}.txt"
        if key.exists():
            continue
        cfg = dict(
            mode="backdrop" if ref else "platform",
            scan=f"IMG_{scan}",
            crop=crop,
            prompt=base + subject,
            seed=81 + i,
            width=160,
            grade=0.3 if scan == 6282 else 0.85,
        )
        if scan == 6349:
            cfg.update(key=3, key_ratio=1.16, key_slope=22)
        if scan == 6301:
            cfg.update(key=24, key_ratio=1.35, key_slope=22)
        if ref:
            path = (
                OUT.parents[1]
                / "disks/unpacked/sles-01090/previews/levels"
                / (ref + "_layer0.png")
            )
            cfg["style"] = (
                "data:image/png;base64," + base64.b64encode(path.read_bytes()).decode()
            )
            cfg[
                "prompt"
            ] += " Full bleed landscape, no foreground characters, quiet distant scenery, fill the entire frame."
        else:
            cfg[
                "prompt"
            ] += " Single complete isolated side-view game prop, clear margins, on pure bright flat chroma green background, green visible through holes, no ground plane or shadow."
        try:
            key.write_text(render(cfg))
        except Exception as exc:
            print(title, exc, flush=True)
