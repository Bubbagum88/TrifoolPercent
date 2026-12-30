#!/usr/bin/env python3
"""Write placeholder PNGs for the Ending scene textures that Triforce% did not publish.

Ending.blend references ~22 images under //textures/ (clouds, grass, marble, pillar
trims, the Kokiri beta trims and more). The triforce-percent repo does not ship them,
and Fast64 refuses to export a material whose image is zero-size, so this script fills
the gaps with simple procedural stand-ins. Any file that already exists is left alone,
so dropping the real textures into the same folder wins. Mirrors
scenes/triforce_chamber/make_placeholder_textures.py.

Usage: make_placeholder_textures.py <textures dir>
"""

import random
import struct
import sys
import zlib
from pathlib import Path


def write_png(path: Path, width: int, height: int, pixel) -> None:
    rows = bytearray()
    for y in range(height):
        rows.append(0)
        for x in range(width):
            rows.extend(pixel(x, y))

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(bytes(rows), 9))
    png += chunk(b"IEND", b"")
    path.write_bytes(png)


def solid(rgba):
    def px(x, y):
        return rgba
    return px


def noise(seed, base):
    rng = random.Random(seed)
    grid = [[rng.randint(-20, 20) for _ in range(32)] for _ in range(32)]

    def px(x, y):
        n = grid[y % 32][x % 32]
        r, g, b = base
        return (max(0, min(255, r + n)), max(0, min(255, g + n)), max(0, min(255, b + n)), 255)
    return px


def bricks(x, y):
    row = y // 8
    bx = (x + (8 if row % 2 else 0)) % 16
    if y % 8 == 7 or bx == 15:
        return (96, 78, 52, 255)
    shade = 20 if (x * 7 + y * 13) % 11 < 3 else 0
    return (196 - shade, 164 - shade, 104 - shade, 255)


# 32x32 placeholders colored to roughly match what each material wants, so if a
# material's UV ends up visible in testing it is at least not a jarring color.
PLACEHOLDERS = {
    "000170B8_32x32_rgba16.png": noise(1, (120, 170, 230)),
    "COS-0x10F08_32x32_RGBA16.png": noise(2, (60, 110, 200)),
    "Beta_Triforce_Bricks_01_1.png": bricks,
    "Beta_Triforce_Bricks_01_2.png": bricks,
    "Sacred_Brick_00.png": bricks,
    "Sacred_Clouds_00.png": noise(3, (210, 220, 240)),
    "Sacred_Clouds_01.png": noise(4, (200, 210, 235)),
    "Sacred_Flower_00.png": solid((230, 180, 210, 255)),
    "Sacred_Grass_00.png": noise(5, (90, 150, 70)),
    "Sacred_Grass_Side_00.png": noise(6, (80, 130, 60)),
    "Sacred_Grass_Trim_00.png": noise(7, (85, 140, 65)),
    "Sacred_Grass_Trim_01.png": noise(8, (85, 140, 65)),
    "Sacred_Island_Side_00.png": noise(9, (150, 130, 90)),
    "Sacred_Marble_00.png": noise(10, (220, 215, 205)),
    "Sacred_Pillar_00.png": noise(11, (220, 215, 205)),
    "Sacred_Tile_00_1.png": noise(12, (200, 196, 180)),
    "Sacred_Triforce_Pillar_00_1.png": noise(13, (210, 190, 120)),
    "Sacred_Triforce_Pillar_00_2.png": noise(14, (210, 190, 120)),
    "Sacred_Triforce_Trim_00_1.png": noise(15, (220, 200, 130)),
    "Tile_1.png": noise(16, (200, 196, 180)),
    "Tile_Grassy.png": noise(17, (120, 150, 90)),
    "Z2_KEIKOKU (1).png": noise(18, (140, 120, 100)),
    "Z2_KEIKOKU (20).png": noise(19, (140, 120, 100)),
    "Z2_ROMANYMAE (2).png": noise(20, (160, 140, 110)),
    "Brick.bmp": None,
}


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__)
        return 1
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    for name, pixel in PLACEHOLDERS.items():
        path = out / name
        if pixel is None or path.exists():
            continue
        write_png(path, 32, 32, pixel)
        print(f"placeholder: {path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
