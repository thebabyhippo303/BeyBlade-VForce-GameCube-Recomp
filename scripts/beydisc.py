#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (c) 2026 The Beyblade GC Template contributors.
"""The user's GameCube disc: identify it, check it, import it from an archive,
and read its banner. Standard library only; everything it writes goes to the
private work folder, never into this repository.

  beydisc.py check DISC            game ID, main.dol SHA-256, verdict (exit 1 if wrong)
  beydisc.py import ARCHIVE|DISC   stage the disc as WORK/disc/<name>.iso (iso/gcm/7z/zip)
  beydisc.py banner DISC OUT.png   the disc's 96x32 banner as a PNG (launcher cover, icon)
  beydisc.py info DISC             game ID and the banner's title text
"""
import hashlib
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile
import zlib
from pathlib import Path

GAME_ID = "GBTE70"
DOL_SHA256 = "a064c55d3f1f043c2fbe4fbcb5661243bcc357cdbfa2134926469790d79794f0"
GAMES = {
    GAME_ID: ("Beyblade VForce: Super Tournament Battle", DOL_SHA256),
}

REPO = Path(__file__).resolve().parents[1]
WORK = Path(os.environ.get("BEY_WORK") or REPO.parent / "work")


def game_id(disc):
    with open(disc, "rb") as f:
        return f.read(6).decode("ascii", "replace")


def files(disc):
    """{lower-case path: (offset, length)} from the disc's FST."""
    out = {}
    with open(disc, "rb") as f:
        header = f.read(0x440)
        fst_offset, fst_size = struct.unpack(">II", header[0x424:0x42C])
        f.seek(fst_offset)
        fst = f.read(fst_size)
    count = struct.unpack(">I", fst[8:12])[0]
    strings = fst[count * 12:]

    def name(i):
        start = struct.unpack(">I", fst[i * 12:i * 12 + 4])[0] & 0xFFFFFF
        return strings[start:strings.find(b"\0", start)].decode("latin1")

    def walk(first, end, prefix):
        i = first
        while i < end:
            word, a, b = struct.unpack(">III", fst[i * 12:i * 12 + 12])
            if word >> 24:
                walk(i + 1, b, prefix + name(i) + "/")
                i = b
            else:
                out[(prefix + name(i)).lower()] = (a, b)
                i += 1
    walk(1, count, "")
    return out


def read_file(disc, path):
    offset, length = files(disc)[path.lower()]
    with open(disc, "rb") as f:
        f.seek(offset)
        return f.read(length)


def dol_sha256(disc):
    with open(disc, "rb") as f:
        header = f.read(0x440)
        dol = struct.unpack(">I", header[0x420:0x424])[0]
        f.seek(dol)
        h = f.read(0x100)
        offs = struct.unpack(">18I", h[0:72])
        sizes = struct.unpack(">18I", h[0x90:0x90 + 72])
        length = max([0x100] + [o + s for o, s in zip(offs, sizes) if s])
        f.seek(dol)
        return hashlib.sha256(f.read(length)).hexdigest()


def check(disc):
    """(ok, message) for the disc the port was built from."""
    try:
        gid = game_id(disc)
    except OSError as e:
        return False, f"cannot read {disc}: {e}"
    if gid not in GAMES:
        return False, f"game ID {gid!r} is not {GAME_ID} (Beyblade VForce: Super Tournament Battle, USA)"
    title, want = GAMES[gid]
    try:
        digest = dol_sha256(disc)
    except (OSError, struct.error) as e:
        return False, f"cannot read main.dol: {e}"
    if digest != want:
        return False, f"{gid}, but main.dol differs (SHA-256 {digest[:16]}...): another revision is not supported"
    return True, f"{gid} ({title}), main.dol verified"


def is_disc(path):
    try:
        with open(path, "rb") as f:
            head = f.read(0x20)
        return len(head) == 0x20 and struct.unpack(">I", head[0x1C:0x20])[0] == 0xC2339F3D
    except OSError:
        return False


def _find_7z():
    exe = shutil.which("7z")
    if exe:
        return exe
    if os.name == "nt":
        for cand in (r"C:\Program Files\7-Zip\7z.exe", r"C:\Program Files (x86)\7-Zip\7z.exe"):
            if Path(cand).is_file():
                return cand
    return None


def import_disc(src):
    """Stage a disc (or the one disc inside a zip/7z archive) under WORK/disc."""
    src = Path(src)
    dest_dir = WORK / "disc"
    dest_dir.mkdir(parents=True, exist_ok=True)
    if is_disc(src):
        return src
    with open(src, "rb") as f:
        magic = f.read(6)
    if magic.startswith(b"PK\x03\x04"):
        with zipfile.ZipFile(src) as zf:
            discs = [n for n in zf.namelist() if n.lower().endswith((".iso", ".gcm"))]
            if len(discs) != 1:
                raise ValueError(f"expected one .iso/.gcm in {src.name}, found {len(discs)}")
            out = dest_dir / Path(discs[0]).name
            if out.exists() and check(out)[0]:
                return out
            with tempfile.TemporaryDirectory(dir=dest_dir) as tmp:
                part = Path(tmp) / out.name
                with zf.open(discs[0]) as fin, open(part, "wb") as fout:
                    shutil.copyfileobj(fin, fout, length=1 << 20)
                part.replace(out)
            return out
    if not magic.startswith(b"7z\xbc\xaf\x27\x1c"):
        raise ValueError(f"{src.name} is neither a GameCube disc nor a 7z/zip archive")
    sz = _find_7z()
    if not sz:
        raise ValueError("7z is needed to unpack a 7z archive (install p7zip-full or 7-Zip)")
    listing = subprocess.run([sz, "l", "-slt", "-ba", str(src)], capture_output=True, text=True, check=True).stdout
    names = [l[7:] for l in listing.splitlines() if l.startswith("Path = ")]
    discs = [n for n in names if n.lower().endswith((".iso", ".gcm"))]
    if len(discs) != 1:
        raise ValueError(f"expected one .iso/.gcm in {src.name}, found {len(discs)}")
    out = dest_dir / Path(discs[0]).name
    if out.exists() and check(out)[0]:
        return out
    with tempfile.TemporaryDirectory(dir=dest_dir) as tmp:
        subprocess.run([sz, "e", "-y", f"-o{tmp}", str(src), discs[0]], check=True, capture_output=True)
        Path(tmp, Path(discs[0]).name).replace(out)
    return out


def _png(width, height, rgba):
    raw = b"".join(b"\0" + rgba[y * width * 4:(y + 1) * width * 4] for y in range(height))

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def banner(disc):
    """(PNG bytes of the 96x32 banner, title text) from opening.bnr."""
    bnr = read_file(disc, "opening.bnr")
    if bnr[:3] != b"BNR":
        raise ValueError("opening.bnr has no banner")
    w, h = 96, 32
    px = bytearray(w * h * 4)
    i = 0x20
    for ty in range(0, h, 4):
        for tx in range(0, w, 4):
            for y in range(4):
                for x in range(4):
                    v = struct.unpack(">H", bnr[i:i + 2])[0]
                    i += 2
                    if v & 0x8000:
                        r, g, b, a = (v >> 10) & 31, (v >> 5) & 31, v & 31, 255
                        r, g, b = (r << 3) | (r >> 2), (g << 3) | (g >> 2), (b << 3) | (b >> 2)
                    else:
                        a = ((v >> 12) & 7) * 255 // 7
                        r, g, b = ((v >> 8) & 15) * 17, ((v >> 4) & 15) * 17, (v & 15) * 17
                    o = ((ty + y) * w + tx + x) * 4
                    px[o:o + 4] = bytes((r, g, b, a))
    title = bnr[0x1860:0x18A0].split(b"\0")[0].decode("latin1").strip() or bnr[0x1820:0x1840].split(b"\0")[0].decode("latin1")
    return _png(w, h, bytes(px)), title


def main(argv):
    if len(argv) < 3:
        print(__doc__.strip())
        return 2
    cmd, disc = argv[1], argv[2]
    if cmd == "check":
        ok, msg = check(disc)
        print(("ok: " if ok else "wrong disc: ") + msg)
        return 0 if ok else 1
    if cmd == "import":
        try:
            path = import_disc(disc)
        except (ValueError, OSError, subprocess.CalledProcessError) as e:
            print(f"import failed: {e}", file=sys.stderr)
            return 1
        ok, msg = check(path)
        print(path)
        print(("ok: " if ok else "wrong disc: ") + msg, file=sys.stderr)
        return 0 if ok else 1
    if cmd == "banner":
        png, _ = banner(disc)
        Path(argv[3]).write_bytes(png)
        return 0
    if cmd == "info":
        print(game_id(disc), banner(disc)[1])
        return 0
    print(__doc__.strip())
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
