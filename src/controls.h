#pragma once
#include "view.h"
#include "host.h"
#include <future>
#include <chrono>

struct Pad {
    int flags = 0;
    short axis[6]{};
    void send() {
        auto inv = [](int n) { return std::clamp(-n, -32767, 32767); };
        auto trig = [](int n) { return std::clamp(n / 128, 0, 255); };
        LiSendMultiControllerEvent(0, 1, flags, trig(axis[4]), trig(axis[5]), axis[0], inv(axis[1]), axis[2],
                                   inv(axis[3]));
    }
    void button(int index, bool down) {
        static constexpr int bits[] = {A_FLAG,       B_FLAG,    X_FLAG,      Y_FLAG,      BACK_FLAG,
                                       SPECIAL_FLAG, PLAY_FLAG, LS_CLK_FLAG, RS_CLK_FLAG, LB_FLAG,
                                       RB_FLAG,      UP_FLAG,   DOWN_FLAG,   LEFT_FLAG,   RIGHT_FLAG};
        if (index < 0 || index >= int(std::size(bits)))
            return;
        if (down)
            flags |= bits[index];
        else
            flags &= ~bits[index];
        send();
    }
};

inline Profile videoProfile(const Settings &s, int w, int h, int quick = -1) {
    auto p = streamProfiles(w, h).at(quick < 0 ? s[Resolution] : quick);
    p.fps = s[FrameRate] == 0 ? (w >= 1024 ? 60 : 30) : s[FrameRate] * 30;
    if (s[MatchPC])
        p.matchDisplay = s[MatchPC] == 1;
    if (s[Bitrate])
        p.kbps = s[Bitrate] * 1000;
    p.hostAudio = s[HostSound];
    return p;
}
inline string dimensions(Profile p) {
    return std::to_string(p.w) + " x " + std::to_string(p.h);
}
inline string optionValue(int field, int value) {
    if (value < 0)
        return "Inherit";
    switch (field) {
    case Resolution:
        return std::array<string, 4>{"Native", "640 x 360", "854 x 480", "1024 x 576"}[value];
    case FrameRate:
        return std::array<string, 3>{"Auto", "30 FPS", "60 FPS"}[value];
    case Bitrate:
        return value ? std::to_string(value) + " Mbps" : "Auto";
    case MatchPC:
        return std::array<string, 3>{"Preset", "On", "Off"}[value];
    case Volume:
        return std::to_string(value * 10) + "%";
    case Speed:
        return std::to_string((value + 1) * 20) + "%";
    case Deadzone:
        return std::to_string(value * 5) + "%";
    case Chord:
        return std::array<string, 3>{"Start + Select", "L + R", "Touch only"}[value];
    default:
        return value ? "On" : "Off";
    }
}
inline constexpr SDL_Rect touchPad{20, 550, 520, 316};
inline constexpr SDL_Rect zoomPad{20, 568, 600, 272};
inline SDL_Rect pointerArea(Profile video) {
    int w = std::clamp(touchPad.h * video.w / std::max(video.h, 1), 2, touchPad.w);
    int h = std::clamp(touchPad.w * video.h / std::max(video.w, 1), 2, touchPad.h);
    return {touchPad.x + (touchPad.w - w) / 2, touchPad.y + (touchPad.h - h) / 2, w, h};
}
struct Controls {
    Pad pad;
    int mods = 0, latch = 0, zoom = 2, px = 320, py = 240;
    bool dragging = false, locked = false;
    Uint32 downAt = 0, chordAt = 0;
    int mx = 0, my = 0, distance = 0, rx = 0, ry = 0, repeatButton = -1;
    unsigned held = 0, blocked = 0, pending = 0;
    int neutral = 0;
    SDL_FingerID finger = -1;
    void cancelRepeat() { repeatButton = -1; }
    static int modKey(int mask) { return mask == MODIFIER_SHIFT ? 16 : mask == MODIFIER_CTRL ? 17 : 18; }
    void clearMods(int keep = 0) {
        for (int bit : {1, 2, 4})
            if ((mods & bit) && !(keep & bit)) {
                mods &= ~bit;
                LiSendKeyboardEvent(modKey(bit), KEY_ACTION_UP, mods);
            }
        latch &= keep;
    }
    void modifier(int bit) {
        if (!(mods & bit)) {
            mods |= bit;
            LiSendKeyboardEvent(modKey(bit), KEY_ACTION_DOWN, mods);
        } else if (!(latch & bit))
            latch |= bit;
        else
            clearMods(mods & ~bit);
    }
    void sendKey(int key) {
        LiSendKeyboardEvent(key, KEY_ACTION_DOWN, mods);
        LiSendKeyboardEvent(key, KEY_ACTION_UP, mods);
        clearMods(latch);
    }
    void toggleDrag() {
        dragging = !dragging;
        LiSendMouseButtonEvent(dragging ? BUTTON_ACTION_PRESS : BUTTON_ACTION_RELEASE, BUTTON_LEFT);
    }
    void release() {
        if (dragging)
            toggleDrag();
        clearMods();
        cancelRepeat();
        finger = -1;
        rx = ry = 0;
        for (int i = 0; i < 6; i++)
            if (std::abs(pad.axis[i]) > 4096)
                neutral |= 1 << i;
        blocked |= held;
        pending = 0;
        pad = {};
        pad.send();
    }
    void click(int button) {
        if (dragging && button == BUTTON_LEFT) {
            toggleDrag();
            return;
        }
        LiSendMouseButtonEvent(BUTTON_ACTION_PRESS, button);
        LiSendMouseButtonEvent(BUTTON_ACTION_RELEASE, button);
    }
    void axis(int i, int value, const Settings &s) {
        if (i >= 6)
            return;
        int floor = std::max(4096, s[Deadzone] * 1638);
        if (std::abs(value) <= floor)
            neutral &= ~(1 << i);
        if (neutral & (1 << i))
            return;
        if (std::abs(value) < s[Deadzone] * 1638)
            value = 0;
        if ((i == 1 || i == 3) && s[InvertY])
            value = std::clamp(-value, -32767, 32767);
        if (i >= 4 && s[SwapShoulders]) {
            pad.button(i == 4 ? 9 : 10, value > 15000);
            return;
        }
        pad.axis[i] = value;
        pad.send();
    }
    void forward(int i, bool down, const Settings &s) {
        if (i < 0 || i >= 15)
            return;
        if ((i < 2 && s[SwapAB]) || ((i == 2 || i == 3) && s[SwapXY]))
            i ^= 1;
        if ((i == 9 || i == 10) && s[SwapShoulders]) {
            pad.axis[i - 5] = down ? 32767 : 0;
            pad.send();
            return;
        }
        pad.button(i, down);
    }
    // Delay only the two shortcut candidates. A completed chord stays local.
    unsigned combo(const Settings &s) const {
        return s[Chord] == 0 ? ((1u << 4) | (1u << 6)) : s[Chord] == 1 ? ((1u << 9) | (1u << 10)) : 0;
    }
    void button(int i, bool down, const Settings &s, Uint32 now) {
        if (i < 0 || i >= 15)
            return;
        unsigned bit = 1u << i;
        if (down)
            held |= bit;
        else
            held &= ~bit;
        if (blocked & bit) {
            if (!down)
                blocked &= ~bit;
            return;
        }
        if (combo(s) & bit) {
            if (down) {
                if (!pending)
                    chordAt = now;
                pending |= bit;
                if (pending == combo(s))
                    chordAt = now;
                return;
            }
            if (pending & bit) {
                forward(i, true, s);
                pending &= ~bit;
            }
        }
        forward(i, down, s);
    }
    bool shortcut(const Settings &s, Uint32 now) {
        if (!pending)
            return false;
        if (pending == combo(s))
            return now - chordAt >= 500;
        if (now - chordAt >= 140) {
            for (int i = 0; i < 15; i++)
                if (pending & (1u << i))
                    forward(i, true, s);
            pending = 0;
        }
        return false;
    }
    void motion(int x, int y, SDL_Rect area, bool absolute, int speed, bool movePC) {
        if (absolute) {
            px = std::clamp((x - area.x) * 639 / (area.w - 1), 0, 639);
            py = std::clamp((y - area.y) * 479 / (area.h - 1), 0, 479);
            if (movePC)
                LiSendMousePositionEvent(px, py, 640, 480);
        } else {
            rx += (x - mx) * (speed + 1) * 2;
            ry += (y - my) * (speed + 1) * 2;
            px = std::clamp(px + rx / 5, 0, 639);
            py = std::clamp(py + ry / 5, 0, 479);
            if (movePC)
                LiSendMouseMoveEvent(rx / 5, ry / 5);
            rx %= 5;
            ry %= 5;
        }
        distance += std::abs(x - mx) + std::abs(y - my);
        mx = x;
        my = y;
    }
};
