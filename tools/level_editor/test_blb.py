#!/usr/bin/env python3
"""Check the level editor's reader and writer against every shipped stage.

    python3 tools/level_editor/test_blb.py [GAME.BLB]

Nothing is written to disk: each world is edited in memory.
"""
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from blb import Blb, SegmentFull  # noqa: E402
from stage import Stage, b64  # noqa: E402

DEFAULT = Path(__file__).resolve().parents[2] / "disks/blb/GAME.BLB"


def full_edit(st: Stage) -> dict:
    """An edit that rewrites everything with the values it already has."""
    edit = {"layers": [{"index": i, "tiles": b64(la["tiles"])}
                       for i, la in enumerate(st.layers)]}
    if st.collision:
        edit["collision"] = {"data": b64(st.collision["data"])}
    if st.has_entities:
        edit["entities"] = st.entities
    return edit


def check_world(args) -> int:
    path, index = args
    blb = Blb.open(path)
    lv = blb.levels[index]
    before = bytes(blb.data)
    for s in range(lv.stage_count):
        where = f"{lv.id} stage {s}"
        st = Stage(blb, lv, s)
        assert blb.expected_data_size_32(lv, st.map_seg.used()) == \
            lv.data_size_32[s], f"{where}: header size field rule"
        st.apply(full_edit(st))
        assert blb.data == before, f"{where}: rewrite is not byte-identical"

        # A real edit lands, and touches no other stage.
        spawn = st.header["spawn_x"] ^ 1
        st.apply({"header": {"spawn_x": spawn}})
        assert Stage(blb, lv, s).header["spawn_x"] == spawn, where
        for other in range(lv.stage_count):
            if other != s:
                seg = blb.map_segment(lv, other)
                assert seg.raw() == before[seg.base:seg.base + seg.capacity], where
        st.apply({"header": {"spawn_x": spawn ^ 1}})
        assert blb.data == before, f"{where}: undoing the edit"

        # Too much data is refused without changing anything.
        if st.has_entities and st.entities:
            extra = st.room()["entity_headroom"] + 1
            try:
                st.apply({"entities": st.entities + [st.entities[0]] * extra})
            except SegmentFull:
                assert blb.data == before, f"{where}: failed save changed data"
            else:
                raise AssertionError(f"{where}: oversize edit accepted")
    return lv.stage_count


def main() -> int:
    path = Path(sys.argv[1]) if len(sys.argv) > 1 else DEFAULT
    if not path.exists():
        print(f"{path} not found; nothing checked", file=sys.stderr)
        return 1
    worlds = len(Blb.open(path).levels)
    with ProcessPoolExecutor(max_workers=4) as pool:
        total = sum(pool.map(check_world, [(path, i) for i in range(worlds)]))
    print(f"ok: {total} stages in {worlds} worlds")
    return 0


if __name__ == "__main__":
    sys.exit(main())
