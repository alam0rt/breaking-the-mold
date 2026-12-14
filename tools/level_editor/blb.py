"""
GAME.BLB container access for the level editor: read, patch in place, repack.

Self-contained (stdlib only) and independent of the ImHex JSON that
tools/extract_blb needs. Everything here was checked against the PAL
GAME.BLB (see test_blb.py, which asserts each rule over all 104 stages):

  * Header = 0x1000 bytes. 26 level entries of 0x70 bytes at offset 0.
    Entry layout (little endian):
        0x00 u16 primary sector       0x02 u16 primary sector count
        0x04 u32 primary buffer size  0x08 u32 offset of TOC entry 1 (asset 601)
        0x0C u8  asset index          0x0D u8  password flag
        0x0E u16 stage count
        0x10 u16[6] data size / 32    (see below)
        0x1E u16[6] tileset sector    0x2C u16[6] tileset sector count
        0x3A u16[6] map sector        0x48 u16[6] map sector count
        0x56 char[5] id               0x5B char[21] name
  * Every segment starts with a TOC: u32 count, then count * {u32 type,
    u32 size, u32 offset-from-segment-start}. The first asset sits right
    after the TOC and each following asset starts at the next 4-byte
    boundary. Pad bytes are zero.
  * A segment owns `sector count` whole sectors. The bytes between the end
    of its last asset and the end of its last sector are slack, which is what
    lets an asset grow without moving anything else in the file.
  * Header field 0x10[stage] is ceil32(map segment used bytes + header field
    0x08) / 32. The loader keeps the primary sprite bank (everything before
    asset 601) in RAM, appends the map segment, and starts the runtime heap at
    ALIGN16(that field << 5) (InitializeAndLoadLevel). It therefore has to be
    refreshed whenever the map segment's used length changes, or the heap
    would be laid over the tail of the level data.
"""

from __future__ import annotations

import struct
from dataclasses import dataclass

SECTOR = 2048
HEADER_SIZE = 0x1000
LEVEL_ENTRY_SIZE = 0x70
MAX_STAGES = 6

OFF_LEVEL_COUNT = 0xF31

ASSET_NAMES = {
    100: "tile_header", 101: "vram_slot_config", 200: "tilemaps",
    201: "layer_entries", 300: "tile_pixels", 301: "palette_indices",
    302: "tile_flags", 303: "animated_tiles", 400: "palettes",
    401: "palette_anim", 500: "collision", 501: "entities",
    502: "vram_rects", 503: "anim_offsets", 504: "vehicle_data",
    600: "sprites", 601: "audio_samples", 602: "audio_meta", 700: "demo",
}


class BlbError(Exception):
    pass


class SegmentFull(BlbError):
    """Raised when edited assets no longer fit in the segment's sectors."""

    def __init__(self, needed: int, capacity: int):
        self.needed = needed
        self.capacity = capacity
        super().__init__(
            f"segment needs {needed} bytes but only has {capacity} "
            f"({needed - capacity} bytes over)")


def align4(n: int) -> int:
    return (n + 3) & ~3


@dataclass
class TocEntry:
    type: int
    size: int
    offset: int


@dataclass
class Level:
    index: int
    id: str
    name: str
    asset_index: int
    stage_count: int
    primary_sector: int
    primary_sector_count: int
    primary_buffer_size: int
    entry1_offset: int
    data_size_32: list
    tileset_sector: list
    tileset_sector_count: list
    map_sector: list
    map_sector_count: list


class Segment:
    """One TOC'd block of sectors inside the BLB (a view, not a copy)."""

    def __init__(self, blb: "Blb", sector: int, sector_count: int):
        self.blb = blb
        self.sector = sector
        self.sector_count = sector_count

    @property
    def base(self) -> int:
        return self.sector * SECTOR

    @property
    def capacity(self) -> int:
        return self.sector_count * SECTOR

    def toc(self) -> list:
        d = self.blb.data
        count = struct.unpack_from("<I", d, self.base)[0]
        if count == 0 or 4 + count * 12 > self.capacity:
            raise BlbError(f"bad TOC at sector {self.sector} (count={count})")
        out = []
        for i in range(count):
            t, size, off = struct.unpack_from("<III", d, self.base + 4 + i * 12)
            if off + size > self.capacity:
                raise BlbError(
                    f"asset {t} at sector {self.sector} overruns its segment")
            out.append(TocEntry(t, size, off))
        return out

    def types(self) -> list:
        return [e.type for e in self.toc()]

    def used(self) -> int:
        """Bytes from the segment start to the end of its last asset."""
        return max(e.offset + e.size for e in self.toc())

    def slack(self) -> int:
        return self.capacity - self.used()

    def get(self, asset_type: int):
        for e in self.toc():
            if e.type == asset_type:
                start = self.base + e.offset
                return bytes(self.blb.data[start:start + e.size])
        return None

    def raw(self) -> bytes:
        return bytes(self.blb.data[self.base:self.base + self.capacity])

    def build(self, replacements: dict) -> bytes:
        """Return this segment's full sector image with some assets replaced.

        TOC order is kept. Raises SegmentFull if the result needs more
        sectors than the segment owns.
        """
        toc = self.toc()
        known = {e.type for e in toc}
        for t in replacements:
            if t not in known:
                raise BlbError(f"segment has no asset {t} to replace")
        blobs = [replacements.get(e.type, None) for e in toc]
        for i, e in enumerate(toc):
            if blobs[i] is None:
                start = self.base + e.offset
                blobs[i] = bytes(self.blb.data[start:start + e.size])

        pos = 4 + len(toc) * 12
        head = bytearray(struct.pack("<I", len(toc)))
        body = bytearray()
        body_start = pos
        for e, blob in zip(toc, blobs):
            pos = align4(pos)
            body.extend(b"\0" * (pos - body_start - len(body)))
            head.extend(struct.pack("<III", e.type, len(blob), pos))
            body.extend(blob)
            pos += len(blob)
        if pos > self.capacity:
            raise SegmentFull(pos, self.capacity)
        image = bytes(head) + bytes(body)
        # Keep whatever followed the old data if it is still beyond the new
        # end; clear anything the new layout no longer covers.
        old_used = self.used()
        tail_from = max(len(image), old_used)
        old = self.raw()
        image += b"\0" * (tail_from - len(image)) + old[tail_from:]
        assert len(image) == self.capacity
        return image

    def write(self, image: bytes) -> None:
        if len(image) != self.capacity:
            raise BlbError("segment image has the wrong size")
        self.blb.data[self.base:self.base + self.capacity] = image
        self.blb.dirty_ranges.append((self.base, self.capacity))


class Blb:
    def __init__(self, data):
        self.data = bytearray(data)
        self.dirty_ranges: list = []
        if len(self.data) < HEADER_SIZE or len(self.data) % SECTOR:
            raise BlbError("not a GAME.BLB (size is not a whole sector count)")
        self.level_count = self.data[OFF_LEVEL_COUNT]
        if not 1 <= self.level_count <= 26:
            raise BlbError(
                f"unexpected level count {self.level_count}; only the PAL/US "
                "header layout is supported")
        self.levels = [self._read_level(i) for i in range(self.level_count)]

    @classmethod
    def open(cls, path) -> "Blb":
        with open(path, "rb") as f:
            return cls(f.read())

    # -- header ------------------------------------------------------------
    def _read_level(self, i: int) -> Level:
        e = self.data[i * LEVEL_ENTRY_SIZE:(i + 1) * LEVEL_ENTRY_SIZE]
        psec, pcnt, pbuf, e1 = struct.unpack_from("<HHII", e, 0)
        stage_count = struct.unpack_from("<H", e, 0x0E)[0]
        if stage_count > MAX_STAGES:
            raise BlbError(f"level {i} claims {stage_count} stages")
        return Level(
            index=i,
            id=bytes(e[0x56:0x5B]).split(b"\0")[0].decode("ascii", "replace"),
            name=bytes(e[0x5B:0x70]).split(b"\0")[0].decode("ascii", "replace"),
            asset_index=e[0x0C],
            stage_count=stage_count,
            primary_sector=psec,
            primary_sector_count=pcnt,
            primary_buffer_size=pbuf,
            entry1_offset=e1,
            data_size_32=list(struct.unpack_from("<6H", e, 0x10)),
            tileset_sector=list(struct.unpack_from("<6H", e, 0x1E)),
            tileset_sector_count=list(struct.unpack_from("<6H", e, 0x2C)),
            map_sector=list(struct.unpack_from("<6H", e, 0x3A)),
            map_sector_count=list(struct.unpack_from("<6H", e, 0x48)),
        )

    def level(self, key) -> Level:
        """Look a level up by index or by its 4-letter id."""
        if isinstance(key, int) or (isinstance(key, str) and key.isdigit()):
            idx = int(key)
            if 0 <= idx < len(self.levels):
                return self.levels[idx]
        else:
            for lv in self.levels:
                if lv.id == key:
                    return lv
        raise BlbError(f"no such level: {key!r}")

    def _check_stage(self, lv: Level, stage: int) -> None:
        if not 0 <= stage < lv.stage_count:
            raise BlbError(f"{lv.id} has no stage {stage}")

    # -- segments ----------------------------------------------------------
    def shared_segment(self, lv: Level) -> Segment:
        return Segment(self, lv.primary_sector, lv.primary_sector_count)

    def tileset_segment(self, lv: Level, stage: int) -> Segment:
        self._check_stage(lv, stage)
        return Segment(self, lv.tileset_sector[stage],
                       lv.tileset_sector_count[stage])

    def map_segment(self, lv: Level, stage: int) -> Segment:
        self._check_stage(lv, stage)
        return Segment(self, lv.map_sector[stage], lv.map_sector_count[stage])

    @staticmethod
    def expected_data_size_32(lv: Level, map_used: int) -> int:
        return (map_used + lv.entry1_offset + 31) // 32

    def replace_map_assets(self, lv: Level, stage: int, replacements: dict):
        """Swap assets in a stage's map segment and keep the header honest."""
        seg = self.map_segment(lv, stage)
        image = seg.build(replacements)
        seg.write(image)
        value = self.expected_data_size_32(lv, seg.used())
        if value > 0xFFFF:
            raise BlbError("map segment too large for the header size field")
        if value != lv.data_size_32[stage]:
            off = lv.index * LEVEL_ENTRY_SIZE + 0x10 + stage * 2
            struct.pack_into("<H", self.data, off, value)
            self.dirty_ranges.append((off, 2))
            lv.data_size_32[stage] = value

    def replace_tileset_assets(self, lv: Level, stage: int, replacements: dict):
        seg = self.tileset_segment(lv, stage)
        seg.write(seg.build(replacements))

    # -- output ------------------------------------------------------------
    def save(self, path) -> None:
        with open(path, "wb") as f:
            f.write(self.data)
        self.dirty_ranges.clear()

    def flush(self, path) -> None:
        """Write only the ranges changed since the last save/flush."""
        with open(path, "r+b") as f:
            for start, length in self.dirty_ranges:
                f.seek(start)
                f.write(self.data[start:start + length])
        self.dirty_ranges.clear()
