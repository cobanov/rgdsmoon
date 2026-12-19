inline std::vector<int> fieldsFor(int tab, bool local) {
    if (tab == 0)
        return {Resolution, Bitrate, MatchPC};
    if (tab == 1)
        return {Volume, Muted, HostSound};
    if (tab == 2)
        return {Speed, Tap, Reverse, Absolute, SwapAB, SwapXY, SwapShoulders, InvertY, Deadzone, Chord};
    return local ? std::vector<int>{Compact, Reconnect} : std::vector<int>{Compact, Remember, Reconnect};
}

void App::render() {
    using std::to_string;
    v.lower();
    if (!live && page != Playing)
        v.header();
    auto heading = [&](const string &t, const string &a = "", const string &b = "") {
        if (live)
            return;
        v.box(0, 257, 640, 223, black);
        v.text(v.title, 320, 302, t, ink, 596);
        v.text(v.body, 320, 369, a, sky, 590);
        v.text(v.label, 320, 416, b, muted, 592);
    };
    auto bar = [&](string title, int back = Back) {
        v.button(20, 498, 114, 52, page == Computers ? "Exit" : "Back", back, blue);
        v.text(v.body, 320, 524, title, ink, 348);
    };
    auto wide = [&](int y, string label, int key, Color color = navy) {
        v.button(24, y, 592, 56, label, key, color);
    };
    auto badges = [&](Computer &p) {
        string status = online.count(p.ip) ? online.at(p.ip) ? "Online" : "Unreachable"
                        : probing == p.ip  ? "Checking"
                                           : "Unknown";
        return status + "   /   " + (pinned(p.ip) ? "Saved key" : "Unpaired");
    };
    auto *p = pc();
    if (page == Computers) {
        if (p) {
            string recent = "Connect to choose an app";
            int64_t latest = 0;
            for (auto &[id, it] : p->apps)
                if (it.played > latest) {
                    latest = it.played;
                    recent = "Last played    " + it.title;
                }
            if (p->success) {
                std::time_t stamp = p->success;
                char when[40]{};
                if (auto t = std::localtime(&stamp))
                    std::strftime(when, sizeof when, "%d %b %H:%M", t);
                recent = string(when) + "   " + recent;
            }
            heading(p->name, badges(*p), recent);
            v.text(v.small, 320, 221, "MOONLIGHT    /    " + dimensions(profile()) + "    /    30 FPS", ink);
        } else
            heading("Moonlight", "Add a computer", "Scan the local network or enter an IPv4 address");
        bar("Computers");
        v.button(506, 498, 114, 52, "Settings", Global, blue);
        for (int j = 0; j < 4 && first + j < int(db.pcs.size()); j++) {
            auto &row = db.pcs[first + j];
            int y = 564 + j * 66;
            bool on = row.id == selected;
            v.button(20, y, 390, 50, "", Row + j, on ? sky : navy);
            v.text(v.label, 215, y + 19, (row.id == db.preferred ? "*  " : "") + row.name, on ? black : ink,
                   368);
            v.text(v.small, 215, y + 42, badges(row), on ? blue : muted, 375);
            v.button(418, y, 115, 59, "Connect", Connect + 2000 + j, on ? mint : blue);
            v.button(541, y, 79, 59, "Edit", MenuActions + 2100 + j, blue);
        }
        if (!p) {
            v.text(v.body, 320, 649, "Your computers will appear here");
            v.text(v.label, 320, 697, "Pair once to reconnect from this screen.", muted);
        }
        v.button(20, 843, 140, 76, "+ Add PC", Add, sky);
        v.button(169, 843, 143, 76, "Discover", Scan, blue);
        if (first)
            v.button(321, 843, 142, 76, "Previous", Previous);
        else if (p && lastGame() && pinned(p->ip))
            v.button(321, 843, 142, 76, "Play last", PlayLast, mint);
        if (first + 4 < int(db.pcs.size()))
            v.button(472, 843, 148, 76, "Next", Next);
    } else if (page == Details && p) {
        heading(p->name, p->ip, badges(*p));
        bar("Computer");
        if (lastGame() && pinned(p->ip)) {
            v.button(24, 563, 180, 56, "Connect", Connect, sky);
            v.button(212, 563, 404, 56, "Play " + title(lastGame()), PlayLast, mint);
        } else
            wide(563, "Connect", Connect, sky);
        wide(626, "Name, address and Wake settings", Edit);
        wide(689, "This PC settings", Local);
        wide(752, db.preferred == selected ? "Clear preferred PC" : "Set as preferred PC", Preferred);
        v.button(24, 816, 186, 57, "Clear recent", ClearHistory);
        v.button(220, 816, 190, 57, "Clear covers", ClearCache);
        v.button(420, 816, 196, 57, "Forget PC", Remove, rose);
        if (!p->mac.empty())
            wide(881, "Wake computer", Wake, blue);
    } else if (page == Editor) {
        heading(editing ? "Edit computer" : "Add computer",
                field == Name  ? name
                : field == Mac ? mac
                               : address,
                field == Name                    ? "Name is optional"
                : field == Mac                   ? "Optional Wake MAC  /  12 hex digits"
                : editing && pc()->ip != address ? "Verify the new address before moving this PC"
                                                 : "Enter the Sunshine PC address");
        v.button(20, 495, 194, 52, "Name", Name, field == Name ? sky : blue);
        v.button(223, 495, 194, 52, "Address", Address, field == Address ? sky : blue);
        v.button(426, 495, 194, 52, "Wake MAC", Mac, field == Mac ? sky : blue);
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
        auto effective = draft.effective(local ? selected : 0);
        auto vid = videoProfile(effective, v.w, panelH());
        string sub = category == 0 ? dimensions(vid) + "   /   30 FPS   /   " + to_string(vid.kbps) + " kbps"
                     : category == 1 ? "Volume and mute apply during play"
                     : category == 2 ? "Restore defaults to reset controls"
                                     : "Changes survive a restart";
        heading(local ? "This PC" : "Settings", sub,
                category == 0 ? (vid.matchDisplay ? "Requests a matching Sunshine display on next launch"
                                                  : "The PC keeps its display mode")
                : local       ? "This PC  /  Global default"
                              : "Overrides on saved PCs take precedence");
        const char *names[] = {"Video", "Audio", "Input", "General"};
        for (int i = 0; i < 4; i++)
            v.button(20 + 152 * i, 495, 144, 50, names[i], Category + i, category == i ? sky : blue);
        auto fields = fieldsFor(category, local);
        for (int j = 0; j < 4 && settingPage * 4 + j < int(fields.size()); j++) {
            int k = fields[settingPage * 4 + j], y = 556 + j * 64;
            v.button(20, y, 60, 56, "-", Minus + k);
            v.button(88, y, 464, 56, "", Plus + k, navy);
            v.text(v.label, 229, y + 28, specs[k].label, ink, 273);
            string val = optionValue(k, effective[k]);
            if (local) {
                if (values()[k] < 0)
                    val = "Default  " + val;
                else
                    val += "  /  " + optionValue(k, draft.global[k]);
            }
            v.text(v.small, 451, y + 28, val, values()[k] < 0 ? muted : mint, 182);
            v.button(560, y, 60, 56, "+", Plus + k + 3000);
        }
        v.button(20, 822, 126, 72, "Back", Back, blue);
        v.button(154, 822, 132, 72, "Reset", Reset);
        if (fields.size() > 4)
            v.button(294, 822, 142, 72, "More  " + to_string(settingPage + 1) + "/3", Next);
        v.button(444, 822, 176, 72, "Apply", Apply, mint);
        v.text(v.small, 320, 923,
               live ? "Saved for the next connection" : "Left / Right to adjust     •     Apply to save",
               muted);
    } else if (page == Library) {
        auto list = listing();
        string appName = game          ? title(game)
                         : filter == 1 ? "No favorites"
                         : filter == 2 ? "No recent apps"
                                       : "No apps configured";
        if (!cover.pixels.empty()) {
            v.box(0, 0, 640, 256, black);
            cover.draw(v.out, {v.px(20), v.px(8), v.px(600), v.px(240)});
        }
        heading(appName,
                host.server.currentGame ? "Running   /   " + title(host.server.currentGame) : p->name,
                string("Verified   /   ") + dimensions(profile()) + "   /   " + to_string(profile().kbps) +
                    " kbps" + (quick >= 0 ? "   /   Session only" : ""));
        v.button(20, 493, 123, 50, "PCs", Back, blue);
        v.button(150, 493, 126, 50, "Refresh", Refresh);
        v.button(283, 493, 130, 50, "Settings", Local);
        v.button(420, 493, 200, 50, dimensions(profile()), Quality, sky);
        const char *tabs[] = {"All", "Favorites", "Recent"};
        for (int i = 0; i < 3; i++)
            v.button(20 + i * 203, 551, 194, 46, tabs[i], Section + i, filter == i ? mint : blue);
        for (int i = 0; i < 3 && offset + i < int(list.size()); i++) {
            auto &g = list[offset + i];
            bool on = game == g.id;
            bool star = p->apps.count(g.id) && p->apps.at(g.id).star;
            string tag = !host.idsInList(g.id)             ? "Unavailable   /   "
                         : host.server.currentGame == g.id ? "Resume   /   "
                                                           : "";
            v.button(20, 607 + i * 63, 600, 56, (star ? "*  " : "") + tag + g.name, PickApp + i,
                     on ? sky : navy);
        }
        if (list.empty())
            v.text(v.label, 320, 700,
                   filter ? "Choose an app in All" : "Refresh after adding an app in Sunshine", muted);
        if (offset)
            v.button(20, 804, 94, 52, "Prev", Previous);
        if (offset + 3 < int(list.size()))
            v.button(122, 804, 94, 52, "Next", Next);
        if (game) {
            bool starred = p->apps.count(game) && p->apps.at(game).star;
            v.button(224, 804, 173, 52, starred ? "Unfavorite" : "Favorite", Favorite);
            v.button(405, 804, 215, 52, game == host.server.currentGame ? "Resume" : "Play", Play, mint);
        }
        if (host.server.currentGame) {
            v.button(20, 869, 284, 58, "Resume session", ShowApps, blue);
            v.button(315, 869, 305, 58, "Quit app on PC", Quit, navy);
        } else
            v.text(v.small, 320, 902, "X  Favorite     /     Y  Quality     /     Start  Play", muted);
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
        wide(602, "Cancel", Back, sky);
        wide(676,
             dialog == QuitYes        ? "Quit app on PC"
             : dialog == ForgetYes    ? "Forget locally"
             : dialog == TrustYes     ? "Reset local trust"
             : dialog == ClearHistory ? "Clear recent"
             : dialog == VerifyPC     ? "Check identity"
             : dialog == ChangePC     ? "Save as new PC"
                                      : "Discard changes",
             dialog, rose);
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
        v.box(0, 939, 640, 21, black);
        v.text(v.small, 320, 949, notice, rose, 606);
    }
    auto selectedHit = [&](const View::Hit &h) { return h.action == focus; };
    if (!v.hits.empty() && std::none_of(v.hits.begin(), v.hits.end(), selectedHit))
        focus = v.hits.front().action;
    if (page != Playing || tool != Trackpad)
        for (auto &h : v.hits)
            if (selectedHit(h)) {
                v.box(h.x + 6, h.y + h.h - 5, h.w - 12, 3, 0xffd073);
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
            int x = 20 + j % 3 * 141, y = 568 + j / 3 * 64;
            if (j == 11)
                v.button(x, y, 133, 56, "Erase", Erase, blue);
            else
                glyph(x, y, 133, 56, j == 9 ? "." : j == 10 ? "0" : std::to_string(j + 1));
        }
        v.button(449, 568, 171, 78, "Clear", Clear);
        v.button(449, 656, 171, 78, "Name", Name);
        v.button(449, 744, 171, 70, "Wake MAC", Mac);
    } else {
        int y = editor ? 561 : 555;
        if (!editor && keys == 2) {
            const char *labels[] = {"F1",  "F2",     "F3",   "F4",   "F5",   "F6",  "F7",   "F8",
                                    "F9",  "F10",    "F11",  "F12",  "Esc",  "Tab", "Del",  "Home",
                                    "End", "Insert", "PgUp", "PgDn", "Left", "Up",  "Down", "Right"};
            int codes[] = {112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123,
                           27,  9,   46,  36,  35,  45,  33,  34,  37,  38,  40,  39};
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
        if (editor) {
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
    if (editor) {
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
    const char *tabs[] = {"Pad", "Keys", "Settings", "Zoom", "Stats", "Exit"};
    for (int i = 0; i < 6; i++)
        v.button(20 + i * 101, 492, 95, 51, tabs[i], ToolTab + i, tool == i ? sky : blue);
    if (tool == Keyboard) {
        keyboard(false);
        return;
    }
    if (tool == Trackpad) {
        if (current[Compact]) {
            string sound = !media::sound ? "Audio unavailable" : current[Muted] ? "Muted" : "Stereo";
            v.text(v.small, 320, 557,
                   to_string(fps) + " FPS    /    " + dimensions(video) + "    /    " + sound, muted);
        }
        v.button(20, 568, 468, 256, "", DragPad, navy);
        if (current[Absolute]) {
            auto area = pointerArea(video);
            v.box(area.x, area.y, area.w, area.h, blue);
            v.box(area.x + input.px * (area.w - 8) / 639, area.y + input.py * (area.h - 8) / 479, 8, 8, mint);
        }
        v.text(v.label, 254, 684,
               input.dragging      ? "Dragging"
               : current[Absolute] ? "Direct pointer"
                                   : "Trackpad",
               muted);
        v.text(v.small, 254, 721, "Hold to drag", muted);
        v.button(496, 568, 124, 80, "Scroll +", Up);
        v.button(496, 656, 124, 80, "Scroll -", Down);
        v.button(496, 744, 124, 80, "Esc", Esc);
        v.button(20, 836, 193, 88, "Left click", Left, blue);
        v.button(223, 836, 193, 88, "Right click", Right, blue);
        v.button(426, 836, 194, 88, input.dragging ? "Release" : "Drag lock", Drag,
                 input.dragging ? rose : blue);
    } else if (tool == Zoom) {
        v.button(20, 568, 600, 272, "", DragPad);
        if (!testing)
            media::magnify(v.out, {v.px(20), v.px(568), v.px(600), v.px(272)}, input.px, input.py,
                           input.zoom);
        v.button(20, 853, 166, 75, "Zoom " + to_string(input.zoom) + "x", ZoomLevel);
        v.button(195, 853, 209, 75, input.locked ? "Unlock" : "Lock region", ZoomLock,
                 input.locked ? mint : blue);
        v.button(413, 853, 207, 75, "Trackpad", BackToPad);
    } else if (tool == Quick) {
        int y = 565;
        for (int i : {Volume, Muted, Speed, Reverse, Compact}) {
            v.button(20, y, 90, 50, "-", Minus + i);
            v.text(v.label, 320, y + 25, string(specs[i].label) + "   /   " + optionValue(i, current[i]));
            v.button(530, y, 90, 50, "+", Plus + i);
            y += 55;
        }
        v.text(v.small, 320, 855, "Saved for this PC. Video changes need a new connection.", muted);
        v.button(20, 879, 600, 54, "Next connection settings", Local, blue);
    } else {
        const string rows[] = {
            "Video    " + to_string(media::frameWidth) + " x " + to_string(media::frameHeight) +
                "   /   30 FPS target",
            "Decoded    " + to_string(decoded) + " FPS     /     Shown    " + to_string(fps) + " FPS",
            "Requested    " + to_string(video.kbps) + " kbps     /     RTT    " + rtt,
            "Decode + scale    " + to_string(media::decodeUs / 1000.0).substr(0, 5) + " ms",
            "Presentation skips    " + to_string(media::skips),
            queues};
        for (int i = 0; i < 6; i++)
            v.text(v.label, 320, 584 + i * 42, rows[i], i == 1 ? mint : ink);
        int x = 28;
        for (auto &sample : history) {
            int value = std::clamp(sample, 0, 30);
            v.box(x, 908 - 2 * value, 16, 2 * value + 1, value >= 28 ? mint : sky);
            x += 19;
        }
        v.text(v.small, 320, 927, "Displayed FPS   /   last 30 seconds", muted);
    }
}
