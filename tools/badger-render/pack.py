"""Packs the rendered frames into the web files in public/badger. Usage: pack.py <folder with sheet/ and front, tail and paw .png>"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

src, out = Path(sys.argv[1]), Path(__file__).resolve().parents[2] / 'public/badger'
out.mkdir(parents=True, exist_ok=True)
COLS, ROWS = 11, 5
w, h = Image.open(src / 'sheet/open-00-00.png').size
# Closed-eye frames only hold the band around the eyes; BadgerPeek.vue uses the same numbers.
top, bottom = int(.25 * h), int(.65 * h)
opened, shut = Image.new('RGBA', (w * COLS, h * ROWS)), Image.new('RGBA', (w * COLS, (bottom - top) * ROWS))
for y in range(ROWS):
    for x in range(COLS):
        opened.paste(Image.open(src / f'sheet/open-{y:02}-{x:02}.png'), (x * w, y * h))
        shut.paste(Image.open(src / f'sheet/shut-{y:02}-{x:02}.png').crop((0, top, w, bottom)), (x * w, y * (bottom - top)))
opened.save(out / 'turn.webp', quality=58, alpha_quality=60, method=6)
shut.save(out / 'blink.webp', quality=45, alpha_quality=40, method=6)

# Depth, head and eyeball map at half size. Empty space takes the values of the nearest fur, so edges move with it.
mw, mh = w // 2, h // 2
maps = Image.new('RGB', (mw * COLS, mh * ROWS))
for y in range(ROWS):
    for x in range(COLS):
        im = Image.open(src / f'sheet/maps-{y:02}-{x:02}.png')
        a = np.asarray(im, np.float32)
        rgb, weight = a[..., :3] * (a[..., 3:] / 255), a[..., 3] / 255
        total, filled = np.zeros((h, w, 2), np.float32), np.zeros((h, w), np.float32)
        for radius in (2, 6, 16, 48, 120):  # the nearest fur counts most
            total += gaussian_filter(rgb[..., :2], (radius, radius, 0)) / radius ** 3
            filled += gaussian_filter(weight, radius) / radius ** 3
        smooth = total / np.maximum(filled, 1e-9)[..., None]
        cell = np.dstack([smooth, rgb[..., 2]]).clip(0, 255).round().astype(np.uint8)
        maps.paste(Image.fromarray(cell).resize((mw, mh), Image.BOX), (x * mw, y * mh))
maps.save(out / 'map.webp', lossless=True, method=6)

for name, quality in (('front', 86), ('tail', 84), ('paw', 86)):
    Image.open(src / f'{name}.png').save(out / f'{name}.webp', quality=quality, method=6)
for f in sorted(out.iterdir()):
    print(f.name, Image.open(f).size, f.stat().st_size // 1024, 'KB')
