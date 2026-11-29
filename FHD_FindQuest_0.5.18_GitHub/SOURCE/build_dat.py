#!/usr/bin/env python3
"""Self-contained SRHD BlockPar compiler/verifier for FHD_FindQuest.
Compiles SOURCE/CFG/{Main.txt, Rus_Lang.txt, Eng_Lang.txt, CacheData.txt}
into Mods/FHD_MODS/FHD_FindQuest/CFG/{Main.dat, Rus/Lang.dat, Eng/Lang.dat, CacheData.dat}
with immediate round-trip verification.

Usage:
    python3 SOURCE/build_dat.py
"""
import struct
import zlib
from pathlib import Path

KEY_BLOCKPAR = 0xB1E8C689
KEY_CACHEDATA = 0xEA8F3F37


def prng_xor(data: bytes, seed: int, key: int) -> bytes:
    state = (seed ^ key) & 0xFFFFFFFF
    if state >= 0x80000000:
        state -= 0x100000000
    out = bytearray(data)
    for i in range(len(out)):
        q = int(state / 127773)
        r = state - q * 127773
        state = 16807 * r - 2836 * q
        if state < 0:
            state += 0x7FFFFFFF
        out[i] ^= ((state - 1) & 0xFF)
    return bytes(out)


def encrypt_dat(raw: bytes, key: int, seed: int = 0xE04A055D) -> bytes:
    payload = b"ZL01" + struct.pack("<I", len(raw)) + zlib.compress(raw, 9)
    crc = zlib.crc32(payload) & 0xFFFFFFFF
    return struct.pack("<II", crc, seed) + prng_xor(payload, seed, key)


def decrypt_dat(data: bytes, key: int) -> bytes:
    crc_stored, seed = struct.unpack_from("<II", data, 0)
    dec = prng_xor(data[8:], seed, key)
    if (zlib.crc32(dec) & 0xFFFFFFFF) != crc_stored:
        raise ValueError("CRC32 mismatch")
    if dec[:4] != b"ZL01":
        return dec
    uncomp_len = struct.unpack_from("<I", dec, 4)[0]
    raw = zlib.decompress(dec[8:])
    if len(raw) != uncomp_len:
        raise ValueError("ZL01 length mismatch")
    return raw


class BPNode:
    def __init__(self, name: str = "", is_block: bool = True, is_sorted: bool = False, value: str = ""):
        self.name = name
        self.is_block = is_block
        self.is_sorted = is_sorted
        self.value = value
        self.children: list[BPNode] = []


def parse_txt(text: str, root_sorted: bool = True) -> BPNode:
    root = BPNode(name="", is_block=True, is_sorted=root_sorted)
    stack = [root]
    lines = text.splitlines()
    i = 0
    while i < len(lines):
        raw_line = lines[i]
        s = raw_line.strip()
        i += 1
        if not s:
            continue
        if s == "}":
            if len(stack) <= 1:
                raise ValueError(f"Unexpected '}}' at line {i}")
            stack.pop()
            continue
        if s.endswith(" ^{") or s.endswith(" ~{"):
            is_sorted = s.endswith(" ^{")
            name = s[:-3].strip()
            node = BPNode(name=name, is_block=True, is_sorted=is_sorted)
            stack[-1].children.append(node)
            stack.append(node)
            continue
        if "=" in s:
            key, val = s.split("=", 1)
            if val == "<<<":
                buf = []
                while i < len(lines) and lines[i].strip() != ">>>":
                    buf.append(lines[i])
                    i += 1
                if i >= len(lines):
                    raise ValueError(f"Unclosed heredoc for {key}")
                i += 1
                val = "\r\n".join(buf)
            stack[-1].children.append(BPNode(name=key, is_block=False, value=val))
            continue
        raise ValueError(f"Unrecognized line {i}: {raw_line!r}")
    if len(stack) != 1:
        raise ValueError("Unclosed block at EOF")
    return root


def encode_wstr(s: str) -> bytes:
    return s.encode("utf-16le") + b"\x00\x00"


def serialize_bp(root: BPNode, is_cachedata: bool = False) -> bytes:
    out = bytearray()
    if is_cachedata:
        def write_cd(node: BPNode):
            out.extend(struct.pack("<I", len(node.children)))
            for c in node.children:
                if c.is_block:
                    out.append(2)
                    out.extend(encode_wstr(c.name))
                    write_cd(c)
                else:
                    out.append(1)
                    out.extend(encode_wstr(c.name))
                    out.extend(encode_wstr(c.value))
        write_cd(root)
        return bytes(out)

    def write_bp(node: BPNode):
        out.append(1 if node.is_sorted else 0)
        out.extend(struct.pack("<I", len(node.children)))
        # Compute duplicate-name metadata (a=index within duplicates, b=1 for first/unique else 0)
        totals: dict[str, int] = {}
        for c in node.children:
            totals[c.name] = totals.get(c.name, 0) + 1
        seen: dict[str, int] = {}
        for c in node.children:
            idx = seen.get(c.name, 0)
            seen[c.name] = idx + 1
            if node.is_sorted:
                out.extend(struct.pack("<II", idx, totals[c.name] if idx == 0 else 0))
            if c.is_block:
                out.append(2)
                out.extend(encode_wstr(c.name))
                write_bp(c)
            else:
                out.append(1)
                out.extend(encode_wstr(c.name))
                out.extend(encode_wstr(c.value))

    write_bp(root)
    return bytes(out)


def main():
    repo_root = Path(__file__).resolve().parent.parent
    src_cfg = repo_root / "SOURCE/CFG"
    dst_cfg = repo_root / "Mods/FHD_MODS/FHD_FindQuest/CFG"

    jobs = [
        (src_cfg / "Main.txt", dst_cfg / "Main.dat", KEY_BLOCKPAR, False, 0xE04A055D),
        (src_cfg / "Rus_Lang.txt", dst_cfg / "Rus/Lang.dat", KEY_BLOCKPAR, False, 0xE04A055D),
        (src_cfg / "Eng_Lang.txt", dst_cfg / "Eng/Lang.dat", KEY_BLOCKPAR, False, 0xE04A055D),
        (src_cfg / "CacheData.txt", dst_cfg / "CacheData.dat", KEY_CACHEDATA, True, 0xBB2DFCE3),
    ]
    for src, dst, key, is_cd, seed in jobs:
        root = parse_txt(src.read_text(encoding="utf-8"), root_sorted=not is_cd)
        raw = serialize_bp(root, is_cachedata=is_cd)
        dat = encrypt_dat(raw, key, seed=seed)
        if decrypt_dat(dat, key) != raw:
            raise RuntimeError(f"Round-trip verification failed for {dst}")
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_bytes(dat)
        print(f"OK: {src.name} -> {dst.relative_to(repo_root)} ({len(dat)} bytes)")


if __name__ == "__main__":
    main()
