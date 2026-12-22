"""Step 4 of the reference files: puts them into the demo's datafiles (gmif_tests/) with manifest.json (the self-test in
GML) and manifest.txt (tests/core_test.cpp). Each test: a file, what its header must say, and the pixels it must give.

    python tools/refs/make_manifest.py <work folder>

Expected pixels are PNG files (lossless) whose own pixels are checked by a CRC-32 worked out here, so the PNG reader is
tested too. A lossy file is compared with its own format's official decoder (dwebp, avifdec, djxl, Apple's sips for
HEIC); `max` is the largest difference of one channel allowed, `mean` the average.
"""
import json, pathlib, shutil, sys, zlib

from PIL import Image

W = pathlib.Path(sys.argv[1])
ROOT = pathlib.Path(__file__).resolve().parents[2]
OUT = ROOT / 'source/GMImageFormats_gml/datafiles/gmif_tests'
shutil.rmtree(OUT, ignore_errors=True)
OUT.mkdir(parents=True)

F = {'png': 1, 'jpeg': 2, 'gif': 3, 'webp': 4, 'avif': 5, 'heic': 6, 'jxl': 7, 'qoi': 8, 'tga': 9, 'psd': 10, 'bmp': 11}
crcs = {}


def expect(path):
    """An expected picture: copied once, with the CRC-32 of its RGBA pixels"""
    name = path.name.replace('.png.png', '.png')
    if name not in crcs:
        im = Image.open(path).convert('RGBA')
        im.save(OUT / name)
        crcs[name] = zlib.crc32(im.tobytes()) & 0xFFFFFFFF
    return name


tests = []


def test(file, fmt, w, h, frames=1, alpha=0, animated=0, loops=0, exp=None, max_=0, mean=0.0, clear=0, durations=None, icc=0, hdr=0,
         depth=8, colours=1):
    src = W / 'ref' / file
    shutil.copyfile(src, OUT / file)
    t = {'file': file, 'format': F[fmt], 'width': w, 'height': h, 'frames': frames, 'alpha': alpha, 'animated': animated, 'loops': loops,
         'icc': icc, 'hdr': hdr, 'bit_depth': depth, 'expect': [expect(p) for p in (exp or [])], 'max_diff': max_, 'mean_diff': mean, 'clear': clear,
         'durations': durations or [], 'colours': colours}
    tests.append(t)


S, R = W / 'src', W / 'ref'
anim = [S / f'anim_{i}.png' for i in range(6)]
durs = [100, 100, 100, 150, 100, 200]
# WebP
test('alpha_lossless.webp', 'webp', 128, 96, alpha=1, exp=[S / 'alpha.png'])
test('photo_lossy.webp', 'webp', 256, 192, exp=[R / 'photo_lossy.webp.png'], max_=2, mean=0.05)
test('alpha_lossy.webp', 'webp', 128, 96, alpha=1, exp=[R / 'alpha_lossy.webp.png'], max_=2, mean=0.05, clear=1)
test('p3_icc.webp', 'webp', 64, 48, icc=1, exp=[R / 'p3_srgb.png'], max_=2, mean=0.5)
test('anim.webp', 'webp', 64, 48, frames=6, alpha=1, animated=1, loops=3, exp=anim, durations=[100, 100, 100, 150, 100, 200], clear=1)
# AVIF
test('alpha_lossless.avif', 'avif', 128, 96, alpha=1, exp=[S / 'alpha.png'], clear=1)
test('photo_lossy.avif', 'avif', 256, 192, exp=[R / 'photo_lossy.avif.png'], max_=3, mean=0.3)
test('alpha_lossy.avif', 'avif', 128, 96, alpha=1, exp=[R / 'alpha_lossy.avif.png'], max_=3, mean=0.3, clear=1)
test('photo_10bit.avif', 'avif', 256, 192, depth=10, exp=[R / 'photo_10bit.avif.png'], max_=3, mean=0.6)  # 10 to 8 bits: avifdec rounds a little differently
test('p3_icc.avif', 'avif', 64, 48, icc=1, exp=[R / 'p3_srgb.png'], max_=2, mean=0.5)
test('photo_hdr_pq.avif', 'avif', 256, 192, hdr=1, colours=0)
test('anim.avif', 'avif', 64, 48, frames=6, alpha=1, animated=1, exp=anim, durations=durs, clear=1)
# JPEG XL
test('alpha_lossless.jxl', 'jxl', 128, 96, alpha=1, exp=[S / 'alpha.png'], clear=1)
test('photo_lossy.jxl', 'jxl', 256, 192, exp=[R / 'photo_lossy.jxl.png'], max_=3, mean=0.3)
test('p3_icc.jxl', 'jxl', 64, 48, icc=1, exp=[R / 'p3_srgb.png'], max_=2, mean=0.5)
test('anim.jxl', 'jxl', 64, 48, frames=6, alpha=1, animated=1, exp=anim, durations=durs, clear=1)
# HEIC (Apple's encoder; compared with Apple's own decode: other platforms' decoders round a little differently)
test('photo.heic', 'heic', 256, 192, exp=[R / 'photo.heic.png'], max_=255, mean=2.0)  # each system's HEVC/colour code: edges differ, the average counts
test('alpha.heic', 'heic', 128, 96, alpha=1, exp=[R / 'alpha.heic.png'], max_=255, mean=2.0, clear=1)
# The rest
test('alpha.qoi', 'qoi', 128, 96, alpha=1, exp=[S / 'alpha.png'])
test('photo.qoi', 'qoi', 256, 192, exp=[S / 'photo.png'])
test('alpha.tga', 'tga', 128, 96, alpha=1, exp=[S / 'alpha.png'])
test('alpha_rle.tga', 'tga', 128, 96, alpha=1, exp=[S / 'alpha.png'])
test('alpha.psd', 'psd', 128, 96, alpha=1, exp=[S / 'alpha.png'], max_=32, mean=0.6, clear=1)  # white taken out again: imprecise at low alpha (make_psd.py)
test('photo.bmp', 'bmp', 256, 192, exp=[S / 'photo.png'])
test('photo.jpg', 'jpeg', 256, 192, exp=[R / 'photo.jpg.png'], max_=40, mean=1.5)
test('p3_icc_tagged.jpg', 'jpeg', 256, 192, icc=1, colours=0)
test('p3_icc.png', 'png', 64, 48, icc=1, exp=[R / 'p3_srgb.png'], max_=2, mean=0.5)
test('anim.gif', 'gif', 64, 48, frames=6, alpha=1, animated=1, exp=anim, durations=durs, clear=1)

shutil.copyfile(S / 'photo.png', OUT / 'photo.png')  # the original, for the encoders and the loose checks
manifest = {'tests': tests, 'crc': crcs, 'original': 'photo.png', 'original_alpha': 'alpha.png'}
shutil.copyfile(S / 'alpha.png', OUT / 'alpha.png')
crcs.setdefault('photo.png', zlib.crc32(Image.open(S / 'photo.png').convert('RGBA').tobytes()) & 0xFFFFFFFF)
crcs.setdefault('alpha.png', zlib.crc32(Image.open(S / 'alpha.png').convert('RGBA').tobytes()) & 0xFFFFFFFF)
(OUT / 'manifest.json').write_text(json.dumps(manifest, indent=1), newline='\n')
with open(OUT / 'manifest.txt', 'w', newline='\n') as f:
    for t in tests:
        f.write(' '.join(str(x) for x in [t['file'], t['format'], t['width'], t['height'], t['frames'], t['alpha'], t['animated'], t['loops'],
                                         t['icc'], t['hdr'], t['bit_depth'], t['max_diff'], t['mean_diff'], t['clear'], t['colours'],
                                         ','.join(t['expect']) or '-', ','.join(map(str, t['durations'])) or '-']) + '\n')
    for k, v in crcs.items():
        f.write(f'crc {k} {v}\n')
total = sum(p.stat().st_size for p in OUT.iterdir())
print(f'{len(tests)} tests, {len(list(OUT.iterdir()))} files, {total // 1024} KB in {OUT}')
