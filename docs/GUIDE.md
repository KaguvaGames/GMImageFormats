# GMImageFormats guide

GameMaker reads PNG, JPEG and GIF at runtime. GMImageFormats adds **WebP** (animated too), **AVIF** (animated, 10-bit,
HDR), **HEIC/HEIF**, **JPEG XL** (animated too), **QOI**, **TGA**, **PSD** and **BMP**, and writes **WebP** (animated
too), **AVIF**, **PNG**, **JPEG** and **QOI**. Pictures become sprites, surfaces or RGBA buffers.

## Setting it up

1. Import the extension `GMImageFormats` and the scripts `ExtensionCore_api`, `ExtensionCore_exports`,
   `GMImageFormats_API` and `GMImageFormats_Tools` (or copy them from the demo project).
2. In a browser game, wait until `image_format_is_ready()` is true before the first call (the decoders load for a
   moment after the start). Everywhere else it is true at once.
3. Show the credit line "Uses GMImageFormats by Kaguva", and give `LICENSE-THIRD-PARTY.txt` with your game.

## Reading pictures

A source is a file name (Included Files, or a file the game saved) or a buffer that holds a whole file.

```gml
// a sprite, like sprite_add: every frame of an animated WebP, AVIF, JPEG XL or GIF
var _spr = image_format_sprite_add("hero.webp", 16, 16);

// in the background: the game keeps running while it decodes
image_format_sprite_add_async("big_photo.avif", function(_sprite, _error, _message, _facts)
{
    if (_error != 0) { show_debug_message(_message); return; }
    sprite_index = _sprite;
});

// what a file is, without decoding it
var _i = image_format_info("level.jxl"); // { format, format_name, width, height, frames, has_alpha, animated, loops, ... }

// a picture, to take frames from as you like
var _pic = image_format_load("anim.webp");
var _surf = image_format_to_surface(_pic, 0);
var _buf = image_format_to_buffer(_pic, 3);   // RGBA, width * height * 4 bytes, rows from the top
var _frame = image_format_frame_at(_pic, _milliseconds_since_start); // with each frame's real length
image_format_free(_pic);
```

| Function | What it gives |
|---|---|
| `image_format_sprite_add(source, [xorig], [yorig], [options])` | a sprite, or -1 |
| `image_format_sprite_add_async(source, callback, [xorig], [yorig], [options])` | `callback(sprite, error, message, facts)` once |
| `image_format_surface_load(source, [options])` | the first frame on a surface, or -1 |
| `image_format_buffer_load(source, [options])` | `{ buffer, width, height }` of the first frame |
| `image_format_load(source, [options])` | a picture: `width`, `height`, `frames`, `durations`, `loops`, `has_alpha`, `format` |
| `image_format_load_async(source, callback, [options])` | `callback(picture, error, message)` once |
| `image_format_to_sprite / _to_surface / _to_buffer(picture, ...)` | a frame (or all frames) of a picture |
| `image_format_info(source)` | facts about a file, without decoding it |
| `image_format_detect(buffer, offset, size)`, `image_format_detect_file(name)` | the format from the first bytes |

Options of reading (a struct, every field can be left out):

- `premultiply`: colours multiplied by alpha, for drawing with `bm_one, bm_inv_src_alpha`. Default: straight alpha,
  as GameMaker's own sprites have.
- `keep_colours`: no colour conversion. Default: pictures with a colour profile (ICC), wide colours (Display P3,
  BT.2020) or HDR (PQ, HLG) are turned into sRGB, as a browser shows them.
- `first_frame_only`: only the first frame of an animation.

A callback comes exactly once, in a later step, also for errors. If you free a picture or end the game while a
background job runs, nothing breaks: the job finishes and its callback still comes (or none after
`image_format_shutdown`, which runs at the end of the game).

## Saving pictures

```gml
image_format_save_surface(application_surface, "shot.webp", undefined, { quality: 85 });
image_format_save_surface_async(_surf, "photo.avif", function(_ok, _error, _message) { ... }, undefined, { quality: 60 });
var _file = image_format_encode(_rgba_buffer, _w, _h, ImageFormatType.Png); // a buffer with the file
```

Options of saving: `quality` 0-100 (WebP, AVIF, JPEG; default 90), `lossless` (WebP and AVIF: exact pixels), `effort`
0-9 (more = smaller and slower; AVIF at 9 is very slow), `premultiplied` (the pixels have colours times alpha: they are
turned back first). The format comes from the file name's ending when it is `undefined`.

Animated WebP:

```gml
var _a = image_format_animation_begin(96, 96, { quality: 80, loops: 0 });
image_format_animation_add_surface(_a, _surf, 80);   // or image_format_animation_add(_a, _rgba_buffer, 80)
image_format_animation_end(_a, "spin.webp");
```

## Limits

Files can say they are huge. Before anything is made, pictures over the limits are refused with `TooBig`:

```gml
image_format_set_limits(max_width, max_height, max_pixels, max_frames, max_megabytes); // 0 = the default
```

Keep `max_frames` at 1023 or less. An animation with more frames can stop the game, because the list of its durations no longer fits.

Defaults: 16384 x 16384, 64 million pixels, 1000 frames, 1024 MB for all frames together. Damaged or cut files give
`Damaged` (or `UnknownFormat`), never a crash: every decoder was tested with thousands of broken files.

## Errors

Functions that fail return `undefined`, `-1` or `false`; `image_format_last_error_code()` (an `ImageFormatError`)
and `image_format_last_error()` say why. Callbacks get the code and the text.

| Code | Name | When |
|---|---|---|
| -1 | `InvalidHandle` | a picture that was freed |
| -2 | `InvalidArgument` | wrong sizes, a buffer too small, an offset outside it |
| -3 | `UnknownFormat` | not a picture this extension knows |
| -4 | `Damaged` | a broken or cut file |
| -5 | `TooBig` | over the limits |
| -6 | `OutOfMemory` | |
| -7 | `NotSupported` | the platform can't do it (HEIC without a decoder; writing HEIC, GIF, JPEG XL...) |
| -8 | `FileNotFound` | |
| -9 | `AsyncOnly` | HTML5: this format is read by the browser, only with the `_async` functions |

## HEIC

HEIC pictures use HEVC, whose patents make a decoder inside the extension a problem for sold games. So GMImageFormats
asks the platform: Windows (with Microsoft's "HEIF Image Extensions" and "HEVC Video Extensions" from the Store), macOS
and iOS (always), Android 11 and later, Linux when `libheif` is installed (with its `libde265` plugin), and Safari.
The decoders of Windows and Android give no transparency: a HEIC with alpha comes out opaque there.
`image_format_can_decode(ImageFormatType.Heic)` says whether it works on the player's device; when it doesn't, use
another format for pictures you ship, and tell players who load their own photos.

## HTML5

The same C++ runs as WebAssembly, so pictures decode to the same pixels and every function works, also the ones that
answer at once. HEIC works only in Safari (the browser decodes it, with the `_async` functions). The `_async` functions
run in turn on the main thread there (browsers give an extension no threads), so a big AVIF can pause the game for a
moment; keep big pictures small or show a "loading" screen.

Files of the game's Included Files can't be read with `buffer_load` in a browser: use the `_async` functions with a
file name (they fetch it), or `buffer_load_async` and pass the buffer.
