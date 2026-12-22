# Notes for developers

## Where things are

E = `source/GMImageFormats_gml/extensions/GMImageFormats`, S = `E/source`.

| | |
|---|---|
| `S/spec.gmidl` | the functions. extgen makes `S/code_gen`, the script `GMImageFormats_API` and most of `E/*.yy` from it |
| `S/src/core/imageformats.*` | formats from the first bytes, limits, the dispatch to each decoder, premultiplying. No GameMaker in it |
| `S/src/core/dec_*.cpp` | one decoder each: WebP (libwebp + demux), AVIF (libavif + aom), JPEG XL (libjxl), stb (PNG, JPEG, GIF, TGA, PSD, BMP) and QOI |
| `S/src/core/os_decode.cpp` | HEIC through the system: WIC, ImageIO, AImageDecoder (dlopen), libheif (dlopen); the browser on HTML5 |
| `S/src/core/colour.cpp` | ICC profiles to sRGB (skcms), CICP (AVIF's primaries and transfer, PQ/HLG) to sRGB |
| `S/src/core/encode.cpp` | WebP (still and animated), AVIF, PNG, JPEG, QOI |
| `S/src/native/GMImageFormats_native.cpp` | the spec's functions: arguments, buffers, handles, two worker threads, callbacks; the browser's part |
| `S/third_party` | the libraries (`tools/vendor.py` copies only the files that are built) and their CMake (OBJECT libraries) |
| `tools/web` | the same C++ as WebAssembly: `build_wasm.sh` (emsdk on the Mac), `bridge.js`, `make_web.py` -> `E/GMImageFormats.js` |
| `scripts/GMImageFormats_Tools` | what games use: load, sprites, surfaces, buffers, saving, animations |
| `scripts/scr_if_*`, `objects/obj_if_app` | demo and self-test. `tools/gen_demo_yy.py` makes their .yy files |
| `tests/` | the C++ test (`core_test`: the reference files, limits, round trips) and `fuzz` (broken files), on Linux or Mac |
| `tools/refs` | how the reference files were made (official tools: cwebp/dwebp, avifenc/avifdec, cjxl, ImageMagick, Apple sips) |

## How it works

- **Decoding is plain C++ on bytes.** `decode()` gives straight RGBA frames with milliseconds, or a `Fail` with a code
  and text. Every decoder checks the size against the limits *after* the header and *before* it makes room.
- **Handles** are numbers from 1, in a map that only the game's thread touches. A job of the async functions keeps its
  own share of the result, so freeing the handle meanwhile is safe; the callback comes exactly once through extgen's
  queue (delivered on the game's next step). After `image_format_shutdown` no callback comes.
- **Colours:** ICC (WebP's ICCP, AVIF's colr, PNG's iCCP, JPEG's APP2) goes through skcms; AVIF's CICP through our own
  formulas (BT.709/P3/BT.2020, sRGB/PQ/HLG; HDR gets 203 nits as white and a soft roll-off); JPEG XL through libjxl's
  own colour management. `keep_colours` skips all of it.
- **PSD:** stb_image reads the merged picture that Photoshop saves with "Maximize compatibility" and takes the white
  out of half-transparent pixels again, as Photoshop blends it in. Layers are not read.
- **HEIC** is never decoded by our code: patents and licences (libheif is LGPL, HEVC has patent pools). The probe in
  `heic_probe.h` (an 8 x 8 HEIC) tells at the first use whether the system can.
- **aom** is built as plain C (no assembler, `CONFIG_MULTITHREAD=0`, generic): the same pixels everywhere and a simple
  build. Its config came from a CMake run on Linux (`tools/vendor.py` patches it for Windows).
- **HTML5:** the C++ is WebAssembly; buffers are copied in and out only where the C++ says it reads or writes them
  (`gmif_reading`, `gmif_written`). The async functions run at once (browsers give no threads) but the callback still
  comes on the next step. File names are fetched by `bridge.js`; HEIC goes to the browser (`createImageBitmap`).

## Building

| Platform | How |
|---|---|
| all | change `S/spec.gmidl` -> `bash tools/mac/extgen.sh` (extgen on the Mac, pulls the results, patches iOS 15 and the HTML5 fixes) |
| Windows | `tools/windows/sync_to_windowspc.sh`, then on the PC `if_build.ps1`; demo and self-test: `if_task.ps1` |
| Linux | `tools/linux/if_build.sh` on the Ubuntu VM (built inside 22.04 so it loads on 22.04 and newer) |
| macOS, iOS | `tools/mac/if_run_mac.sh`, `if_ios_build.sh`, `if_ios_sim.sh` |
| Android | `tools/mac/if_android.sh` or `tools/windows/if_android.ps1` |
| HTML5 | `bash tools/web/build_wasm.sh` |
| C++ tests | `bash tests/run.sh core_test` and `bash tests/run.sh fuzz` (Linux/Mac; `SAN=address,undefined` for the sanitizers) |

## Updating a library

Download the release, put it in a scratch folder, change `VERSIONS` in `tools/vendor.py`, run it, then
`python tools/make_licences.py`. For aom, make a new config first (see the comment in `tools/vendor.py`).
