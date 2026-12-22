// GMImageFormats: the functions games use, on top of GMImageFormats_API. Copy this script with the extension.
//
//     var _spr = image_format_sprite_add("hero.webp", 16, 16);            // a sprite, all frames of an animated WebP
//     image_format_sprite_add_async("photo.avif", function(_sprite, _error, _message) { ... });
//     var _pic = image_format_load("level.jxl");                          // a picture: width, height, frames, durations
//     var _surf = image_format_to_surface(_pic);  image_format_free(_pic);
//     image_format_save_surface(application_surface, "shot.webp", ImageFormatType.WebP, { quality: 85 });
//
// A source is a file name (Included Files or the save area) or a buffer that holds a whole file. Functions that can fail
// return undefined or -1, and image_format_last_error() says why.
//
// HTML5: the browser reads AVIF, HEIC (Safari) and JPEG XL (where it can): only the _async functions read those there.
// Files of the game's Included Files are fetched by the _async functions; buffer_load can't read them in a browser.

// --------------------------------------------------------------------------------------------------------------- options

/// @func ImageFormatLoadOptions()
/// @desc What image_format_load, image_format_sprite_add... may be told. Give a struct with any of these fields.
function ImageFormatLoadOptions() constructor
{
    premultiply = false;      // colours multiplied by alpha (for bm_one / bm_inv_src_alpha blending)
    keep_colours = false;     // true: no conversion of colour profiles (ICC, wide gamut, HDR) to sRGB
    first_frame_only = false; // only the first frame of an animation
}

/// @func ImageFormatSaveOptions()
/// @desc What image_format_save_surface, image_format_encode... may be told.
function ImageFormatSaveOptions() constructor
{
    quality = 90;          // 0-100 (WebP, AVIF, JPEG)
    lossless = false;      // WebP and AVIF: exact pixels (PNG and QOI are always exact)
    effort = 4;            // 0-9: more = smaller files, slower (AVIF: 9 is very slow)
    premultiplied = false; // the pixels are premultiplied (as surfaces drawn with bm_one / bm_inv_src_alpha are)
    loops = 0;             // animations: how many times to play, 0 = for ever
}

/// @ignore
function __image_format_flags(_options)
{
    if (!is_struct(_options)) return 0;
    var _f = 0;
    if (_options[$ "premultiply"] ?? false) _f |= 1;
    if (_options[$ "keep_colours"] ?? false) _f |= 2;
    if (_options[$ "first_frame_only"] ?? false) _f |= 4;
    return _f;
}

/// @ignore
function __image_format_setting(_options, _name, _default)
{
    return is_struct(_options) ? (_options[$ _name] ?? _default) : _default;
}

/// @ignore
function __image_format_is_web()
{
    return os_browser != browser_not_a_browser;
}

// --------------------------------------------------------------------------------------------------------------- picture

/// @func ImageFormatPicture(handle)
/// @desc A decoded picture, made by image_format_load: don't make one yourself. Free it with image_format_free.
/// @ignore
function ImageFormatPicture(_handle) constructor
{
    handle = _handle;
    var _i = __image_format_image_info(_handle);
    width = _i[0];
    height = _i[1];
    frames = _i[2];
    has_alpha = _i[3] != 0;
    format = _i[4];            // an ImageFormatType
    loops = _i[5];             // how many times an animation plays, 0 = for ever
    premultiplied = _i[6] != 0;
    durations = __image_format_image_durations(_handle); // milliseconds of each frame (0 for still pictures)
    total_ms = 0;
    for (var _k = 0; _k < array_length(durations); _k++) total_ms += durations[_k];
}

/// @ignore
function __image_format_picture(_handle)
{
    if (_handle <= 0) return undefined;
    var _i = __image_format_image_info(_handle);
    if (array_length(_i) < 8)
    {
        __image_format_free(_handle);
        return undefined;
    }
    return new ImageFormatPicture(_handle);
}

/// @ignore
/// Reads a file into a new buffer; -1 when it isn't there (last_error says so)
function __image_format_read(_filename)
{
    if (!file_exists(_filename))
    {
        __image_format_error(ImageFormatError.FileNotFound, "no such file: " + string(_filename));
        return -1;
    }
    var _b = buffer_load(_filename);
    if (_b < 0) __image_format_error(ImageFormatError.FileNotFound, "the file couldn't be read: " + string(_filename));
    return _b;
}

/// @func image_format_detect_file(filename)
/// @desc The format of a file (an ImageFormatType) from its first bytes.
/// @param {String} filename
/// @returns {Real}
function image_format_detect_file(_filename)
{
    var _b = __image_format_read(_filename);
    if (_b < 0) return ImageFormatType.Unknown;
    var _f = image_format_detect(_b, 0, buffer_get_size(_b));
    buffer_delete(_b);
    return _f;
}

/// @func image_format_info(source, [offset], [size])
/// @desc What a picture is, without decoding it: a struct { format, format_name, width, height, frames, has_alpha,
///       animated, loops, bit_depth, has_icc, hdr }, or undefined (see image_format_last_error).
/// @param {String|Id.Buffer} source a file name, or a buffer with the file
/// @param {Real} [offset]
/// @param {Real} [size] -1 = to the end
/// @returns {Struct|Undefined}
function image_format_info(_source, _offset = 0, _size = -1)
{
    var _b = _source, _own = false;
    if (is_string(_source))
    {
        _b = __image_format_read(_source);
        if (_b < 0) return undefined;
        _own = true;
    }
    var _a = __image_format_info(_b, _offset, _size);
    if (_own) buffer_delete(_b);
    if (array_length(_a) < 10) return undefined;
    return {
        format: _a[0], format_name: image_format_name(_a[0]), width: _a[1], height: _a[2], frames: _a[3], has_alpha: _a[4] != 0,
        animated: _a[5] != 0, loops: _a[6], bit_depth: _a[7], has_icc: _a[8] != 0, hdr: _a[9] != 0
    };
}

/// @func image_format_load(source, [options])
/// @desc Decodes a picture at once. A struct ImageFormatPicture (width, height, frames, durations, has_alpha, format,
///       loops), or undefined. Free it with image_format_free when you have taken what you need.
/// @param {String|Id.Buffer} source a file name, or a buffer that holds the whole file
/// @param {Struct} [options] ImageFormatLoadOptions
/// @returns {Struct.ImageFormatPicture|Undefined}
function image_format_load(_source, _options = undefined)
{
    var _b = _source, _own = false;
    if (is_string(_source))
    {
        _b = __image_format_read(_source);
        if (_b < 0) return undefined;
        _own = true;
    }
    var _h = __image_format_decode(_b, 0, -1, __image_format_flags(_options));
    if (_own) buffer_delete(_b);
    return __image_format_picture(_h);
}

/// @func image_format_load_async(source, callback, [options])
/// @desc Decodes a picture on another thread. callback(picture, error, message) comes exactly once, a later step:
///       picture is an ImageFormatPicture, or undefined when error (an ImageFormatError) isn't 0.
///       A buffer may be deleted right after the call. Returns false when it couldn't even start (no callback then).
/// @param {String|Id.Buffer} source
/// @param {Function} callback
/// @param {Struct} [options]
/// @returns {Bool}
function image_format_load_async(_source, _callback, _options = undefined)
{
    var _flags = __image_format_flags(_options);
    var _done = method({ cb: _callback }, function(_handle, _error, _message)
    {
        if (_error != 0)
        {
            __image_format_free(_handle);
            cb(undefined, _error, _message);
            return;
        }
        var _p = __image_format_picture(_handle);
        if (_p == undefined) cb(undefined, image_format_last_error_code(), image_format_last_error());
        else cb(_p, 0, "");
    });
    var _h;
    if (is_string(_source) && __image_format_is_web())
    {
        _h = __image_format_decode_file_async(_source, _flags, _done);
    }
    else
    {
        var _b = _source, _own = false;
        if (is_string(_source))
        {
            _b = __image_format_read(_source);
            if (_b < 0) return false;
            _own = true;
        }
        _h = __image_format_decode_async(_b, 0, -1, _flags, _done);
        if (_own) buffer_delete(_b);
    }
    return _h > 0;
}

/// @func image_format_free(picture)
/// @desc Frees the pixels of a picture.
/// @param {Struct.ImageFormatPicture} picture
function image_format_free(_picture)
{
    if (is_struct(_picture) && _picture.handle > 0)
    {
        __image_format_free(_picture.handle);
        _picture.handle = -1;
    }
}

/// @func image_format_to_buffer(picture, [frame], [buffer], [offset])
/// @desc The RGBA pixels of a frame (width * height * 4 bytes, rows from the top). Into a new buffer, or into yours.
/// @param {Struct.ImageFormatPicture} picture
/// @param {Real} [frame]
/// @param {Id.Buffer} [buffer]
/// @param {Real} [offset]
/// @returns {Id.Buffer} the buffer, or -1
function image_format_to_buffer(_picture, _frame = 0, _buffer = -1, _offset = 0)
{
    var _new = _buffer < 0;
    if (_new) _buffer = buffer_create(_picture.width * _picture.height * 4, buffer_fixed, 1);
    if (__image_format_frame_read(_picture.handle, _frame, _buffer, _offset) != 0)
    {
        if (_new) buffer_delete(_buffer);
        return -1;
    }
    // bytes written by an extension don't count as used: buffer_save, buffer_copy and sounds would see none
    var _end = _offset + _picture.width * _picture.height * 4;
    if (buffer_get_used_size(_buffer) < _end) buffer_set_used_size(_buffer, _end);
    return _buffer;
}

/// @func image_format_to_surface(picture, [frame], [surface])
/// @desc A frame on a surface: a new one of the picture's size, or yours (it must have that size).
/// @param {Struct.ImageFormatPicture} picture
/// @param {Real} [frame]
/// @param {Id.Surface} [surface]
/// @returns {Id.Surface} or -1
function image_format_to_surface(_picture, _frame = 0, _surface = -1)
{
    // a new buffer each time: a browser may read it later than buffer_set_surface returns
    var _b = image_format_to_buffer(_picture, _frame);
    if (_b < 0) return -1;
    if (!surface_exists(_surface)) _surface = surface_create(_picture.width, _picture.height);
    if (__image_format_is_web()) draw_flush();
    buffer_set_surface(_b, _surface, 0);
    buffer_delete(_b);
    return _surface;
}

/// @func image_format_to_sprite(picture, [origin_x], [origin_y], [first], [count])
/// @desc A new sprite with the frames of a picture. Its speed is set (in frames per second) from the average frame
///       length; for frames of different lengths use image_format_frame_at.
/// @param {Struct.ImageFormatPicture} picture
/// @param {Real} [origin_x]
/// @param {Real} [origin_y]
/// @param {Real} [first]
/// @param {Real} [count] -1 = to the last frame
/// @returns {Asset.GMSprite} or -1
function image_format_to_sprite(_picture, _origin_x = 0, _origin_y = 0, _first = 0, _count = -1)
{
    if (_count < 0) _count = _picture.frames - _first;
    var _sprite = -1, _surface = -1;
    for (var _i = 0; _i < _count; _i++)
    {
        _surface = image_format_to_surface(_picture, _first + _i, _surface);
        if (_surface < 0)
        {
            if (_sprite >= 0) sprite_delete(_sprite);
            return -1;
        }
        if (_i == 0) _sprite = sprite_create_from_surface(_surface, 0, 0, _picture.width, _picture.height, false, false, _origin_x, _origin_y);
        else sprite_add_from_surface(_sprite, _surface, 0, 0, _picture.width, _picture.height, false, false);
    }
    if (surface_exists(_surface)) surface_free(_surface);
    if (_sprite >= 0 && _count > 1 && _picture.total_ms > 0)
    {
        sprite_set_speed(_sprite, 1000 * _count / _picture.total_ms, spritespeed_framespersecond);
    }
    return _sprite;
}

/// @func image_format_frame_at(picture, milliseconds)
/// @desc Which frame shows at a time since the animation began, with the real length of each frame and the loops.
/// @param {Struct.ImageFormatPicture} picture
/// @param {Real} milliseconds
/// @returns {Real}
function image_format_frame_at(_picture, _milliseconds)
{
    var _n = array_length(_picture.durations);
    if (_n <= 1 || _picture.total_ms <= 0) return 0;
    var _t = max(0, _milliseconds);
    if (_picture.loops > 0 && _t >= _picture.total_ms * _picture.loops) return _n - 1;
    _t = _t mod _picture.total_ms;
    for (var _i = 0; _i < _n; _i++)
    {
        _t -= _picture.durations[_i];
        if (_t < 0) return _i;
    }
    return _n - 1;
}

/// @func image_format_sprite_add(source, [origin_x], [origin_y], [options])
/// @desc Like sprite_add, for every format here: a new sprite (all frames of an animation), or -1.
/// @param {String|Id.Buffer} source
/// @param {Real} [origin_x]
/// @param {Real} [origin_y]
/// @param {Struct} [options] ImageFormatLoadOptions
/// @returns {Asset.GMSprite}
function image_format_sprite_add(_source, _origin_x = 0, _origin_y = 0, _options = undefined)
{
    var _p = image_format_load(_source, _options);
    if (_p == undefined) return -1;
    var _s = image_format_to_sprite(_p, _origin_x, _origin_y);
    image_format_free(_p);
    return _s;
}

/// @func image_format_sprite_add_async(source, callback, [origin_x], [origin_y], [options])
/// @desc Decodes on another thread, then makes the sprite: callback(sprite, error, message, picture_facts) once.
///       sprite is -1 when error isn't 0. picture_facts: { width, height, frames, durations, loops, format }.
/// @param {String|Id.Buffer} source
/// @param {Function} callback
/// @param {Real} [origin_x]
/// @param {Real} [origin_y]
/// @param {Struct} [options]
/// @returns {Bool} false: it couldn't start (no callback)
function image_format_sprite_add_async(_source, _callback, _origin_x = 0, _origin_y = 0, _options = undefined)
{
    var _ctx = { cb: _callback, ox: _origin_x, oy: _origin_y };
    return image_format_load_async(_source, method(_ctx, function(_p, _error, _message)
    {
        if (_p == undefined)
        {
            cb(-1, _error, _message, undefined);
            return;
        }
        var _s = image_format_to_sprite(_p, ox, oy);
        var _facts = { width: _p.width, height: _p.height, frames: _p.frames, durations: _p.durations, loops: _p.loops, format: _p.format };
        image_format_free(_p);
        if (_s < 0) cb(-1, image_format_last_error_code(), image_format_last_error(), _facts);
        else cb(_s, 0, "", _facts);
    }), _options);
}

/// @func image_format_surface_load(source, [options])
/// @desc The first frame of a picture on a new surface, or -1. Surfaces can be lost: keep the file to load it again.
/// @param {String|Id.Buffer} source
/// @param {Struct} [options]
/// @returns {Id.Surface}
function image_format_surface_load(_source, _options = undefined)
{
    var _o = is_struct(_options) ? variable_clone(_options) : {};
    _o.first_frame_only = true;
    var _p = image_format_load(_source, _o);
    if (_p == undefined) return -1;
    var _s = image_format_to_surface(_p, 0);
    image_format_free(_p);
    return _s;
}

/// @func image_format_buffer_load(source, [options])
/// @desc The first frame as RGBA pixels: { buffer, width, height } or undefined. Delete the buffer yourself.
/// @param {String|Id.Buffer} source
/// @param {Struct} [options]
/// @returns {Struct|Undefined}
function image_format_buffer_load(_source, _options = undefined)
{
    var _o = is_struct(_options) ? variable_clone(_options) : {};
    _o.first_frame_only = true;
    var _p = image_format_load(_source, _o);
    if (_p == undefined) return undefined;
    var _r = { buffer: image_format_to_buffer(_p, 0), width: _p.width, height: _p.height };
    image_format_free(_p);
    return _r.buffer < 0 ? undefined : _r;
}

// ---------------------------------------------------------------------------------------------------------------- saving

/// @func image_format_from_filename(filename)
/// @desc The ImageFormatType that the end of a file name means (".webp" -> WebP), or Unknown.
/// @param {String} filename
/// @returns {Real}
function image_format_from_filename(_filename)
{
    var _e = string_lower(filename_ext(_filename));
    switch (_e)
    {
        case ".png": return ImageFormatType.Png;
        case ".jpg": case ".jpeg": return ImageFormatType.Jpeg;
        case ".gif": return ImageFormatType.Gif;
        case ".webp": return ImageFormatType.WebP;
        case ".avif": return ImageFormatType.Avif;
        case ".heic": case ".heif": return ImageFormatType.Heic;
        case ".jxl": return ImageFormatType.Jxl;
        case ".qoi": return ImageFormatType.Qoi;
        case ".tga": return ImageFormatType.Tga;
        case ".psd": return ImageFormatType.Psd;
        case ".bmp": return ImageFormatType.Bmp;
    }
    return ImageFormatType.Unknown;
}

/// @func image_format_encode(buffer, width, height, format, [options], [offset])
/// @desc RGBA pixels (width * height * 4 bytes) to a file in a new buffer, or -1. Formats: WebP, AVIF, PNG, JPEG, QOI.
/// @param {Id.Buffer} buffer
/// @param {Real} width
/// @param {Real} height
/// @param {Real} format an ImageFormatType
/// @param {Struct} [options] ImageFormatSaveOptions
/// @param {Real} [offset]
/// @returns {Id.Buffer}
function image_format_encode(_buffer, _width, _height, _format, _options = undefined, _offset = 0)
{
    var _h = __image_format_encode(_buffer, _offset, _width, _height, _format, __image_format_setting(_options, "quality", 90),
                                   __image_format_setting(_options, "lossless", false), __image_format_setting(_options, "effort", 4),
                                   __image_format_setting(_options, "premultiplied", false) ? 1 : 0);
    return __image_format_take_encoded(_h);
}

/// @ignore
function __image_format_take_encoded(_h)
{
    if (_h <= 0) return -1;
    var _n = __image_format_encoded_size(_h);
    var _out = buffer_create(max(1, _n), buffer_fixed, 1);
    var _r = __image_format_encoded_read(_h, _out, 0);
    __image_format_free(_h);
    if (_r != 0)
    {
        buffer_delete(_out);
        return -1;
    }
    buffer_set_used_size(_out, _n); // written by the extension: not counted as used otherwise
    return _out;
}

/// @func image_format_encode_async(buffer, width, height, format, callback, [options], [offset])
/// @desc The same on another thread: callback(file_buffer, error, message) once; file_buffer is -1 on error.
///       The pixels are copied at once: the buffer may change or be deleted after the call.
/// @returns {Bool} false: it couldn't start (no callback)
function image_format_encode_async(_buffer, _width, _height, _format, _callback, _options = undefined, _offset = 0)
{
    var _done = method({ cb: _callback }, function(_handle, _error, _message)
    {
        if (_error != 0)
        {
            __image_format_free(_handle);
            cb(-1, _error, _message);
            return;
        }
        var _b = __image_format_take_encoded(_handle);
        if (_b < 0) cb(-1, image_format_last_error_code(), image_format_last_error());
        else cb(_b, 0, "");
    });
    var _h = __image_format_encode_async(_buffer, _offset, _width, _height, _format, __image_format_setting(_options, "quality", 90),
                                         __image_format_setting(_options, "lossless", false), __image_format_setting(_options, "effort", 4),
                                         __image_format_setting(_options, "premultiplied", false) ? 1 : 0, _done);
    return _h > 0;
}

/// @ignore
/// The RGBA pixels of a surface in a new buffer
function __image_format_surface_pixels(_surface)
{
    var _w = surface_get_width(_surface), _h = surface_get_height(_surface);
    var _b = buffer_create(_w * _h * 4, buffer_fixed, 1);
    buffer_get_surface(_b, _surface, 0);
    return _b;
}

/// @func image_format_save_buffer(buffer, width, height, filename, [format], [options])
/// @desc RGBA pixels to a file (the format from the file name's ending when not given). true when written.
/// @returns {Bool}
function image_format_save_buffer(_buffer, _width, _height, _filename, _format = undefined, _options = undefined)
{
    _format ??= image_format_from_filename(_filename);
    var _out = image_format_encode(_buffer, _width, _height, _format, _options);
    if (_out < 0) return false;
    buffer_save(_out, _filename);
    buffer_delete(_out);
    return true;
}

/// @func image_format_save_surface(surface, filename, [format], [options])
/// @desc A surface to a file (WebP, AVIF, PNG, JPEG or QOI). true when written.
/// @returns {Bool}
function image_format_save_surface(_surface, _filename, _format = undefined, _options = undefined)
{
    if (!surface_exists(_surface))
    {
        __image_format_error(ImageFormatError.InvalidArgument, "no such surface");
        return false;
    }
    var _b = __image_format_surface_pixels(_surface);
    var _ok = image_format_save_buffer(_b, surface_get_width(_surface), surface_get_height(_surface), _filename, _format, _options);
    buffer_delete(_b);
    return _ok;
}

/// @func image_format_save_surface_async(surface, filename, callback, [format], [options])
/// @desc The same with the encoding on another thread (the pixels are read at once): callback(ok, error, message).
/// @returns {Bool} false: it couldn't start (no callback)
function image_format_save_surface_async(_surface, _filename, _callback, _format = undefined, _options = undefined)
{
    if (!surface_exists(_surface))
    {
        __image_format_error(ImageFormatError.InvalidArgument, "no such surface");
        return false;
    }
    _format ??= image_format_from_filename(_filename);
    var _b = __image_format_surface_pixels(_surface);
    var _ok = image_format_encode_async(_b, surface_get_width(_surface), surface_get_height(_surface), _format,
        method({ cb: _callback, name: _filename }, function(_file, _error, _message)
        {
            if (_file < 0)
            {
                cb(false, _error, _message);
                return;
            }
            buffer_save(_file, name);
            buffer_delete(_file);
            cb(true, 0, "");
        }), _options);
    buffer_delete(_b);
    return _ok;
}

/// @func image_format_save_sprite(sprite, subimg, filename, [format], [options])
/// @desc One image of a sprite to a file. true when written.
/// @returns {Bool}
function image_format_save_sprite(_sprite, _subimg, _filename, _format = undefined, _options = undefined)
{
    var _w = sprite_get_width(_sprite), _h = sprite_get_height(_sprite);
    var _s = surface_create(_w, _h);
    surface_set_target(_s);
    draw_clear_alpha(c_black, 0);
    gpu_push_state();
    gpu_set_blendenable(false);
    draw_sprite(_sprite, _subimg, sprite_get_xoffset(_sprite), sprite_get_yoffset(_sprite));
    gpu_pop_state();
    surface_reset_target();
    var _ok = image_format_save_surface(_s, _filename, _format, _options);
    surface_free(_s);
    return _ok;
}

// ------------------------------------------------------------------------------------------------------- animated WebP

/// @func image_format_animation_begin(width, height, [options])
/// @desc Starts an animated WebP. Add frames with image_format_animation_add, then image_format_animation_end.
///       options: ImageFormatSaveOptions (quality, lossless, effort, loops). Returns a handle (> 0) or an error.
/// @returns {Real}
function image_format_animation_begin(_width, _height, _options = undefined)
{
    return __image_format_anim_begin(_width, _height, __image_format_setting(_options, "loops", 0), __image_format_setting(_options, "quality", 90),
                                     __image_format_setting(_options, "lossless", false), __image_format_setting(_options, "effort", 4));
}

/// @func image_format_animation_add(animation, buffer, milliseconds, [premultiplied])
/// @desc Adds a frame: a buffer of RGBA pixels of the animation's size.
/// @returns {Real} 0 or an ImageFormatError
function image_format_animation_add(_anim, _buffer, _milliseconds, _premultiplied = false)
{
    return __image_format_anim_add(_anim, _buffer, 0, _milliseconds, _premultiplied ? 1 : 0);
}

/// @func image_format_animation_add_surface(animation, surface, milliseconds, [premultiplied])
/// @desc Adds a frame from a surface of the animation's size.
/// @returns {Real} 0 or an ImageFormatError
function image_format_animation_add_surface(_anim, _surface, _milliseconds, _premultiplied = false)
{
    if (!surface_exists(_surface)) return __image_format_error(ImageFormatError.InvalidArgument, "no such surface");
    var _b = __image_format_surface_pixels(_surface);
    var _r = __image_format_anim_add(_anim, _b, 0, _milliseconds, _premultiplied ? 1 : 0);
    buffer_delete(_b);
    return _r;
}

/// @func image_format_animation_end(animation, [filename])
/// @desc Finishes the animation: the file in a new buffer, or saved to filename (then true/false). -1 on error.
function image_format_animation_end(_anim, _filename = undefined)
{
    var _b = __image_format_take_encoded(__image_format_anim_end(_anim));
    if (_filename == undefined || _b < 0) return _b;
    buffer_save(_b, _filename);
    buffer_delete(_b);
    return true;
}

/// @func image_format_animation_cancel(animation)
/// @desc Throws an unfinished animation away.
function image_format_animation_cancel(_anim)
{
    __image_format_free(_anim);
}
