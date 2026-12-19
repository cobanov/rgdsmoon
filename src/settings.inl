// Settings are grouped by purpose. Global switches toggle immediately in the draft.
// A per-PC choice always includes a way back to the global value.
inline std::vector<int> fieldsFor(int tab, bool local) {
    if (tab == 0)
        return {Resolution, Bitrate, FrameRate, MatchPC};
    if (tab == 1)
        return {Volume, Muted, HostSound};
    if (tab == 2)
        return {Speed, Tap, Reverse, Absolute};
    if (tab == 3)
        return {SwapAB, SwapXY, SwapShoulders, InvertY, Deadzone};
    return local ? std::vector<int>{Chord, Compact, Reconnect}
                 : std::vector<int>{Chord, Compact, Remember, Reconnect};
}
inline string settingName(int key) {
    switch (key) {
    case HostSound:
        return "Sound on PC";
    case Muted:
        return "Mute audio";
    case SwapShoulders:
        return "Swap bumpers & triggers";
    case Absolute:
        return "Direct pointer";
    case Compact:
        return "Show stream status";
    default:
        return specs[key].label;
    }
}
inline string settingValue(int key, int value) {
    if (key == MatchPC && value == 0)
        return "Automatic";
    if (key == Bitrate && value == 0)
        return "Automatic";
    return optionValue(key, value);
}
void App::settingRow(int key, int value, int def, int y, int height) {
    bool inherited = value < 0;
    bool isSwitch = specs[key].max == 1 && (page == Playing || !local);
    int actual = inherited ? def : value;
    int mid = y + height / 2;
    v.button(20, y, 600, height, "", Setting + key);
    const auto name = settingName(key);
    int nameWidth = std::min(315, (v.measure(v.label, name) * 640 + v.w - 1) / v.w + 1);
    v.left(v.label, 40, mid, name, ink, nameWidth);
    if (isSwitch) {
        v.toggle(536, mid, actual);
        return;
    }
    string label = settingValue(key, actual);
    if (inherited)
        label = "Default · " + label;
    v.right(v.label, 563, mid, label, inherited ? muted : mint, 505 - nameWidth);
    v.arrow(593, mid, muted);
}
void App::drawSettings() {
    using std::to_string;
    auto effective = draft.effective(local ? selected : 0);
    auto vid = videoProfile(effective, v.w, panelH());
    const char *tabs[] = {"Video", "Audio", "Pointer", "Gamepad", "General"};
    const string tips[] = {
        live ? "Video changes apply on reconnect." :
            vid.matchDisplay ? "Sunshine will try to match the display." : "Keep the PC display unchanged.",
        "Local volume and PC audio are independent.", "Tap to click or hold to start a drag.",
        "Button swaps apply to the game only.", "Choose how Moonlight connects and opens tools."};
    string summary = category == 0 ? dimensions(vid) + "   ·   " + to_string(vid.fps) + " FPS   ·   " + to_string(vid.kbps) + " kbps"
                     : local       ? pc()->name
                                   : "All computers";
    if (local && focus >= Setting && focus < Setting + OptionsCount)
        summary = "Global default   ·   " + settingValue(focus - Setting, draft.global[focus - Setting]);
    drawProfile(local ? "PC settings" : "Settings", summary, tips[category]);
    for (int i = 0; i < 5; i++)
        v.tab(20 + i * 121, 493, 116, 53, tabs[i], Category + i, i == category);
    auto fields = fieldsFor(category, local);
    int step = fields.size() == 5 ? 59 : fields.size() == 4 ? 72 : 86;
    for (size_t i = 0; i < fields.size(); ++i) {
        int key = fields[i];
        settingRow(key, values()[key], draft.global[key], 560 + int(i) * step, step - 8);
    }
    if (fields.size() == 3)
        v.text(v.small, 320, 831,
               "Mute affects only this handheld.",
               muted, 580);
    v.button(20, 861, 152, 64, "Back", Back, blue);
    v.button(182, 861, 188, 64, "Reset all", Reset);
    v.button(380, 861, 240, 64, local ? "Save for PC" : "Save", Apply, mint);
}
void App::drawPicker() {
    bool inherit = pickerFrom == Options && local;
    bool slider = rangeField(picking);
    int effective = picked < 0 ? draft.global[picking] : picked;
    string label = settingName(picking);
    string value = settingValue(picking, effective);
    if (picked == -1)
        value = "Default · " + value;
    drawProfile(label, value,
                pickerFrom == LibraryMenu ? "Applies to this session only."
                : slider                  ? "Drag the bar or press Left and Right."
                                          : "Choose a value below.");
    v.button(20, 494, 128, 56, "Cancel", Back, blue);
    v.text(v.body, 320, 522, label, ink, 326);
    if (slider) {
        const int max = specs[picking].max;
        v.text(v.title, 320, 608, value, mint, 580);
        v.button(20, 655, 600, 114, "", Slider);
        v.panel(60, 690, 520, 10, edge, 5);
        int x = 60 + (520 * effective + max / 2) / max;
        v.panel(60, 690, x - 60, 10, sky, 5);
        v.panel(x - 16, 679, 32, 32, mint, 16);
        v.left(v.small, 44, 741, settingValue(picking, 0), muted, 180);
        v.right(v.small, 596, 741, settingValue(picking, max), muted, 180);
        v.text(v.label, 320, 806, "Drag to adjust", muted);
        if (inherit)
            v.button(20, 851, 288, 72, "Use global default", Inherit, blue);
        v.button(inherit ? 320 : 20, 851, inherit ? 300 : 600, 72, "Done", Done, mint);
    } else {
        int n = specs[picking].max + 1 + (inherit ? 1 : 0);
        int step = std::min(84, 358 / n);
        for (int i = 0; i < n; i++) {
            int num = i - (inherit ? 1 : 0), y = 566 + i * step;
            string s = num < 0 ? "Default · " + settingValue(picking, draft.global[picking])
                               : settingValue(picking, num);
            if (picking == FrameRate && num == 0)
                s = "Auto · " + std::to_string(videoProfile(defaults(), v.w, panelH()).fps) + " FPS";
            if (picking == Resolution && num == 0)
                s = "Native · " + std::to_string(v.w) + " × " + std::to_string(panelH());
            bool active = num == picked;
            v.button(20, y, 600, step - 9, "", num < 0 ? Inherit : Choice + num, active ? blue : navy);
            int mid = y + (step - 9) / 2;
            v.left(v.label, 43, mid, s, active ? mint : ink, 487);
            v.panel(563, mid - 12, 24, 24, active ? mint : edge, 12);
            v.panel(566, mid - 9, 18, 18, active ? blue : navy, 9);
            if (active)
                v.panel(570, mid - 5, 10, 10, mint, 5);
        }
    }
}
