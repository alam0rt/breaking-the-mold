#!/usr/bin/env python3
"""
Skullmonkeys level editor: local web app for editing a stage's tile layers,
collision map, entity placements and spawn point, and writing the result
into a copy of GAME.BLB.

    python3 tools/level_editor/server.py        # http://127.0.0.1:8078
    make level-editor

The original GAME.BLB is only ever read. Edits go to a working copy
(default disks/custom/GAME.BLB, created on the first save), which the PC port
can boot directly and which can be written into a copy of the disc image for
PCSX-Redux. See README.md next to this file.

Endpoints:
    GET  /                       the simple UI (app.html)
    GET  /hammer/                ClayHammer, the multi-view editor (clayhammer/)
    GET  /api/index              levels, stages, which stages are modified
    GET  /api/stage?level&stage  everything the UI needs for one stage
    GET  /api/atlas.png?...      the stage's tile sheet
    GET  /api/sprite.png?...&id  one frame of a sprite (&anim=, &frame=)
    GET  /api/sprites?...        the sprite bank a stage can see
    GET  /api/sheet?...&id       a sprite's animations, frame by frame
    GET  /api/slopes             floor-height table read from the executable
    POST /api/save               validate + write an edit to the working copy
    POST /api/revert             restore one stage from the original
    POST /api/export-iso         write the working copy into a copy of the ISO
    POST /api/playtest           launch the PC port or PCSX-Redux on a stage
    POST /api/run                launch the PC port on unsaved edits
"""

from __future__ import annotations

import argparse
import base64
import json
import os
import shutil
import subprocess
import sys
import threading
import time
from functools import lru_cache
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

HERE = Path(__file__).resolve().parent
REPO = HERE.parent.parent
sys.path.insert(0, str(HERE))

from blb import Blb, BlbError, SegmentFull, LEVEL_ENTRY_SIZE  # noqa: E402
from catalog import Catalog, SpriteBank  # noqa: E402
from iso import IsoError, write_patched_iso  # noqa: E402
from stage import Stage, png_rgba  # noqa: E402

MAX_BODY = 64 * 1024 * 1024

HAMMER = HERE / "clayhammer"
STATIC_TYPES = {".html": "text/html; charset=utf-8",
                ".css": "text/css; charset=utf-8",
                ".js": "text/javascript; charset=utf-8"}

# g_SlopeHeightTable @ 0x8009D228: 16 floor heights for each solid collision
# value 0x00-0x3B. Read from the user's own executable, never shipped here.
SLOPE_TABLE_OFFSET = 0x8009D228 - 0x80010000 + 0x800
SLOPE_TABLE_SIZE = 0x3C * 16


class Workspace:
    """The pristine BLB, the working copy, and everything derived from them."""

    def __init__(self, source: Path, work: Path, iso_src: Path, iso_out: Path,
                 port_bin: Path, exe: Path = REPO / "bin/SLES_010.90"):
        self.source_path = source
        self.work_path = work
        self.iso_src = iso_src
        self.iso_out = iso_out
        self.port_bin = port_bin
        self.exe = exe
        self.lock = threading.RLock()
        self.catalog = Catalog()
        self.orig = Blb.open(source)
        if work.exists():
            self.work = Blb.open(work)
            self._check_compatible()
        else:
            self.work = Blb(self.orig.data)
        self._modified_cache: dict = {}
        self._bank_cache: dict = {}
        self.port_proc = None

    def _check_compatible(self) -> None:
        a, b = self.orig, self.work
        same = len(a.data) == len(b.data) and len(a.levels) == len(b.levels)
        if same:
            for la, lb in zip(a.levels, b.levels):
                if (la.id, la.stage_count, la.map_sector, la.map_sector_count,
                        la.tileset_sector, la.tileset_sector_count) != (
                        lb.id, lb.stage_count, lb.map_sector,
                        lb.map_sector_count, lb.tileset_sector,
                        lb.tileset_sector_count):
                    same = False
                    break
        if not same:
            raise BlbError(
                f"{self.work_path} was not made from {self.source_path} "
                "(different layout). Move it away or pass --work.")

    # -- queries -----------------------------------------------------------
    def is_modified(self, level_index: int, stage: int) -> bool:
        key = (level_index, stage)
        hit = self._modified_cache.get(key)
        if hit is None:
            lo, lw = self.orig.levels[level_index], self.work.levels[level_index]
            hit = (self.orig.map_segment(lo, stage).raw() !=
                   self.work.map_segment(lw, stage).raw() or
                   self.orig.tileset_segment(lo, stage).raw() !=
                   self.work.tileset_segment(lw, stage).raw())
            self._modified_cache[key] = hit
        return hit

    def index(self) -> dict:
        with self.lock:
            levels = []
            for lv in self.work.levels:
                levels.append({
                    "index": lv.index, "id": lv.id, "name": lv.name,
                    "stages": [{"modified": self.is_modified(lv.index, s)}
                               for s in range(lv.stage_count)],
                })
            return {
                "source": str(self.source_path),
                "work": str(self.work_path),
                "work_exists": self.work_path.exists(),
                "levels": levels,
                "can_port": self.port_bin.exists(),
                "can_iso": self.iso_src.exists(),
                "can_emulator": self.iso_src.exists() and bool(
                    shutil.which("pcsx-redux")),
                "iso_out": str(self.iso_out),
            }

    def bank(self, lv, stage: int) -> SpriteBank:
        key = (lv.index, stage)
        hit = self._bank_cache.get(key)
        if hit is None:
            hit = SpriteBank([self.work.map_segment(lv, stage).get(600),
                              self.work.shared_segment(lv).get(600)])
            self._bank_cache[key] = hit
        return hit

    def stage_json(self, level_key, stage: int) -> dict:
        with self.lock:
            lv = self.work.level(level_key)
            st = Stage(self.work, lv, stage)
            out = st.to_json()
            out["modified"] = self.is_modified(lv.index, stage)
            out["kinds"] = self._kinds(lv, stage, st)
            return out

    def _kinds(self, lv, stage: int, current: Stage) -> list:
        """Every (type, layer) pair used anywhere in this level.

        A stage can only show sprites that are in its own sprite bank or the
        level's shared one, so the "add entity" list is limited to pairs the
        level already uses and says whether the sprite is loaded here.
        """
        counts: dict = {}
        variants: dict = {}
        templates: dict = {}
        for s in range(lv.stage_count):
            try:
                ents = current.entities if s == stage else Stage(
                    self.work, lv, s).entities
            except BlbError:
                continue
            for e in ents:
                key = (e["type"], e["layer"])
                here, total = counts.get(key, (0, 0))
                counts[key] = (here + (s == stage), total + 1)
                variants.setdefault(key, set()).add(e["variant"])
                if key not in templates or (s == stage and here == 0):
                    templates[key] = e
        bank = self.bank(lv, stage)
        out = []
        for (blb_type, layer), (here, total) in sorted(counts.items()):
            info = self.catalog.describe(blb_type, layer)
            info["count_here"] = here
            info["count_level"] = total
            info["variants"] = sorted(variants[(blb_type, layer)])[:32]
            info["template"] = templates[(blb_type, layer)]
            sprite = bank.first_present(
                self.catalog.sprite_candidates(blb_type, layer))
            info["sprite"] = None
            if sprite is not None:
                frame = bank.frame(sprite)
                if frame is not None:
                    w, h, ox, oy, _ = frame
                    info["sprite"] = {"id": f"0x{sprite:08x}", "w": w, "h": h,
                                      "ox": ox, "oy": oy}
            out.append(info)
        return out

    def atlas_png(self, level_key, stage: int) -> bytes:
        lv = self.work.level(level_key)
        return _atlas_cached(self, lv.index, stage)

    def sprites(self, level_key, stage: int) -> list:
        with self.lock:
            bank = self.bank(self.work.level(level_key), stage)
            return [{"id": f"0x{sid:08x}", "name": sprite_name(sid)}
                    for sid in sorted(bank.index)]

    def sheet(self, level_key, stage: int, sprite_id: int) -> dict:
        with self.lock:
            bank = self.bank(self.work.level(level_key), stage)
            anims = bank.sheet(sprite_id)
        if anims is None:
            raise BlbError("no such sprite in this stage")
        return {"id": f"0x{sprite_id:08x}", "name": sprite_name(sprite_id),
                "anims": anims}

    def slopes(self) -> dict:
        """Floor heights per collision value, or null without the executable."""
        try:
            with open(self.exe, "rb") as f:
                f.seek(SLOPE_TABLE_OFFSET)
                table = f.read(SLOPE_TABLE_SIZE)
        except OSError:
            table = b""
        # Values 0x02 and 0x12 are a full block and a 45 degree ramp in the
        # PAL build; anything else means this is a different executable.
        ok = (len(table) == SLOPE_TABLE_SIZE and
              table[0x20:0x30] == b"\x10" * 16 and
              table[0x120:0x130] == bytes(range(16, 0, -1)))
        return {"slopes": base64.b64encode(table).decode() if ok else None}

    def sprite_png(self, level_key, stage: int, sprite_id: int,
                   anim: int = 0, index: int = 0) -> bytes:
        with self.lock:
            lv = self.work.level(level_key)
            frame = self.bank(lv, stage).frame(sprite_id, anim, index)
        if frame is None:
            raise BlbError("no such sprite in this stage")
        w, h, _, _, rgba = frame
        return png_rgba(w, h, rgba)

    # -- mutations ---------------------------------------------------------
    def _persist(self) -> None:
        if self.work_path.exists():
            self.work.flush(self.work_path)
        else:
            self.work_path.parent.mkdir(parents=True, exist_ok=True)
            tmp = self.work_path.with_suffix(self.work_path.suffix + ".tmp")
            self.work.save(tmp)
            os.replace(tmp, self.work_path)

    def save(self, level_key, stage: int, edit: dict) -> dict:
        with self.lock:
            lv = self.work.level(level_key)
            st = Stage(self.work, lv, stage)
            room = st.apply(edit)
            self._persist()
            self._modified_cache.pop((lv.index, stage), None)
            return {"ok": True, "room": room, "work": str(self.work_path),
                    "modified": self.is_modified(lv.index, stage)}

    def revert(self, level_key, stage: int) -> dict:
        with self.lock:
            lo = self.orig.level(level_key)
            lw = self.work.levels[lo.index]
            for get in (Blb.map_segment, Blb.tileset_segment):
                src = get(self.orig, lo, stage)
                get(self.work, lw, stage).write(src.raw())
            start = lo.index * LEVEL_ENTRY_SIZE
            self.work.data[start:start + LEVEL_ENTRY_SIZE] = \
                self.orig.data[start:start + LEVEL_ENTRY_SIZE]
            self.work.dirty_ranges.append((start, LEVEL_ENTRY_SIZE))
            self.work.levels[lo.index] = self.work._read_level(lo.index)
            # Other stages of this level keep their edits, so put their size
            # fields back in step with what is actually in their segments.
            lw = self.work.levels[lo.index]
            for s in range(lw.stage_count):
                if s != stage:
                    self.work.replace_map_assets(lw, s, {})
            if self.work_path.exists():
                self.work.flush(self.work_path)
            else:
                self.work.dirty_ranges.clear()
            self._modified_cache.clear()
            return {"ok": True}

    def export_iso(self) -> dict:
        with self.lock:
            if not self.iso_src.exists():
                raise BlbError(f"disc image not found: {self.iso_src}")
            info = write_patched_iso(self.iso_src, self.iso_out,
                                     bytes(self.work.data))
        info["ok"] = True
        info["command"] = f"make emu ISO={self.iso_out}"
        return info

    def playtest(self, level_key, stage: int, target: str) -> dict:
        with self.lock:
            lv = self.work.level(level_key)
            if not self.work_path.exists():
                self._persist()
        if target == "emulator":
            info = self.export_iso()
            cmd = ["make", "record", f"LEVEL={lv.index}", f"STAGE={stage}",
                   f"ISO={self.iso_out}"]
            if not shutil.which("pcsx-redux"):
                return {"ok": False, "command": " ".join(cmd),
                        "error": "pcsx-redux is not on PATH (run the editor "
                                 "inside `nix develop`). The ISO was written; "
                                 "start it yourself with the command shown."}
            subprocess.Popen(cmd, cwd=REPO, stdin=subprocess.DEVNULL,
                             stdout=subprocess.DEVNULL,
                             stderr=subprocess.DEVNULL,
                             start_new_session=True)
            return {"ok": True, "command": " ".join(cmd), "iso": info["path"]}

        return self._launch_port(self.work_path, lv, stage)

    def run_unsaved(self, level_key, stage: int, edit: dict) -> dict:
        """Boot the port on the working copy plus `edit`, saving neither.

        The result goes to its own file so a throwaway test (a moved spawn
        point, say) can never end up in the working copy.
        """
        with self.lock:
            trial = Blb(self.work.data)
            lv = trial.level(level_key)
            Stage(trial, lv, stage).apply(edit)
            path = self.work_path.parent / "run.blb"
            path.parent.mkdir(parents=True, exist_ok=True)
            # Replace, not overwrite: a port still running keeps its old file.
            tmp = path.with_suffix(".tmp")
            trial.save(tmp)
            os.replace(tmp, path)
            return self._launch_port(path, lv, stage)

    def _launch_port(self, blb_path: Path, lv, stage: int) -> dict:
        if not self.port_bin.exists():
            return {"ok": False,
                    "error": f"PC port not built ({self.port_bin}); "
                             "run `make port`."}
        if self.port_proc is not None and self.port_proc.poll() is None:
            self.port_proc.terminate()
        env = dict(os.environ)
        env["SKULLMONKEYS_BLB"] = str(blb_path)
        env["PORT_LEVEL"] = str(lv.index)
        # The port's stage override is the loader's 1-based sub-block index.
        env["PORT_STAGE"] = str(stage + 1)
        log_path = self.work_path.parent / "port-playtest.log"
        with open(log_path, "wb") as log:
            self.port_proc = subprocess.Popen(
                [str(self.port_bin)], cwd=REPO, env=env,
                stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT,
                start_new_session=True)
        time.sleep(1.5)
        code = self.port_proc.poll()
        if code is not None:
            tail = log_path.read_text(errors="replace").strip().splitlines()[-6:]
            return {"ok": False,
                    "error": f"the port exited straight away (status {code})",
                    "log": tail}
        return {"ok": True, "log_path": str(log_path)}


def sprite_name(sprite_id: int) -> str:
    try:
        from extract_blb.asset_names import lookup_name
        return lookup_name(sprite_id, "sprite") or ""
    except Exception:  # the name catalogue is optional
        return ""


@lru_cache(maxsize=16)
def _atlas_cached(ws: Workspace, level_index: int, stage: int) -> bytes:
    with ws.lock:
        return Stage(ws.work, ws.work.levels[level_index], stage).atlas_png()


class Handler(BaseHTTPRequestHandler):
    ws: Workspace = None
    protocol_version = "HTTP/1.1"

    def log_message(self, *_):
        pass

    def _send(self, code: int, body, ctype="application/json", cache=False):
        if isinstance(body, (dict, list)):
            body = json.dumps(body, separators=(",", ":")).encode()
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control",
                         "max-age=3600" if cache else "no-store")
        self.end_headers()
        self.wfile.write(body)

    def _fail(self, exc: Exception):
        if isinstance(exc, SegmentFull):
            self._send(409, {"ok": False, "error": str(exc),
                             "over": exc.needed - exc.capacity})
        elif isinstance(exc, (BlbError, IsoError, ValueError, KeyError)):
            self._send(400, {"ok": False, "error": str(exc)})
        else:
            self._send(500, {"ok": False,
                             "error": f"{type(exc).__name__}: {exc}"})

    def do_GET(self):
        url = urlparse(self.path)
        q = {k: v[0] for k, v in parse_qs(url.query).items()}
        try:
            if url.path in ("/", "/index.html"):
                self._send(200, (HERE / "app.html").read_bytes(),
                           "text/html; charset=utf-8")
            elif url.path == "/hammer":
                self.send_response(301)
                self.send_header("Location", "/hammer/")
                self.send_header("Content-Length", "0")
                self.end_headers()
            elif url.path.startswith("/hammer/"):
                name = url.path[len("/hammer/"):] or "index.html"
                path = HAMMER / name
                # Flat directory, known extensions: no traversal possible.
                if "/" in name or path.suffix not in STATIC_TYPES or \
                        not path.is_file():
                    self._send(404, {"ok": False, "error": "not found"})
                else:
                    self._send(200, path.read_bytes(), STATIC_TYPES[path.suffix])
            elif url.path == "/api/slopes":
                self._send(200, self.ws.slopes())
            elif url.path == "/api/sprites":
                self._send(200, self.ws.sprites(q["level"], int(q["stage"])))
            elif url.path == "/api/sheet":
                self._send(200, self.ws.sheet(
                    q["level"], int(q["stage"]), int(q["id"], 16)))
            elif url.path == "/api/index":
                self._send(200, self.ws.index())
            elif url.path == "/api/stage":
                self._send(200, self.ws.stage_json(q["level"], int(q["stage"])))
            elif url.path == "/api/atlas.png":
                self._send(200, self.ws.atlas_png(q["level"], int(q["stage"])),
                           "image/png")
            elif url.path == "/api/sprite.png":
                self._send(200, self.ws.sprite_png(
                    q["level"], int(q["stage"]), int(q["id"], 16),
                    int(q.get("anim", 0)), int(q.get("frame", 0))),
                    "image/png", cache=True)
            else:
                self._send(404, {"ok": False, "error": "not found"})
        except Exception as exc:  # noqa: BLE001 - reported to the client
            self._fail(exc)

    def do_POST(self):
        url = urlparse(self.path)
        try:
            # Only same-origin JSON: a page on another site cannot send
            # application/json here without a CORS preflight we never grant.
            origin = self.headers.get("Origin")
            if origin and urlparse(origin).netloc != self.headers.get("Host"):
                self._send(403, {"ok": False, "error": "cross-origin request"})
                return
            if "application/json" not in (self.headers.get("Content-Type") or ""):
                self._send(415, {"ok": False, "error": "expected JSON"})
                return
            length = int(self.headers.get("Content-Length") or 0)
            if length > MAX_BODY:
                self._send(413, {"ok": False, "error": "request too large"})
                return
            body = json.loads(self.rfile.read(length) or b"{}")
            if url.path == "/api/save":
                self._send(200, self.ws.save(body["level"], int(body["stage"]),
                                             body.get("edit") or {}))
            elif url.path == "/api/revert":
                self._send(200, self.ws.revert(body["level"], int(body["stage"])))
            elif url.path == "/api/export-iso":
                self._send(200, self.ws.export_iso())
            elif url.path == "/api/run":
                self._send(200, self.ws.run_unsaved(
                    body["level"], int(body["stage"]), body.get("edit") or {}))
            elif url.path == "/api/playtest":
                self._send(200, self.ws.playtest(
                    body["level"], int(body["stage"]),
                    body.get("target", "port")))
            else:
                self._send(404, {"ok": False, "error": "not found"})
        except Exception as exc:  # noqa: BLE001 - reported to the client
            self._fail(exc)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--blb", type=Path, default=REPO / "disks/blb/GAME.BLB",
                    help="original GAME.BLB (read only)")
    ap.add_argument("--work", type=Path, default=REPO / "disks/custom/GAME.BLB",
                    help="working copy that receives edits")
    ap.add_argument("--iso", type=Path,
                    default=REPO / "disks/pal/sles-01090.iso01.iso",
                    help="original disc image, for ISO export")
    ap.add_argument("--iso-out", type=Path,
                    default=REPO / "disks/custom/skullmonkeys-edited.iso")
    ap.add_argument("--port-bin", type=Path,
                    default=REPO / "port/build-linux-debug/skullmonkeys")
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=8078)
    ap.add_argument("--exe", type=Path, default=REPO / "bin/SLES_010.90",
                    help="PAL executable, for the collision slope shapes")
    args = ap.parse_args()

    if not args.blb.exists():
        print(f"GAME.BLB not found at {args.blb} (pass --blb)", file=sys.stderr)
        return 1
    if args.blb.resolve() == args.work.resolve():
        print("--work must not be the original GAME.BLB", file=sys.stderr)
        return 1
    try:
        Handler.ws = Workspace(args.blb, args.work, args.iso, args.iso_out,
                               args.port_bin, args.exe)
    except BlbError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1
    server = ThreadingHTTPServer((args.host, args.port), Handler)
    print(f"ClayHammer  : http://{args.host}:{args.port}/hammer/")
    print(f"  simple UI: http://{args.host}:{args.port}/")
    print(f"  original : {args.blb}")
    state = "exists" if args.work.exists() else "created on first save"
    print(f"  edits    : {args.work} ({state})")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print()
    return 0


if __name__ == "__main__":
    sys.exit(main())
