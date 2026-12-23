"""Handler for asset type 504 - paths (FINN and RUNN only).

One 64-byte record for each rope or ribbon that leads into the distance: PathDef in
src/cxx/effects.hh. Each end has a path number, an area, a point, a parallax and a depth.
"""
import json
import struct
from pathlib import Path
from . import register_handler

ENTRY = struct.Struct('<i i4h2h2iI i4h2h2iI i')


def end(v) -> dict:
    return {"path": v[0], "area": list(v[1:5]), "at": list(v[5:7]),
            "parallax": [v[7] / 0x10000, v[8] / 0x10000], "z": v[9]}


@register_handler(504)
def handle_paths(data: bytes, asset_info, output_dir: Path, context: dict) -> list[Path]:
    """Extract asset 504 - ropes and ribbons."""
    output_dir.mkdir(parents=True, exist_ok=True)
    if len(data) % ENTRY.size != 0:
        bin_path = output_dir / "504_paths.bin"
        bin_path.write_bytes(data)
        return [bin_path]
    records = [{"look": v[0], "front": end(v[1:11]), "back": end(v[11:21]), "shown": v[21]}
               for v in ENTRY.iter_unpack(data)]
    json_path = output_dir / "504_paths.json"
    with open(json_path, 'w') as f:
        json.dump({"asset_type": 504, "count": len(records), "level": asset_info.level,
                   "segment": asset_info.segment, "paths": records}, f, indent=2)
    return [json_path]
