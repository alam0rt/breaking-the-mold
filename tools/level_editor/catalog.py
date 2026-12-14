"""
Entity naming and sprite previews for the level editor.

Asset 501 stores a "BLB type" per entity. At load the game maps
(layer, BLB type) to an internal type (RemapEntityTypesForLevel) and the
internal type picks the init function. None of that is in GAME.BLB, so this
module borrows the tables the entity viewer already derived from the
executable (tools/entity_viewer/*.json). They are the project's best guesses,
not ground truth: every label shown in the editor is a hint.

Everything here is optional. If a table or the sprite decoder is missing the
editor still works and just shows numeric types and plain markers.
"""

from __future__ import annotations

import json
import re
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
TOOLS = HERE.parent
REPO = TOOLS.parent
VIEWER = TOOLS / "entity_viewer"

try:  # the verified RLE sprite decoder, shared with the extractor and viewer
    sys.path.insert(0, str(TOOLS))
    from extract_blb.handlers.sprites import (  # noqa: E402
        parse_sprite_header, parse_animation_entry, parse_frame_metadata,
        parse_palette, decode_rle_sprite)
    HAVE_SPRITES = True
except Exception:  # pragma: no cover - depends on the checkout
    HAVE_SPRITES = False


def _load_json(path: Path):
    try:
        return json.loads(path.read_text())
    except (OSError, ValueError):
        return None


def _symbols_by_addr() -> dict:
    out = {}
    try:
        text = (REPO / "symbol_addrs.txt").read_text()
    except OSError:
        return out
    for m in re.finditer(r"^(\w+)\s*=\s*0x([0-9A-Fa-f]{8})", text, re.M):
        out.setdefault(int(m.group(2), 16), m.group(1))
    return out


def _pretty(fn_name: str) -> str:
    """EntityType025_PhartHeadCollectible_Init -> Phart Head Collectible."""
    m = re.match(r"EntityType[\d_]*?_?([A-Za-z]\w*?)_Init$", fn_name)
    if not m:
        return ""
    words = re.sub(r"(?<=[a-z0-9])(?=[A-Z])", " ", m.group(1).replace("_", " "))
    return words.strip()


class Catalog:
    def __init__(self):
        self.remap = {}
        raw = _load_json(VIEWER / "entity_remap.json") or {}
        for key, internal in raw.items():
            try:
                layer, blb_type = (int(p) for p in key.split(","))
            except ValueError:
                continue
            self.remap[(layer, blb_type)] = int(internal)

        symbols = _symbols_by_addr()
        self.names = {}
        raw = _load_json(VIEWER / "entity_callbacks.json") or {}
        for key, info in raw.items():
            try:
                internal = int(key)
                addr = int(str(info.get("init_addr", "0")), 16)
            except ValueError:
                continue
            fn = symbols.get(addr) or info.get("init_fn") or ""
            label = _pretty(fn) or info.get("alias") or ""
            category = info.get("category") or ""
            self.names[internal] = {
                "fn": fn, "name": label,
                "category": category if category not in ("?", "-") else "",
            }

        self.sprites = {}
        raw = _load_json(VIEWER / "entity_sprite_map.json") or {}
        for key, info in raw.items():
            try:
                self.sprites[int(key)] = [int(h, 16) for h in info.get("hashes", [])]
            except (ValueError, AttributeError):
                continue

    def internal_type(self, blb_type: int, layer: int):
        return self.remap.get((layer & 0xFF, blb_type))

    def describe(self, blb_type: int, layer: int) -> dict:
        internal = self.internal_type(blb_type, layer)
        info = self.names.get(internal, {}) if internal is not None else {}
        return {
            "type": blb_type, "layer": layer, "internal": internal,
            "name": info.get("name", ""), "fn": info.get("fn", ""),
            "category": info.get("category", ""),
        }

    def sprite_candidates(self, blb_type: int, layer: int) -> list:
        internal = self.internal_type(blb_type, layer)
        return self.sprites.get(internal, []) if internal is not None else []


class SpriteBank:
    """The sprite containers (asset 600) visible to one stage."""

    def __init__(self, containers: list):
        self.index = {}
        for data in containers:
            if not data or len(data) < 4:
                continue
            count = struct.unpack_from("<I", data, 0)[0]
            if count > 4096 or 4 + count * 12 > len(data):
                continue
            for i in range(count):
                sid, _size, off = struct.unpack_from("<III", data, 4 + i * 12)
                self.index.setdefault(sid, (data, off))

    def first_present(self, hashes: list):
        for h in hashes:
            if h in self.index:
                return h
        return None

    def frame(self, sprite_id: int):
        """First frame of the first animation: (w, h, origin_x, origin_y, rgba)."""
        if not HAVE_SPRITES or sprite_id not in self.index:
            return None
        data, off = self.index[sprite_id]
        try:
            header = parse_sprite_header(data, off)
            if header["animation_count"] == 0:
                return None
            anim = parse_animation_entry(data, off + 12)
            meta = parse_frame_metadata(
                data, off + header["frame_meta_offset"] + anim["frame_offset"] * 36)
            w, h = meta["render_width"], meta["render_height"]
            if not (0 < w <= 512 and 0 < h <= 512):
                return None
            palette = parse_palette(data, off + header["palette_offset"])
            rgba = decode_rle_sprite(
                data, off + header["rle_offset"] + meta["rle_offset"], w, h, palette)
            return w, h, meta["origin_x"], meta["origin_y"], rgba
        except (struct.error, IndexError, KeyError):
            return None
