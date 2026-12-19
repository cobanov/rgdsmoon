#pragma once
#include <SDL.h>
#include <SDL_ttf.h>
#include <cmath>
#include <climits>
#include <string>
#include <vector>
#include <algorithm>

using std::string;
using Color = Uint32;
constexpr Color black = 0x080f20, navy = 0x16243b, blue = 0x223957, ink = 0xf3f7ff, sky = 0x91d6ff,
                muted = 0xb3c5de, mint = 0x72ebc8, rose = 0xffa2ab, edge = 0x314965, focusGold = 0xffdc91;
struct View {
    SDL_Surface *out, *night;
    TTF_Font *small, *label, *body, *title, *code;
    int w;
    int px(int n) const { return (w * n + 320) / 640; }
    View(SDL_Surface *s, const char *font) : out(s), w(s->w) {
        small = TTF_OpenFont(font, px(17));
        label = TTF_OpenFont(font, px(21));
        body = TTF_OpenFont(font, px(26));
        title = TTF_OpenFont(font, px(42));
        code = TTF_OpenFont(font, px(60));
        night = SDL_CreateRGBSurfaceWithFormat(0, 320, 128, 32, SDL_PIXELFORMAT_RGB888);
        if (night)
            landscape();
    }
    ~View() {
        for (auto f : {small, label, body, title, code})
            if (f)
                TTF_CloseFont(f);
        SDL_FreeSurface(night);
    }
    // A crescent above the lake. Draw at half resolution once, then scale as pixel art.
    void landscape() {
        auto box = [&](int x, int y, int a, int b, Color c) {
            SDL_Rect r{x, y, a, b};
            SDL_FillRect(night, &r, c);
        };
        unsigned seed = 890;
        auto pick = [&](int n) {
            seed = seed * 1664525 + 1013904223;
            return int((seed >> 8) % n);
        };
        for (int y = 0; y < 128; y++) {
            int i = std::max(0, y < 90 ? y / 8 : (127 - y) / 4);
            box(0, y, 320, 1, black + 0x010407 * i);
        }
        for (int i = 0; i < 125; i++) {
            int x = pick(320), y = pick(79);
            if (std::hypot(x - 160, y - 47) < 32)
                continue;
            box(x, y, 1, 1, i % 4 ? 0x395884 : 0x9bdcff);
            if (i % 13 == 0) {
                box(x - 1, y, 3, 1, sky);
                box(x, y - 2, 1, 5, sky);
            }
        }
        for (int y = -25; y <= 25; y++)
            for (int x = -25; x <= 25; x++)
                if (x * x + y * y < 625 && (x - 11) * (x - 11) + (y + 9) * (y + 9) > 526)
                    box(160 + x, 47 + y, 1, 1, y < 13 ? 0xe0f8ff : 0x8dd9ff);
        for (int i = 0; i < 105; i++) {
            int y = pick(36), x = pick(320), n = pick(17) + 1;
            bool shine = std::abs(x - 157) < 22 && pick(2);
            box(x, 91 + y, n, 1, shine ? (y < 14 ? sky : 0x326d9c) : 0x123053);
        }
        for (int x = 0; x < 320; x++) {
            double d = std::abs(x - 160) / 160.;
            int y = int(90 - 30 * d + 6 * sin(x * .077) + 3 * cos(x * .18)) + pick(3);
            if (y < 91)
                box(x, y, 1, 91 - y, 0x142841);
            int edge = 103 - int(23 * d) + int(5 * sin(.05 * x));
            if (edge < 98)
                box(x, edge, 1, 98 - edge, 0x081425);
            if (d > .47 && pick(3) == 0) {
                int h = 4 + int((d - .47) * pick(52));
                for (int j = 0; j < h; j++) {
                    int k = (j + j % 4) / 6;
                    box(x - k, edge - h + j, 1 + 2 * k, 1, 0x081425);
                }
            }
            int base = 146 - int(42 * d) + pick(3);
            if (base < 128)
                box(x, base, 1, 128 - base, black);
        }
    }
    void box(int x, int y, int a, int b, Color c) {
        SDL_Rect r{px(x), px(y), px(x + a) - px(x), px(y + b) - px(y)};
        SDL_FillRect(out, &r, SDL_MapRGB(out->format, c >> 16, c >> 8, c));
    }

    // All coordinates are logical panel pixels. Only this layer scales to the framebuffer.
    void panel(int x, int y, int a, int b, Color c, int radius = 10) {
        if (a <= 0 || b <= 0)
            return;
        int r = std::min({a / 2, b / 2, radius});
        box(x, y + r, a, b - 2 * r, c);
        for (int i = 0; i < r; i++) {
            int d = r - int(std::sqrt(r * r - (r - i - .5) * (r - i - .5)) + .5);
            box(x + d, y + i, a - 2 * d, 1, c);
            box(x + d, y + b - 1 - i, a - 2 * d, 1, c);
        }
    }
    struct Hit {
        int x, y, w, h, action;
    };
    std::vector<Hit> hits;
    bool audit = false;
    std::vector<SDL_Rect> labels;
    int shortened = 0;
    int measure(TTF_Font *font, const string &s) const {
        if (s.empty())
            return 0;
        int a = 0, b = 0;
        return TTF_SizeUTF8(font, s.c_str(), &a, &b) == 0 ? a : INT_MAX;
    }
    static void popCharacter(string &s) {
        size_t n = s.size() - 1;
        while (n && (static_cast<unsigned char>(s[n]) & 0xc0) == 0x80)
            --n;
        s.resize(n);
    }
    // Width is a hard layout constraint. Never crop a rendered glyph.
    void text(TTF_Font *f, int x, int y, string str, Color c = ink, int maxWidth = 600, int align = 0) {
        if (str.empty())
            return;
        int width = px(maxWidth);
        if (f == title && measure(f, str) > width)
            f = body;
        if (f == body && measure(f, str) > width)
            f = label;
        if (f == label && measure(f, str) > width)
            f = small;
        if (measure(f, str) > width) {
            ++shortened;
            while (!str.empty() && measure(f, str + "…") > width)
                popCharacter(str);
            str += "…";
        }
        auto *s = TTF_RenderUTF8_Blended(f, str.c_str(), {Uint8(c >> 16), Uint8(c >> 8), Uint8(c), 255});
        if (!s) {
            if (audit)
                labels.push_back({-1, -1, 1, 1});
            return;
        }
        SDL_Rect dest{px(x) - (align < 0 ? 0 : align > 0 ? s->w : s->w / 2), px(y) - s->h / 2, s->w, s->h};
        if (audit)
            labels.push_back(dest);
        SDL_BlitSurface(s, nullptr, out, &dest);
        SDL_FreeSurface(s);
    }
    void left(TTF_Font *f, int x, int y, const string &s, Color color, int width) {
        text(f, x, y, s, color, width, -1);
    }
    void right(TTF_Font *f, int x, int y, const string &s, Color color, int width) {
        text(f, x, y, s, color, width, 1);
    }
    void header() {
        box(0, 0, 640, 480, black);
        SDL_Rect dst{0, 0, w, px(256)};
        SDL_BlitScaled(night, nullptr, out, &dst);
    }
    void lower() {
        labels.clear();
        hits.clear();
        shortened = 0;
        box(0, 480, 640, 480, black);
        box(20, 480, 600, 1, edge);
    }
    void button(int x, int y, int a, int b, const string &str, int action, Color color = navy) {
        hits.push_back({x, y, a, b, action});
        panel(x, y, a, b, color, b < 50 ? 8 : 11);
        bool light = color == sky || color == mint || color == rose;
        text(str.size() == 1 || b >= 68 ? body : label, x + a / 2, y + b / 2, str, light ? black : ink,
             a - 16);
    }
    void outline(const Hit &h) {
        // Paint the whole ring outside the target, including its rounded corners.
        const int r = h.h < 50 ? 10 : 13;
        auto inset = [](int radius, int row) {
            if (row >= radius)
                return 0;
            double dy = radius - row - .5;
            return radius - int(std::sqrt(radius * radius - dy * dy) + .5);
        };
        for (int i = 0; i < r; i++) {
            int d = inset(r, i);
            int end = i < 2 ? h.w / 2 + 2 : 2 + inset(r - 2, i - 2);
            for (int yy : {h.y - 2 + i, h.y + h.h + 1 - i}) {
                if (i < 2)
                    box(h.x - 2 + d, yy, h.w + 4 - 2 * d, 1, focusGold);
                else {
                    box(h.x - 2 + d, yy, end - d, 1, focusGold);
                    box(h.x + h.w + 2 - end, yy, end - d, 1, focusGold);
                }
            }
        }
        box(h.x - 2, h.y + r - 2, 2, h.h + 4 - 2 * r, focusGold);
        box(h.x + h.w, h.y + r - 2, 2, h.h + 4 - 2 * r, focusGold);
    }
    void arrow(int x, int y, Color c) {
        for (int i = -8; i <= 8; i++)
            box(x + 2 - std::abs(i), y + i, 4, 1, c);
    }
    void dots(int x, int y, Color c) {
        for (int i = -1; i <= 1; i++)
            panel(x + 11 * i - 3, y - 3, 6, 6, c, 3);
    }
    void toggle(int x, int y, bool on) {
        panel(x, y - 16, 62, 32, on ? mint : 0x48617f, 16);
        panel(x + (on ? 34 : 4), y - 12, 24, 24, on ? black : ink, 12);
    }
    void tab(int x, int y, int a, int b, const string &str, int action, bool on) {
        hits.push_back({x, y, a, b, action});
        if (on)
            panel(x, y, a, b, blue);
        text(label, x + a / 2, y + b / 2 - 1, str, on ? ink : muted, a - 8);
        if (on)
            panel(x + a / 2 - 15, y + b - 5, 30, 3, mint, 1);
    }
    void monitor(int x, int y, Color c, Color fill) {
        panel(x - 19, y - 15, 38, 26, c, 4);
        panel(x - 16, y - 12, 32, 20, fill, 2);
        box(x - 2, y + 10, 4, 5, c);
        box(x - 10, y + 15, 20, 3, c);
    }
    void triangle(int x, int y, Color c) {
        for (int i = -10; i <= 10; i++)
            box(x - 6, y + i, 2 + (10 - std::abs(i)) * 3 / 2, 1, c);
    }
    int hit(int x, int y) const {
        for (auto &b : hits)
            if (x >= b.x && y >= b.y && x < b.x + b.w && y < b.y + b.h)
                return b.action;
        return -1;
    }
};
