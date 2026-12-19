#include "settings.inl"

void App::drawProfile(const string &title, const string &firstLine, const string &secondLine) {
    if (live)
        return;
    // The banner owns y=0..255. The content below never shares space with the controls.
    if (v.measure(v.body, title) > v.px(588)) {
        string line = title;
        while (!line.empty() && v.measure(v.label, line) > v.px(588))
            View::popCharacter(line);
        auto space = line.rfind(' ');
        if (space != string::npos && space > line.size() / 2)
            line.resize(space);
        auto rest = title.substr(line.size());
        if (!rest.empty() && rest[0] == ' ')
            rest.erase(0, 1);
        v.text(v.label, 320, 290, line, ink, 588);
        v.text(v.label, 320, 320, rest, ink, 588);
    } else
        v.text(v.title, 320, 307, title, ink, 588);
    v.text(v.body, 320, 370, firstLine, sky, 588);
    v.text(v.label, 320, 421, secondLine, muted, 592);
}

void App::drawLibrary() {
    auto list = listing();
    int running = host.server.currentGame;
    auto *p = pc();
    if (!cover.pixels.empty()) {
        v.box(0, 0, 640, 256, black);
        cover.draw(v.out, {v.px(20), v.px(8), v.px(600), v.px(240)});
    }
    string label = game          ? title(game)
                   : filter == 1 ? "No favorites"
                   : filter == 2 ? "No recent apps"
                                 : "No apps yet";
    drawProfile(label,
                running == game && game ? "Running on " + p->name
                : running               ? "Running · " + title(running)
                                        : p->name,
                dimensions(profile()) + "   ·   " + std::to_string(profile().fps) + " FPS   ·   " +
                    std::to_string(profile().kbps) + " kbps" +
                    (quick >= 0 ? "   ·   This session" : ""));
    v.button(20, 493, 114, 56, "PCs", Back, blue);
    string position = list.size() > 3 ? "  ·  " + std::to_string(offset / 3 + 1) + " / " +
                                            std::to_string((list.size() + 2) / 3)
                                      : "";
    v.text(v.body, 320, 521, "Library" + position, ink, 322);
    v.button(494, 493, 126, 56, "More", MenuActions, blue);
    const char *tabs[] = {"All apps", "Favorites", "Recent"};
    for (int i = 0; i < 3; i++)
        v.tab(20 + i * 203, 559, 194, 51, tabs[i], Section + i, filter == i);
    for (int i = 0; i < 3 && offset + i < int(list.size()); i++) {
        const auto &g = list[offset + i];
        bool on = game == g.id;
        bool star = p->apps.count(g.id) && p->apps.at(g.id).star;
        int y = 622 + i * 66;
        v.button(20, y, 600, 58, "", PickApp + i, on ? blue : navy);
        if (on)
            v.panel(20, y + 10, 5, 38, mint, 2);
        if (g.id == running)
            v.triangle(49, y + 29, mint);
        else
            v.panel(44, y + 24, 10, 10, on ? sky : edge, 5);
        string suffix = !host.idsInList(g.id) ? "Missing"
                        : g.id == running     ? "Running"
                        : star                ? "Favorite"
                                              : "";
        v.left(v.label, 74, y + 29, g.name, ink, suffix.empty() ? 520 : 395);
        if (!suffix.empty())
            v.right(v.small, 596, y + 29, suffix, g.id == running ? mint : star ? focusGold : muted, 112);
    }
    if (list.empty()) {
        v.text(v.label, 320, 695,
               filter == 1   ? "Select an app and choose Favorite."
               : filter == 2 ? "Played apps appear here."
                             : "Add an app in Sunshine, then refresh.",
               muted);
        v.button(20, 847, 600, 75, filter ? "View all apps" : "Refresh", filter ? Section : Refresh, blue);
        return;
    }
    if (offset)
        v.button(20, 839, 96, 82, "Prev", Previous);
    if (offset + 3 < int(list.size()))
        v.button(124, 839, 96, 82, "Next", Next);
    bool pages = list.size() > 3;
    bool starred = p->apps.count(game) && p->apps.at(game).star;
    bool unavailable = !host.idsInList(game);
    bool conflict = running && game != running;
    v.button(pages ? 230 : 20, 839, pages ? 178 : 235, 82, starred ? "Unfavorite" : "Favorite", Favorite,
             blue);
    int x = pages ? 418 : 265;
    v.button(x, 839, 620 - x, 82,
             unavailable ? "Refresh"
             : conflict  ? "Session"
             : running   ? "Resume"
                         : "Play",
             unavailable ? Refresh
             : conflict  ? MenuActions
                         : Play,
             mint);
}

void App::render() {
    using std::to_string;
    v.lower();
    if (!live && page != Playing)
        v.header();
    auto heading = [&](const string &t, const string &a = "", const string &b = "") { drawProfile(t, a, b); };
    auto bar = [&](string title, int back = Back) {
        v.button(20, 493, 111, 56, page == Computers ? "Exit" : "Back", back, blue);
        v.text(v.body, 320, 521, title, ink, 320);
    };
    auto wide = [&](int y, string label, int key, Color color = navy) {
        v.button(20, y, 600, 59, label, key, color);
    };
    auto badges = [&](Computer &p) {
        string status = online.count(p.ip) ? online.at(p.ip) ? "Online" : "Unreachable"
                        : probing == p.ip  ? "Checking"
                                           : "Not checked";
        return status + (pinned(p.ip) ? "   ·   Saved key" : "   ·   Unpaired");
    };
    auto *p = pc();
    if (page == Computers) {
        if (p) {
            string recent = "Choose a computer to connect";
            if (lastGame())
                recent = "Last played · " + title(lastGame());
            if (p->success) {
                std::time_t stamp = p->success;
                char when[40]{};
                if (auto t = std::localtime(&stamp))
                    std::strftime(when, sizeof when, "%d %b %H:%M", t);
                recent = lastGame() ? string(when) + "   ·   " + title(lastGame())
                                    : "Last connected · " + string(when);
            }
            heading(p->name, badges(*p), recent);
        } else
            heading("Moonlight", "Add your first computer", "Start Sunshine on a PC on the same network.");
        bar(db.pcs.size() > 4
                ? "Computers  ·  " + to_string(first / 4 + 1) + " / " + to_string((db.pcs.size() + 3) / 4)
                : "Computers");
        v.button(478, 493, 142, 56, "Settings", Global, blue);
        for (int j = 0; j < 4 && first + j < int(db.pcs.size()); j++) {
            auto &row = db.pcs[first + j];
            int y = 562 + j * 73;
            bool active = selected == row.id;
            Color bg = active ? blue : navy;
            v.button(20, y, 510, 64, "", Row + j, bg);
            v.monitor(58, y + 31, db.preferred == row.id ? focusGold : active ? sky : muted, bg);
            bool up = online.count(row.ip) && online.at(row.ip);
            v.panel(67, y + 35, 14, 14, bg, 7);
            v.panel(69, y + 37, 10, 10, up ? mint : online.count(row.ip) ? rose : muted, 5);
            v.left(v.label, 98, y + 32, row.name, ink, active ? 274 : 374);
            if (active)
                v.right(v.small, 487, y + 32, "Connect", mint, 105);
            v.arrow(506, y + 32, active ? mint : muted);
            v.button(540, y, 80, 64, "", Manage + j, navy);
            v.dots(580, y + 32, muted);
        }
        if (!p) {
            v.monitor(320, 618, sky, black);
            v.text(v.body, 320, 683, "Find a PC on your network");
            v.text(v.label, 320, 732, "Or enter its IPv4 address manually.", muted);
            v.button(20, 835, 286, 86, "Enter address", Add, blue);
            v.button(316, 835, 304, 86, "Discover PCs", Scan, mint);
        } else {
            bool pages = db.pcs.size() > 4;
            v.button(20, 861, pages ? 172 : 293, 64, "Add PC", Add, blue);
            v.button(pages ? 202 : 324, 861, pages ? 173 : 296, 64, "Discover", Scan, blue);
            if (first)
                v.button(386, 861, 112, 64, "Prev", Previous);
            if (first + 4 < int(db.pcs.size()))
                v.button(508, 861, 112, 64, "Next", Next);
        }
    } else if (page == Details && p) {
        heading(p->name, p->ip, badges(*p));
        bar("PC options");
        if (lastGame() && pinned(p->ip)) {
            v.button(20, 568, 220, 59, "Connect", Connect, mint);
            v.button(250, 568, 370, 59, "Play last app", PlayLast, blue);
        } else
            wide(568, "Connect", Connect, mint);
        wide(640, "PC settings", Local);
        wide(712, "Edit name or address", Edit);
        wide(784, db.preferred == selected ? "Remove preference" : "Set as preferred PC", Preferred);
        if (!p->mac.empty()) {
            v.button(20, 856, 291, 64, "Wake PC", Wake, blue);
            v.button(321, 856, 299, 64, "Manage data", ManageData);
        } else
            wide(856, "Manage data", ManageData);
    } else if (page == Maintenance && p) {
        heading(p->name, "Manage data", "Changes apply only to this handheld.");
        bar("Manage data");
        wide(582, "Clear recent apps", ClearHistory);
        wide(662, "Clear cover art", ClearCache);
        wide(848, "Forget computer", Remove, rose);
    } else if (page == LibraryMenu && p) {
        heading(p->name, "Library options",
                host.server.currentGame ? "Running · " + title(host.server.currentGame) : "No app running");
        bar("More");
        wide(565, "Refresh apps", Refresh);
        wide(636, "Session video   ·   " + dimensions(profile()), SessionVideo);
        wide(707, "PC settings", Local);
        if (host.server.currentGame) {
            wide(778, "Resume running app", ShowApps, mint);
            wide(849, "Quit app on PC", Quit, rose);
        }

    } else if (page == Editor) {
        heading(editing ? "Edit computer" : "Add computer",
                field == Name  ? (name.empty() ? "Computer name" : name)
                : field == Mac ? (mac.empty() ? "Wake address" : mac)
                               : (address.empty() ? "IPv4 address" : address),
                field == Name                    ? "Name is optional"
                : field == Mac                   ? "Optional Wake MAC  /  12 hex digits"
                : editing && pc()->ip != address ? "Verify the new address before moving this PC"
                                                 : "Enter the Sunshine PC address");
        v.tab(20, 493, 194, 52, "Address", Address, field == Address);
        v.tab(223, 493, 194, 52, "Name", Name, field == Name);
        v.tab(426, 493, 194, 52, "Wake MAC", Mac, field == Mac);
        keyboard(true);
    } else if (page == Discover) {
        heading("Discover",
                scan.valid()    ? "Looking for Sunshine"
                : found.empty() ? "No computers found"
                                : "Choose a computer",
                "You can always add a PC by address");
        bar("Local network");
        if (scan.valid())
            for (int i = 0; i < 5; i++)
                v.box(225 + i * 40, 666, 30, 7, (SDL_GetTicks() / 180) % 5 == unsigned(i) ? mint : blue);
        for (int i = 0; i < 4 && first + i < int(found.size()); i++)
            wide(576 + 64 * i, found[first + i].second + "   /   " + found[first + i].first, Row + i);
        v.button(20, 850, 131, 68, "Add PC", Add, sky);
        if (!scan.valid())
            v.button(160, 850, 138, 68, "Scan again", Scan);
        if (first)
            v.button(307, 850, 146, 68, "Previous", Previous);
        if (first + 4 < int(found.size()))
            v.button(462, 850, 158, 68, "Next", Next);
    } else if (page == Options) {
        drawSettings();
    } else if (page == Picker) {
        drawPicker();
    } else if (page == Library) {
        drawLibrary();
    } else if (page == Playing) {
        drawTools();
    } else if (page == Confirm) {
        heading(prompt,
                dialog == QuitYes ? title(host.server.currentGame)
                : p               ? p->name
                                  : "",
                dialog == QuitYes ? "Save first. This stops the app on the PC." : detail);
        if (live) {
            v.text(v.body, 320, 531, prompt);
            v.text(v.label, 320, 570, detail, muted, 596);
        }
        wide(602, dialog == Discard ? "Keep editing" : "Cancel", Back, blue);
        wide(676,
             dialog == ResetYes       ? "Reset settings"
             : dialog == QuitYes      ? "Quit app on PC"
             : dialog == ForgetYes    ? "Forget locally"
             : dialog == TrustYes     ? "Reset local trust"
             : dialog == ClearHistory ? "Clear recent"
             : dialog == VerifyPC     ? "Check identity"
             : dialog == ChangePC     ? "Save as new PC"
                                      : "Discard changes",
             dialog, dialog == VerifyPC || dialog == ChangePC ? mint : rose);
        if (dialog == Discard && origin == Options)
            wide(750, "Apply changes", Apply, mint);
        if (dialog == Discard && origin == Editor)
            wide(750, "Save computer", Save, mint);
    } else if (page == Pairing) {
        heading("Pair computer", p ? p->name : "", "Enter this code in Sunshine's PIN tab");
        v.text(v.code, 320, 672, host.pin, mint);
        wide(843, "Cancel", Back);
    } else if (page == Failed) {
        heading(failedStage, p ? p->name : "", notice);
        wide(565, "Computers", Back, sky);
        if (changedKey) {
            v.text(v.label, 320, 671, "Verify the PC identity before pairing again.", rose);
            wide(724, "Review local trust", Review);
        } else {
            wide(640, "Retry", Retry, mint);
            wide(715, "Edit address", Edit);
            if (failedStart && video.matchDisplay)
                wide(790, "Retry without matching PC display", RetryDisplay, blue);
        }
    } else {
        string label = page == Verifying   ? "Checking identity"
                       : page == WakeWait  ? "Waiting for PC"
                       : page == Countdown ? "Reconnecting"
                       : page == Stopping  ? "Cancelling"
                       : page == Quitting  ? "Closing app"
                       : page == Loading   ? "Loading apps"
                       : page == Starting  ? "Starting stream"
                                           : "Connecting";
        string explanation = page == Starting ? activeName : "Sunshine";
        if (page == Countdown || page == WakeWait)
            explanation = to_string(std::max(0, int(deadline - SDL_GetTicks()) + 999) / 1000) + " seconds";
        if (page == Countdown)
            explanation = "Attempt " + to_string(tries + 1) + " of 3    /    " + explanation;
        heading(label, p ? p->name : "", explanation);
        for (int i = 0; i < 5; i++)
            v.box(225 + i * 40, 666, 30, 7, (SDL_GetTicks() / 180) % 5 == unsigned(i) ? mint : blue);
        if (page != Stopping && page != Quitting)
            wide(841, "Cancel", Back);
    }
    if (db.readOnly && notice.empty() && !live)
        notice = "Read only. Existing keys only. Edits are temporary.";
    if (!notice.empty() && page != Failed) {
        v.box(0, 934, 640, 26, black);
        v.text(v.small, 320, 947, notice, rose, 606);
    }
    auto selectedHit = [&](const View::Hit &h) { return h.action == focus; };
    if (!v.hits.empty() && std::none_of(v.hits.begin(), v.hits.end(), selectedHit))
        focus = v.hits.front().action;
    if (page != Playing || tool != Trackpad)
        for (auto &h : v.hits)
            if (selectedHit(h)) {
                v.outline(h);
            }
    dirty = false;
}

void App::keyboard(bool editor) {
    auto &c = input;
    characters.clear();
    auto glyph = [&](int x, int y, int w, int h, string label) {
        int id = Character + int(characters.size());
        characters.push_back(label);
        v.button(x, y, w, h, label, id);
    };
    if (editor && field == Address) {
        for (int j = 0; j < 12; j++) {
            int x = 20 + j % 3 * 158, y = 562 + j / 3 * 67;
            if (j == 11)
                v.button(x, y, 148, 58, "Erase", Erase, blue);
            else
                glyph(x, y, 148, 58, j == 9 ? "." : j == 10 ? "0" : std::to_string(j + 1));
        }
        v.button(494, 562, 126, 126, "Clear", Clear);
        v.button(494, 696, 126, 125, "Back", Back, blue);
    } else {
        int y = editor ? 561 : 555;
        if (!editor && keys == 2) {
            const char *labels[] = {"F1",  "F2",     "F3",   "F4",   "F5",   "F6",   "F7",   "F8",
                                    "F9",  "F10",    "F11",  "F12",  "Esc",  "Caps", "Del",  "Home",
                                    "End", "Insert", "PgUp", "PgDn", "Left", "Up",   "Down", "Right"};
            int codes[] = {112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123,
                           27,  20,  46,  36,  35,  45,  33,  34,  37,  38,  40,  39};
            for (int i = 0; i < 24; i++)
                v.button(20 + i % 6 * 101, y + i / 6 * 53, 95, 47, labels[i], Key + codes[i]);
        } else {
            string letters = keys ? R"sym(!@#$%^&*()[]{}<>\/|?:;'"+=-_,.0123456789)sym"
                                  : "1234567890qwertyuiopasdfghjkl;zxcvbnm,./";
            if (editor && field == Mac)
                letters = "0123456789ABCDEF";
            for (int i = 0; i < int(letters.size()); i++) {
                bool wide = editor && field == Mac;
                int cols = wide ? 4 : 10;
                char ch = letters[i];
                if (editor ? shift : bool(c.mods & MODIFIER_SHIFT))
                    ch = char(std::toupper((unsigned char)ch));
                glyph(20 + i % cols * (wide ? 152 : 61), y + i / cols * 53, wide ? 144 : 55, 47,
                      string(1, ch));
            }
            if (!editor && keys == 1) {
                const char *tr[] = {"ç", "ğ", "ı", "ö", "ş", "ü", "Ç", "Ğ", "İ", "Ö", "Ş", "Ü"};
                for (int j = 0; j < 12; j++)
                    v.button(20 + j * 51, 766, 46, 43, tr[j], TextKey + j, blue);
            }
        }
        if (editor && field == Mac) {
            v.button(20, 776, 296, 52, "Clear", Clear);
            v.button(326, 776, 294, 52, "Erase", Erase);
        } else if (editor) {
            v.button(20, 776, 112, 52, "Shift", Shift, shift ? mint : blue);
            v.button(140, 776, 110, 52, keys ? "ABC" : "#+=", PageKeys);
            v.button(258, 776, 124, 52, "Space", Key + 32);
            v.button(390, 776, 108, 52, "Clear", Clear);
            v.button(506, 776, 114, 52, "Erase", Erase);
        } else {
            auto mod = [&](int x, int bit, string name, int key) {
                v.button(x, 815, 114, 48, name + ((c.latch & bit) ? " *" : ""), key,
                         c.mods & bit ? mint : blue);
            };
            mod(20, 1, "Shift", ModShift);
            mod(142, 2, "Ctrl", ModCtrl);
            mod(264, 4, "Alt", ModAlt);
            v.button(386, 815, 111, 48, "Release", ClearMods);
            v.button(505, 815, 115, 48, keys == 0 ? "#+=" : keys == 1 ? "F keys" : "ABC", PageKeys, sky);
            v.button(20, 873, 100, 57, "Tab", Key + 9);
            v.button(127, 873, 172, 57, "Space", Key + 32);
            v.button(306, 873, 145, 57, "Erase", Key + 8);
            v.button(458, 873, 162, 57, "Enter", Key + 13, mint);
        }
    }
    if (editor && field == Address) {
        v.button(20, 847, 220, 76, "Save", Save, blue);
        v.button(250, 847, 370, 76, "Save and connect", SaveConnect, mint);
    } else if (editor) {
        v.button(20, 847, 129, 76, "Back", Back, blue);
        v.button(159, 847, 155, 76, "Save", Save, sky);
        v.button(324, 847, 296, 76, "Save and connect", SaveConnect, mint);
    }
}

void App::drawTools() {
    using std::to_string;
    if (tool == Disconnect) {
        v.text(v.body, 320, 573, "Disconnect from " + pc()->name + "?");
        v.text(v.label, 320, 633, "The app will keep running on the PC.", muted);
        v.button(24, 729, 288, 88, "Cancel", BackToPad, sky);
        v.button(328, 729, 288, 88, "Disconnect", DisconnectYes, rose);
        return;
    }
    const char *tabs[] = {"Trackpad", "Keyboard", "Tools"};
    for (int i = 0; i < 3; i++)
        v.tab(20 + i * 203, 491, 194, 50, tabs[i], ToolTab + i, tool == i || (tool > Quick && i == Quick));
    if (tool == Keyboard) {
        keyboard(false);
        return;
    }
    if (tool == Trackpad) {
        v.button(touchPad.x, touchPad.y, touchPad.w, touchPad.h, "", DragPad, navy);
        if (current[Absolute]) {
            auto area = pointerArea(video);
            v.box(area.x, area.y, area.w, area.h, blue);
        }
        constexpr int mid = touchPad.x + touchPad.w / 2;
        v.text(v.label, mid, 690,
               input.dragging ? "Dragging" : current[Absolute] ? "Direct pointer" : "Trackpad", ink);
        v.text(v.small, mid, 720,
               input.dragging ? (dragStarted ? "Lift to release" : "Tap Release to stop") : "Hold to drag",
               muted);
        if (current[Compact]) {
            string sound = !media::sound ? "Audio unavailable" : current[Muted] ? "Muted" : "Stereo";
            v.text(v.small, mid, 840,
                   to_string(fps) + " FPS    /    " + dimensions(video) + "    /    " + sound, muted);
        }
        if (current[Absolute]) {
            auto area = pointerArea(video);
            v.box(area.x + input.px * (area.w - 8) / 639, area.y + input.py * (area.h - 8) / 479, 8, 8, mint);
        }
        for (int i = 0; i < 2; ++i) {
            int y = 550 + 108 * i;
            v.button(548, y, 72, 100, "", i ? Down : Up);
            for (int dx = -11; dx <= 11; ++dx)
                v.box(582 + dx, y + 33 + (i ? -1 : 1) * (std::abs(dx) - 6), 4, 4, sky);
            v.text(v.small, 584, y + 65, "Scroll", ink, 66);
        }
        v.button(548, 766, 72, 100, "Esc", Esc);
        v.button(20, 874, 193, 56, "Left click", Left, blue);
        v.button(223, 874, 193, 56, "Right click", Right, blue);
        v.button(426, 874, 194, 56, input.dragging ? "Release" : "Drag lock", Drag,
                 input.dragging ? rose : blue);
    } else if (tool == Zoom) {
        v.button(zoomPad.x, zoomPad.y, zoomPad.w, zoomPad.h, "", DragPad);
        if (!testing)
            media::magnify(v.out, {v.px(zoomPad.x), v.px(zoomPad.y), v.px(zoomPad.w), v.px(zoomPad.h)}, input.px, input.py,
                           input.zoom);
        v.button(20, 853, 166, 75, "Zoom " + to_string(input.zoom) + "x", ZoomLevel);
        v.button(195, 853, 209, 75, input.locked ? "Unlock" : "Lock region", ZoomLock,
                 input.locked ? mint : blue);
        v.button(413, 853, 207, 75, "Trackpad", BackToPad);
    } else if (tool == Quick) {
        settingRow(Volume, current[Volume], 0, 557, 64);
        settingRow(Speed, current[Speed], 0, 631, 64);
        v.button(20, 705, 293, 62, "", Setting + Muted);
        v.left(v.label, 42, 736, "Mute audio", ink, 170);
        v.toggle(230, 736, current[Muted]);
        v.button(323, 705, 297, 62, "Settings", Local, blue);
        v.button(20, 777, 293, 62, "Zoom", ToolTab + Zoom);
        v.button(323, 777, 297, 62, "Statistics", ToolTab + Stats);
        v.button(20, 852, 600, 68, "Disconnect", ToolTab + Disconnect, blue);
    } else {
        const string rows[] = {
            "Video    " + to_string(media::frameWidth) + " x " + to_string(media::frameHeight) +
                "   /   " + to_string(video.fps) + " FPS target",
            "Decoded    " + to_string(decoded) + " FPS     /     Shown    " + to_string(fps) + " FPS",
            "Requested    " + to_string(video.kbps) + " kbps     /     RTT    " + rtt,
            "Decode + scale    " + to_string(media::decodeUs / 1000.0).substr(0, 5) + " ms",
            "Presentation skips    " + to_string(media::skips),
            queues};
        for (int i = 0; i < 6; i++)
            v.text(v.label, 320, 584 + i * 42, rows[i], i == 1 ? mint : ink);
        int x = 28;
        for (auto &sample : history) {
            int height = std::clamp(sample, 0, video.fps) * 60 / video.fps;
            v.box(x, 908 - height, 16, height + 1, height >= 56 ? mint : sky);
            x += 19;
        }
        v.text(v.small, 320, 917, "Displayed FPS   /   last 30 seconds", muted);
    }
}
