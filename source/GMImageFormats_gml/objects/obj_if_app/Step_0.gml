/// @desc The page, and the autotest
if (os_browser != browser_not_a_browser && (page_w != browser_width || page_h != browser_height))
{
    // as large as the page allows
    page_w = browser_width;
    page_h = browser_height;
    var _scale = min(page_w / DEMO_W, page_h / DEMO_H);
    window_set_size(floor(DEMO_W * _scale), floor(DEMO_H * _scale));
    window_center();
}
if (!image_format_is_ready()) exit; // browsers: for a moment after the start
if (page != undefined) page.step(min(delta_time / 1000000, 0.1));
if (!autotest)
{
    if (page != undefined && keyboard_check_pressed(vk_escape)) open_page("menu");
    exit;
}

// the autotest: one thing of the script when the page is done and a moment has passed
frames++;
if (frames < 30) exit;
if (page != undefined && !page.done)
{
    frames = 20;
    exit;
}
if (results == undefined && variable_global_exists("if_state") && global.if_state.done) results = global.if_state;
if (step_at < array_length(script))
{
    var _s = script[step_at];
    step_at++;
    frames = os_browser == browser_not_a_browser ? 16 : 0; // in a browser the picture is taken from outside, a little later
    switch (_s[0])
    {
        case "open": open_page(_s[1]); break;
        case "press": press = _s[1]; break;
        case "shot": shot = _s[1]; break;
    }
    exit;
}
var _t = results;
var _want = 0;
for (var _i = 0; _i < array_length(script); _i++) if (script[_i][0] == "press") _want++;
var _buttons_ok = pressed == _want;
if (!_buttons_ok) array_push(_t.lines, $"  FAILED: {pressed} of {_want} buttons pressed");
// the exact number, so that a run that leaves something out is no PASS
var _result = _t.failed == 0 && _buttons_ok && _t.passed + _t.skipped == IF_CHECKS ? "PASS" : "FAIL";
var _text = $"{image_format_get_version()}, on os {os_type}, browser {os_browser}\n";
for (var _i = 0; _i < array_length(_t.lines); _i++) _text += _t.lines[_i] + "\n";
_text += $"{pressed} of {_want} buttons pressed\n{_t.passed} passed, {_t.skipped} skipped, {_t.failed} failed (of {IF_CHECKS})\nRESULT={_result}\n";
show_debug_message($"GMIF: {_t.passed} passed, {_t.skipped} skipped, {_t.failed} failed, {pressed} buttons RESULT={_result}");
open_page("gallery");
autotest = false;
if (os_browser == browser_not_a_browser)
{
    var _f = file_text_open_write("gmimageformats_autotest_log.txt");
    file_text_write_string(_f, _text);
    file_text_close(_f);
    if (os_type != os_android && os_type != os_ios) game_end(); // a phone's script takes a picture of the gallery and reads the file
}
