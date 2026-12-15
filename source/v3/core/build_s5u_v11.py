#!/usr/bin/env python3
"""Build zero-reflash API v1.1 Stage-1 S5U.BIN (< 2 KiB) + Stage-2 S5UCORE.BIN (<= 26 KiB).

Offline only. Zero camera I/O, zero flash writes, zero Panasonic firmware bytes.
"""
from __future__ import annotations

import hashlib
import pathlib
import struct
import subprocess
import sys
import tempfile
import zlib

HERE = pathlib.Path(__file__).resolve().parent
LOADER_DIR = HERE.parent / "loader"
PLUGINS_DIR = HERE.parent / "plugins"
BUILD_V11 = HERE.parents[1] / ".build" / "v3" / "v11"
sys.path.insert(0, str(LOADER_DIR))

import pack_s5u as packer

STAGE1_PART = 0x07EE7000
STAGE1_BASE = STAGE1_PART + 0x20
STAGE1_LIMIT = 0x07EE8000  # 4 KiB strict Stage-1 ceiling (well under v2.4's 8,160 B limit)

STAGE2_PART = 0x07EE8000   # 4 KiB aligned segment; 64 B S5U1 header sits at 0x07EE8000..0x07EE803F
STAGE2_BASE = STAGE2_PART + 0x40
STAGE2_ENTRY = STAGE2_BASE + 1
STAGE2_LIMIT = 0x07EEDC00  # 23,488 B payload ceiling below reserved 1 KiB CineLook bank (0x07EEDC00..0x07EEDFFF)

ARM_FLAGS = (
    "-target", "armv7-apple-ios10.0", "-march=armv7-r", "-mthumb", "-mfloat-abi=soft",
    "-mabi=aapcs", "-mstack-alignment=8", "-ffixed-r9", "-mno-unaligned-access",
    "-Wno-incompatible-sysroot",
)
C_FLAGS = ("-std=c11", "-Wall", "-Wextra", "-Werror", "-Wframe-larger-than=384", "-Os")
BARE_FLAGS = (
    "-ffreestanding", "-fno-builtin", "-mdynamic-no-pic", "-fno-stack-protector",
    "-fno-unwind-tables", "-fno-asynchronous-unwind-tables", "-fno-jump-tables",
)


def extract_sections(blob: bytes, base_addr: int, limit_addr: int, skip_prefix: int = 0) -> bytes:
    magic, cpu, _, filetype, ncmds, _, flags = struct.unpack_from("<7I", blob)
    if (magic, cpu, filetype) != (0xFEEDFACE, 12, 2) or (flags & 0x200000):
        raise ValueError("expected static non-PIE ARM32 Mach-O")
    sections = {}
    cur = 28
    for _ in range(ncmds):
        cmd, cmdsize = struct.unpack_from("<2I", blob, cur)
        if cmd == 0x01:
            nsects = struct.unpack_from("<I", blob, cur + 48)[0]
            soff = cur + 56
            for _ in range(nsects):
                name, seg, addr, size, off, _, _, relocs, kind, _, _ = struct.unpack_from(
                    "<16s16s9I", blob, soff
                )
                soff += 68
                if size == 0:
                    continue
                name = name.rstrip(b"\0")
                seg = seg.rstrip(b"\0")
                if seg != b"__S5U" or name not in (b"__text", b"__const"):
                    raise ValueError(f"unexpected section {seg!r}/{name!r}")
                if relocs or addr < base_addr or addr + size > limit_addr:
                    raise ValueError(
                        f"invalid section {name!r} @ 0x{addr:08X}+{size} (bounds 0x{base_addr:08X}..0x{limit_addr:08X})"
                    )
                sections[name] = (addr, blob[off : off + size])
        cur += cmdsize

    if b"__text" not in sections or sections[b"__text"][0] != base_addr:
        raise ValueError(f"__text must start at 0x{base_addr:08X}")

    image = bytearray()
    end = base_addr
    for addr, data in sorted(sections.values()):
        if addr < end:
            raise ValueError("overlapping sections")
        image.extend(bytes(addr - end))
        image.extend(data)
        end = addr + len(data)
    if skip_prefix:
        assert image[:skip_prefix] == bytes(skip_prefix), f"first 0x{skip_prefix:X} bytes must be zero"
        payload = bytearray(image[skip_prefix:])
    else:
        payload = image
    if len(payload) % 2:
        payload.append(0)
    return bytes(payload)


def pack_s5u_custom(payload: bytes, entry_addr: int) -> bytes:
    crc = zlib.crc32(payload) & 0xFFFFFFFF
    sha = hashlib.sha256(payload).digest()
    hdr = struct.pack(
        "<IHHIIII32s8s",
        packer.S5U_MAGIC,
        packer.S5U_ABI_VERSION,
        packer.S5U_TARGET_MC801_FW29,
        len(payload),
        entry_addr,
        packer.S5U_FLAG_SHA256,
        crc,
        sha,
        b"\x00" * 8,
    )
    return hdr + payload


def build_stage1(work: pathlib.Path) -> bytes:
    stage_o = work / "stage1_stub.o"
    s1_o = work / "s5u_stage1.o"
    macho = work / "stage1.macho"
    subprocess.run(["xcrun", "clang", *ARM_FLAGS, "-c", str(HERE / "stage.s"), "-o", str(stage_o)], check=True)
    subprocess.run(
        [
            "xcrun", "clang", *ARM_FLAGS, *C_FLAGS, *BARE_FLAGS,
            "-DS5U_CAMERA", f"-I{HERE}", "-fstack-usage",
            "-c", str(HERE / "s5u_stage1.c"), "-o", str(s1_o),
        ],
        check=True,
    )
    subprocess.run(
        [
            "xcrun", "ld", "-arch", "armv7", "-static", "-no_pie", "-no_uuid",
            "-pagezero_size", "0", "-segaddr", "__S5U", hex(STAGE1_PART),
            "-rename_section", "__TEXT", "__cstring", "__S5U", "__const",
            "-rename_section", "__DATA", "__const", "__S5U", "__const",
            "-e", "_s5u_stage", "-o", str(macho), str(stage_o), str(s1_o),
        ],
        check=True,
    )
    payload = extract_sections(macho.read_bytes(), STAGE1_PART, STAGE1_LIMIT, skip_prefix=0x20)
    return packer.pack_s5u(payload)


def build_stage2(work: pathlib.Path) -> bytes:
    stage2_o = work / "stage2_stub.o"
    entry_o = work / "s5u_entry_v11.o"
    host_o = work / "s5p_host_v11.o"
    macho = work / "stage2.macho"
    subprocess.run(["xcrun", "clang", *ARM_FLAGS, "-c", str(HERE / "stage2.s"), "-o", str(stage2_o)], check=True)
    for src, dst in ((HERE / "s5u_entry.c", entry_o), (PLUGINS_DIR / "s5p_host.c", host_o)):
        subprocess.run(
            [
                "xcrun", "clang", *ARM_FLAGS, *C_FLAGS, *BARE_FLAGS,
                "-DS5U_CAMERA", "-DS5U_STAGE2",
                f"-I{HERE}", f"-I{PLUGINS_DIR}", "-fstack-usage",
                "-c", str(src), "-o", str(dst),
            ],
            check=True,
        )
    subprocess.run(
        [
            "xcrun", "ld", "-arch", "armv7", "-static", "-no_pie", "-no_uuid",
            "-pagezero_size", "0", "-segaddr", "__S5U", hex(STAGE2_PART),
            "-rename_section", "__TEXT", "__cstring", "__S5U", "__const",
            "-rename_section", "__DATA", "__const", "__S5U", "__const",
            "-e", "_s5u_stage2", "-o", str(macho), str(stage2_o), str(entry_o), str(host_o),
        ],
        check=True,
    )
    payload = extract_sections(macho.read_bytes(), STAGE2_PART, STAGE2_LIMIT, skip_prefix=0x40)
    return pack_s5u_custom(payload, STAGE2_ENTRY)


def main() -> int:
    BUILD_V11.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as td:
        work = pathlib.Path(td)
        s1_bin = build_stage1(work)
        s2_bin = build_stage2(work)

    s1_out = BUILD_V11 / "S5U.BIN"
    s2_out = BUILD_V11 / "S5UCORE.BIN"
    s1_out.write_bytes(s1_bin)
    s2_out.write_bytes(s2_bin)

    s1_info = packer.verify_s5u(s1_bin)
    s2_plen = len(s2_bin) - 64
    s2_crc = struct.unpack_from("<I", s2_bin, 0x14)[0]
    print(
        f"Stage-1 S5U.BIN     : {len(s1_bin):5d} B (payload {s1_info['payload_len']}/{STAGE1_LIMIT - STAGE1_BASE} B, "
        f"entry=0x{s1_info['entry']:08X}, crc32=0x{s1_info['crc32']:08X})"
    )
    print(
        f"Stage-2 S5UCORE.BIN : {len(s2_bin):5d} B (payload {s2_plen}/{STAGE2_LIMIT - STAGE2_BASE} B, "
        f"entry=0x{STAGE2_ENTRY:08X}, crc32=0x{s2_crc:08X})"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
