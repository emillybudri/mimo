# Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
import sys

from PIL import Image


def rounded(x, y, x0, y0, x1, y1, r):
    cx = min(max(x, x0 + r), x1 - r)
    cy = min(max(y, y0 + r), y1 - r)
    return (x - cx) ** 2 + (y - cy) ** 2 <= r * r


def draw(size):
    img = Image.new("RGBA", (size, size))
    s = float(size)
    px = img.load()
    for y in range(size):
        for x in range(size):
            bg = fg = 0
            for sy in range(4):
                for sx in range(4):
                    fx, fy = x + (sx + 0.5) / 4, y + (sy + 0.5) / 4
                    if not rounded(fx, fy, 0, 0, s, s, s * 0.28):
                        continue
                    bg += 1
                    card = rounded(fx, fy, s * 0.2, s * 0.2, s * 0.62, s * 0.5, s * 0.08)
                    dot = (fx - s * 0.66) ** 2 + (fy - s * 0.68) ** 2 <= (s * 0.15) ** 2
                    fg += card or dot
            w = fg / bg if bg else 0
            color = tuple(round(c + (255 - c) * w) for c in (214, 51, 108))
            px[x, y] = color + (round(bg / 16 * 255),)
    return img


sizes = [16, 20, 24, 32, 40, 48, 64, 256]
big = draw(256)
big.save(sys.argv[1], sizes=[(n, n) for n in sizes], append_images=[draw(n) for n in sizes[:-1]])
if len(sys.argv) > 2:
    big.save(sys.argv[2])
