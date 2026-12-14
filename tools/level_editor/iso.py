"""
Put an edited GAME.BLB into a copy of the disc image.

Only handles what this project needs: a 2048-byte-per-sector ISO9660 image
(disks/pal/sles-01090.iso01.iso) and a replacement file of exactly the same
size, so nothing else on the disc moves.
"""

from __future__ import annotations

import os
import shutil
import struct

SECTOR = 2048


class IsoError(Exception):
    pass


def find_file(iso_path, name: str):
    """Return (lba, size) of a root-directory file such as 'GAME.BLB'."""
    want = name.upper().encode("ascii")
    with open(iso_path, "rb") as f:
        f.seek(16 * SECTOR)
        pvd = f.read(SECTOR)
        if pvd[1:6] != b"CD001":
            raise IsoError(
                f"{iso_path} is not a 2048-byte-sector ISO9660 image")
        root_lba = struct.unpack_from("<I", pvd, 156 + 2)[0]
        root_size = struct.unpack_from("<I", pvd, 156 + 10)[0]
        f.seek(root_lba * SECTOR)
        directory = f.read(root_size)
    i = 0
    while i < len(directory):
        length = directory[i]
        if length == 0:                       # records never span sectors
            i = (i // SECTOR + 1) * SECTOR
            continue
        ident = directory[i + 33:i + 33 + directory[i + 32]]
        if ident.split(b";")[0] == want:
            return (struct.unpack_from("<I", directory, i + 2)[0],
                    struct.unpack_from("<I", directory, i + 10)[0])
        i += length
    raise IsoError(f"{name} not found in {iso_path}")


def write_patched_iso(src_iso, dst_iso, blb_bytes: bytes) -> dict:
    lba, size = find_file(src_iso, "GAME.BLB")
    if size != len(blb_bytes):
        raise IsoError(
            f"GAME.BLB on the disc is {size} bytes but the edited file is "
            f"{len(blb_bytes)}; only same-size replacement is supported")
    os.makedirs(os.path.dirname(os.path.abspath(dst_iso)), exist_ok=True)
    fresh = (not os.path.exists(dst_iso) or
             os.path.getsize(dst_iso) != os.path.getsize(src_iso))
    if fresh:
        tmp = str(dst_iso) + ".tmp"
        shutil.copyfile(src_iso, tmp)
        os.replace(tmp, dst_iso)
    with open(dst_iso, "r+b") as f:
        f.seek(lba * SECTOR)
        f.write(blb_bytes)
    return {"path": str(dst_iso), "lba": lba, "copied": fresh}
