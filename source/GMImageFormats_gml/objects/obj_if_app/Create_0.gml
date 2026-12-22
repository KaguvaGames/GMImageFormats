/// The demo's controller: the menu, one page at a time, and the autotest
page = undefined;
page_w = 0;
page_h = 0;
press = "";   // the autotest presses a button by its text
pressed = 0;
draw_set_circle_precision(32);
display_set_gui_size(DEMO_W, DEMO_H);
if (os_browser == browser_not_a_browser && os_type != os_android && os_type != os_ios) window_set_size(DEMO_W, DEMO_H);

// Unattended run: GMIMAGEFORMATS_AUTOTEST=1, the argument -autotest, or ?autotest=1 in a browser. The self-test, then each
// page with every button pressed, a picture of each, the log file, and the game ends.
var _desktop = os_browser == browser_not_a_browser;
autotest = DEMO_AUTOTEST || (_desktop && environment_get_variable("GMIMAGEFORMATS_AUTOTEST") != "");
for (var _i = 0; _i <= parameter_count(); _i++) if (string_pos("autotest", parameter_string(_i)) > 0) autotest = true;
// what the autotest does, one thing at a time: open a page, press a button by its text, take a picture
script = [
    ["open", "tests"], ["shot", "tests"], ["open", "gallery"], ["shot", "gallery"],
    ["open", "save"], ["press", "AVIF"], ["press", "PNG"], ["press", "JPEG"], ["press", "QOI"], ["press", "WebP"], ["press", "Lossless: off"],
    ["press", "Lossless: on"], ["press", "Save again"], ["shot", "save"],
    ["press", "< Back to menu"], ["shot", "menu"], ["press", "Gallery"], ["press", "< Back to menu"], ["press", "Saving"], ["press", "< Back to menu"],
    ["press", "Self-test"], ["press", "< Back to menu"]];
step_at = 0;
frames = 0;
shot = "";
results = undefined; // the first self-test's state: pressing Self-test later starts another

open_page = function(_name)
{
    if (page != undefined) page.clean();
    page = undefined;
    switch (_name)
    {
        case "gallery": page = new DemoGalleryPage(); break;
        case "save": page = new DemoSavePage(); break;
        case "tests": page = new DemoTestsPage(); break;
    }
};

if (autotest) exception_unhandled_handler(function(_e)
{
    show_debug_message($"GMIF: exception {_e.longMessage}");
    if (os_browser == browser_not_a_browser)
    {
        var _f = file_text_open_write("gmimageformats_autotest_log.txt");
        if (variable_global_exists("if_state")) for (var _i = 0; _i < array_length(global.if_state.lines); _i++) file_text_write_string(_f, global.if_state.lines[_i] + "\n");
        file_text_write_string(_f, $"{_e.longMessage}\nRESULT=FAIL\n");
        file_text_close(_f);
    }
    return 1;
});
