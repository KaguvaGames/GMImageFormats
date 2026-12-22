"""Writes a PSD as Photoshop saves one with "Maximize compatibility": the merged picture, its colours blended with white
where it is see-through (readers take the white out again). python tools/refs/make_psd.py <picture.png> <out.psd>"""
import struct, sys
from PIL import Image

im = Image.open(sys.argv[1]).convert('RGBA')
w, h = im.size
px = list(im.getdata())
out = bytearray(b'8BPS' + struct.pack('>H', 1) + bytes(6) + struct.pack('>HIIHH', 4, h, w, 8, 3))
out += struct.pack('>I', 0) * 3  # colour mode data, image resources, layers: none
out += struct.pack('>H', 0)      # raw channels
for c in range(4):
    for r, g, b, a in px:
        v = (r, g, b, a)[c]
        out.append(v if c == 3 else round(v * a / 255 + 255 * (1 - a / 255)))
open(sys.argv[2], 'wb').write(out)

# what stb_image (and so GMImageFormats) gets back: the largest and average difference against the original
worst = total = n = 0
for i, (r, g, b, a) in enumerate(px):
    if a == 0:
        continue
    for c, v in enumerate((r, g, b)):
        m = round(v * a / 255 + 255 * (1 - a / 255))
        if a != 255:
            ra = 1.0 / (a / 255.0)
            m = int(m * ra + 255.0 * (1 - ra)) & 255
        worst = max(worst, abs(m - v)); total += abs(m - v); n += 1
print(f'{sys.argv[2]}: {len(out)} bytes; back: max {worst}, mean {total / max(1, n * 4 / 3):.3f}')
