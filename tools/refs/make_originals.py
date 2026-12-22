"""Step 1 of the reference files: the PNG originals (and the formats Pillow writes: TGA, BMP, QOI, GIF).

    python tools/refs/make_originals.py <work folder>

Then tools/refs/encode_linux.sh (cwebp, avifenc, cjxl, ImageMagick and their decoders) on Linux, tools/refs/encode_mac.sh
(HEIC with Apple's sips) on a Mac, and tools/refs/make_manifest.py, which puts everything into the demo's datafiles.
"""
import math, pathlib, struct, sys

from PIL import Image, ImageDraw

W = pathlib.Path(sys.argv[1])
(W / 'src').mkdir(parents=True, exist_ok=True)
(W / 'ref').mkdir(parents=True, exist_ok=True)


def photo(w, h):
    """Something like a photo: soft gradients, a sun, hills, a few hard edges"""
    im = Image.new('RGB', (w, h))
    px = im.load()
    for y in range(h):
        for x in range(w):
            t = y / h
            r = int(70 + 120 * t + 20 * math.sin(x * 0.05))
            g = int(120 + 80 * t)
            b = int(230 - 90 * t)
            hill = h * 0.62 + 14 * math.sin(x * 0.045) + 8 * math.sin(x * 0.13 + 1)
            if y > hill:
                d = (y - hill) / (h - hill + 1)
                r, g, b = int(60 + 60 * d + 25 * math.sin(x * 0.3) * (1 - d)), int(150 - 40 * d), int(60 + 20 * d)
            sx, sy = w * 0.72, h * 0.28
            dist = math.hypot(x - sx, y - sy)
            if dist < h * 0.13:
                r, g, b = 255, 225, 120
            elif dist < h * 0.2:
                k = (h * 0.2 - dist) / (h * 0.07)
                r, g, b = int(r + (255 - r) * k * 0.6), int(g + (220 - g) * k * 0.6), int(b + (140 - b) * k * 0.6)
            px[x, y] = (max(0, min(255, r)), max(0, min(255, g)), max(0, min(255, b)))
    d = ImageDraw.Draw(im)
    d.rectangle([w * 0.12, h * 0.45, w * 0.3, h * 0.78], fill=(200, 60, 50))
    d.polygon([(w * 0.1, h * 0.46), (w * 0.21, h * 0.3), (w * 0.32, h * 0.46)], fill=(120, 40, 40))
    d.rectangle([w * 0.18, h * 0.6, w * 0.24, h * 0.78], fill=(60, 40, 30))
    return im


def alpha(w, h):
    """See-through: a ring with an alpha gradient, coloured shapes at half alpha, fully clear corners"""
    im = Image.new('RGBA', (w, h))
    px = im.load()
    cx, cy = w / 2, h / 2
    for y in range(h):
        for x in range(w):
            dist = math.hypot(x - cx, y - cy)
            a = 0
            if dist < h * 0.45:
                a = int(255 * (1 - dist / (h * 0.45)) ** 0.5)
            px[x, y] = (int(255 * x / w), int(255 * y / h), 160, a)
    d = ImageDraw.Draw(im, 'RGBA')
    d.rectangle([4, 4, w * 0.3, h * 0.3], fill=(255, 40, 40, 128))
    d.ellipse([w * 0.65, h * 0.6, w - 4, h - 4], fill=(30, 220, 90, 200))
    return im


def anim_frames(w, h, n):
    """Flat colours and 1-bit alpha, so that GIF holds them exactly too"""
    out = []
    for i in range(n):
        im = Image.new('RGBA', (w, h), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        d.rectangle([0, h - 10, w - 1, h - 1], fill=(40, 120, 200, 255))
        x = 6 + i * (w - 28) / (n - 1)
        d.ellipse([x, 10 + 4 * (i % 2), x + 18, 28 + 4 * (i % 2)], fill=(250, 200, 40, 255))
        d.rectangle([w - 14, 4, w - 4, 4 + i * 3 + 2], fill=(220, 40, 60, 255))
        out.append(im)
    return out


# ---- an ICC profile (v2, matrix + gamma): Display P3 primaries, D65, gamma 2.2 ----------------------------------------
def s15(v):
    return struct.pack('>i', int(round(v * 65536)))


def xyz_tag(x, y, z):
    return b'XYZ ' + b'\0' * 4 + s15(x) + s15(y) + s15(z)


def p3_icc():
    import numpy as np
    prim = [(0.680, 0.320), (0.265, 0.690), (0.150, 0.060)]
    white = (0.3127, 0.3290)
    P = np.array([[x / y for x, y in prim], [1, 1, 1], [(1 - x - y) / y for x, y in prim]])
    Wv = np.array([white[0] / white[1], 1, (1 - white[0] - white[1]) / white[1]])
    M = P * np.linalg.solve(P, Wv)  # RGB -> XYZ (D65)
    # Bradford to D50, as ICC wants
    B = np.array([[0.8951, 0.2664, -0.1614], [-0.7502, 1.7135, 0.0367], [0.0389, -0.0685, 1.0296]])
    d50 = np.array([0.9642, 1.0, 0.8249])
    sd, dd = B @ Wv, B @ d50
    A = np.linalg.inv(B) @ np.diag(dd / sd) @ B
    M50 = A @ M
    tags = [
        (b'desc', b'desc' + b'\0' * 4 + struct.pack('>I', 9) + b'P3 g2.2\0\0' + b'\0' * 12 + b'\0' * 67),
        (b'cprt', b'text' + b'\0' * 4 + b'Public domain\0'),
        (b'wtpt', xyz_tag(*d50)),
        (b'rXYZ', xyz_tag(*M50[:, 0])),
        (b'gXYZ', xyz_tag(*M50[:, 1])),
        (b'bXYZ', xyz_tag(*M50[:, 2])),
    ]
    curve = b'curv' + b'\0' * 4 + struct.pack('>I', 1) + struct.pack('>H', int(2.2 * 256)) + b'\0\0'
    tags += [(b'rTRC', curve), (b'gTRC', curve), (b'bTRC', curve)]
    body, table, at = b'', b'', 128 + 4 + 12 * len(tags)
    for sig, data in tags:
        while len(data) % 4:
            data += b'\0'
        table += sig + struct.pack('>II', at + len(body), len(data))
        body += data
    size = at + len(body)
    header = struct.pack('>I', size) + b'none' + struct.pack('>I', 0x02100000) + b'mntrRGB XYZ ' + b'\0' * 12 + b'acsp' + b'\0' * 4 + \
        b'\0' * 4 + b'\0' * 8 + b'\0' * 8 + b'\0' * 4 + s15(0.9642) + s15(1.0) + s15(0.8249) + b'\0' * 4 + b'\0' * 44
    assert len(header) == 128, len(header)
    return header + struct.pack('>I', len(tags)) + table + body, M


def p3_picture():
    """A P3 picture whose colours stay inside sRGB, and the sRGB it must become (worked out here, independently of skcms)"""
    import numpy as np
    icc, m_p3 = p3_icc()
    w, h = 64, 48
    src = Image.new('RGB', (w, h))
    px = src.load()
    for y in range(h):
        for x in range(w):
            px[x, y] = (40 + int(150 * x / w), 60 + int(120 * y / h), 90 + int(60 * ((x + y) % 16) / 16))
    a = np.asarray(src, dtype=np.float64) / 255
    lin = a ** 2.2
    prim = [(0.64, 0.33), (0.30, 0.60), (0.15, 0.06)]
    white = (0.3127, 0.3290)
    P = np.array([[x / y for x, y in prim], [1, 1, 1], [(1 - x - y) / y for x, y in prim]])
    Wv = np.array([white[0] / white[1], 1, (1 - white[0] - white[1]) / white[1]])
    m_srgb = P * np.linalg.solve(P, Wv)
    conv = np.linalg.inv(m_srgb) @ m_p3
    out = np.clip(lin @ conv.T, 0, 1)
    s = np.where(out <= 0.0031308, out * 12.92, 1.055 * out ** (1 / 2.4) - 0.055)
    expect = Image.fromarray(np.round(s * 255).astype('uint8'), 'RGB')
    return src, icc, expect


ph = photo(256, 192)
ph.save(W / 'src/photo.png')
al = alpha(128, 96)
al.save(W / 'src/alpha.png')
frames = anim_frames(64, 48, 6)
for i, f in enumerate(frames):
    f.save(W / f'src/anim_{i}.png')
p3, icc, expect = p3_picture()
p3.save(W / 'src/p3.png', icc_profile=icc)
(W / 'src/p3.icc').write_bytes(icc)
expect.save(W / 'ref/p3_srgb.png')

# Pillow's own formats (lossless: expected = the original)
al.save(W / 'ref/alpha.tga')
al.save(W / 'ref/alpha_rle.tga', compression='tga_rle')
ph.save(W / 'ref/photo.bmp')
al.save(W / 'ref/alpha.qoi')
ph.save(W / 'ref/photo.qoi')
gif = [f.convert('RGBA') for f in frames]
gif[0].save(W / 'ref/anim.gif', save_all=True, append_images=gif[1:], duration=[100, 100, 100, 150, 100, 200], loop=0, disposal=2,
            transparency=0, optimize=False)
print('originals in', W)
