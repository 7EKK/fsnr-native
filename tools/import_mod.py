#!/usr/bin/env python3
"""Extract local data-only resources from a user-supplied mod PE DLL.
Does not execute, copy into the project, or distribute any Windows code."""
import argparse
import struct
from pathlib import Path

def resources(data):
    def u16(o):
        return struct.unpack_from("<H", data, o)[0]
    def u32(o):
        return struct.unpack_from("<I", data, o)[0]
    if data[:2] != b"MZ":
        raise ValueError("not a PE file")
    pe = u32(0x3c)
    if data[pe:pe + 4] != b"PE\0\0":
        raise ValueError("not a PE file")
    opt = pe + 24
    magic = u16(opt)
    if magic not in (0x10b, 0x20b):
        raise ValueError("unsupported PE format")
    directory = opt + (112 if magic == 0x20b else 96)
    resource_rva = u32(directory + 16)
    resource_size = u32(directory + 20)
    if not resource_rva or not resource_size:
        raise ValueError("no PE resources")
    sections = []
    start = opt + u16(pe + 20)
    for i in range(u16(pe + 6)):
        vsize, va, rawsize, raw = struct.unpack_from("<IIII", data, start + 40*i + 8)
        sections.append((va, rawsize, raw))
    def offset(rva, size):
        for va, length, raw in sections:
            delta = rva - va
            if 0 <= delta <= length and size <= length - delta and raw + delta + size <= len(data):
                return raw + delta
        raise ValueError("resource outside mapped PE data")
    base = offset(resource_rva, resource_size)
    def rel(pos, size):
        if pos < 0 or size < 0 or pos + size > resource_size:
            raise ValueError("resource directory outside section")
        return base + pos
    def entries(pos):
        head = rel(pos, 16)
        count = u16(head+12) + u16(head+14)
        table = rel(pos+16, count*8)
        for i in range(count):
            name, child = struct.unpack_from("<II", data, table + 8*i)
            if name & 0x80000000:
                n = name & 0x7fffffff
                length = u16(rel(n, 2))
                s = rel(n+2, length*2)
                name = data[s:s+length*2].decode("utf-16le")
            yield name, child
    result = {}
    for kind, types in entries(0):
        if kind != 10 or not types & 0x80000000:
            continue
        for name, langs in entries(types & 0x7fffffff):
            if not isinstance(name, str) or not langs & 0x80000000:
                continue
            for language, leaf in entries(langs & 0x7fffffff):
                if leaf & 0x80000000:
                    continue
                rva, size = struct.unpack_from("<II", data, rel(leaf, 16))
                p = offset(rva, size)
                result.setdefault(name, data[p:p+size])
    return result

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("dll", type=Path, help="local restoration mod WINMM.dll (not system winmm.dll)")
    p.add_argument("data_dir", type=Path)
    p.add_argument("--edition", type=int, choices=(0,1,2,3), required=True)
    p.add_argument("--translation", type=int, choices=(0,1,2), default=0)
    p.add_argument("--name", type=int, choices=(0,1,2), default=0)
    p.add_argument("--violence", type=int, choices=(0,1), default=0)
    p.add_argument("--music", type=int, choices=(0,1,2,3), required=True)
    a = p.parse_args()
    r = resources(a.dll.read_bytes())
    routes = r.get("FSN_CONTENT_ROUTES")
    if routes is None:
        p.error("FSN_CONTENT_ROUTES missing; select the mod DLL")
    rows = routes.decode("utf-8").splitlines()
    if not rows or rows[0] != "profile\tpath\ttarget":
        p.error("unsupported route table format")
    profile = 3 * (2 * int(a.edition != 3) + a.violence) + a.translation + 12 * a.name
    ids = {str(profile)}
    if a.music:
        ids.add(f"music:{a.music}")
    selected = set()
    for row in rows[1:]:
        fields = row.split("\t")
        if len(fields) != 3:
            p.error("malformed route row")
        selected.add(fields[0])
    if not ids <= selected:
        p.error("selected profiles missing")
    a.data_dir.mkdir(parents=True, exist_ok=True)
    (a.data_dir / "fsnr-mod-routes.tsv").write_bytes(routes)
    for key, filename in (("FSN_CUSTOM_MESSAGES", "fsnr-mod-messages.tsv"),
                          ("FSN_CG_PATCH_DOMAIN_REPAIRS", "fsnr-mod-cg-repairs.tsv")):
        if key in r:
            (a.data_dir / filename).write_bytes(r[key])
        else:
            (a.data_dir / filename).unlink(missing_ok=True)
    cfg = "\n".join(f"{k}={getattr(a,k)}" for k in ("edition","translation","name","violence","music")) + "\n"
    (a.data_dir / "fsnr-mod.ini").write_text(cfg, encoding="utf-8")
    print(f"Imported {len(rows)-1} routes; content profile {profile}, music {a.music}.")
    print("Copy fsnr-mod*.tsv and fsnr-mod.ini beside the modified game archives.")

if __name__ == "__main__":
    main()
