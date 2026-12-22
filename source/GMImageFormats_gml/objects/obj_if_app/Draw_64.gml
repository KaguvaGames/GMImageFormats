/// @desc Texts and buttons
if (page != undefined)
{
    page.draw();
    if (page != undefined)
    {
        demo_text(DEMO_W / 2, 14, page.title, DEMO_TEXT, 30, fa_center);
        if (demo_button(12, 8, 210, 50, "< Back to menu")) open_page("menu");
    }
    exit;
}
demo_text(DEMO_W / 2, 26, "GMImageFormats", c_white, 64, fa_center);
demo_text(DEMO_W / 2, 124, "WebP, AVIF, HEIC, JPEG XL, QOI, TGA and PSD pictures in GameMaker, and WebP, AVIF, PNG files out", DEMO_SOFT, 24, fa_center);
var _cards = [
    ["gallery", "Gallery", "One picture of each format,\nread in the background"],
    ["save", "Saving", "A drawing saved as WebP, AVIF,\nPNG, JPEG or QOI, and read back"],
    ["tests", "Self-test", "Every reference file against\nits original, and wrong input"]];
var _go = "";
for (var _i = 0; _i < 3; _i++)
{
    var _x = 70, _y = 186 + _i * 150;
    var _over = demo_mouse_in(_x, _y, 1140, 136);
    demo_round(_x, _y, 1140, 136, _over ? #2c3a55 : DEMO_PANEL, 24);
    demo_round(_x, _y + 22, 8, 92, [DEMO_COOL, DEMO_HOT, DEMO_GOOD][_i], 6);
    demo_text(_x + 32, _y + 14, _cards[_i][1], c_white, 36);
    demo_text(_x + 420, _y + 22, _cards[_i][2], DEMO_SOFT, 26);
    if (_over && mouse_check_button_pressed(mb_left) && !autotest) _go = _cards[_i][0];
    if (press == _cards[_i][1])
    {
        press = "";
        pressed++;
        _go = _cards[_i][0];
    }
}
var _ready = image_format_is_ready();
demo_text(DEMO_W / 2, 668, _ready ? image_format_get_version() : "One moment...", DEMO_SOFT, 20, fa_center);
if (_go != "" && _ready) open_page(_go);
