#include "../src/controls.h"
#include "../src/covers.h"
#include <iostream>
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            std::cerr << "Failed line " << __LINE__ << " " #x "\n";                                          \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)

static int flags, trigger, buttons, mods, drag, posX, posY, yAxis;
extern "C" int __wrap_LiSendMultiControllerEvent(short, short, int bits, unsigned char lt, unsigned char,
                                                 short, short y, short, short) {
    buttons++;
    flags = bits;
    trigger = lt;
    yAxis = y;
    return 0;
}
extern "C" int __wrap_LiSendKeyboardEvent(short, char, char mask) {
    mods = mask;
    return 0;
}
extern "C" int __wrap_LiSendMouseButtonEvent(char action, int) {
    drag = action == BUTTON_ACTION_PRESS;
    return 0;
}
extern "C" int __wrap_LiSendMousePositionEvent(short x, short y, short w, short h) {
    if (w == 640 && h == 480) {
        posX = x;
        posY = y;
    }
    return 0;
}
extern "C" int rgds_parse_status(PHTTP_DATA);
static int status(string state, string app, string paired = "1") {
    string xml = "<root status_code=\"200\"><PairStatus>" + paired + "</PairStatus><state>" + state +
                 "</state><currentgame>" + app + "</currentgame></root>";
    HTTP_DATA data{};
    data.memory = xml.data();
    data.size = xml.size();
    return rgds_parse_status(&data);
}
int main() {
    CHECK(status("SUNSHINE_SERVER_BUSY", "23") == 23);
    CHECK(status("SUNSHINE_SERVER_FREE", "23") == 0);
    CHECK(status("SUNSHINE_SERVER_BUSY", "23", "0") == -2);
    CHECK(status("SUNSHINE_SERVER_BUSY", "7bad") == -1);
    CHECK(status("UNKNOWN", "7") == -1);
    Controls c;
    auto s = defaults();
    c.button(4, true, s, 0);
    c.button(6, true, s, 60);
    CHECK(!c.shortcut(s, 559) && c.shortcut(s, 560) && !buttons);
    c.release();
    c.button(4, false, s, 561);
    c.button(6, false, s, 562);
    CHECK(buttons == 1 && !flags && !c.blocked);
    c.button(6, true, s, 580);
    c.button(6, false, s, 640);
    CHECK(buttons == 3 && !flags);
    s[SwapAB] = 1;
    s[SwapShoulders] = 1;
    s[InvertY] = 1;
    c.button(0, true, s, 700);
    CHECK(flags == B_FLAG);
    c.button(9, true, s, 710);
    CHECK(trigger == 255);
    c.axis(1, -32768, s);
    CHECK(yAxis == -32767);
    c.modifier(MODIFIER_CTRL);
    c.sendKey('A');
    CHECK(!mods);
    c.modifier(MODIFIER_SHIFT);
    c.modifier(MODIFIER_SHIFT);
    c.sendKey(37);
    CHECK(mods == MODIFIER_SHIFT);
    c.toggleDrag();
    CHECK(drag);
    c.release();
    CHECK(!flags && !mods && !trigger && !drag && !yAxis);
    c.axis(1, 20000, s);
    CHECK(!yAxis);
    c.axis(1, 0, s);
    c.axis(1, 20000, s);
    CHECK(yAxis == 20000);
    for (auto video : streamProfiles(1024, 768)) {
        auto area = pointerArea(video);
        CHECK(area.x >= touchPad.x && area.x + area.w <= touchPad.x + touchPad.w &&
              area.y >= touchPad.y && area.y + area.h <= touchPad.y + touchPad.h);
        c.motion(area.x, area.y, area, true, 4, true);
        CHECK(!posX && !posY);
        c.motion(area.x + area.w - 1, area.y + area.h - 1, area, true, 4, true);
        CHECK(posX == 639 && posY == 479);
    }
    c.motion(-2, 10, touchPad, true, 4, true);
    CHECK(!posX && !posY);
    c.motion(600, 900, touchPad, true, 4, true);
    CHECK(posX == 639 && posY == 479);
    CHECK(covers::decode("broken").pixels.empty() && covers::decode(string(4194305, 'x')).pixels.empty());
    png_image im{};
    im.version = PNG_IMAGE_VERSION;
    im.width = im.height = 1;
    im.format = PNG_FORMAT_RGBA;
    png_alloc_size_t n = 0;
    unsigned char rgba[] = {2, 4, 6, 255};
    CHECK(png_image_write_to_memory(&im, nullptr, &n, 0, rgba, 0, nullptr));
    string png(n, 0);
    CHECK(png_image_write_to_memory(&im, png.data(), &n, 0, rgba, 0, nullptr));
    CHECK(covers::decode(png).pixels.size() == 4);
    covers::Image large{1280, 768, std::vector<unsigned char>(1280 * 768 * 4, 30)};
    auto image = covers::decode(covers::thumbnail(large));
    CHECK(image.w == 640 && image.h == 384);
    char cache[] = "/tmp/rgdsmoon-art.XXXXXX";
    CHECK(mkdtemp(cache));
    string old = string(cache) + "/1.png", recent = string(cache) + "/2.png";
    CHECK(atomicSave(old, png) && atomicSave(recent, png));
    fs::last_write_time(old, fs::last_write_time(recent) - std::chrono::seconds(10));
    covers::trim(cache, png.size());
    CHECK(!fs::exists(old) && fs::exists(recent));
    fs::remove_all(cache);
    puts("Status conflicts, shortcuts, controller remaps, held inputs, pointer bounds and cover decoding "
         "passed.");
}
