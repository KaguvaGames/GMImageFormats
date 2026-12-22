"""Puts the libraries into source/GMImageFormats_gml/extensions/GMImageFormats/source/third_party, only the files that are built.

    python tools/vendor.py <folder with the unpacked archives> <folder with aom's generated config>

The archives (official sources, see LICENSE-THIRD-PARTY.txt for the versions):
    libwebp-1.6.0, libavif-1.4.2, libaom-3.15.3, libjxl-0.13.0 with the highway, brotli and skcms commits it pins, stb, qoi.
aom's generated files come from its own CMake run for the generic C target (no assembler, the same on every processor):
    cmake <aom> -DAOM_TARGET_CPU=generic -DCONFIG_MULTITHREAD=0 -DCONFIG_WEBM_IO=0 -DCONFIG_LIBYUV=0 -DENABLE_EXAMPLES=0
          -DENABLE_TOOLS=0 -DENABLE_TESTS=0 -DENABLE_DOCS=0 -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
    then the folder config/ and the list of compiled files (aom_sources.txt, from compile_commands.json).
"""
import pathlib, re, shutil, sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
TP = ROOT / 'source/GMImageFormats_gml/extensions/GMImageFormats/source/third_party'
SRC = pathlib.Path(sys.argv[1])
AOMGEN = pathlib.Path(sys.argv[2])

VERSIONS = {'libwebp': 'libwebp-1.6.0', 'libavif': 'libavif-1.4.2', 'aom': 'libaom-3.15.3', 'libjxl': 'libjxl-0.13.0',
            'highway': 'highway-457c891775a7397bdb0376bb1031e6e027af1c48', 'brotli': 'brotli-db24a98aed38a16de78cc05ca15cdd8dc2a0d92d',
            'skcms': 'skcms-96d9171c94b937a1b5f0293de7309ac16311b722', 'stb': 'stb-21866938dc8288aec83f31bb02e655a0d3847cd7',
            'qoi': 'qoi-ffb2d2cb74a1de60819b21b939f7209aa53e91c1'}


def copy(name, patterns, exclude=()):
    src, dst = SRC / VERSIONS[name], TP / name
    n = 0
    for pattern in patterns:
        for p in src.glob(pattern):
            rel = p.relative_to(src).as_posix()
            if p.is_dir() or any(re.search(x, rel) for x in exclude):
                continue
            out = dst / rel
            out.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(p, out)
            n += 1
    print(f'{name}: {n} files')


for d in VERSIONS:
    shutil.rmtree(TP / d, ignore_errors=True)
TP.mkdir(parents=True, exist_ok=True)

copy('libwebp', ['src/**/*.[ch]', 'sharpyuv/*.[ch]', 'COPYING', 'PATENTS'])
copy('libavif', ['src/*.c', 'include/avif/*.h', 'LICENSE', 'third_party/libyuv/**/*.[ch]', 'third_party/libyuv/AUTHORS'],
     [r'codec_(avm|dav1d|libgav1|rav1e|svt)\.c'])
copy('libjxl', ['lib/jxl/**/*.h', 'lib/jxl/**/*.cc', 'lib/include/jxl/*.h', 'LICENSE', 'PATENTS', 'lib/jxl_lists.cmake'],
     [r'_test\.cc$', r'_gbench\.cc$', r'/test_', r'fuzz'])
copy('highway', ['hwy/*.h', 'hwy/*.cc', 'hwy/ops/*.h', 'LICENSE', 'LICENSE-BSD3'], [r'_test\.cc$'])
copy('brotli', ['c/common/*.[ch]', 'c/dec/*.[ch]', 'c/include/brotli/*.h', 'LICENSE'])
copy('skcms', ['skcms.cc', 'skcms.h', 'src/*', 'LICENSE'])
copy('stb', ['stb_image.h', 'stb_image_write.h', 'LICENSE'])
copy('qoi', ['qoi.h', 'LICENSE'])

# aom: the files of the library itself (no programs), and its headers
keep = []
for line in (AOMGEN / 'aom_sources.txt').read_text().split():
    if line.startswith('/'):
        continue  # generated: config/aom_config.c is taken below, the no-op files are empty
    if line == 'common/args_helper.c':
        keep.append(line)  # aom_codec_internal.h uses it
        continue
    if re.match(r'(apps|common|examples|stats)/', line) or line.endswith('.cc'):
        continue
    keep.append(line)
src = SRC / VERSIONS['aom']
for rel in keep + [p.relative_to(src).as_posix() for p in list(src.glob('**/*.h')) + list(src.glob('**/*.inc'))]:
    if re.match(r'(apps|common|examples|stats|test|tools|third_party/(googletest|libwebm|libyuv|libjpeg|highway))/', rel) \
            and not rel.startswith('common/args_helper.'):
        continue
    out = TP / 'aom' / rel
    out.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(src / rel, out)
for f in ['LICENSE', 'PATENTS']:
    shutil.copyfile(src / f, TP / 'aom' / f)
(TP / 'aom/config').mkdir(parents=True, exist_ok=True)
for f in ['aom_config.c', 'aom_config.h', 'aom_dsp_rtcd.h', 'aom_scale_rtcd.h', 'aom_version.h', 'av1_rtcd.h']:
    text = (AOMGEN / 'config' / f).read_text()
    if f == 'aom_config.h':
        # the generic C build is the same everywhere, but these depend on the system
        text = text.replace('#define HAVE_PTHREAD_H 1', '#if defined(_WIN32)\n#define HAVE_PTHREAD_H 0\n#else\n#define HAVE_PTHREAD_H 1\n#endif')
        text = text.replace('#define HAVE_UNISTD_H 1', '#if defined(_WIN32)\n#define HAVE_UNISTD_H 0\n#else\n#define HAVE_UNISTD_H 1\n#endif')
        text = text.replace('#define HAVE_FEXCEPT 1', '#define HAVE_FEXCEPT 0')
        text = text.replace('#define HAVE_PTHREAD_SETNAME_NP 1', '#define HAVE_PTHREAD_SETNAME_NP 0')
    if f == 'aom_config.c':
        # the CMake command line with the path of the machine that made it
        text = re.sub(r'static const char\* const cfg = ".*?";', 'static const char* const cfg = "generic";', text, flags=re.S)
    (TP / 'aom/config' / f).write_text(text, newline='\n')
(TP / 'aom/sources.txt').write_text('\n'.join(keep + ['config/aom_config.c']) + '\n', newline='\n')
print(f'aom: {len(keep)} sources')
