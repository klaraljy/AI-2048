#!/usr/bin/env python3
"""Pack the upstream TDL2048+ 4x6patt weights for the Android APK.

The upstream 4x6patt.w is an 805 MB float32 training file (four 2^24-entry tables plus
coherence accumulators). Android ships only the four value tables, block-quantized to int8
with one float32 scale per block of 16 values. The resulting AI2048Q2 asset is ~84 MB raw
and ~61 MB compressed inside the APK; the native bridge dequantizes it lazily into the
same float32 tables the desktop TDL search uses.

This script is an offline tool, not part of the C++/KIT gate. It needs numpy.

Usage:
  python tools/quantize-tdl-weights.py <input 4x6patt.w> <output .bin> [--block-size 16]
"""

from __future__ import annotations

import argparse
import hashlib
import struct
from pathlib import Path

import numpy as np


TABLE_LENGTH = 1 << 24
TABLE_COUNT = 4


def read_exact(stream, size: int) -> bytes:
    data = stream.read(size)
    if len(data) != size:
        raise ValueError("truncated TDL weight file")
    return data


def quantize(input_path: Path, output_path: Path, block_size: int) -> None:
    if block_size <= 0 or TABLE_LENGTH % block_size != 0:
        raise ValueError("block size must be a positive divisor of 16777216")
    with input_path.open("rb") as source, output_path.open("wb") as output:
        if read_exact(source, 1) != b"\x00":
            raise ValueError("unsupported TDL weight file header")
        count = struct.unpack("<I", read_exact(source, 4))[0]
        if count != TABLE_COUNT:
            raise ValueError(f"expected {TABLE_COUNT} weight tables, found {count}")
        output.write(b"AI2048Q2")
        output.write(struct.pack("<I", count))
        for index in range(count):
            read_exact(source, 1)  # legacy weight-record tag, not needed in the packed asset
            name = read_exact(source, 8)
            block_bytes, length = struct.unpack("<HQ", read_exact(source, 10))
            if length != TABLE_LENGTH or block_bytes != 4:
                raise ValueError(
                    f"table {index}: expected 4-byte values and length {TABLE_LENGTH}, "
                    f"got block_bytes={block_bytes}, length={length}"
                )
            values = np.frombuffer(read_exact(source, length * 4), dtype="<f4")
            rows = values.reshape(-1, block_size)
            scales = (np.max(np.abs(rows), axis=1) / 127.0).astype("<f4")
            scales[scales == 0.0] = 1.0
            quantized = np.rint(rows / scales[:, None]).astype("<i2")
            quantized = np.clip(quantized, -127, 127).astype(np.int8)
            scale_count = length // block_size
            output.write(name)
            output.write(struct.pack("<III", length, block_size, scale_count))
            output.write(scales.tobytes())
            output.write(quantized.tobytes())
            print(
                f"table {index}: name={name.hex()} length={length} "
                f"block={block_size} scale_range=[{scales.min():.3f}, {scales.max():.3f}]"
            )
            # Skip coherence accumulators / extra fields (present in the original 805 MB file).
            while True:
                extra_bytes = read_exact(source, 2)
                extra = struct.unpack("<H", extra_bytes)[0]
                if extra == 0:
                    break
                extra_length = struct.unpack("<Q", read_exact(source, 8))[0]
                read_exact(source, extra * extra_length)
        if source.read(1):
            raise ValueError("unexpected trailing data in TDL weight file")
    digest = hashlib.sha256(output_path.read_bytes()).hexdigest()
    print(f"wrote {output_path} ({output_path.stat().st_size} bytes, sha256={digest})")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--block-size", type=int, default=16)
    args = parser.parse_args()
    quantize(args.input, args.output, args.block_size)


if __name__ == "__main__":
    main()
