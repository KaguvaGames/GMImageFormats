# GMImageFormats

Picture formats that GameMaker can't read while the game runs: **WebP**, **AVIF**, **HEIC/HEIF**, **JPEG XL**, **QOI**,
**TGA**, **PSD** and **BMP**, still and animated, into sprites, surfaces or RGBA buffers. It also saves **WebP**
(animated too), **AVIF**, **PNG**, **JPEG** and **QOI** from a surface or a buffer. Every function starts with
`image_format_`.

- **Like `sprite_add`:** `image_format_sprite_add("hero.webp")`, with every frame of an animation and each frame's own length.
- **In the background:** the `_async` functions decode or encode on another thread; one callback comes later, also for errors.
- **Colours right:** colour profiles (ICC), wide colours (Display P3, BT.2020) and HDR (PQ, HLG) become sRGB, as a
  browser shows them. Straight or premultiplied alpha, as you choose.
- **Safe with any file:** limits for size, pixels, frames and memory are checked before anything is made; damaged
  files give an error, never a crash.
- **Same pixels everywhere:** the decoders are the same C++ on every platform (WebAssembly in the browser).

```gml
// a sprite from a WebP, AVIF, JPEG XL, HEIC, QOI, TGA, PSD or BMP file (Included Files, or one the game saved)
sprite_index = image_format_sprite_add("hero.webp");

// in the background, from a download or a big file
image_format_sprite_add_async("photo.avif", function(_sprite, _error, _message) { if (_error == 0) sprite_index = _sprite; });

// a screenshot as a small WebP
image_format_save_surface(application_surface, "shot.webp", undefined, { quality: 85 });
```

![The demo's gallery: one picture of each format](docs/pictures/gallery.png)

[The guide](docs/GUIDE.md) explains every function. [Notes for developers](docs/HANDOFF.md) say how it is built and tested.

## When to use it

**A good choice for:**

- Opening WebP, AVIF, HEIC or JPEG XL pictures from players, downloads or mods while the game runs.
- Saving small screenshots as WebP, JPEG or AVIF, where GameMaker saves PNG.
- Reading big photos on another thread, so the game keeps moving.

**Better with something else:**

- PNG, JPEG and GIF pictures: sprite_add reads them while the game runs, and surface_save writes PNG.
- Small web games: it adds 1.6 MB to the download, much more than a few PNG pictures would.
- Saving memory on the graphics card: these pictures are unpacked in full, so use GMBasisTextures for that.

## Formats

| Format | Read | Write | Animated | Notes |
|---|---|---|---|---|
| WebP | yes | yes (lossy, lossless) | read and write | libwebp 1.6.0 |
| AVIF | yes | yes (lossy, lossless) | read | 8, 10 and 12 bits, HDR, alpha. libavif 1.4.2 with libaom 3.15.3 |
| JPEG XL | yes | no | read | libjxl 0.13.0 (decoder only: the encoder would double the size) |
| HEIC / HEIF | through the system (table below) | no | no | HEVC's patents: no HEVC decoder of our own |
| QOI | yes | yes | | |
| TGA, BMP | yes | no | | stb_image |
| PSD | the merged picture | no | | Photoshop saves it with "Maximize compatibility" (on by default). Layers are not read |
| PNG, JPEG | yes | yes | | also with their colour profiles. GameMaker reads them too |
| GIF | yes | no | read | GameMaker's `sprite_add` reads GIFs too, without each frame's length |

## Platforms

| | HEIC | Self-test | Binary |
|---|---|---|---|
| Windows x64 | Windows' own decoder, with Microsoft's "HEIF Image Extensions" and "HEVC Video Extensions" from the Store; no transparency | 816 passed, 18 skipped (the transparent HEIC), 0 failed: Windows 10 PC with the HEIF/HEVC extensions | GMImageFormats.dll 5.7 MB |
| macOS (Apple silicon and Intel) | Apple ImageIO | 831 passed, 0 failed: Mac mini M1 | libGMImageFormats.dylib 13.0 MB (two architectures) |
| Linux x64 | the system's libheif (with libde265), if installed | 831 passed, 0 failed: Ubuntu 24.04 (virtual machine) with libheif 1.17 | libGMImageFormats.so 7.8 MB (built on 22.04: glibc 2.35) |
| Android (arm64, armv7, x86_64) | Android 11 and later; no transparency | **Pixel 9, Android 17: 813 passed, 18 skipped (the transparent HEIC), 0 failed.** Emulator with Android 15, arm64: the same (before the large pictures) | arm64 7.1 MB, armv7 4.9 MB, x86_64 8.0 MB (about 2.9 MB each in the APK) |
| iOS 15+ | Apple ImageIO | **iPhone 13: 831 passed, 0 failed.** Simulator with iOS 27: 814 of 814 (before the large pictures) | GMImageFormats.zip (xcframework) 8.8 MB |
| HTML5 | Safari only (the browser decodes it) | 792 passed, 42 skipped (no HEIC), 0 failed: Edge without a window | GMImageFormats.js 2.1 MB (1.6 MB gzipped) |

Windows and HTML5 ran again on 2027-01-01, with 3 new checks for an animation of 200 frames; the other rows are from before them.

The self-test (in the demo) reads 28 reference files of every format and compares each frame with a PNG made by
the format's own official tool (`dwebp`, `avifdec`, `djxl`, Apple `sips`, ImageMagick): exact for lossless files,
within a small tolerance where tools round differently. It also tests sprites, surfaces, buffers, the background
functions, saving and reading back, animated WebP, limits, wrong arguments and damaged files, and presses every
button of the demo. Last, it reads a 12-megapixel picture in each format (below). A check that is skipped (HEIC where the system has no decoder) is counted; a check that silently
stops running fails the test.

- **The C++ alone** (`tests/core_test.cpp`): 741 checks pass on Linux and the Mac, 701 on Windows (no HEIC there over SSH),
  also with the address and undefined-behaviour checkers on. Saved files are byte for byte the same size on Linux and
  Windows.
- **Damaged files** (`tests/fuzz.cpp`): 8,400 files made from the reference files by changing, cutting and mixing bytes,
  with the same checkers on: no crash, no hang, no memory fault; 2,560 of them still decode to a picture.

### Speed: a 12-megapixel picture

4032 x 3024 (an iPhone photo's size), the same scene in each format, made with the official tools. Milliseconds to read
it into memory with `image_format_load` (the second read; the first warms up), on one thread. PNG and QOI are saved by
GMImageFormats from the JPEG's pixels; their saving time is in brackets, and saving the picture as WebP (quality 80) is
the last row. Every lossy result is checked against the JPEG (about 1 apart on average, of 255).

| File | iPhone 13 | Pixel 9 | Mac mini M1 | Windows PC |
|---|---|---|---|---|
| JPEG, 461 KB | 32 | 67 | 24 | 92 |
| WebP, 105 KB | 44 | 94 | 40 | 122 |
| AVIF, 58 KB | 384 | 607 | 408 | 1435 |
| JPEG XL, 114 KB | 136 | 291 | 154 | 689 |
| HEIC, 127 KB (the system's decoder) | 79 (ImageIO) | 236 (AImageDecoder) | 99 (ImageIO) | 472 (WIC) |
| PNG, 3.8 MB (saving) | 88 (438) | 136 (523) | 111 (466) | 193 (1492) |
| QOI, 10.5 MB (saving) | 62 (78) | 88 (108) | 58 (81) | 126 (209) |
| saving as WebP | 456 | 794 | 524 | 1072 |

AVIF is the slowest to read: libaom is built without assembly, which keeps it the same on every platform. Read big
AVIF files with `image_format_load_async`, so the game keeps running meanwhile. The Windows PC is an older desktop.
In a browser (Edge on a laptop, WebAssembly, the second run) the same picture takes: JPEG 310, WebP 484, AVIF 2117,
JPEG XL 2868, PNG 221 (saving 2537), QOI 137 (saving 187), saving as WebP 2996. Linux (a virtual machine): JPEG 163,
WebP 272, AVIF 1912, JPEG XL 488, HEIC 359 (libheif).

![The Saving page: paint, save, read back](docs/pictures/saving.png)

**Never tried:** an iPad, other phones than the iPhone 13 and the Pixel 9, an Intel Mac, armv7 and x86_64 Android on
a device, Android versions before 15, Safari (the only browser with HEIC),
Firefox and Chrome (only Edge), games compiled with YYC, pictures over 12 megapixels, HDR pictures from real cameras,
and old or slow phones.

## Binary size

The libraries are big because AVIF needs a whole video codec (libaom, encoder and decoder) and JPEG XL a large
decoder. What each part takes on Linux x64, in machine code: libaom 3.3 MB, libjxl 1.8 MB with Brotli 0.2 MB,
libwebp 0.5 MB, libavif 0.2 MB, our code with stb_image 0.3 MB. In a browser the module is downloaded when the game
starts: GMImageFormats.js is 2.1 MB, 1.6 MB when the server compresses it (gzip). If you need it smaller and don't save AVIF, ask: an AVIF reader without the encoder is about half.

## Install

1. Copy into your project: the extensions `GMImageFormats` and `ExtensionCore`, and the scripts `GMImageFormats_API`,
   `GMImageFormats_Tools`, `ExtensionCore_api` and `ExtensionCore_exports` (or import the demo project's). GameMaker 2024.14.
2. In a browser game, wait until `image_format_is_ready()` is true (the decoders load for a moment).
3. Put "Uses GMImageFormats by Kaguva" in your credits and give [LICENSE-THIRD-PARTY.txt](LICENSE-THIRD-PARTY.txt) with the game.

## What GameMaker does itself

`sprite_add` reads PNG, JPEG and GIF while the game runs, `surface_save` writes PNG. Use them when they are enough.
GameMaker 2024.14 can't read WebP, AVIF, HEIC or JPEG XL at runtime, and can't save WebP, AVIF, JPEG or QOI.

## Other tools

There was no GameMaker extension for WebP, AVIF, HEIC or JPEG XL when this was made (December 2026): only GIF
readers written in GML. Other engines have plugins for one format each.

## Demo

The project in `source/GMImageFormats_gml` has three pages: **Gallery** (one picture of each format, with the time it
took), **Saving** (paint, then save as WebP, AVIF, PNG, JPEG or QOI with a quality slider, and an animated WebP) and
**Self-test**. `-autotest` (desktop), the environment variable `GMIMAGEFORMATS_AUTOTEST=1`, `?autotest=1` (browser) or
the configuration `Autotest` (phones) runs the test by itself and writes `gmimageformats_autotest_log.txt`, ending in
`RESULT=PASS` or `RESULT=FAIL`.

## Support

GMImageFormats is free, also in games that you sell (see the licence). If it helps your game, you can support Kaguva
on Ko-fi: https://ko-fi.com/kaguva. Tips pay for new extensions and test devices. They are never required.

## Licence

[LICENSE](LICENSE): free, also in games that you sell, with the line "Uses GMImageFormats by Kaguva" in the credits.

Inside are, with [their licences](LICENSE-THIRD-PARTY.txt): libwebp, libavif, libaom, libjxl, Highway, skcms (BSD
licences; libwebp, libaom and libjxl with their patent grants), Brotli and QOI (MIT), stb_image and stb_image_write
(public domain / MIT), and parts of libyuv (BSD). HEIC is decoded by the operating system or the browser, under their
own terms.
