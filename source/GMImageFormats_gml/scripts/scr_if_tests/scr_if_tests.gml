// The self-test: every function, the reference files against the PNG originals, the background functions, saving, wrong
// input and damaged files. if_tests_step does a little of it in each frame. The files are read with buffer_load_async (the
// Async - Save/Load event of obj_if_app hands them over), which works the same on every platform, browsers too.

#macro IF_CHECKS 834 // passed + skipped: a check that silently stops running fails the run
#macro IF_DIR "gmif_tests/"

function if_tests_start()
{
    global.if_state = {
        lines: [], passed: 0, failed: 0, skipped: 0, bad: 0, done: false, part: "", index: -1, at: 0, steps: [], wait: undefined, since: 0,
        began: current_time, files: {}, loading: {}, waiting: 0, tests: [], crcs: {},
        parts: [
            ["Basics", if_basics], ["Reading the files", if_files], ["Expected pictures", if_expected], ["Every reference file", if_references],
            ["Sprites, surfaces, buffers", if_outputs], ["In the background", if_background], ["Saving", if_saving],
            ["Animated WebP", if_animation], ["Limits", if_limits], ["Wrong input", if_wrong], ["Damaged files", if_damaged],
            ["Large pictures", if_speed], ["Nothing left over", if_left]]
    };
}

function if_tests_step()
{
    var _t = global.if_state;
    if (_t.done) return;
    if (_t.wait != undefined)
    {
        var _ready = _t.wait();
        if (!_ready && current_time - _t.since < 60000) return;
        if_ok(_ready, "waited a minute in vain");
        _t.wait = undefined;
    }
    var _began = current_time;
    while (_t.wait == undefined && current_time - _began < 12)
    {
        if (_t.at < array_length(_t.steps))
        {
            var _step = _t.steps[_t.at];
            _t.at++;
            _step();
            continue;
        }
        if (_t.index >= 0) if_log($"{_t.part}: {_t.failed == _t.bad ? "ok" : "FAILED"}");
        _t.index++;
        if (_t.index >= array_length(_t.parts))
        {
            _t.done = true;
            if_log($"{_t.passed} passed, {_t.skipped} skipped, {_t.failed} failed, {(current_time - _t.began) div 1000} seconds");
            return;
        }
        _t.part = _t.parts[_t.index][0];
        _t.bad = _t.failed;
        _t.at = 0;
        _t.steps = [_t.parts[_t.index][1]];
    }
}

/// One more step of this part, after those already planned
function if_then(_function)
{
    array_push(global.if_state.steps, _function);
}

function if_log(_line)
{
    array_push(global.if_state.lines, _line);
    show_debug_message("GMIF: " + _line);
}

function if_ok(_good, _what)
{
    if (_good)
    {
        global.if_state.passed++;
        return true;
    }
    global.if_state.failed++;
    if_log($"  FAILED: {_what}   [{image_format_last_error_code()} {image_format_last_error()}]");
    return false;
}

/// Checks that this platform can't make: counted, and said
function if_skip(_count, _why)
{
    global.if_state.skipped += _count;
    if_log($"  skipped {_count}: {_why}");
}

/// It must fail with this code, and say something
function if_bad(_result, _code, _what)
{
    if_ok(_result == _code && image_format_last_error_code() == _code && image_format_last_error() != "", $"{_what}: {_result} instead of {_code}");
}

function if_later(_function)
{
    global.if_state.wait = _function;
    global.if_state.since = current_time;
}

/// A file read at the start (a buffer the test keeps)
function if_file(_name)
{
    return global.if_state.files[$ _name] ?? -1;
}

/// The CRC-32 of the manifest is zlib's; buffer_crc32 may leave out the last inversion
function if_crc_is(_crc, _want)
{
    return _crc == _want || ((~_crc) & 0xFFFFFFFF) == _want;
}

function if_crc(_buffer)
{
    return buffer_crc32(_buffer, 0, buffer_get_size(_buffer));
}

/// [largest difference, average difference] of two RGBA pictures. clear: colours under alpha 0 don't count
function if_diff(_a, _b, _bytes, _clear)
{
    var _max = 0, _sum = 0;
    for (var _i = 0; _i < _bytes; _i += 4)
    {
        var _a0 = buffer_peek(_a, _i + 3, buffer_u8), _b0 = buffer_peek(_b, _i + 3, buffer_u8);
        var _d = abs(_a0 - _b0);
        _max = max(_max, _d);
        _sum += _d;
        if (_clear && _a0 == 0 && _b0 == 0) continue;
        for (var _k = 0; _k < 3; _k++)
        {
            _d = abs(buffer_peek(_a, _i + _k, buffer_u8) - buffer_peek(_b, _i + _k, buffer_u8));
            _max = max(_max, _d);
            _sum += _d;
        }
    }
    return [_max, _sum / max(1, _bytes)];
}

/// JPEG has no alpha: compares the colours of the opaque right half only
function if_diff_opaque(_a, _b, _w, _h)
{
    var _max = 0, _sum = 0, _n = 0;
    for (var _y = 0; _y < _h; _y++) for (var _x = _w div 2; _x < _w; _x++)
    {
        var _i = (_y * _w + _x) * 4;
        for (var _k = 0; _k < 3; _k++)
        {
            var _d = abs(buffer_peek(_a, _i + _k, buffer_u8) - buffer_peek(_b, _i + _k, buffer_u8));
            _max = max(_max, _d);
            _sum += _d;
            _n++;
        }
        if (buffer_peek(_b, _i + 3, buffer_u8) != 255) _max = 999;
    }
    return [_max, _sum / max(1, _n)];
}

/// A test picture: w x h RGBA with colours that change in x and y; the left quarter is see-through, the next half-see-through
function if_pattern(_w, _h)
{
    var _b = buffer_create(_w * _h * 4, buffer_fixed, 1);
    for (var _y = 0; _y < _h; _y++) for (var _x = 0; _x < _w; _x++)
    {
        buffer_write(_b, buffer_u8, (_x * 255) div max(1, _w - 1));
        buffer_write(_b, buffer_u8, (_y * 255) div max(1, _h - 1));
        buffer_write(_b, buffer_u8, ((_x + _y) * 7) mod 256);
        buffer_write(_b, buffer_u8, _x < _w div 4 ? 0 : (_x < _w div 2 ? 128 : 255));
    }
    return _b;
}

/// A fixed buffer with a copy of some bytes
function if_copy(_src, _bytes)
{
    var _c = buffer_create(max(1, _bytes), buffer_fixed, 1);
    buffer_copy(_src, 0, _bytes, _c, 0);
    return _c;
}

// ---------------------------------------------------------------------------------------------------------------- the parts

function if_basics()
{
    if_ok(image_format_get_version() == "1.0.0", "version " + image_format_get_version());
    var _v = image_format_library_versions();
    if_log("  " + _v);
    if_ok(string_pos("libwebp", _v) > 0, "the libraries' versions");
    if_ok(image_format_is_ready(), "ready");
    if_ok(image_format_get_count() == 0, "nothing loaded");
    var _can = "";
    for (var _f = ImageFormatType.Png; _f <= ImageFormatType.Bmp; _f++)
    {
        if_ok(image_format_name(_f) != image_format_name(ImageFormatType.Unknown), $"the name of {_f}");
        _can += $"{image_format_name(_f)}:{image_format_can_decode(_f) ? "r" : "-"}{image_format_can_encode(_f) ? "w" : "-"} ";
        if (_f != ImageFormatType.Heic) if_ok(image_format_can_decode(_f), $"reads {image_format_name(_f)}");
    }
    if_log("  " + _can);
    if_ok(image_format_can_encode(ImageFormatType.Png) && image_format_can_encode(ImageFormatType.WebP) && image_format_can_encode(ImageFormatType.Avif)
          && image_format_can_encode(ImageFormatType.Jpeg) && image_format_can_encode(ImageFormatType.Qoi), "writes PNG, WebP, AVIF, JPEG, QOI");
    if_ok(!image_format_can_decode(ImageFormatType.Unknown) && !image_format_can_encode(ImageFormatType.Heic) && !image_format_can_encode(-3), "nothing for unknown formats");
    if_ok(image_format_from_filename("a/b/Pic.WEBP") == ImageFormatType.WebP && image_format_from_filename("x.jxl") == ImageFormatType.Jxl
          && image_format_from_filename("x.heif") == ImageFormatType.Heic && image_format_from_filename("x") == ImageFormatType.Unknown, "formats from file names");
    if_ok(image_format_info(IF_DIR + "nothing.webp") == undefined && image_format_last_error_code() == ImageFormatError.FileNotFound, "a file that isn't there");
    if_ok(image_format_get_count() == 0, "still nothing");
}

/// Reads manifest.json, then every file in it (each test's file and expected pictures)
function if_files()
{
    if_read("manifest.json");
    if_later(function() { return global.if_state.waiting == 0; });
    if_then(function()
    {
        var _b = if_file("manifest.json");
        if (!if_ok(_b >= 0, "manifest.json")) return;
        buffer_seek(_b, buffer_seek_start, 0);
        var _m = json_parse(buffer_read(_b, buffer_text));
        global.if_state.tests = _m.tests;
        global.if_state.crcs = _m.crc;
        for (var _i = 0; _i < array_length(_m.tests); _i++)
        {
            var _e = _m.tests[_i];
            if_read(_e.file);
            for (var _k = 0; _k < array_length(_e.expect); _k++) if_read(_e.expect[_k]);
        }
        var _names = struct_get_names(_m.crc);
        for (var _i = 0; _i < array_length(_names); _i++) if_read(_names[_i]);
        if_read("photo.png");
        if_later(function() { return global.if_state.waiting == 0; });
        if_then(function()
        {
            var _t = global.if_state, _names = struct_get_names(_t.loading), _missing = [];
            for (var _i = 0; _i < array_length(_names); _i++) if (if_file(_names[_i]) < 0) array_push(_missing, _names[_i]);
            if_ok(array_length(_missing) == 0, $"files that couldn't be read: {_missing}");
            if_log($"  {array_length(_names)} files, {array_length(_t.tests)} reference tests");
        });
    });
}

/// Starts reading a file; obj_if_app's Async - Save/Load event puts it in global.if_state.files
function if_read(_name)
{
    var _t = global.if_state;
    if (struct_exists(_t.loading, _name)) return;
    var _b = buffer_create(1, buffer_grow, 1);
    var _id = buffer_load_async(_b, IF_DIR + _name, 0, -1);
    _t.loading[$ _name] = { id: _id, buffer: _b };
    _t.waiting++;
}

/// From the Async - Save/Load event
function if_tests_loaded(_id, _status)
{
    if (!variable_global_exists("if_state")) return;
    var _t = global.if_state, _names = struct_get_names(_t.loading);
    for (var _i = 0; _i < array_length(_names); _i++)
    {
        var _l = _t.loading[$ _names[_i]];
        if (_l.id != _id || _l.buffer < 0) continue;
        _t.waiting--;
        // a fixed copy of exactly the file's bytes
        if (_status) _t.files[$ _names[_i]] = if_copy(_l.buffer, buffer_get_size(_l.buffer));
        buffer_delete(_l.buffer);
        _l.buffer = -1;
        return;
    }
}

/// The expected PNGs, decoded here, have the CRCs Python found: the PNG reader is right, so the comparisons can trust it
function if_expected()
{
    var _t = global.if_state, _names = struct_get_names(_t.crcs);
    array_sort(_names, true);
    for (var _i = 0; _i < array_length(_names); _i++)
    {
        var _p = image_format_load(if_file(_names[_i]));
        if (!if_ok(_p != undefined, $"{_names[_i]} decodes")) continue;
        var _b = image_format_to_buffer(_p);
        var _crc = if_crc(_b);
        if_ok(if_crc_is(_crc, _t.crcs[$ _names[_i]]), $"{_names[_i]}: CRC {_crc} instead of {_t.crcs[$ _names[_i]]}");
        buffer_delete(_b);
        image_format_free(_p);
    }
}

/// Each reference file: its format, what info says, and each frame against the original
function if_references()
{
    var _t = global.if_state;
    for (var _i = 0; _i < array_length(_t.tests); _i++) if_then(method({ e: _t.tests[_i] }, function() { if_reference(e); }));
}

function if_reference(_e)
{
    var _b = if_file(_e.file);
    if (!image_format_can_decode(_e.format))
    {
        if_skip(16 + array_length(_e.expect) * 2, $"{_e.file}: this platform doesn't read {image_format_name(_e.format)}");
        return;
    }
    // the HEIF decoders of Windows (Microsoft's Store extension) and Android give no transparency: a HEIC with alpha comes out opaque
    if (_e.format == ImageFormatType.Heic && _e.alpha != 0 && (os_type == os_windows || os_type == os_android) && os_browser == browser_not_a_browser)
    {
        if_skip(16 + array_length(_e.expect) * 2, $"{_e.file}: this system reads HEIC without its transparency");
        return;
    }
    if (!if_ok(_b >= 0, _e.file)) return;
    if_ok(image_format_detect(_b, 0, -1) == _e.format, $"{_e.file}: format {image_format_detect(_b, 0, -1)}");
    var _i = image_format_info(_b);
    if (!if_ok(_i != undefined, $"{_e.file}: info")) return;
    if_ok(_i.format == _e.format && _i.width == _e.width && _i.height == _e.height, $"{_e.file}: {_i.width} x {_i.height}");
    if_ok(_i.frames == _e.frames && _i.animated == (_e.animated != 0), $"{_e.file}: {_i.frames} frames");
    if_ok(_i.has_alpha == (_e.alpha != 0), $"{_e.file}: alpha {_i.has_alpha}");
    if_ok(_i.loops == _e.loops, $"{_e.file}: loops {_i.loops}");
    // HEIC: each system says differently whether the file's profile counts (Apple: yes)
    if_ok((_i.has_icc == (_e.icc != 0) || _e.format == ImageFormatType.Heic) && _i.hdr == (_e.hdr != 0) && _i.bit_depth == _e.bit_depth, $"{_e.file}: icc {_i.has_icc} hdr {_i.hdr} depth {_i.bit_depth}");

    var _p = image_format_load(_b);
    if (!if_ok(_p != undefined, $"{_e.file}: decodes")) return;
    if_ok(_p.width == _e.width && _p.height == _e.height && _p.frames == _e.frames && _p.format == _e.format, $"{_e.file}: the picture's size");
    if_ok(!_p.premultiplied && _p.has_alpha == (_e.alpha != 0), $"{_e.file}: straight alpha");
    var _want = array_length(_e.durations) > 0 ? _e.durations : array_create(_e.frames, 0);
    if_ok(array_equals(_p.durations, _want), $"{_e.file}: durations {_p.durations}");
    var _sums = "";
    for (var _f = 0; _f < _p.frames; _f++)
    {
        var _px = image_format_to_buffer(_p, _f);
        _sums += string(if_crc(_px)) + " ";
        if (_f < array_length(_e.expect))
        {
            var _x = image_format_load(if_file(_e.expect[_f]));
            if (if_ok(_x != undefined && _x.width == _p.width && _x.height == _p.height, $"{_e.file}: {_e.expect[_f]}"))
            {
                var _xb = image_format_to_buffer(_x);
                var _d = if_diff(_px, _xb, buffer_get_size(_px), _e.clear != 0);
                if_ok(_d[0] <= _e.max_diff && _d[1] <= _e.mean_diff, $"{_e.file} frame {_f}: differs by {_d[0]} at most, {_d[1]} on average (allowed {_e.max_diff}, {_e.mean_diff})");
                buffer_delete(_xb);
                image_format_free(_x);
            }
        }
        buffer_delete(_px);
    }
    // the same file with the colours kept as they are: different exactly when there was something to convert
    var _k = image_format_load(_b, { keep_colours: true, first_frame_only: true });
    if (if_ok(_k != undefined && _k.frames == 1, $"{_e.file}: first frame only"))
    {
        var _kb = image_format_to_buffer(_k), _pb = image_format_to_buffer(_p);
        var _same = if_crc(_kb) == if_crc(_pb);
        var _converts = _e.icc != 0 || _e.hdr != 0;
        if_ok(_same != _converts, $"{_e.file}: colours converted {!_same}");
        buffer_delete(_kb);
        buffer_delete(_pb);
        image_format_free(_k);
    }
    if_ok(image_format_get_count() == 1, $"{_e.file}: one picture held");
    image_format_free(_p);
    if_ok(image_format_get_count() == 0, $"{_e.file}: freed");
    if_log($"  {_e.file}: {_sums}");
}

function if_outputs()
{
    var _p = image_format_load(if_file("anim.webp"));
    if (!if_ok(_p != undefined, "anim.webp")) return;
    var _s = image_format_to_sprite(_p, 32, 24);
    if_ok(sprite_exists(_s) && sprite_get_number(_s) == 6 && sprite_get_width(_s) == 64 && sprite_get_height(_s) == 48, "a sprite of 6 frames");
    if_ok(sprite_get_xoffset(_s) == 32 && sprite_get_yoffset(_s) == 24, "its origin");
    if_ok(abs(sprite_get_speed(_s) - 6000 / 750) < 0.01 && sprite_get_speed_type(_s) == spritespeed_framespersecond, $"its speed {sprite_get_speed(_s)}");
    // what the sprite shows is what the picture has
    var _surf = surface_create(64, 48);
    for (var _f = 0; _f < 6; _f += 5)
    {
        surface_set_target(_surf);
        draw_clear_alpha(c_black, 0);
        gpu_push_state();
        gpu_set_blendenable(false);
        draw_sprite(_s, _f, 32, 24);
        gpu_pop_state();
        surface_reset_target();
        var _a = buffer_create(64 * 48 * 4, buffer_fixed, 1);
        buffer_get_surface(_a, _surf, 0);
        var _b = image_format_to_buffer(_p, _f);
        var _d = if_diff(_a, _b, 64 * 48 * 4, true);
        if_ok(_d[0] <= 1, $"sprite frame {_f} differs by {_d[0]}");
        buffer_delete(_a);
        buffer_delete(_b);
    }
    surface_free(_surf);
    sprite_delete(_s);
    // a surface, and a buffer at an offset
    var _sf = image_format_to_surface(_p, 3);
    if_ok(surface_exists(_sf) && surface_get_width(_sf) == 64 && surface_get_height(_sf) == 48, "a surface");
    var _a = buffer_create(64 * 48 * 4, buffer_fixed, 1);
    buffer_get_surface(_a, _sf, 0);
    var _b = buffer_create(64 * 48 * 4 + 10, buffer_fixed, 1);
    if_ok(image_format_to_buffer(_p, 3, _b, 10) == _b, "into a buffer at an offset");
    if_ok(buffer_crc32(_a, 0, 64 * 48 * 4) == buffer_crc32(_b, 10, 64 * 48 * 4), "the surface has the same pixels");
    if_ok(image_format_to_surface(_p, 4, _sf) == _sf, "onto the same surface");
    buffer_delete(_a);
    buffer_delete(_b);
    surface_free(_sf);
    if_ok(image_format_frame_at(_p, 0) == 0 && image_format_frame_at(_p, 99) == 0 && image_format_frame_at(_p, 100) == 1
          && image_format_frame_at(_p, 449) == 3 && image_format_frame_at(_p, 749) == 5 && image_format_frame_at(_p, 750) == 0, "frames by time");
    _p.loops = 2;
    if_ok(image_format_frame_at(_p, 1500) == 5 && image_format_frame_at(_p, 99999) == 5 && image_format_frame_at(_p, 760) == 0, "it stops after its loops");
    image_format_free(_p);
    image_format_free(_p); // twice is harmless
    // premultiplied: colours times alpha
    var _st = image_format_load(if_file("alpha_lossless.webp"));
    var _pm = image_format_load(if_file("alpha_lossless.webp"), { premultiply: true });
    if (if_ok(_st != undefined && _pm != undefined && _pm.premultiplied, "premultiplied"))
    {
        var _sb = image_format_to_buffer(_st), _pb = image_format_to_buffer(_pm), _worst = 0, _n = buffer_get_size(_sb);
        for (var _i = 0; _i < _n; _i += 4)
        {
            var _al = buffer_peek(_sb, _i + 3, buffer_u8);
            if (buffer_peek(_pb, _i + 3, buffer_u8) != _al) _worst = 999;
            for (var _k = 0; _k < 3; _k++) _worst = max(_worst, abs(buffer_peek(_pb, _i + _k, buffer_u8) - round(buffer_peek(_sb, _i + _k, buffer_u8) * _al / 255)));
        }
        if_ok(_worst <= 1, $"premultiplied colours off by {_worst}");
        buffer_delete(_sb);
        buffer_delete(_pb);
    }
    image_format_free(_st);
    image_format_free(_pm);
    // the one-call helpers
    var _sp = image_format_sprite_add(if_file("anim.gif"), 1, 2);
    if_ok(sprite_exists(_sp) && sprite_get_number(_sp) == 6 && sprite_get_xoffset(_sp) == 1, "image_format_sprite_add");
    if (sprite_exists(_sp)) sprite_delete(_sp);
    var _su = image_format_surface_load(if_file("anim.gif"));
    if_ok(surface_exists(_su) && surface_get_width(_su) == 64, "image_format_surface_load");
    if (surface_exists(_su)) surface_free(_su);
    var _bl = image_format_buffer_load(if_file("photo.qoi"));
    if_ok(_bl != undefined && _bl.width == 256 && _bl.height == 192 && buffer_get_size(_bl.buffer) == 256 * 192 * 4, "image_format_buffer_load");
    if (_bl != undefined) buffer_delete(_bl.buffer);
    if_ok(image_format_get_count() == 0, "all freed");
}

/// Each callback comes exactly once, a later step, with the same pixels as at once
function if_background()
{
    global.if_seen = [];
    global.if_bg = ["photo_lossy.webp", "anim.avif", "photo_lossy.jxl", "anim.gif", "photo.qoi", "alpha.psd"];
    for (var _i = 0; _i < array_length(global.if_bg); _i++)
    {
        // a copy that is deleted right away: the extension must have taken its own
        var _src = if_file(global.if_bg[_i]);
        var _c = if_copy(_src, buffer_get_size(_src));
        var _started = image_format_load_async(_c, method({ name: global.if_bg[_i] }, function(_p, _error, _message)
        {
            array_push(global.if_seen, { name: name, picture: _p, error: _error });
        }));
        buffer_delete(_c);
        if_ok(_started, $"{global.if_bg[_i]} later");
    }
    var _junk = buffer_create(64, buffer_fixed, 1);
    buffer_fill(_junk, 0, buffer_u8, 7, 64);
    if_ok(image_format_load_async(_junk, function(_p, _error, _message)
    {
        array_push(global.if_seen, { name: "junk", picture: _p, error: _error, message: _message });
    }), "junk later");
    buffer_delete(_junk);
    if_ok(array_length(global.if_seen) == 0, "no callback at once");
    if_later(function() { return array_length(global.if_seen) >= array_length(global.if_bg) + 1; });
    if_then(if_background_check);
}

function if_background_check()
{
    if_ok(array_length(global.if_seen) == array_length(global.if_bg) + 1, $"{array_length(global.if_seen)} callbacks");
    for (var _i = 0; _i < array_length(global.if_seen); _i++)
    {
        var _s = global.if_seen[_i];
        if (_s.name == "junk")
        {
            if_ok(_s.picture == undefined && _s.error == ImageFormatError.UnknownFormat && _s.message != "", $"junk: {_s.error}");
            continue;
        }
        if (!if_ok(_s.picture != undefined && _s.error == 0, $"{_s.name}: {_s.error}")) continue;
        var _now = image_format_load(if_file(_s.name));
        var _a = image_format_to_buffer(_s.picture, _s.picture.frames - 1), _b = image_format_to_buffer(_now, _now.frames - 1);
        if_ok(_s.picture.frames == _now.frames && if_crc(_a) == if_crc(_b), $"{_s.name}: the same pixels");
        buffer_delete(_a);
        buffer_delete(_b);
        image_format_free(_now);
        image_format_free(_s.picture);
    }
    global.if_seen = [];
    // a file to a sprite, and a file that isn't there
    if_ok(image_format_sprite_add_async(IF_DIR + "anim.webp", function(_sprite, _error, _message, _facts)
    {
        array_push(global.if_seen, { name: "sprite", sprite: _sprite, error: _error, facts: _facts });
    }, 3, 4), "a sprite later");
    // a browser fetches the file, and says later that it isn't there; elsewhere it is known at once
    var _web = os_browser != browser_not_a_browser;
    var _started = image_format_load_async(IF_DIR + "nothing.avif", function(_p, _error, _message)
    {
        array_push(global.if_seen, { name: "missing", picture: _p, error: _error });
    });
    global.if_expect = _started ? 2 : 1;
    if_ok(_started == _web && (_started || image_format_last_error_code() == ImageFormatError.FileNotFound), "a file that isn't there");
    if_later(function() { return array_length(global.if_seen) >= global.if_expect; });
    if_then(function()
    {
        for (var _i = 0; _i < array_length(global.if_seen); _i++)
        {
            var _s = global.if_seen[_i];
            if (_s.name == "sprite")
            {
                if_ok(_s.error == 0 && sprite_exists(_s.sprite) && sprite_get_number(_s.sprite) == 6 && sprite_get_xoffset(_s.sprite) == 3, "the sprite");
                if_ok(_s.facts != undefined && array_equals(_s.facts.durations, [100, 100, 100, 150, 100, 200]) && _s.facts.loops == 3, "its facts");
                if (sprite_exists(_s.sprite)) sprite_delete(_s.sprite);
            }
            else if_ok(_s.picture == undefined && _s.error == ImageFormatError.FileNotFound, $"no such file: {_s.error}");
        }
        if (global.if_expect == 1) if_ok(true, "no callback for it");
        if_ok(array_length(global.if_seen) == global.if_expect, "each callback once");
        if_ok(image_format_get_count() == 0, "nothing held");
    });
}

/// Pictures to files and back: exact where the format is, close where it is lossy
function if_saving()
{
    var _w = 64, _h = 48, _src = if_pattern(_w, _h), _n = _w * _h * 4;
    global.if_src = _src;
    var _cases = [
        [ImageFormatType.Png, false, 0, 0], [ImageFormatType.Qoi, false, 0, 0], [ImageFormatType.WebP, true, 0, 0], [ImageFormatType.Avif, true, 0, 0],
        [ImageFormatType.WebP, false, 200, 4], [ImageFormatType.Avif, false, 200, 4], [ImageFormatType.Jpeg, false, 220, 6]]; // a noisy pattern: hard for lossy codecs
    for (var _i = 0; _i < array_length(_cases); _i++)
    {
        var _c = _cases[_i], _name = image_format_name(_c[0]) + (_c[1] ? " lossless" : "");
        var _file = image_format_encode(_src, _w, _h, _c[0], { lossless: _c[1], quality: 90 });
        if (!if_ok(_file >= 0, $"{_name}: written")) continue;
        if_ok(image_format_detect(_file, 0, -1) == _c[0], $"{_name}: its format");
        var _p = image_format_load(_file);
        if (if_ok(_p != undefined && _p.width == _w && _p.height == _h, $"{_name}: read back"))
        {
            var _b = image_format_to_buffer(_p);
            var _d = _c[0] == ImageFormatType.Jpeg ? if_diff_opaque(_src, _b, _w, _h) : if_diff(_src, _b, _n, true);
            if_ok(_d[0] <= _c[2] && _d[1] <= _c[3], $"{_name}: differs by {_d[0]} at most, {_d[1]} on average");
            buffer_delete(_b);
        }
        image_format_free(_p);
        buffer_delete(_file);
    }
    // quality makes files smaller
    var _q20 = image_format_encode(_src, _w, _h, ImageFormatType.WebP, { quality: 20 }), _q95 = image_format_encode(_src, _w, _h, ImageFormatType.WebP, { quality: 95 });
    if_ok(_q20 >= 0 && _q95 >= 0 && buffer_get_size(_q20) < buffer_get_size(_q95), "quality 20 is smaller than 95");
    if (_q20 >= 0) buffer_delete(_q20);
    if (_q95 >= 0) buffer_delete(_q95);
    // a surface to a file and back
    var _sf = surface_create(_w, _h);
    buffer_set_surface(_src, _sf, 0);
    if_ok(image_format_save_surface(_sf, "gmif_test_save.webp", undefined, { lossless: true }), "a surface saved");
    var _back = image_format_load("gmif_test_save.webp");
    if (if_ok(_back != undefined && _back.format == ImageFormatType.WebP, "and read again"))
    {
        var _b = image_format_to_buffer(_back);
        var _d = if_diff(_src, _b, _n, true);
        if_ok(_d[0] == 0, $"the same pixels ({_d[0]})");
        buffer_delete(_b);
    }
    image_format_free(_back);
    if_ok(image_format_save_buffer(_src, _w, _h, "gmif_test_save.png"), "a buffer saved as PNG");
    var _info = image_format_info("gmif_test_save.png");
    if_ok(_info != undefined && _info.format == ImageFormatType.Png, "the file is a PNG");
    // premultiplied input comes out straight
    var _pm = buffer_create(_n, buffer_fixed, 1);
    for (var _i = 0; _i < _n; _i += 4)
    {
        var _a = buffer_peek(_src, _i + 3, buffer_u8);
        for (var _k = 0; _k < 3; _k++) buffer_poke(_pm, _i + _k, buffer_u8, round(buffer_peek(_src, _i + _k, buffer_u8) * _a / 255));
        buffer_poke(_pm, _i + 3, buffer_u8, _a);
    }
    var _f = image_format_encode(_pm, _w, _h, ImageFormatType.Png, { premultiplied: true });
    var _pp = _f >= 0 ? image_format_load(_f) : undefined;
    if (if_ok(_pp != undefined, "premultiplied pixels saved"))
    {
        var _b = image_format_to_buffer(_pp);
        var _d = if_diff(_src, _b, _n, true);
        if_ok(_d[0] <= 2, $"come back straight ({_d[0]})");
        buffer_delete(_b);
        image_format_free(_pp);
    }
    if (_f >= 0) buffer_delete(_f);
    buffer_delete(_pm);
    if_ok(image_format_encode(_src, _w, _h, ImageFormatType.Heic) == -1 && image_format_last_error_code() == ImageFormatError.NotSupported, "HEIC isn't written");
    if_ok(image_format_encode(_src, 0, _h, ImageFormatType.Png) == -1 && image_format_last_error_code() == ImageFormatError.InvalidArgument, "no width");
    if_ok(image_format_encode(_src, _w, _h + 1, ImageFormatType.Png) == -1 && image_format_last_error_code() == ImageFormatError.InvalidArgument, "more rows than the buffer has");
    if_ok(!image_format_encode_async(_src, _w, _h, ImageFormatType.Heic, function(_file, _error, _message) { array_push(global.if_seen, "heic"); })
          && image_format_last_error_code() == ImageFormatError.NotSupported, "nor later");
    // in the background
    global.if_seen = [];
    if_ok(image_format_save_surface_async(_sf, "gmif_test_async.avif", function(_ok, _error, _message) { array_push(global.if_seen, _ok, _error); }, undefined, { quality: 70 }), "saved later");
    if_ok(image_format_encode_async(_src, _w, _h, ImageFormatType.Qoi, function(_file, _error, _message) { array_push(global.if_seen, _file, _error); }), "QOI later");
    surface_free(_sf);
    buffer_poke(_src, 0, buffer_u32, 0); // the pixels were copied at once
    if_later(function() { return array_length(global.if_seen) >= 4; });
    if_then(function()
    {
        var _s = global.if_seen;
        if_ok(array_length(_s) == 4, "two callbacks");
        var _file = is_bool(_s[0]) ? _s[2] : _s[0], _saved = is_bool(_s[0]) ? _s[0] : _s[2];
        if_ok(_saved == true && _s[1] == 0 && _s[3] == 0 && _file >= 0, $"what they said: {_s}");
        if (_file >= 0)
        {
            var _p = image_format_load(_file);
            var _px = _p == undefined ? -1 : image_format_to_buffer(_p);
            var _pat = if_pattern(64, 48);
            if_ok(_px >= 0 && buffer_crc32(_px, 0, 64 * 48 * 4) == buffer_crc32(_pat, 0, 64 * 48 * 4), "the QOI has the pixels from before the change");
            if (_px >= 0) buffer_delete(_px);
            buffer_delete(_pat);
            image_format_free(_p);
            buffer_delete(_file);
        }
        var _i = image_format_info("gmif_test_async.avif");
        if_ok(_i != undefined && _i.format == ImageFormatType.Avif && _i.width == 64 && _i.has_alpha, "the AVIF file");
        buffer_delete(global.if_src);
        if_ok(image_format_get_count() == 0, "nothing held");
    });
}

function if_animation()
{
    var _w = 40, _h = 30;
    var _a = image_format_animation_begin(_w, _h, { lossless: true, loops: 2 });
    if (!if_ok(_a > 0, "an animation")) return;
    var _frames = [];
    for (var _f = 0; _f < 4; _f++)
    {
        var _b = if_pattern(_w, _h);
        for (var _k = 0; _k < 40; _k++) buffer_poke(_b, (_w * 15 + _k) * 4, buffer_u32, 0xFF000000 | (_f * 60) | (_k << 8));
        array_push(_frames, _b);
        if_ok(image_format_animation_add(_a, _b, 50 + _f * 25) == 0, $"frame {_f}");
    }
    // a frame from a surface
    var _sf = surface_create(_w, _h);
    buffer_set_surface(_frames[0], _sf, 0);
    if_ok(image_format_animation_add_surface(_a, _sf, 60) == 0, "a frame from a surface");
    surface_free(_sf);
    var _small = buffer_create(16, buffer_fixed, 1);
    if_bad(image_format_animation_add(_a, _small, 10), ImageFormatError.InvalidArgument, "a buffer too small");
    buffer_delete(_small);
    var _file = image_format_animation_end(_a);
    if (if_ok(_file >= 0, "the WebP file"))
    {
        var _p = image_format_load(_file);
        if (if_ok(_p != undefined && _p.frames == 5 && _p.loops == 2 && _p.width == _w, "read back: 5 frames, 2 loops"))
        {
            if_ok(array_equals(_p.durations, [50, 75, 100, 125, 60]), $"durations {_p.durations}");
            var _worst = 0;
            for (var _f = 0; _f < 5; _f++)
            {
                var _b = image_format_to_buffer(_p, _f);
                var _d = if_diff(_frames[_f mod 4], _b, _w * _h * 4, true);
                _worst = max(_worst, _d[0]);
                buffer_delete(_b);
            }
            if_ok(_worst == 0, $"the same frames ({_worst})");
            image_format_free(_p);
        }
        buffer_delete(_file);
    }
    for (var _f = 0; _f < 4; _f++) buffer_delete(_frames[_f]);
    if_bad(image_format_animation_add(_a, if_file("photo.png"), 10), ImageFormatError.InvalidHandle, "an animation that ended");
    var _c = image_format_animation_begin(8, 8);
    if_ok(_c > 0 && image_format_get_count() == 1, "another");
    image_format_animation_cancel(_c);
    // a long one: the lengths of all its frames come back in one list
    _a = image_format_animation_begin(4, 4, { lossless: true });
    var _dot = buffer_create(64, buffer_fixed, 1), _long = [], _added = 0;
    for (var _f = 0; _f < 200; _f++)
    {
        buffer_fill(_dot, 0, buffer_u32, 0xFF000000 | (_f * 1000 + 77), 64);
        array_push(_long, 20 + _f);
        if (image_format_animation_add(_a, _dot, _long[_f]) == 0) _added++;
    }
    buffer_delete(_dot);
    _file = image_format_animation_end(_a);
    if (if_ok(_added == 200 && _file >= 0, $"an animation of 200 frames ({_added})"))
    {
        var _p = image_format_load(_file), _same = 0;
        if (if_ok(_p != undefined && _p.frames == 200, "read back: 200 frames"))
        {
            for (var _f = 0; _f < 200; _f++) if (_f < array_length(_p.durations) && _p.durations[_f] == _long[_f]) _same++;
            if_ok(_same == 200, $"the durations of 200 frames ({_same} right)");
            image_format_free(_p);
        }
        buffer_delete(_file);
    }
    if_bad(image_format_animation_begin(0, 8), ImageFormatError.InvalidArgument, "no width");
    if_ok(image_format_get_count() == 0, "nothing held");
}

function if_limits()
{
    if_ok(image_format_set_limits(200, 0, 0, 0, 0) == 0, "at most 200 wide");
    if_ok(image_format_load(if_file("photo_lossy.webp")) == undefined && image_format_last_error_code() == ImageFormatError.TooBig, "256 is too wide");
    if_ok(image_format_info(if_file("photo_lossy.webp")) != undefined, "info still says what it is");
    var _small = image_format_load(if_file("alpha.qoi"));
    if_ok(_small != undefined, "128 is fine");
    image_format_free(_small);
    if_ok(image_format_set_limits(0, 0, 4000, 0, 0) == 0, "at most 4000 pixels");
    var _names = ["photo.qoi", "photo_lossy.avif", "photo_lossy.jxl", "photo.bmp", "photo.jpg", "alpha.tga", "alpha.psd", "photo.png"];
    for (var _i = 0; _i < array_length(_names); _i++)
    {
        var _p = image_format_load(if_file(_names[_i]));
        if_ok(_p == undefined && image_format_last_error_code() == ImageFormatError.TooBig, $"{_names[_i]} is too big");
        image_format_free(_p);
    }
    if_ok(image_format_set_limits(0, 0, 0, 3, 0) == 0, "at most 3 frames");
    if_ok(image_format_load(if_file("anim.webp")) == undefined && image_format_last_error_code() == ImageFormatError.TooBig, "6 frames are too many");
    var _first = image_format_load(if_file("anim.webp"), { first_frame_only: true });
    if_ok(_first != undefined && _first.frames == 1, "but the first frame is fine");
    image_format_free(_first);
    if_bad(image_format_set_limits(-1, 0, 0, 0, 0), ImageFormatError.InvalidArgument, "a limit below 0");
    if_ok(image_format_set_limits(0, 0, 0, 0, 0) == 0, "the defaults again");
    var _p = image_format_load(if_file("anim.webp"));
    if_ok(_p != undefined && _p.frames == 6, "6 frames again");
    image_format_free(_p);
    // a QOI header that says 60000 x 60000: refused before anything is made
    var _q = buffer_create(22, buffer_fixed, 1);
    var _head = [ord("q"), ord("o"), ord("i"), ord("f"), 0, 0, 0xEA, 0x60, 0, 0, 0xEA, 0x60, 4, 0];
    for (var _i = 0; _i < array_length(_head); _i++) buffer_write(_q, buffer_u8, _head[_i]);
    if_ok(image_format_load(_q) == undefined && image_format_last_error_code() == ImageFormatError.TooBig, "a huge QOI");
    buffer_delete(_q);
}

function if_wrong()
{
    var _b = if_file("photo.png");
    if_bad(__image_format_decode(_b, -5, -1, 0), ImageFormatError.InvalidArgument, "an offset below 0");
    if_bad(__image_format_decode(_b, 0, buffer_get_size(_b) + 1, 0), ImageFormatError.InvalidArgument, "more bytes than the buffer has");
    if_bad(__image_format_decode(_b, buffer_get_size(_b), -1, 0), ImageFormatError.UnknownFormat, "no bytes");
    if_ok(array_length(__image_format_image_info(12345)) == 0 && image_format_last_error_code() == ImageFormatError.InvalidHandle, "info of a handle that isn't");
    if_bad(__image_format_frame_read(12345, 0, _b, 0), ImageFormatError.InvalidHandle, "pixels of a handle that isn't");
    var _p = image_format_load(_b);
    if (!if_ok(_p != undefined, "photo.png")) return;
    var _small = buffer_create(100, buffer_fixed, 1);
    if_bad(__image_format_frame_read(_p.handle, 0, _small, 0), ImageFormatError.InvalidArgument, "a buffer too small");
    if_bad(__image_format_frame_read(_p.handle, 1, _small, 0), ImageFormatError.InvalidArgument, "a frame that isn't");
    if_ok(image_format_to_buffer(_p, -1) == -1, "frame -1");
    buffer_delete(_small);
    var _h = _p.handle;
    image_format_free(_p);
    if_bad(__image_format_frame_read(_h, 0, _b, 0), ImageFormatError.InvalidHandle, "a freed picture");
    if_bad(__image_format_free(_h), ImageFormatError.InvalidHandle, "freed twice");
    if_bad(__image_format_encoded_size(_h), ImageFormatError.InvalidHandle, "file size of a freed handle");
    var _junk = buffer_create(100, buffer_fixed, 1);
    buffer_fill(_junk, 0, buffer_u8, 0, 100);
    if_ok(image_format_detect(_junk, 0, -1) == ImageFormatType.Unknown, "zeros are no format");
    if_ok(image_format_load(_junk) == undefined && image_format_last_error_code() == ImageFormatError.UnknownFormat, "nor a picture");
    buffer_delete(_junk);
    if_ok(image_format_name(99) == image_format_name(ImageFormatType.Unknown) && image_format_name(NaN) == image_format_name(0), "names of formats that aren't");
}

/// Each reference file cut short, and with bytes changed: an error or a picture, never a crash
function if_damaged()
{
    var _t = global.if_state, _seed = 1;
    for (var _i = 0; _i < array_length(_t.tests); _i++)
    {
        var _e = _t.tests[_i], _src = if_file(_e.file);
        if (_src < 0 || !image_format_can_decode(_e.format))
        {
            if_skip(2, $"{_e.file}: not read here");
            continue;
        }
        var _n = buffer_get_size(_src);
        var _cut = if_copy(_src, _n div 2);
        var _p = image_format_load(_cut);
        if_ok(_p == undefined ? image_format_last_error_code() < 0 && image_format_last_error() != "" : _p.width == _e.width, $"{_e.file} cut in half: {image_format_last_error_code()}");
        image_format_free(_p);
        buffer_delete(_cut);
        var _ch = if_copy(_src, _n);
        for (var _k = 0; _k < 8; _k++)
        {
            _seed = (_seed * 1103515245 + 12345) mod 2147483648;
            buffer_poke(_ch, min(16 + (_seed mod max(1, _n - 16)), _n - 1), buffer_u8, (_seed div 65536) mod 256);
        }
        _p = image_format_load(_ch);
        if_ok(_p == undefined || (_p.width > 0 && _p.height > 0), $"{_e.file} with bytes changed");
        image_format_free(_p);
        buffer_delete(_ch);
    }
}

// ------------------------------------------------------------------------------------------------------- large pictures

#macro IF_LARGE_W 4032
#macro IF_LARGE_H 3024

/// A 12-megapixel picture (4032 x 3024, a phone photo) in each format: read twice and timed, and compared with the JPEG on
/// a grid of points. PNG and QOI are made here from the JPEG's pixels (saving timed too). The times go to the log and to
/// one line "SPEED ..." that the test scripts pick up.
function if_speed()
{
    var _names = ["large.jpg", "large.webp", "large.avif", "large.jxl", "large.heic"];
    for (var _i = 0; _i < array_length(_names); _i++) if_read(_names[_i]);
    global.if_state.large = { reference: -1, line: "" };
    if_later(function() { return global.if_state.waiting == 0; });
    if_then(function() { if_speed_file("large.jpg", ImageFormatType.Jpeg); });
    if_then(function() { if_speed_file("large.webp", ImageFormatType.WebP); });
    if_then(function() { if_speed_file("large.avif", ImageFormatType.Avif); });
    if_then(function() { if_speed_file("large.jxl", ImageFormatType.Jxl); });
    if_then(function() { if_speed_file("large.heic", ImageFormatType.Heic); });
    if_then(function() { if_speed_made(ImageFormatType.Png, "png"); });
    if_then(function() { if_speed_made(ImageFormatType.Qoi, "qoi"); });
    if_then(function()
    {
        var _s = global.if_state.large;
        if (_s.reference >= 0)
        {
            var _t0 = get_timer();
            var _w = image_format_encode(_s.reference, IF_LARGE_W, IF_LARGE_H, ImageFormatType.WebP, { quality: 80 });
            var _ms = (get_timer() - _t0) / 1000;
            if (if_ok(_w >= 0, "large WebP saved")) if_speed_note("save_webp", _ms, $"  saving it as WebP (quality 80): {round(_ms)} ms, {buffer_get_size(_w) div 1024} KB");
            if (_w >= 0) buffer_delete(_w);
            buffer_delete(_s.reference);
            _s.reference = -1;
        }
        else if_skip(1, "no large picture to save");
        if_log("SPEED" + _s.line);
    });
}

function if_speed_note(_key, _ms, _line)
{
    global.if_state.large.line += $" {_key}={round(_ms)}";
    if_log(_line);
}

/// Reads a picture twice (the first time includes warming up), returns [picture, ms of the second read] or undefined
function if_speed_read(_buffer)
{
    var _p = image_format_load(_buffer);
    if (_p == undefined) return undefined;
    image_format_free(_p);
    var _t0 = get_timer();
    _p = image_format_load(_buffer);
    return _p == undefined ? undefined : [_p, (get_timer() - _t0) / 1000];
}

/// [largest, average] difference of the colours of two large pictures on a grid of every 16th pixel
function if_speed_diff(_a, _b)
{
    var _max = 0, _sum = 0, _n = 0;
    for (var _y = 8; _y < IF_LARGE_H; _y += 16) for (var _x = 8; _x < IF_LARGE_W; _x += 16)
    {
        var _i = (_y * IF_LARGE_W + _x) * 4;
        for (var _k = 0; _k < 3; _k++)
        {
            var _d = abs(buffer_peek(_a, _i + _k, buffer_u8) - buffer_peek(_b, _i + _k, buffer_u8));
            _max = max(_max, _d);
            _sum += _d;
            _n++;
        }
    }
    return [_max, _sum / max(1, _n)];
}

function if_speed_file(_name, _format)
{
    var _s = global.if_state.large, _b = if_file(_name), _jpeg = _format == ImageFormatType.Jpeg;
    if (_b < 0 || !image_format_can_decode(_format))
    {
        if_skip(_jpeg ? 1 : 2, $"{_name}: not read here");
        return;
    }
    var _r = if_speed_read(_b);
    if (!if_ok(_r != undefined && _r[0].width == IF_LARGE_W && _r[0].height == IF_LARGE_H, $"{_name} read at 4032 x 3024"))
    {
        if (_r != undefined) image_format_free(_r[0]);
        if (!_jpeg) if_skip(1, $"{_name}: not compared");
        return;
    }
    var _px = image_format_to_buffer(_r[0]);
    image_format_free(_r[0]);
    var _line = $"  {_name}: {buffer_get_size(_b) div 1024} KB read in {round(_r[1])} ms";
    if (_jpeg) _s.reference = _px;
    else
    {
        var _d = _s.reference >= 0 && _px >= 0 ? if_speed_diff(_s.reference, _px) : [999, 999];
        // two lossy pictures of the same scene: each a little off the original
        if_ok(_d[1] < 6, $"{_name} against the JPEG: {_d[1]} on average");
        _line += $", {string_format(_d[1], 1, 2)} off the JPEG on average";
        if (_px >= 0) buffer_delete(_px);
    }
    if_speed_note(string_copy(_name, 7, 4), _r[1], _line);
}

/// PNG and QOI: saved from the JPEG's pixels, read back, the same pixels
function if_speed_made(_format, _key)
{
    var _s = global.if_state.large;
    if (_s.reference < 0)
    {
        if_skip(3, $"{_key}: no large picture to make it from");
        return;
    }
    var _t0 = get_timer();
    var _f = image_format_encode(_s.reference, IF_LARGE_W, IF_LARGE_H, _format);
    var _save = (get_timer() - _t0) / 1000;
    if (!if_ok(_f >= 0, $"large {_key} saved"))
    {
        if_skip(2, $"{_key}: nothing to read");
        return;
    }
    var _r = if_speed_read(_f);
    if (if_ok(_r != undefined && _r[0].width == IF_LARGE_W, $"large {_key} read back"))
    {
        var _px = image_format_to_buffer(_r[0]);
        image_format_free(_r[0]);
        if_ok(_px >= 0 && if_speed_diff(_s.reference, _px)[0] == 0, $"large {_key}: other pixels");
        if (_px >= 0) buffer_delete(_px);
        if_speed_note(_key, _r[1], $"  large.{_key} (made here): {buffer_get_size(_f) div 1024} KB read in {round(_r[1])} ms, saved in {round(_save)} ms");
        global.if_state.large.line += $" save_{_key}={round(_save)}";
    }
    else
    {
        if (_r != undefined) image_format_free(_r[0]);
        if_skip(1, $"{_key}: not compared");
    }
    buffer_delete(_f);
}

function if_left()
{
    if_ok(image_format_get_count() == 0, $"{image_format_get_count()} things held");
    var _names = struct_get_names(global.if_state.files);
    for (var _i = 0; _i < array_length(_names); _i++) buffer_delete(global.if_state.files[$ _names[_i]]);
    global.if_state.files = {};
}
