// The demo's buttons, texts and pages. The self-test is in scr_if_tests.

#macro DEMO_W 1280
#macro DEMO_H 720
#macro DEMO_AUTOTEST false // the Android and iOS scripts turn it on: there are no environment variables there
#macro Autotest:DEMO_AUTOTEST true // the configuration Autotest does too
#macro DEMO_BACK #12161f
#macro DEMO_PANEL #1b2230
#macro DEMO_LINE #2d3850
#macro DEMO_TEXT #e8eef8
#macro DEMO_SOFT #8b9ab5
#macro DEMO_HOT #ffb454
#macro DEMO_COOL #5cc8ff
#macro DEMO_GOOD #7bdc9a
#macro DEMO_BAD #ff7a7a

/// @param {Real} _size height of the letters' line in pixels
function demo_text(_x, _y, _text, _color = DEMO_TEXT, _size = 24, _align = fa_left)
{
    draw_set_font(fnt_if);
    draw_set_halign(_align);
    var _s = _size / 32;
    draw_text_transformed_color(_x, _y, _text, _s, _s, 0, _color, _color, _color, _color, 1);
    draw_set_halign(fa_left);
}

function demo_round(_x, _y, _w, _h, _color, _r = 12)
{
    draw_roundrect_color_ext(_x, _y, _x + _w - 1, _y + _h - 1, _r, _r, _color, _color, false);
}

function demo_mouse_in(_x, _y, _w, _h)
{
    return point_in_rectangle(device_mouse_x_to_gui(0), device_mouse_y_to_gui(0), _x, _y, _x + _w, _y + _h);
}

/// A button: true when it was clicked or touched just now (or the autotest presses it)
function demo_button(_x, _y, _w, _h, _text, _lit = false, _size = 24)
{
    var _over = demo_mouse_in(_x, _y, _w, _h);
    demo_round(_x, _y, _w, _h, _lit ? #2c6e93 : (_over ? #35435f : #27324a));
    demo_text(_x + _w / 2, _y + _h / 2 - _size * 0.68, _text, _lit ? c_white : DEMO_TEXT, _size, fa_center);
    var _app = obj_if_app;
    if (_app.press == _text)
    {
        _app.press = "";
        _app.pressed++;
        return true;
    }
    return _over && mouse_check_button_pressed(mb_left) && !_app.autotest;
}

/// A slider. Returns the value it has now
function demo_slider(_key, _x, _y, _w, _name, _value, _low, _high, _digits = 0)
{
    static _held = "";
    if (!mouse_check_button(mb_left)) _held = "";
    if (mouse_check_button_pressed(mb_left) && demo_mouse_in(_x - 10, _y, _w + 20, 56) && !obj_if_app.autotest) _held = _key;
    if (_held == _key) _value = lerp(_low, _high, clamp((device_mouse_x_to_gui(0) - _x) / _w, 0, 1));
    var _at = _x + _w * clamp((_value - _low) / (_high - _low), 0, 1);
    demo_text(_x, _y, _name, DEMO_SOFT, 20);
    demo_text(_x + _w, _y, string_format(_value, 1, _digits), DEMO_TEXT, 20, fa_right);
    demo_round(_x, _y + 36, _w, 8, DEMO_LINE, 6);
    demo_round(_x, _y + 36, max(8, _at - _x), 8, DEMO_COOL, 6);
    draw_circle_color(_at, _y + 40, 11, c_white, c_white, false);
    return _value;
}

/// A board that shows what is see-through: grey squares
function demo_checker(_x, _y, _w, _h)
{
    draw_rectangle_color(_x, _y, _x + _w - 1, _y + _h - 1, #3a4254, #3a4254, #3a4254, #3a4254, false);
    var _s = 12;
    for (var _j = 0; _j * _s < _h; _j++) for (var _i = (_j mod 2); _i * _s < _w; _i += 2)
    {
        draw_rectangle_color(_x + _i * _s, _y + _j * _s, min(_x + _w, _x + _i * _s + _s) - 1, min(_y + _h, _y + _j * _s + _s) - 1, #4b5468, #4b5468, #4b5468, #4b5468, false);
    }
}

/// A sprite drawn as large as fits a box, in its middle
function demo_fit(_sprite, _frame, _x, _y, _w, _h)
{
    var _sw = sprite_get_width(_sprite), _sh = sprite_get_height(_sprite);
    var _s = min(_w / _sw, _h / _sh);
    if (_s > 1) _s = floor(_s);
    var _dw = _sw * _s, _dh = _sh * _s;
    var _dx = _x + (_w - _dw) / 2, _dy = _y + (_h - _dh) / 2;
    demo_checker(_dx, _dy, _dw, _dh);
    draw_sprite_ext(_sprite, _frame, _dx + sprite_get_xoffset(_sprite) * _s, _dy + sprite_get_yoffset(_sprite) * _s, _s, _s, 0, c_white, 1);
}

function demo_kb(_bytes)
{
    return _bytes < 1024 ? $"{_bytes} B" : $"{string_format(_bytes / 1024, 1, 1)} KB";
}

// ------------------------------------------------------------------------------------------------------------------ gallery

/// One picture of each format, each read in the background
function DemoGalleryPage() constructor
{
    title = "One picture of each format";
    done = false;
    began = current_time;
    cards = [];
    var _list = [
        ["photo_lossy.webp", "WebP"], ["anim.webp", "WebP, animated"], ["photo_lossy.avif", "AVIF"], ["anim.avif", "AVIF, animated"],
        ["photo.heic", "HEIC"], ["photo_lossy.jxl", "JPEG XL"], ["anim.jxl", "JPEG XL, animated"], ["photo_hdr_pq.avif", "AVIF, HDR"],
        ["alpha.qoi", "QOI"], ["alpha_rle.tga", "TGA"], ["alpha.psd", "PSD"], ["anim.gif", "GIF, animated"]];
    for (var _i = 0; _i < array_length(_list); _i++)
    {
        var _c = { file: _list[_i][0], name: _list[_i][1], sprite: -1, error: 0, message: "", ms: 0, durations: [0], total: 0, w: 0, h: 0, waiting: true };
        array_push(cards, _c);
        var _started = image_format_sprite_add_async(IF_DIR + _c.file, method({ card: _c, began: current_time }, function(_sprite, _error, _message, _facts)
        {
            card.waiting = false;
            card.sprite = _sprite;
            card.error = _error;
            card.message = _message;
            card.ms = current_time - began;
            if (_facts != undefined)
            {
                card.durations = _facts.durations;
                card.w = _facts.width;
                card.h = _facts.height;
                card.total = 0;
                for (var _k = 0; _k < array_length(_facts.durations); _k++) card.total += _facts.durations[_k];
            }
        }));
        if (!_started)
        {
            _c.waiting = false;
            _c.error = image_format_last_error_code();
            _c.message = image_format_last_error();
        }
    }
    static step = function(_seconds)
    {
        var _all = true;
        for (var _i = 0; _i < array_length(cards); _i++) if (cards[_i].waiting) _all = false;
        done = _all && current_time - began > 400;
    };
    static draw = function()
    {
        for (var _i = 0; _i < array_length(cards); _i++)
        {
            var _c = cards[_i], _x = 24 + (_i mod 4) * 312, _y = 72 + (_i div 4) * 208;
            demo_round(_x, _y, 300, 196, DEMO_PANEL, 16);
            demo_text(_x + 14, _y + 8, _c.name, c_white, 24);
            if (_c.waiting)
            {
                demo_text(_x + 150, _y + 90, "Reading...", DEMO_SOFT, 22, fa_center);
                continue;
            }
            if (!sprite_exists(_c.sprite))
            {
                var _why = _c.error == ImageFormatError.NotSupported ? "This device has no decoder for it" : _c.message;
                demo_text(_x + 150, _y + 80, string_copy(_why, 1, 30), DEMO_BAD, 18, fa_center);
                if (string_length(_why) > 30) demo_text(_x + 150, _y + 102, string_copy(_why, 31, 30), DEMO_BAD, 18, fa_center);
                continue;
            }
            // the real length of each frame
            var _f = 0;
            if (_c.total > 0)
            {
                var _t = (current_time - began) mod _c.total;
                for (_f = 0; _f < array_length(_c.durations) - 1; _f++)
                {
                    _t -= _c.durations[_f];
                    if (_t < 0) break;
                }
            }
            demo_fit(_c.sprite, _f, _x + 14, _y + 44, 272, 118);
            demo_text(_x + 14, _y + 166, $"{_c.w} x {_c.h}" + (array_length(_c.durations) > 1 ? $", {array_length(_c.durations)} frames" : ""), DEMO_SOFT, 18);
            demo_text(_x + 286, _y + 166, $"{_c.ms} ms", DEMO_GOOD, 18, fa_right);
        }
        demo_text(DEMO_W / 2, 694, "Each file read in the background with image_format_sprite_add_async; the time is until the sprite was there", DEMO_SOFT, 18, fa_center);
    };
    static clean = function()
    {
        for (var _i = 0; _i < array_length(cards); _i++) if (sprite_exists(cards[_i].sprite)) sprite_delete(cards[_i].sprite);
    };
}

// --------------------------------------------------------------------------------------------------------------------- save

/// A drawing saved in each format, and read back
function DemoSavePage() constructor
{
    title = "Saving";
    done = false;
    formats = [ImageFormatType.WebP, ImageFormatType.Avif, ImageFormatType.Png, ImageFormatType.Jpeg, ImageFormatType.Qoi];
    format = 0;
    quality = 80;
    lossless = false;
    size = 0;
    ms = 0;
    sprite = -1;
    anim = -1;
    anim_bytes = 0;
    busy = false;
    message = "";
    surface = -1;
    began = current_time;
    w = 256;
    h = 192;
    static paint = function()
    {
        if (!surface_exists(surface)) surface = surface_create(w, h);
        surface_set_target(surface);
        draw_clear_alpha(c_black, 0);
        // a sky that fades to see-through, a sun, hills
        draw_rectangle_color(0, 0, w, h * 0.7, #3b7bd6, #3b7bd6, #9fd0ff, #9fd0ff, false);
        draw_circle_color(w * 0.75, h * 0.25, 26, #ffe08a, #ffb454, false);
        for (var _i = 0; _i < 3; _i++) draw_ellipse_color(-40 + _i * 110, h * 0.55, 140 + _i * 110, h * 1.2, #3f9a5a, #2c6e3f, false);
        // the lowest part half see-through: only its alpha is written
        gpu_push_state();
        gpu_set_blendenable(false);
        gpu_set_colorwriteenable(false, false, false, true);
        draw_set_alpha(0.4);
        draw_rectangle(0, h * 0.8, w, h, false);
        draw_set_alpha(1);
        gpu_pop_state();
        surface_reset_target();
    };
    static save = function()
    {
        if (busy) return;
        paint();
        busy = true;
        message = "";
        var _page = self;
        var _ctx = { page: _page, began: current_time, format: formats[format] };
        var _pixels = __image_format_surface_pixels(surface);
        var _ok = image_format_encode_async(_pixels, w, h, formats[format], method(_ctx, function(_file, _error, _message)
        {
            page.busy = false;
            page.ms = current_time - began;
            if (_file < 0)
            {
                page.message = _message;
                return;
            }
            page.size = buffer_get_size(_file);
            if (sprite_exists(page.sprite)) sprite_delete(page.sprite);
            page.sprite = image_format_sprite_add(_file);
            buffer_save(_file, "gmif_demo." + string_lower(image_format_name(format)));
            buffer_delete(_file);
        }), { quality: quality, lossless: lossless });
        buffer_delete(_pixels); // the extension took a copy
        if (!_ok)
        {
            busy = false;
            message = image_format_last_error();
        }
    };
    static save_animation = function()
    {
        var _a = image_format_animation_begin(96, 96, { quality: quality, lossless: lossless });
        var _s = surface_create(96, 96);
        for (var _f = 0; _f < 12; _f++)
        {
            surface_set_target(_s);
            draw_clear_alpha(c_black, 0);
            var _r = _f * 30;
            draw_circle_color(48, 48, 40, #5cc8ff, #2c6e93, false);
            draw_line_width_color(48, 48, 48 + lengthdir_x(36, _r), 48 + lengthdir_y(36, _r), 8, c_white, #ffb454);
            surface_reset_target();
            image_format_animation_add_surface(_a, _s, 80);
        }
        surface_free(_s);
        var _file = image_format_animation_end(_a);
        if (_file < 0) return;
        anim_bytes = buffer_get_size(_file);
        if (sprite_exists(anim)) sprite_delete(anim);
        anim = image_format_sprite_add(_file, 48, 48);
        buffer_delete(_file);
    };
    save();
    save_animation();
    static step = function(_seconds)
    {
        done = !busy && current_time - began > 600;
    };
    static draw = function()
    {
        if (!surface_exists(surface)) paint();
        demo_round(24, 72, 540, 440, DEMO_PANEL, 16);
        demo_round(588, 72, 668, 440, DEMO_PANEL, 16);
        demo_text(294, 84, "The drawing (a surface)", DEMO_SOFT, 22, fa_center);
        demo_checker(38, 140, 512, 384 * 0.9);
        draw_surface_stretched(surface, 38, 140, 512, 384 * 0.9);
        var _name = image_format_name(formats[format]) + (lossless && formats[format] != ImageFormatType.Png && formats[format] != ImageFormatType.Qoi ? ", lossless" : "");
        demo_text(922, 84, busy ? "Saving..." : (message != "" ? message : $"{_name}: {demo_kb(size)} in {ms} ms, read back"), message != "" ? DEMO_BAD : DEMO_GOOD, 22, fa_center);
        if (sprite_exists(sprite))
        {
            var _x = 602, _y = 140;
            demo_checker(_x, _y, 512, 384 * 0.9);
            draw_sprite_stretched(sprite, 0, _x, _y, 512, 384 * 0.9);
        }
        if (sprite_exists(anim))
        {
            demo_checker(1128, 140, 112, 112);
            draw_sprite(anim, (current_time div 80) mod 12, 1184, 196);
            demo_text(1184, 262, "Animated", DEMO_SOFT, 18, fa_center);
            demo_text(1184, 284, "WebP", DEMO_SOFT, 18, fa_center);
            demo_text(1184, 306, demo_kb(anim_bytes), DEMO_GOOD, 18, fa_center);
        }
        var _names = ["WebP", "AVIF", "PNG", "JPEG", "QOI"];
        for (var _i = 0; _i < 5; _i++) if (demo_button(24 + _i * 132, 530, 124, 50, _names[_i], _i == format))
        {
            format = _i;
            save();
        }
        if (demo_button(690, 530, 200, 50, lossless ? "Lossless: on" : "Lossless: off", lossless))
        {
            lossless = !lossless;
            save();
            save_animation();
        }
        var _q = round(demo_slider("quality", 920, 524, 320, "Quality", quality, 0, 100));
        if (_q != quality && !mouse_check_button(mb_left)) { quality = _q; save(); save_animation(); }
        else if (_q != quality) quality = _q;
        if (demo_button(24, 600, 300, 50, "Save again")) { save(); save_animation(); }
        demo_text(DEMO_W / 2, 676, "image_format_encode_async in the background, then image_format_sprite_add on the file", DEMO_SOFT, 20, fa_center);
    };
    static clean = function()
    {
        if (sprite_exists(sprite)) sprite_delete(sprite);
        if (sprite_exists(anim)) sprite_delete(anim);
        if (surface_exists(surface)) surface_free(surface);
    };
}

// ---------------------------------------------------------------------------------------------------------------- self-test

function DemoTestsPage() constructor
{
    title = "Self-test";
    done = false;
    if_tests_start();
    static step = function(_seconds) {};
    static draw = function()
    {
        if_tests_step();
        var _t = global.if_state;
        done = _t.done;
        var _n = array_length(_t.lines), _from = max(0, _n - 26);
        for (var _i = _from; _i < _n; _i++)
        {
            var _l = _t.lines[_i];
            demo_text(40, 76 + (_i - _from) * 22, string_copy(_l, 1, 120), string_pos("FAILED", _l) > 0 ? DEMO_BAD : DEMO_TEXT, 17);
        }
        var _state = _t.done ? (_t.failed == 0 ? "PASS" : "FAIL") : _t.part;
        demo_text(DEMO_W / 2, 676, $"{_t.passed} passed, {_t.skipped} skipped, {_t.failed} failed: {_state}", _t.failed == 0 ? DEMO_GOOD : DEMO_BAD, 24, fa_center);
    };
    static clean = function() {};
}
