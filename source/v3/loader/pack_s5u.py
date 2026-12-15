#!/usr/bin/env python3
"""Package a raw ARMv7-R Thumb-2 payload into S5U.BIN (64-byte header + payload).

Canonical header policy (shared with 2 KiB SD loader and macOS RAM CLI):
  +0x00 (4B): Magic ASCII "S5U1" (0x31553553)
  +0x04 (2B): Loader ABI version (1)
  +0x06 (2B): Target camera & FW ID (MC801 FW 2.9 = 0x8012)
  +0x08 (4B): Payload byte length (even, 64 <= payload_len <= 122880 / 0x1E000)
  +0x0C (4B): Entry address (0x07EE7021, Thumb bit set)
  +0x10 (4B): Flags (bit 0 = SHA-256 digest populated; bits 1..31 must be 0)
  +0x14 (4B): CRC-32/ISO-HDLC over payload bytes [64 .. 64 + payload_len)
  +0x18 (32B): SHA-256 digest if flags&1 else all zero
  +0x38 (8B): Reserved (must be all zero)
"""
from __future__ import annotations

import hashlib
import pathlib
import struct
import sys
import zlib

S5U_MAGIC = 0x31553553       # "S5U1"
S5U_ABI_VERSION = 1
S5U_TARGET_MC801_FW29 = 0x8012
S5U_ENTRY_ADDR = 0x07EE7021
S5U_HEADER_SIZE = 64
S5U_MIN_PAYLOAD = 64
S5U_MAX_PAYLOAD = 0x1E000    # 122,880 bytes (0x07EE7020..0x07F05020, strictly < 0x07F06000)
S5U_FLAG_SHA256 = 0x00000001


def pack_s5u(
    payload: bytes,
    entry_addr: int = S5U_ENTRY_ADDR,
    target_id: int = S5U_TARGET_MC801_FW29,
    abi_version: int = S5U_ABI_VERSION,
) -> bytes:
    if len(payload) < S5U_MIN_PAYLOAD or len(payload) > S5U_MAX_PAYLOAD or (len(payload) & 1):
        raise ValueError(
            f"payload length {len(payload)} must be even and in [{S5U_MIN_PAYLOAD}, {S5U_MAX_PAYLOAD}]"
        )
    if entry_addr != S5U_ENTRY_ADDR:
        raise ValueError(f"entry_addr must be 0x{S5U_ENTRY_ADDR:08X}, got 0x{entry_addr:08X}")
    crc = zlib.crc32(payload) & 0xFFFFFFFF
    sha = hashlib.sha256(payload).digest()
    hdr = struct.pack(
        "<IHHIIII32s8s",
        S5U_MAGIC,
        abi_version,
        target_id,
        len(payload),
        entry_addr,
        S5U_FLAG_SHA256,
        crc,
        sha,
        b"\x00" * 8,
    )
    assert len(hdr) == S5U_HEADER_SIZE
    return hdr + payload


def verify_s5u(blob: bytes) -> dict:
    if len(blob) < S5U_HEADER_SIZE + S5U_MIN_PAYLOAD:
        raise ValueError("S5U.BIN too small")
    magic, abi, target, plen, entry, flags, crc, sha, rsv = struct.unpack_from(
        "<IHHIIII32s8s", blob, 0
    )
    if magic != S5U_MAGIC:
        raise ValueError(f"bad magic: 0x{magic:08X}")
    if abi != S5U_ABI_VERSION:
        raise ValueError(f"unsupported ABI: {abi}")
    if target != S5U_TARGET_MC801_FW29:
        raise ValueError(f"unsupported target: 0x{target:04X}")
    if plen < S5U_MIN_PAYLOAD or plen > S5U_MAX_PAYLOAD or (plen & 1):
        raise ValueError(f"payload length out of bounds or odd: {plen}")
    if len(blob) != S5U_HEADER_SIZE + plen:
        raise ValueError(f"file length mismatch: {len(blob)} != {S5U_HEADER_SIZE + plen}")
    if entry != S5U_ENTRY_ADDR:
        raise ValueError(f"bad entry: 0x{entry:08X}")
    if flags & ~S5U_FLAG_SHA256:
        raise ValueError(f"unknown flags: 0x{flags:08X}")
    if rsv != b"\x00" * 8:
        raise ValueError("non-zero reserved bytes")
    payload = blob[S5U_HEADER_SIZE:]
    got_crc = zlib.crc32(payload) & 0xFFFFFFFF
    if got_crc != crc:
        raise ValueError(f"CRC-32 mismatch: 0x{got_crc:08X} != 0x{crc:08X}")
    got_sha = hashlib.sha256(payload).digest()
    if flags & S5U_FLAG_SHA256:
        if got_sha != sha:
            raise ValueError("SHA-256 mismatch")
    else:
        if sha != b"\x00" * 32:
            raise ValueError("SHA-256 field must be zero when flag bit 0 is clear")
    return {
        "abi": abi,
        "target": target,
        "payload_len": plen,
        "entry": entry,
        "crc32": crc,
        "sha256": got_sha.hex(),
    }


def main() -> int:
    if len(sys.argv) != 3:
        print(f"Usage: {sys.argv[0]} <input_raw.bin> <output_S5U.BIN>", file=sys.stderr)
        return 1
    src = pathlib.Path(sys.argv[1])
    dst = pathlib.Path(sys.argv[2])
    blob = pack_s5u(src.read_bytes())
    info = verify_s5u(blob)
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_bytes(blob)
    print(
        f"Packed {dst} ({len(blob)} bytes: 64B header + {info['payload_len']}B payload, "
        f"crc32=0x{info['crc32']:08X}, sha256={info['sha256'][:16]}...)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
