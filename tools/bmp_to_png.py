#!/usr/bin/env python3

import struct
import sys
import zlib
from pathlib import Path


def read_bmp(path):
    data = path.read_bytes()
    if data[:2] != b"BM" or len(data) < 54:
        raise ValueError(f"{path} is not a BMP file")

    pixel_offset = struct.unpack_from("<I", data, 10)[0]
    dib_size = struct.unpack_from("<I", data, 14)[0]
    if dib_size < 40:
        raise ValueError(f"{path} has an unsupported DIB header")

    width, height, planes, bpp = struct.unpack_from("<iiHH", data, 18)
    if width != 240 or height != 240 or planes != 1 or bpp != 24:
        raise ValueError(
            f"{path} must be a 240x240 24-bit BMP "
            f"(got {width}x{height}, planes={planes}, bpp={bpp})"
        )

    row_stride = width * 3
    if row_stride % 4:
        row_stride += 4 - (row_stride % 4)

    rows = []
    for y in range(height):
        source_y = height - 1 - y
        source = pixel_offset + source_y * row_stride
        row = bytearray(b"\x00")
        for x in range(width):
            blue, green, red = data[source + x * 3:source + x * 3 + 3]
            dx = x - 119.5
            dy = y - 119.5
            alpha = 255 if dx * dx + dy * dy <= 120.0 * 120.0 else 0
            row.extend((red, green, blue, alpha))
        rows.append(bytes(row))

    return width, height, b"".join(rows)


def png_chunk(chunk_type, payload):
    checksum = zlib.crc32(chunk_type)
    checksum = zlib.crc32(payload, checksum) & 0xffffffff
    return (
        struct.pack(">I", len(payload))
        + chunk_type
        + payload
        + struct.pack(">I", checksum)
    )


def write_png(path, width, height, rgba_rows):
    header = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    payload = (
        b"\x89PNG\r\n\x1a\n"
        + png_chunk(b"IHDR", header)
        + png_chunk(b"IDAT", zlib.compress(rgba_rows, 9))
        + png_chunk(b"IEND", b"")
    )
    path.write_bytes(payload)


def main():
    source_dir = Path(sys.argv[1] if len(sys.argv) > 1 else "build/ui-snapshots")
    output_dir = source_dir / "png"
    output_dir.mkdir(parents=True, exist_ok=True)

    bmp_files = sorted(source_dir.glob("*.bmp"))
    if not bmp_files:
        raise SystemExit(f"No BMP snapshots found in {source_dir}")

    for bmp in bmp_files:
        width, height, rows = read_bmp(bmp)
        output = output_dir / f"{bmp.stem}.png"
        write_png(output, width, height, rows)
        print(output)


if __name__ == "__main__":
    main()
