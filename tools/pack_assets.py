#!/usr/bin/env python3
"""
Pack JXQY assets into data.dat PAK format.

PAK format:
  Header (16 bytes):
    - "PACKAGE\0" (8 bytes)
    - fileCount (uint32 LE)
    - compressType (uint32 LE) — 0 = uncompressed blocks

  File index (12 bytes per entry, sorted by fileID):
    - fileID (uint32 LE) — hash of relative path
    - offset (uint32 LE) — byte offset of packed data in file
    - fileSize (uint32 LE) — original (decompressed) size

  Packed data per file:
    - Block headers: ceil(fileSize / 65536) × uint16 LE
      (0 = full 64KB block, else = actual block size)
    - Raw block data
"""

import os
import sys
import struct
from pathlib import Path

BLOCK_SIZE = 0x10000  # 64 KB
PAK_HEAD = b"PACKAGE\x00"
COMPRESS_TYPE = 0  # uncompressed


def hash_filename(filename: str) -> int:
    """Reproduce PakFile::hashFileName exactly."""
    # Normalize: forward slash → backslash, uppercase → lowercase
    s = filename.replace("/", "\\")
    result = 0
    for cnt, ch in enumerate(s.encode("utf-8")):
        b = ch
        if ord("A") <= b <= ord("Z"):
            b = b + 0x20
        if b == ord("/"):
            b = ord("\\")
        result = (b * (cnt + 1) + result) % 0x8000000B
        result = ((((result ^ 0xFFFFFFFF) + 1) & 0xFFFFFFFF) << 4) - result
        result &= 0xFFFFFFFF
    result ^= 0x12345678
    return result & 0xFFFFFFFF


def pack_file_data(raw: bytes) -> bytes:
    """Pack a single file into block format (uncompressed)."""
    file_size = len(raw)
    if file_size == 0:
        return b"\x00\x00"  # one block header of 0

    block_count = file_size // BLOCK_SIZE
    if file_size % BLOCK_SIZE > 0:
        block_count += 1

    # Write block size headers (uint16 each)
    headers = bytearray()
    for i in range(block_count):
        if i < block_count - 1:
            headers += struct.pack("<H", 0)  # 0 = full BLOCK_SIZE
        else:
            remaining = file_size - i * BLOCK_SIZE
            if remaining == BLOCK_SIZE:
                headers += struct.pack("<H", 0)
            else:
                headers += struct.pack("<H", remaining)

    return bytes(headers) + raw


def main():
    if len(sys.argv) < 2:
        print(f"Usage: {sys.argv[0]} <assets_dir> [output_file]")
        print(f"  assets_dir: path to jxqy2-assets-main/")
        print(f"  output_file: default 'data.dat'")
        sys.exit(1)

    assets_dir = Path(sys.argv[1])
    output_file = sys.argv[2] if len(sys.argv) > 2 else "data.dat"

    if not assets_dir.is_dir():
        print(f"Error: {assets_dir} is not a directory")
        sys.exit(1)

    # Collect all files (relative paths with backslash separator, like Windows)
    files = []
    skip_dirs = {".git", "__pycache__", ".DS_Store", "video"}  # video excluded for Switch (no FFmpeg)
    skip_files = {"README.md", ".gitignore", ".gitattributes", "vssver.scc"}

    for root, dirs, filenames in os.walk(assets_dir):
        dirs[:] = [d for d in dirs if d not in skip_dirs]
        for fname in filenames:
            if fname in skip_files or fname.startswith("."):
                continue
            full_path = Path(root) / fname
            rel_path = full_path.relative_to(assets_dir)
            # Use backslash separator (as the game expects)
            rel_str = str(rel_path).replace("/", "\\")
            files.append((rel_str, full_path))

    print(f"Found {len(files)} files to pack")

    # Compute hashes and sort by fileID
    entries = []
    hash_collisions = {}
    for rel_str, full_path in files:
        fid = hash_filename(rel_str)
        if fid in hash_collisions:
            print(f"WARNING: hash collision! {rel_str} vs {hash_collisions[fid]}")
        hash_collisions[fid] = rel_str
        file_size = full_path.stat().st_size
        entries.append((fid, rel_str, full_path, file_size))

    # Sort by fileID for binary search
    entries.sort(key=lambda e: e[0])

    file_count = len(entries)
    header_size = 16  # PakHead
    index_size = file_count * 12  # PakFileInfo array
    data_offset_base = header_size + index_size

    # Pre-compute packed data and offsets
    print("Packing files...")
    packed_data_list = []
    current_offset = data_offset_base

    index_entries = []
    for i, (fid, rel_str, full_path, file_size) in enumerate(entries):
        raw = full_path.read_bytes()
        packed = pack_file_data(raw)
        packed_data_list.append(packed)
        index_entries.append((fid, current_offset, file_size))
        current_offset += len(packed)
        if (i + 1) % 500 == 0:
            print(f"  {i + 1}/{file_count} files packed...")

    # Write output
    print(f"Writing {output_file}...")
    with open(output_file, "wb") as f:
        # Header
        f.write(PAK_HEAD)
        f.write(struct.pack("<I", file_count))
        f.write(struct.pack("<I", COMPRESS_TYPE))

        # File index
        for fid, offset, fsize in index_entries:
            f.write(struct.pack("<III", fid, offset, fsize))

        # Packed data
        for packed in packed_data_list:
            f.write(packed)

    total_size = current_offset
    print(f"Done! {output_file}: {total_size:,} bytes ({total_size / 1024 / 1024:.1f} MB)")
    print(f"Packed {file_count} files")


if __name__ == "__main__":
    main()
