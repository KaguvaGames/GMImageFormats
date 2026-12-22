"""Writes LICENSE-THIRD-PARTY.txt (here and in the extension) from the licences in the sources: python tools/make_licences.py"""
import pathlib, re

ROOT = pathlib.Path(__file__).resolve().parents[1]
E = ROOT / 'source/GMImageFormats_gml/extensions/GMImageFormats'
T = E / 'source/third_party'
read = lambda p: (T / p).read_text(encoding='utf-8', errors='replace').strip()


def avif_parts():
    """libavif's LICENSE: its own part, and the parts for the files it has that GMImageFormats uses (obu.c, libyuv)"""
    t = read('libavif/LICENSE')
    parts = re.split(r'\n-{20,}\n', t)
    keep = [parts[0]] + [p.strip() for p in parts[1:] if re.search(r'^Files: (src/obu\.c|third_party/libyuv/)', p.strip(), re.M)]
    return '\n\n------------------------------------------------------------------------------\n\n'.join(keep)


PARTS = [
    ('libwebp 1.6.0', 'https://chromium.googlesource.com/webm/libwebp', 'Reads and writes WebP, animated too (and sharpyuv, in it).',
     read('libwebp/COPYING') + '\n\n' + read('libwebp/PATENTS')),
    ('libavif 1.4.2', 'https://github.com/AOMediaCodec/libavif', 'Reads and writes AVIF. With parts of dav1d (obu.c) and of libyuv (its scaler).', avif_parts()),
    ('libaom 3.15.3', 'https://aomedia.googlesource.com/aom', 'Decodes and encodes AV1, the pictures inside AVIF files. The Alliance for Open Media Patent License 1.0 comes with it.',
     read('aom/LICENSE') + '\n\n' + read('aom/PATENTS')),
    ('libjxl 0.13.0', 'https://github.com/libjxl/libjxl', 'Reads JPEG XL (only its decoder is inside).', read('libjxl/LICENSE') + '\n\n' + read('libjxl/PATENTS')),
    ('Highway', 'https://github.com/google/highway', 'Used by libjxl. Highway may be used under the Apache License 2.0 or this BSD licence; GMImageFormats uses it under BSD.',
     read('highway/LICENSE-BSD3')),
    ('Brotli', 'https://github.com/google/brotli', 'Used by libjxl to unpack compressed metadata (only its decoder is inside).', read('brotli/LICENSE')),
    ('skcms', 'https://skia.googlesource.com/skcms', 'Turns colour profiles (ICC) into sRGB.', read('skcms/LICENSE')),
    ('stb_image and stb_image_write', 'https://github.com/nothings/stb', 'Reads PNG, JPEG, GIF, TGA, PSD and BMP; writes PNG and JPEG. Used under its MIT licence.',
     read('stb/LICENSE')),
    ('QOI', 'https://github.com/phoboslab/qoi', 'Reads and writes QOI.', read('qoi/LICENSE')),
]

text = ['What is inside GMImageFormats, and its licences', '=' * 47, '',
        'All of these allow use in games that are sold. Give this file with your game (or show its text), as these licences ask.',
        'HEIC is not decoded by anything inside: the operating system does it (Windows, Apple, Android) or the browser (Safari),',
        'or on Linux a libheif that the user has installed.', '']
for name, url, what, lic in PARTS:
    text += ['', f'==== {name}', url, '', what, '', lic, '']
out = '\n'.join(text).rstrip() + '\n'
(E / 'LICENSE-THIRD-PARTY.txt').write_text(out, encoding='utf-8', newline='\n')
# the repository also has the demo, whose fonts are Noto Sans and Noto Sans Mono (not part of the extension)
demo = ['', '', '==== Noto Sans and Noto Sans Mono (only in the demo project, not in the extension)', 'https://notofonts.github.io', '',
        'The demo\'s fonts fnt_if and fnt_if_mono. Apache License 2.0:', '',
        (ROOT / 'tools/assets/apache-2.0.txt').read_text(encoding='utf-8').strip(), '']
(ROOT / 'LICENSE-THIRD-PARTY.txt').write_text(out + '\n'.join(demo).rstrip() + '\n', encoding='utf-8', newline='\n')
print(len(out), 'characters')
