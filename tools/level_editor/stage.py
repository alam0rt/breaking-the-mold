"""
Stage model for the level editor: decode a stage's editable assets from a
Blb, render its tile atlas, and write edits back.

Format notes. Each one was checked against the PAL GAME.BLB and, where a
doc under docs/ disagrees, against the loader/renderer code (test_blb.py
asserts the data-side rules over every stage):

Asset 100, tile header, 36 bytes. Present in BOTH the tileset and the map
segment of a stage with identical bytes, so edits are written to both.
    0x00 u8[3] background RGB      0x04 u8[3] secondary RGB
    0x08 u16 level width (tiles)   0x0A u16 level height
    0x0C u16 spawn X (tiles)       0x0E u16 spawn Y
    0x10 u16 count of 8bpp tiles   0x12 u16 count of 4bpp tiles
    0x1E u16 entity count (= asset 501 size / 24)

Assets 300/301/302/400, tile graphics. All tiles are 16x16 pixels. The
first `count 8bpp` tiles are 256 bytes each, one palette index per pixel.
The rest are 128 bytes each: 16 rows of 8 bytes, two 4-bit pixels per byte,
low nibble on the left, using the first 16 colours of their palette
(LoadTileDataToVRAM uploads them as a 4-bit texture page; docs/ calls these
"8x8 tiles", which the upload code does not bear out). 301 holds one
palette index per tile, 302 one flag byte per tile (bit0 = draw
semi-transparent). 400 is a sub-TOC'd list of 256-colour 15-bit palettes; a
colour word of 0 is transparent, bit 15 marks the pixels that blend when the
tile is drawn semi-transparent.

Asset 201, layer entries, 92 bytes each:
    0x00 u16 x, 0x02 u16 y      position of the tilemap in layer space (tiles)
    0x04 u16 width, 0x06 u16 height of the tilemap (tiles)
    0x08 u16 span_w, 0x0A u16 span_h   the layer's wrap period in tiles
    0x0C s16 priority (draw order, lower is further back)
    0x0E u16 number of non-empty cells in the tilemap. The loader sizes the
             primitive pool for small layers from this, so it is recomputed
             on every save.
    0x10 u32 scroll_x, 0x14 u32 scroll_y   parallax factor, 16.16 fixed
    0x18 u16 auto_speed_x, 0x1A u16 auto_speed_y
    0x1C u8 reverse_x, 0x1D u8 reverse_y
    0x1E u8[4] camera scroll enables (left, right, up, down)
    0x22 u16 wrap_y, 0x24 u16 wrap_x   non-zero = repeat every span tiles
    0x26 u8 blend   PSX semi-transparency mode for bit0 tiles (0..2);
                    3 = layer is not drawn
    0x28 u16 skip   non-zero = layer is not drawn
    0x2C u8[16][3] tint table. A tilemap cell's top 4 bits pick an entry;
                   the tile is drawn as texel * tint / 128.
A tile at tilemap cell (col, row) appears on screen at
    ((x + col) * 16 - camera_x * scroll_x, (y + row) * 16 - camera_y * scroll_y).

Asset 200, tilemaps: u32 count, count * {u32 index, u32 size, u32 offset},
then one u16[width * height] grid per layer, each zero-padded to a 4-byte
boundary (the padding counts towards the asset size). Cell = tile index
(bits 0-11, 1-based, 0 = empty) | tint index << 12.

Asset 500, collision: u16 x, u16 y, u16 width, u16 height, then width*height
attribute bytes. The map is a cropped rectangle placed at tile (x, y) of the
level; it is usually smaller than the level.

Asset 501, entities, 24 bytes each: u16 x1, y1, x2, y2 (the rectangle that
triggers the spawn when it scrolls on screen), u16 x, y (position), u16
variant, 4 zero bytes, u16 type, u8 layer, u8 flags, u16 zero (bit0 is the
runtime "already spawned" mark). The list is not ordered.
"""

from __future__ import annotations

import base64
import struct
import zlib

from blb import Blb, BlbError, Level

ATLAS_COLS = 32
TILE = 16
LAYER_ENTRY_SIZE = 92
ENTITY_SIZE = 24
HEADER100_SIZE = 36
MAX_LAYER_TILES = 0x4000 * 4      # sanity bound for resize requests


class StageError(BlbError):
    pass


def b64(data: bytes) -> str:
    return base64.b64encode(data).decode("ascii")


def unb64(text: str) -> bytes:
    return base64.b64decode(text, validate=True)


# --------------------------------------------------------------------------- #
# PNG (stdlib only)
# --------------------------------------------------------------------------- #
def png_rgba(width: int, height: int, rgba: bytes) -> bytes:
    def chunk(tag: bytes, payload: bytes) -> bytes:
        return (struct.pack(">I", len(payload)) + tag + payload +
                struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF))

    stride = width * 4
    rows = bytearray()
    for y in range(height):
        rows.append(0)
        rows.extend(rgba[y * stride:(y + 1) * stride])
    return (b"\x89PNG\r\n\x1a\n" +
            chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)) +
            chunk(b"IDAT", zlib.compress(bytes(rows), 6)) +
            chunk(b"IEND", b""))


# --------------------------------------------------------------------------- #
# Asset decoders
# --------------------------------------------------------------------------- #
def parse_header100(data: bytes) -> dict:
    if len(data) != HEADER100_SIZE:
        raise StageError(f"asset 100 is {len(data)} bytes, expected 36")
    (w, h, sx, sy, n8bpp, n4bpp, nextra, waypoints, flags, special,
     rects, ents, world) = struct.unpack_from("<13H", data, 8)
    return {
        "bg": list(data[0:3]), "bg2": list(data[4:7]),
        "width": w, "height": h, "spawn_x": sx, "spawn_y": sy,
        "tiles_8bpp": n8bpp, "tiles_4bpp": n4bpp, "tiles_extra": nextra,
        "tile_count": n8bpp + n4bpp + nextra,
        "level_flags": flags, "special_id": special,
        "vram_rect_count": rects, "entity_count": ents, "world": world,
    }


def parse_layers(a201: bytes, a200: bytes) -> list:
    count = len(a201) // LAYER_ENTRY_SIZE
    if len(a201) % LAYER_ENTRY_SIZE:
        raise StageError("asset 201 size is not a multiple of 92")
    toc_count = struct.unpack_from("<I", a200, 0)[0]
    if toc_count != count:
        raise StageError(
            f"asset 200 has {toc_count} tilemaps but asset 201 has {count} layers")
    layers = []
    for i in range(count):
        e = a201[i * LAYER_ENTRY_SIZE:(i + 1) * LAYER_ENTRY_SIZE]
        x, y, w, h, span_w, span_h = struct.unpack_from("<6H", e, 0)
        priority, tile_count = struct.unpack_from("<hH", e, 0x0C)
        scroll_x, scroll_y = struct.unpack_from("<II", e, 0x10)
        speed_x, speed_y = struct.unpack_from("<HH", e, 0x18)
        wrap_y, wrap_x = struct.unpack_from("<HH", e, 0x22)
        skip = struct.unpack_from("<H", e, 0x28)[0]
        _, size, off = struct.unpack_from("<III", a200, 4 + i * 12)
        if size != w * h * 2 or off + size > len(a200):
            raise StageError(f"layer {i}: tilemap size does not match {w}x{h}")
        layers.append({
            "index": i, "x": x, "y": y, "w": w, "h": h,
            "span_w": span_w, "span_h": span_h,
            "priority": priority, "tile_count": tile_count,
            "scroll_x": scroll_x, "scroll_y": scroll_y,
            "auto_speed_x": speed_x, "auto_speed_y": speed_y,
            "reverse_x": e[0x1C], "reverse_y": e[0x1D],
            "wrap_x": wrap_x, "wrap_y": wrap_y,
            "blend": e[0x26], "skip": skip,
            "tints": [list(e[0x2C + t * 3:0x2F + t * 3]) for t in range(16)],
            "tiles": a200[off:off + size],
        })
    return layers


def parse_collision(a500):
    if a500 is None:
        return None
    x, y, w, h = struct.unpack_from("<4H", a500, 0)
    if len(a500) != 8 + w * h:
        raise StageError("asset 500 size does not match its dimensions")
    return {"x": x, "y": y, "w": w, "h": h, "data": a500[8:]}


ENTITY_FIELDS = ("x1", "y1", "x2", "y2", "x", "y", "variant",
                 "u0e", "u10", "type", "layer_word", "u16")


def parse_entities(a501) -> list:
    if not a501:
        return []
    if len(a501) % ENTITY_SIZE:
        raise StageError("asset 501 size is not a multiple of 24")
    out = []
    for off in range(0, len(a501), ENTITY_SIZE):
        v = struct.unpack_from("<12H", a501, off)
        e = dict(zip(ENTITY_FIELDS, v))
        e["layer"] = e["layer_word"] & 0xFF
        e["flags"] = e.pop("layer_word") >> 8
        out.append(e)
    return out


def pack_entities(entities: list) -> bytes:
    out = bytearray()
    for i, e in enumerate(entities):
        try:
            vals = [int(e[k]) for k in ("x1", "y1", "x2", "y2", "x", "y", "variant")]
            vals += [int(e.get("u0e", 0)), int(e.get("u10", 0)), int(e["type"]),
                     (int(e["layer"]) & 0xFF) | ((int(e.get("flags", 0)) & 0xFF) << 8),
                     int(e.get("u16", 0))]
        except (KeyError, TypeError, ValueError) as exc:
            raise StageError(f"entity {i}: bad or missing field ({exc})")
        if any(not 0 <= v <= 0xFFFF for v in vals):
            raise StageError(f"entity {i}: a field is outside 0..65535")
        # No ordering check on the rectangle: the shipped data has a few
        # entities whose x1 > x2, and they must survive a round trip.
        out.extend(struct.pack("<12H", *vals))
    return bytes(out)


def parse_palettes(a400: bytes) -> list:
    count = struct.unpack_from("<I", a400, 0)[0]
    pals = []
    for i in range(count):
        _, size, off = struct.unpack_from("<III", a400, 4 + i * 12)
        n = min(size // 2, 256)
        pals.append(struct.unpack_from(f"<{n}H", a400, off))
    return pals


# --------------------------------------------------------------------------- #
# Stage
# --------------------------------------------------------------------------- #
class Stage:
    def __init__(self, blb: Blb, level: Level, stage: int):
        self.blb = blb
        self.level = level
        self.stage = stage
        self.map_seg = blb.map_segment(level, stage)
        self.tile_seg = blb.tileset_segment(level, stage)
        a100 = self.map_seg.get(100)
        if a100 is None:
            raise StageError("stage has no tile header (asset 100)")
        self.header_raw = a100
        self.header = parse_header100(a100)
        a200, a201 = self.map_seg.get(200), self.map_seg.get(201)
        if a200 is None or a201 is None:
            raise StageError("stage has no tilemap layers (assets 200/201)")
        self.layers_raw = a201
        self.layers = parse_layers(a201, a200)
        self.collision = parse_collision(self.map_seg.get(500))
        self.entities = parse_entities(self.map_seg.get(501))
        self.has_entities = self.map_seg.get(501) is not None

    # -- tile graphics -----------------------------------------------------
    def tile_flags(self) -> bytes:
        return self.map_seg.get(302) or self.tile_seg.get(302) or b""

    def atlas(self):
        """Render every tile into one RGBA sheet, ATLAS_COLS tiles wide.

        Slot n holds tile index n as used by tilemap cells, so slot 0 is the
        empty tile. Alpha: 0 = transparent, 255 = opaque, 254 = opaque but
        marked for blending (colour bit 15) on a tile whose flag asks for
        semi-transparency. The editor turns 254 into real alpha per layer.
        """
        pixels = self.tile_seg.get(300)
        pal_idx = self.tile_seg.get(301)
        a400 = self.tile_seg.get(400)
        if pixels is None or pal_idx is None or a400 is None:
            raise StageError("tileset is missing tile graphics (300/301/400)")
        flags = self.tile_flags()
        palettes = parse_palettes(a400)
        n8 = self.header["tiles_8bpp"]
        total = self.header["tile_count"]
        slots = total + 1
        rows = (slots + ATLAS_COLS - 1) // ATLAS_COLS
        width, height = ATLAS_COLS * TILE, rows * TILE
        out = bytearray(width * height * 4)

        # One RGBA lookup table per (palette, semi) pair, built on demand.
        lut_cache = {}

        def lut(pal_i: int, semi: bool):
            key = (pal_i, semi)
            hit = lut_cache.get(key)
            if hit is None:
                pal = palettes[pal_i] if pal_i < len(palettes) else ()
                hit = []
                for c in pal:
                    if c == 0:
                        hit.append(b"\0\0\0\0")
                    else:
                        r, g, b_ = c & 31, (c >> 5) & 31, (c >> 10) & 31
                        a = 254 if (semi and c & 0x8000) else 255
                        hit.append(bytes(((r << 3) | (r >> 2), (g << 3) | (g >> 2),
                                          (b_ << 3) | (b_ >> 2), a)))
                hit += [b"\0\0\0\0"] * (256 - len(hit))
                lut_cache[key] = hit
            return hit

        for k in range(total):
            slot = k + 1
            ox, oy = (slot % ATLAS_COLS) * TILE, (slot // ATLAS_COLS) * TILE
            table = lut(pal_idx[k] if k < len(pal_idx) else 0,
                        bool(flags[k] & 1) if k < len(flags) else False)
            if k < n8:
                src = k * 256
                if src + 256 > len(pixels):
                    break
                for row in range(TILE):
                    line = pixels[src + row * 16:src + row * 16 + 16]
                    dst = ((oy + row) * width + ox) * 4
                    out[dst:dst + 64] = b"".join(table[p] for p in line)
            else:
                src = n8 * 256 + (k - n8) * 128
                if src + 128 > len(pixels):
                    break
                for row in range(TILE):
                    line = pixels[src + row * 8:src + row * 8 + 8]
                    dst = ((oy + row) * width + ox) * 4
                    out[dst:dst + 64] = b"".join(
                        table[p & 15] + table[p >> 4] for p in line)
        return width, height, bytes(out)

    def atlas_png(self) -> bytes:
        w, h, rgba = self.atlas()
        return png_rgba(w, h, rgba)

    # -- JSON for the UI ---------------------------------------------------
    def room(self) -> dict:
        slack = self.map_seg.slack()
        return {
            "map_capacity": self.map_seg.capacity,
            "map_used": self.map_seg.used(),
            "map_slack": slack,
            "entity_headroom": slack // ENTITY_SIZE if self.has_entities else 0,
        }

    def to_json(self) -> dict:
        layers = []
        for layer in self.layers:
            item = dict(layer)
            item["tiles"] = b64(layer["tiles"])
            layers.append(item)
        collision = None
        if self.collision is not None:
            collision = dict(self.collision)
            collision["data"] = b64(self.collision["data"])
        return {
            "level": {"index": self.level.index, "id": self.level.id,
                      "name": self.level.name},
            "stage": self.stage,
            "header": self.header,
            "layers": layers,
            "collision": collision,
            "entities": self.entities,
            "has_entities": self.has_entities,
            "tileset": {"count": self.header["tile_count"],
                        "tiles_8bpp": self.header["tiles_8bpp"],
                        "cols": ATLAS_COLS,
                        "flags": b64(self.tile_flags())},
            "room": self.room(),
            "assets": {"map": self.map_seg.types(),
                       "tileset": self.tile_seg.types()},
        }

    # -- writing edits back ------------------------------------------------
    def apply(self, edit: dict) -> dict:
        """Validate an edit from the UI and write it into the Blb.

        `edit` may contain any of: header {spawn_x, spawn_y, bg, bg2, width,
        height}, layers [{index, tiles, and optionally w, h, x, y, priority,
        scroll_x, scroll_y, blend, skip, tints, ...}], collision {data, and
        optionally x, y, w, h}, entities [...]. Anything left out is kept.
        Nothing is written unless the whole edit validates and fits.
        """
        total_tiles = self.header["tile_count"]
        map_repl: dict = {}

        # ---- layers (201 + 200) -------------------------------------------
        new_layers = [dict(layer) for layer in self.layers]
        layers_touched = False
        for item in edit.get("layers") or []:
            idx = item.get("index")
            if not isinstance(idx, int) or not 0 <= idx < len(new_layers):
                raise StageError(f"no layer {idx!r}")
            layer = new_layers[idx]
            for key, lo, hi in (("x", 0, 0xFFFF), ("y", 0, 0xFFFF),
                                ("w", 1, 0xFFFF), ("h", 1, 0xFFFF),
                                ("span_w", 0, 0xFFFF), ("span_h", 0, 0xFFFF),
                                ("priority", -0x8000, 0x7FFF),
                                ("scroll_x", 0, 0xFFFFFFFF),
                                ("scroll_y", 0, 0xFFFFFFFF),
                                ("auto_speed_x", 0, 0xFFFF),
                                ("auto_speed_y", 0, 0xFFFF),
                                ("reverse_x", 0, 0xFF), ("reverse_y", 0, 0xFF),
                                ("wrap_x", 0, 0xFFFF), ("wrap_y", 0, 0xFFFF),
                                ("blend", 0, 3), ("skip", 0, 0xFFFF)):
                if key in item:
                    val = item[key]
                    if not isinstance(val, int) or not lo <= val <= hi:
                        raise StageError(f"layer {idx}: {key}={val!r} out of range")
                    layer[key] = val
            if "tints" in item:
                tints = item["tints"]
                if (not isinstance(tints, list) or len(tints) != 16 or any(
                        not isinstance(t, list) or len(t) != 3 or
                        any(not isinstance(c, int) or not 0 <= c <= 255 for c in t)
                        for t in tints)):
                    raise StageError(f"layer {idx}: tints must be 16 RGB triples")
                layer["tints"] = [list(t) for t in tints]
            if "tiles" in item:
                layer["tiles"] = unb64(item["tiles"])
            if layer["w"] * layer["h"] > MAX_LAYER_TILES:
                raise StageError(f"layer {idx}: {layer['w']}x{layer['h']} is too large")
            if len(layer["tiles"]) != layer["w"] * layer["h"] * 2:
                raise StageError(
                    f"layer {idx}: tile data does not match {layer['w']}x{layer['h']}")
            cells = struct.unpack(f"<{layer['w'] * layer['h']}H", layer["tiles"])
            worst = max((c & 0xFFF for c in cells), default=0)
            if worst > total_tiles:
                raise StageError(
                    f"layer {idx}: tile {worst} does not exist "
                    f"(tileset has {total_tiles})")
            layer["tile_count"] = sum(1 for c in cells if c)
            if layer["tile_count"] > 0xFFFF:
                raise StageError(f"layer {idx}: too many non-empty tiles")
            layers_touched = True

        if layers_touched:
            a201 = bytearray(self.layers_raw)
            toc = bytearray(struct.pack("<I", len(new_layers)))
            body = bytearray()
            body_base = 4 + len(new_layers) * 12
            for i, layer in enumerate(new_layers):
                o = i * LAYER_ENTRY_SIZE
                struct.pack_into("<6H", a201, o, layer["x"], layer["y"], layer["w"],
                                 layer["h"], layer["span_w"], layer["span_h"])
                struct.pack_into("<hH", a201, o + 0x0C, layer["priority"],
                                 layer["tile_count"])
                struct.pack_into("<II", a201, o + 0x10, layer["scroll_x"],
                                 layer["scroll_y"])
                struct.pack_into("<HH", a201, o + 0x18, layer["auto_speed_x"],
                                 layer["auto_speed_y"])
                a201[o + 0x1C] = layer["reverse_x"]
                a201[o + 0x1D] = layer["reverse_y"]
                struct.pack_into("<HH", a201, o + 0x22, layer["wrap_y"],
                                 layer["wrap_x"])
                a201[o + 0x26] = layer["blend"]
                struct.pack_into("<H", a201, o + 0x28, layer["skip"])
                for t, rgb in enumerate(layer["tints"]):
                    a201[o + 0x2C + t * 3:o + 0x2F + t * 3] = bytes(rgb)
                toc.extend(struct.pack("<III", i, len(layer["tiles"]),
                                       body_base + len(body)))
                body.extend(layer["tiles"])
                body.extend(b"\0" * (-len(body) % 4))
            map_repl[201] = bytes(a201)
            map_repl[200] = bytes(toc) + bytes(body)

        # ---- collision (500) ----------------------------------------------
        col_edit = edit.get("collision")
        if col_edit is not None:
            if self.collision is None:
                raise StageError("this stage has no collision map (asset 500)")
            col = dict(self.collision)
            for key in ("x", "y", "w", "h"):
                if key in col_edit:
                    val = col_edit[key]
                    if not isinstance(val, int) or not 0 <= val <= 0xFFFF:
                        raise StageError(f"collision {key}={val!r} out of range")
                    col[key] = val
            if "data" in col_edit:
                col["data"] = unb64(col_edit["data"])
            if col["w"] < 1 or col["h"] < 1 or len(col["data"]) != col["w"] * col["h"]:
                raise StageError("collision data does not match its dimensions")
            map_repl[500] = struct.pack("<4H", col["x"], col["y"], col["w"],
                                        col["h"]) + col["data"]

        # ---- entities (501) -----------------------------------------------
        entity_count = self.header["entity_count"]
        if "entities" in edit and edit["entities"] is not None:
            if not self.has_entities:
                raise StageError("this stage has no entity list (asset 501)")
            ents = edit["entities"]
            if not isinstance(ents, list) or len(ents) > 0xFFFF:
                raise StageError("entities must be a list")
            map_repl[501] = pack_entities(ents)
            entity_count = len(ents)

        # ---- header (100, both segments) ----------------------------------
        a100 = bytearray(self.header_raw)
        hdr = edit.get("header") or {}
        for key, off in (("width", 0x08), ("height", 0x0A),
                         ("spawn_x", 0x0C), ("spawn_y", 0x0E)):
            if key in hdr:
                val = hdr[key]
                if not isinstance(val, int) or not 0 <= val <= 0xFFFF:
                    raise StageError(f"header {key}={val!r} out of range")
                struct.pack_into("<H", a100, off, val)
        for key, off in (("bg", 0), ("bg2", 4)):
            if key in hdr:
                rgb = hdr[key]
                if (not isinstance(rgb, list) or len(rgb) != 3 or
                        any(not isinstance(c, int) or not 0 <= c <= 255 for c in rgb)):
                    raise StageError(f"header {key} must be an RGB triple")
                a100[off:off + 3] = bytes(rgb)
        struct.pack_into("<H", a100, 0x1E, entity_count)
        header_changed = bytes(a100) != self.header_raw
        if header_changed:
            map_repl[100] = bytes(a100)

        if not map_repl:
            return self.room()

        # Build first (raises SegmentFull before anything is modified).
        self.map_seg.build(map_repl)
        self.blb.replace_map_assets(self.level, self.stage, map_repl)
        if header_changed and self.tile_seg.get(100) is not None:
            self.blb.replace_tileset_assets(self.level, self.stage,
                                            {100: bytes(a100)})
        self.__init__(self.blb, self.level, self.stage)
        return self.room()
