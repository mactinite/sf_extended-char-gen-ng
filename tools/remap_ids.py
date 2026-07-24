"""Remap Address Library V1 IDs (game <= 1.14.74) to V2 IDs (game >= 1.15.216).

The V2 library regenerated the ID space, so plugin code carrying raw V1
REL::IDs must be remapped. Strategy: libxse's IDs*.h headers annotate every
remapped ID with its V1 ID in a trailing comment (`REL::ID X{ new };  // old`),
giving thousands of (oldID, newID) anchor pairs. Old bin (format 2, delta
encoded) maps oldID -> 1.14.74 offset; new bin (format 5, flat u32 array
indexed by ID) maps newID -> current-exe offset. Anchors around a target's old
offset estimate the code-shift delta; a candidate new offset only counts when
it lands exactly on a known function start in the V2 table.

Usage:
    python tools/remap_ids.py <oldID> [<oldID> ...]
"""

from __future__ import annotations

import io
import re
import struct
import sys
from pathlib import Path

DATA = Path(r"D:/Modlists/starfield/mods/Address Library for SFSE Plugins/SFSE/Plugins")
OLD_BIN = DATA / "versionlib-1-14-74-0.bin"
NEW_BIN = DATA / "versionlib-1-16-244-0.bin"
LIBXSE_INCLUDE = Path(__file__).resolve().parent.parent / "lib/commonlibsf/include"


def parse_v1(path: Path) -> dict[int, int]:
    """Format-2 bin: delta-encoded (id, offset) records -> {id: offset}."""
    f = io.BytesIO(path.read_bytes())
    fmt, = struct.unpack("<I", f.read(4))
    assert fmt == 2, fmt
    f.read(16)  # version[4]
    namelen, = struct.unpack("<I", f.read(4))
    f.read(namelen)
    ptr_size, count = struct.unpack("<II", f.read(8))

    def u8():   return struct.unpack("<B", f.read(1))[0]
    def u16():  return struct.unpack("<H", f.read(2))[0]
    def u32():  return struct.unpack("<I", f.read(4))[0]
    def u64():  return struct.unpack("<Q", f.read(8))[0]

    out: dict[int, int] = {}
    prev_id = prev_off = 0
    for _ in range(count):
        t = u8()
        lo, hi = t & 0xF, t >> 4
        if   lo == 0: ident = u64()
        elif lo == 1: ident = prev_id + 1
        elif lo == 2: ident = prev_id + u8()
        elif lo == 3: ident = prev_id - u8()
        elif lo == 4: ident = prev_id + u16()
        elif lo == 5: ident = prev_id - u16()
        elif lo == 6: ident = u16()
        elif lo == 7: ident = u32()
        else: raise ValueError(f"id type {lo}")
        tmp = (prev_off // ptr_size) if (hi & 8) else prev_off
        h = hi & 7
        if   h == 0: off = u64()
        elif h == 1: off = tmp + 1
        elif h == 2: off = tmp + u8()
        elif h == 3: off = tmp - u8()
        elif h == 4: off = tmp + u16()
        elif h == 5: off = tmp - u16()
        elif h == 6: off = u16()
        elif h == 7: off = u32()
        else: raise ValueError(f"off type {h}")
        if hi & 8:
            off *= ptr_size
        out[ident] = off
        prev_id, prev_off = ident, off
    return out


def parse_v5(path: Path) -> list[int]:
    """Format-5 bin: flat u32 offset array, index == ID."""
    raw = path.read_bytes()
    fmt, = struct.unpack_from("<i", raw, 0)
    assert fmt == 5, fmt
    # header: i32 fmt, u32 gameVersion[4], char name[64], i32 ptrSize, i32 dataFormat, i32 offsetCount
    count, = struct.unpack_from("<i", raw, 4 + 16 + 64 + 8)
    base = 4 + 16 + 64 + 12
    return list(struct.unpack_from(f"<{count}I", raw, base))


ANCHOR_RE = re.compile(r"REL::ID\s+\w+\{\s*(\d+)\s*\};?\s*//\s*(\d+)")
OLD_IDS_DIR = Path(r"D:/Modlists/starfield/tools/sf_extended_chargen/extern/CommonLibSF/include/RE")

NAMESPACE_RE = re.compile(r"namespace\s+([\w:]+)")
ENTRY_RE = re.compile(r"REL::ID\s+(\w+)\{\s*(\d+)\s*\}")


def named_ids(path: Path) -> dict[str, int]:
    """qualified-name -> ID from an IDs.h-style header (tracks namespace nesting)."""
    out: dict[str, int] = {}
    stack: list[str] = []
    depth_at: list[int] = []
    depth = 0
    pending: str | None = None
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        m = NAMESPACE_RE.search(line)
        if m:
            pending = m.group(1)
        for ch in line:
            if ch == "{":
                depth += 1
                if pending is not None:
                    stack.append(pending)
                    depth_at.append(depth)
                    pending = None
            elif ch == "}":
                if depth_at and depth_at[-1] == depth:
                    stack.pop()
                    depth_at.pop()
                depth -= 1
        for em in ENTRY_RE.finditer(line):
            out["::".join([*stack, em.group(1)])] = int(em.group(2))
    return out


def anchors_from_headers(include_dir: Path) -> list[tuple[int, int]]:
    """(oldID, newID) anchor pairs: explicit `// old` comments in libxse headers
    PLUS a qualified-name join between the old CommonLibSF IDs.h and libxse's
    (functions only — RTTI/vtables are data-section and shift differently)."""
    pairs = set()
    for h in include_dir.rglob("*.h"):
        for m in ANCHOR_RE.finditer(h.read_text(encoding="utf-8", errors="replace")):
            new, old = int(m.group(1)), int(m.group(2))
            if new:  # 0 = placeholder, not remapped upstream
                pairs.add((old, new))
    old_named = named_ids(OLD_IDS_DIR / "IDs.h")
    new_named = named_ids(include_dir / "RE/IDs.h")
    joined = 0
    for name, old_id in old_named.items():
        new_id = new_named.get(name)
        if new_id:
            pairs.add((old_id, new_id))
            joined += 1
    print(f"name-join added {joined} anchor pairs")
    return sorted(pairs)


def main(targets: list[int]) -> None:
    old_map = parse_v1(OLD_BIN)
    new_arr = parse_v5(NEW_BIN)
    new_off2id: dict[int, int] = {}
    for i, off in enumerate(new_arr):
        new_off2id.setdefault(off, i)

    anchors = []
    for old_id, new_id in anchors_from_headers(LIBXSE_INCLUDE):
        old_off = old_map.get(old_id)
        new_off = new_arr[new_id] if new_id < len(new_arr) else None
        if old_off and new_off:
            anchors.append((old_off, new_off, old_id, new_id))
    anchors.sort()
    print(f"v1 ids={len(old_map)}  v2 ids={len(new_arr)}  usable anchors={len(anchors)}")

    old_offs = [a[0] for a in anchors]
    import bisect
    for tid in targets:
        t_off = old_map.get(tid)
        if t_off is None:
            print(f"old {tid}: NOT IN v1 bin")
            continue
        i = bisect.bisect_left(old_offs, t_off)
        near = anchors[max(0, i - 3):i + 3]
        candidates: dict[int, list] = {}
        for a_old, a_new, a_oid, a_nid in near:
            cand = t_off + (a_new - a_old)
            nid = new_off2id.get(cand)
            if nid is not None:
                candidates.setdefault(nid, []).append((a_oid, a_nid, a_new - a_old))
        print(f"old {tid} (offset {t_off:#x}):")
        if not candidates:
            print("    no candidate landed on a known v2 function start")
            for a_old, a_new, a_oid, a_nid in near:
                print(f"    anchor old {a_oid}@{a_old:#x} -> new {a_nid}@{a_new:#x} delta {a_new - a_old:+#x}")
            continue
        for nid, votes in sorted(candidates.items(), key=lambda kv: -len(kv[1])):
            print(f"    new ID {nid} @ {new_arr[nid]:#x}  votes={len(votes)} "
                  f"deltas={sorted({v[2] for v in votes})}")


if __name__ == "__main__":
    main([int(x) for x in sys.argv[1:]] or [151391, 72399, 879512, 166314])
