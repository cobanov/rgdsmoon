void App::checkNetwork(Uint32 now) {
    using namespace std::chrono;
    if (testing)
        return;
    if (scan.valid() && scan.wait_for(seconds(0)) == std::future_status::ready) {
        auto hosts = scan.get();
        if (page == Discover && !cancelScan) {
            found.assign(hosts.begin(), hosts.end());
            first = 0;
            focus = found.empty() ? Add : Row;
            dirty = true;
        }
    }
    if (probe.valid() && probe.wait_for(seconds(0)) == std::future_status::ready) {
        bool up = probe.get();
        online[probing] = up;
        if (page == WakeWait && pc() && pc()->ip == probing && up) {
            go(Details, Connect);
            notice = "PC responded. Ready to connect.";
        }
        probing.clear();
        dirty = true;
    }
    if (page == WakeWait && SDL_TICKS_PASSED(now, deadline)) {
        go(Details, Wake);
        notice = "No response. Check the PC and network.";
    }
    if (page != Computers && page != Details && page != WakeWait)
        return;
    if (!db.pcs.empty() && !probe.valid() && SDL_TICKS_PASSED(now, nextProbe)) {
        auto &p = page == Computers ? db.pcs[probeCursor++ % db.pcs.size()] : *pc();
        probing = p.ip;
        probe = std::async(std::launch::async, net::reachable, probing);
        nextProbe = now + (page == WakeWait    ? 1500
                           : page == Computers ? std::max(500, 8000 / int(db.pcs.size()))
                                               : 6000);
    }
}
void App::setTool(Tool t) {
    if (t == Zoom) {
        zoomSkips = media::skips;
        slowZoom = 0;
    }
    repeatAction = 0;
    if (!testing)
        input.release();
    tool = t;
    keys = 0;
    focus = t == Disconnect ? BackToPad : ToolTab + std::min(t, Quick);
    notice.clear();
    dirty = true;
    v.hits.clear();
    fingerButton = -1;
}
void App::gameAction(int k) {
    auto &c = input;
    if (k >= ToolTab && k < ToolTab + 6) {
        setTool(Tool(k - ToolTab));
        return;
    }
    if (k == Back || k == BackToPad) {
        setTool(k == Back && tool == Trackpad ? Quick : Trackpad);
        return;
    }
    if (k == DisconnectYes && tool == Disconnect) {
        stopLive();
        home();
        return;
    }
    if (k == Local) {
        if (!testing)
            input.release();
        settings(true);
        return;
    }
    if (k >= Setting && k < Setting + OptionsCount && tool == Quick) {
        chooseSetting(k - Setting);
        return;
    }
    if (k == PageKeys) {
        keys = (keys + 1) % 3;
        c.cancelRepeat();
    }
    if (k == ModShift || k == ModCtrl || k == ModAlt)
        c.modifier(k == ModShift ? 1 : k == ModCtrl ? 2 : 4);
    if (k == ClearMods)
        c.clearMods();
    if (k >= Character && k < Character + int(characters.size())) {
        auto text = characters[k - Character];
        unsigned char ch = text[0];
        if (std::isalnum(ch))
            c.sendKey(std::toupper(ch));
        else {
            LiSendUtf8TextEvent(text.data(), int(text.size()));
            c.clearMods(c.latch);
        }
    }
    if (k >= TextKey && k < TextKey + 12) {
        const char *tr[] = {"ç", "ğ", "ı", "ö", "ş", "ü", "Ç", "Ğ", "İ", "Ö", "Ş", "Ü"};
        string text = tr[k - TextKey];
        LiSendUtf8TextEvent(text.data(), int(text.size()));
        c.clearMods(c.latch);
    }
    if (k >= Key && k <= Key + 255)
        c.sendKey(k - Key);
    if (k == Left || k == Right)
        c.click(k == Left ? BUTTON_LEFT : BUTTON_RIGHT);
    if (k == Up || k == Down)
        LiSendScrollEvent((k == Up ? 3 : -3) * (current[Reverse] ? -1 : 1));
    if (k == Esc)
        c.sendKey(27);
    if (k == Drag)
        c.toggleDrag();
    if (k == ZoomLock)
        c.locked = !c.locked;
    if (k == ZoomLevel)
        c.zoom = c.zoom == 4 ? 2 : c.zoom + 1;
}
void App::action(int k) {
    if (k <= 0 || result >= 0)
        return;
    dirty = true;
    if (page == Picker) {
        if (k == Back) {
            finishPicker(false);
            return;
        }
        if (k == Inherit && pickerFrom == Options && local) {
            picked = -1;
            finishPicker(true);
            return;
        }
        if (k >= Choice && k <= Choice + specs[picking].max) {
            picked = k - Choice;
            finishPicker(true);
            return;
        }
        if (k == Done || k == Slider)
            finishPicker(true);
        return;
    }
    if (page == Playing) {
        gameAction(k);
        return;
    }
    if (page == Quitting || page == Stopping)
        return;
    if (task.valid()) {
        if (k == Back)
            cancel();
        return;
    }
    if (coverTask.valid() &&
        !(page == Library && (k == Quality || k == Favorite || (k >= Section && k < Section + 3) ||
                              k == Previous || k == Next))) {
        if (k == Back || !deferred)
            deferred = k;
        interrupt = true;
        return;
    }
    notice.clear();
    if (page == Confirm) {
        if (dialog == ResetYes && k == ResetYes) {
            values() = defaults(local);
            go(Options, Apply);
            notice = "Defaults selected. Save to keep them.";
            return;
        }
        if (k == Back) {
            go(origin, dialogFocus);
            return;
        }
        if (k == Apply && origin == Options) {
            applySettings();
            return;
        }
        if (k == Save && origin == Editor) {
            go(Editor);
            action(Save);
            return;
        }
        if (k != dialog)
            return;
        if (k == Discard) {
            if (origin == Editor && editing && !sessionUsed)
                go(Details, Edit);
            else if (origin == Editor)
                home();
            else
                returnFromSettings();
            return;
        }
        if (k == VerifyPC) {
            sessionUsed = true;
            begin(Verifying, [candidate = address, path = pinPath(pc()->ip)]() mutable {
                return rgds_verify_move(candidate.data(), path.c_str()) != 0;
            });
            return;
        }
        if (k == ChangePC) {
            go(Editor);
            if (savePC()) {
                if (connectAfterSave)
                    connect();
                else
                    home();
            }
            return;
        }
        if (k == QuitYes) {
            int running = host.server.currentGame;
            begin(Quitting, [this, running] {
                return running && host.check(running) && !interrupt &&
                       (gs_quit_app(&host.server) == GS_OK || host.fail("Quit refused by PC"));
            });
            return;
        }
        if (k == ClearHistory) {
            auto next = db;
            auto *p = next.find(selected);
            for (auto &entry : p->apps)
                entry.second.played = 0;
            p->prune();
            go(Maintenance, ClearHistory);
            if (commit(std::move(next)))
                notice = "Recent apps cleared";
            return;
        }
        if (k == ForgetYes) {
            if (db.forget(selected)) {
                selected = db.selected();
                home();
            } else {
                go(Details);
                notice = "Removal incomplete. Check storage and retry.";
            }
            return;
        }
        if (k == TrustYes) {
            if (db.readOnly || unlink(pinPath(pc()->ip).c_str()) != 0) {
                go(Failed);
                notice = "Cannot reset the local key";
                return;
            }
            home();
            return;
        }
    }
    if (k == Back) {
        if (page == LibraryMenu) {
            go(Library);
            alignLibrary();
            return;
        }
        if (page == Maintenance) {
            go(Details, ManageData);
            return;
        }
        if (page == Computers) {
            result = 0;
            return;
        }
        if (page == Editor && edited()) {
            ask(Discard, "Discard edit?", "Keep your previous computer details?");
            return;
        }
        if (page == Options) {
            if (draft.encode() != db.encode()) {
                auto before = local ? db.find(selected)->overrides : db.global;
                int n = 0;
                string firstChange;
                for (int i = 0; i < OptionsCount; i++)
                    if (before[i] != values()[i]) {
                        if (!n++)
                            firstChange = string(specs[i].label) + "  " + optionValue(i, values()[i]);
                    }
                if (n > 1)
                    firstChange += "  + " + std::to_string(n - 1) + " more";
                ask(Discard, "Unsaved settings", firstChange);
            } else
                returnFromSettings();
            return;
        }
        if (page == Editor && editing && !sessionUsed) {
            go(Details, Edit);
            return;
        }
        if (page == Discover)
            cancelScan = true;
        if (page == WakeWait) {
            go(Details);
            return;
        }
        home();
        return;
    }
    if (page == Failed || page == Countdown) {
        if (k == Review)
            ask(TrustYes, "Reset local key?", "Verify this PC first. The next connection needs a PIN.");
        if (db.readOnly && k == Retry) {
            home();
            return;
        }
        if (k == Retry || k == RetryDisplay) {
            restart = {selected, expected ? expected : -1, 0, quick, keepDisplay || k == RetryDisplay};
            result = 42;
        }
        if (k == Edit)
            edit(selected);
        return;
    }
    if (k == PlayLast && (page == Details || page == Computers) && lastGame() && pinned(pc()->ip)) {
        playIdle = true;
        connect(lastGame());
        return;
    }
    if (page == LibraryMenu) {
        if (k == SessionVideo) {
            pickerFrom = page;
            picking = Resolution;
            picked = quick < 0 ? db.effective(selected)[Resolution] : quick;
            go(Picker, Choice + picked);
            return;
        }
        if (k == Quit && host.server.currentGame) {
            ask(QuitYes, "Quit on PC?", title(host.server.currentGame));
            return;
        }
        if (k == Local || k == Refresh || k == ShowApps) {
            go(Library);
            alignLibrary();
            action(k);
        }
        return;
    }
    if (k == Local || k == Global) {
        settings(k == Local);
        return;
    }
    if (page == Options) {
        if (k >= Category && k < Category + 5) {
            category = k - Category;
            focus = k;
        }
        if (k >= Setting && k < Setting + OptionsCount)
            chooseSetting(k - Setting);
        if (k == Reset)
            ask(ResetYes, local ? "Use global settings?" : "Reset all settings?",
                local ? "Remove this PC’s overrides. Save to confirm."
                      : "PCs and favorites will stay. Save to confirm.");
        if (k == Apply)
            applySettings();
        return;
    }
    if (k == Add) {
        cancelScan = true;
        edit(0);
        return;
    }
    if (k == Scan) {
        if (scan.valid())
            return;
        first = 0;
        found.clear();
        cancelScan = false;
        go(Discover, Back);
        if (!testing)
            scan = std::async(std::launch::async, [this] { return net::discover(cancelScan); });
        return;
    }
    if (page == Computers || page == Discover) {
        if (k == Next || k == Previous) {
            first = std::max(0, first + (k == Previous ? -4 : 4));
            focus = Row;
            if (page == Computers && first < int(db.pcs.size()))
                selected = db.pcs[first].id;
            return;
        }
        if (page == Discover && k >= Row && k < Row + 4 && first + k - Row < int(found.size())) {
            auto entry = found[first + k - Row];
            int id = db.byAddress(entry.first);
            if (id) {
                selected = id;
                go(Details, Connect);
            } else
                edit(0, entry.first, entry.second);
            return;
        }
        bool manage = k >= Manage && k < Manage + 4;
        int j = k - (manage ? Manage : Row);
        if (page == Computers && j >= 0 && j < 4 && first + j < int(db.pcs.size())) {
            selected = db.pcs[first + j].id;
            if (manage)
                go(Details, Connect);
            else
                connect();
            return;
        }
        if (k == Connect && pc())
            connect();
        return;
    }
    if ((page == Details || page == Maintenance) && pc()) {
        if (k == ManageData) {
            go(Maintenance, Back);
            return;
        }
        if (k == Connect)
            connect();
        if (k == Edit)
            edit(selected);
        if (k == Remove)
            ask(ForgetYes, "Forget PC?", "Remove key, favorites, history and covers here.");
        if (k == Preferred) {
            auto next = db;
            next.preferred = next.preferred == selected ? 0 : selected;
            commit(std::move(next));
        }
        if (k == ClearHistory)
            ask(ClearHistory, "Clear recent?", "Favorites and pairing will stay.");
        if (k == ClearCache) {
            if (db.readOnly) {
                notice = "Storage read only";
                return;
            }
            std::error_code ec;
            fs::remove_all(covers::folder(selected), ec);
            notice = ec ? "Cannot clear covers" : "Artwork cache cleared";
        }
        if (k == Wake) {
            Uint32 now = SDL_GetTicks();
            if (wakeAgain && !SDL_TICKS_PASSED(now, wakeAgain)) {
                notice = "Please wait before waking again";
                return;
            }
            if (!net::wake(*pc())) {
                notice = "Wake unavailable on this network";
                return;
            }
            online.erase(pc()->ip);
            wakeAgain = deadline = now + 30000;
            nextProbe = now + 800;
            go(WakeWait, Back);
        }
        return;
    }
    if (page == Editor) {
        if (k == Name || k == Address || k == Mac) {
            field = k;
            keys = 0;
            shift = false;
            focus = Character;
            return;
        }
        auto &s = field == Name ? name : field == Mac ? mac : address;
        if (k == Shift)
            shift = !shift;
        if (k == PageKeys)
            keys = keys ? 0 : 1;
        if (k == Clear)
            s.clear();
        if (k == Erase && !s.empty()) {
            size_t i = s.size() - 1;
            while (i && ((unsigned char)s[i] & 192) == 128)
                --i;
            s.resize(i);
        }
        if (k == Key + 32 && field == Name && name.size() < 32)
            name += " ";
        if (k >= Character && k < Character + int(characters.size()) &&
            s.size() < (field == Name  ? 32u
                        : field == Mac ? 12u
                                       : 15u))
            s += characters[k - Character];
        if (k == Save || k == SaveConnect) {
            if (editing && address != pc()->ip && validAddress(address)) {
                connectAfterSave = k == SaveConnect;
                if (!mac.empty() && !macValid(mac)) {
                    notice = "Wake needs 12 hex digits";
                    return;
                }
                if (db.byAddress(address)) {
                    notice = "This address is already saved";
                    return;
                }
                if (!sessionUsed && !db.readOnly && pinned(pc()->ip) && !pinned(address))
                    ask(VerifyPC, "Verify new address", "Keep history only if the original PC responds.");
                else
                    ask(ChangePC, "New address", "Keep the original and add a separate PC?");
                return;
            }
            if (savePC()) {
                if (k == SaveConnect)
                    connect();
                else if (editing && !sessionUsed)
                    go(Details, Edit);
                else
                    home();
            }
        }
        return;
    }
    if (page == Library) {
        if (k == MenuActions) {
            go(LibraryMenu, Refresh);
            return;
        }
        if (k == Quality) {
            quick = ((quick < 0 ? db.effective(selected)[Resolution] : quick) + 1) % 4;
            return;
        }
        if (k == Refresh) {
            prefetched = coverId = 0;
            cover = {};
            requestList(true);
            return;
        }
        if (k == Quit && host.server.currentGame)
            ask(QuitYes, "Quit on PC?", title(host.server.currentGame) + " will close. Save first.");
        if (k == ShowApps && host.server.currentGame) {
            selectGame(host.server.currentGame);
            play();
            return;
        }
        if (k == Play) {
            if (host.server.currentGame && game != host.server.currentGame) {
                go(LibraryMenu, ShowApps);
                return;
            }
            play();
            return;
        }
        if (k == Favorite) {
            favorite();
            return;
        }
        if (k >= Section && k < Section + 3) {
            filter = k - Section;
            offset = 0;
            selectGame(0);
            alignLibrary();
            return;
        }
        auto rows = listing();
        if (k == Previous || k == Next) {
            offset = std::max(0, offset + (k == Next ? 3 : -3));
            if (offset < int(rows.size()))
                selectGame(rows[offset].id);
            focus = PickApp;
            return;
        }
        if (k >= PickApp && k < PickApp + 3 && offset + k - PickApp < int(rows.size())) {
            int id = rows[offset + k - PickApp].id;
            if (game == id)
                action(Play);
            else {
                selectGame(id);
                focus = k;
            }
        }
    }
}

void App::navigate(int dx, int dy) {
    if (v.hits.empty())
        return;
    if (page == Picker && focus == Slider && dx) {
        if (picked < 0)
            picked = draft.global[picking];
        picked = std::clamp(picked + dx, 0, specs[picking].max);
        dirty = true;
        return;
    }
    if (page == Options && dx && focus >= Setting && focus < Setting + OptionsCount) {
        int key = focus - Setting;
        int value = values()[key];
        if (value < 0 && dx > 0)
            value = draft.global[key];
        else
            value += dx;
        setValue(key, std::clamp(value, local ? -1 : 0, specs[key].max));
        dirty = true;
        return;
    }
    auto from = v.hits.front();
    for (auto &b : v.hits)
        if (b.action == focus)
            from = b;
    int best = 10000000, action = focus;
    for (auto &to : v.hits) {
        int x = to.x + to.w / 2 - from.x - from.w / 2, y = to.y + to.h / 2 - from.y - from.h / 2;
        int advance = x * dx + y * dy, side = std::abs(x * dy - y * dx);
        if (advance <= 0)
            continue;
        // A full-width row below a narrow tab is a closer destination than
        // a distant button whose center happens to line up with that tab.
        int halfSpan = dx ? (from.h + to.h) / 2 : (from.w + to.w) / 2;
        int gap = std::max(0, side - halfSpan);
        int score = advance * 8 + gap * 20 + side;
        // Prefer another control on the same line to a diagonal jump.
        if (dx && side >= halfSpan)
            score += 10000;
        if (dy && to.y < from.y + from.h && from.y < to.y + to.h)
            continue;
        if (page == Options && dy < 0 && focus >= Setting && focus < Setting + OptionsCount &&
            to.action >= Category && to.action < Category + 5 && to.action != Category + category)
            continue;
        if (page == Library && dy < 0 && focus >= PickApp && focus < PickApp + 3 && to.action >= Section &&
            to.action < Section + 3 && to.action != Section + filter)
            continue;
        if (score < best) {
            best = score;
            action = to.action;
        }
    }
    focus = action;
    dirty = true;
    if (page == Computers) {
        int j = focus >= Manage ? focus - Manage : focus - Row;
        if (j >= 0 && j < 4 && first + j < int(db.pcs.size()))
            selected = db.pcs[first + j].id;
    }
    if (page == Library && focus >= PickApp && focus < PickApp + 3) {
        auto rows = listing();
        int idx = offset + focus - PickApp;
        if (idx < int(rows.size()))
            selectGame(rows[idx].id);
    }
}
inline bool repeats(int k) {
    return k == App::Erase || k == App::Key + 8 || k == App::Key + 46 ||
           (k >= App::Key + 33 && k <= App::Key + 40);
}
void App::controller(const SDL_Event &e) {
    auto &c = input;
    bool gameplay = page == Playing && tool == Trackpad;
    if (e.type == SDL_CONTROLLERAXISMOTION) {
        if (gameplay)
            c.axis(e.caxis.axis, e.caxis.value, current);
        else if (live && e.caxis.axis < 6 && std::abs(e.caxis.value) > 4096)
            c.neutral |= 1 << e.caxis.axis;
        return;
    }
    int b = e.cbutton.button;
    bool down = e.type == SDL_CONTROLLERBUTTONDOWN;
    if (b >= 31)
        return;
    if (gameplay) {
        if (b == SDL_CONTROLLER_BUTTON_GUIDE && down) {
            setTool(Quick);
            return;
        }
        if (b != SDL_CONTROLLER_BUTTON_GUIDE)
            c.button(b, down, current, SDL_GetTicks());
        return;
    }
    if (!down) {
        c.held &= ~(1u << b);
        c.blocked &= ~(1u << b);
        if (c.repeatButton == b) {
            repeatAction = 0;
            c.cancelRepeat();
        }
        return;
    }
    if (live) {
        if (c.blocked & (1u << b))
            return;
        c.held |= 1u << b;
    }
    if (b == SDL_CONTROLLER_BUTTON_A) {
        action(Back);
        return;
    }
    if ((page == Library || page == Computers || page == Discover) &&
        (b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER || b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) {
        int target = b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER ? Previous : Next;
        if (std::any_of(v.hits.begin(), v.hits.end(), [target](const auto &h) { return h.action == target; }))
            action(target);
        return;
    }
    if (b == SDL_CONTROLLER_BUTTON_Y && page == Library) {
        action(Quality);
        return;
    }
    if (b == SDL_CONTROLLER_BUTTON_X && page == Library) {
        action(Favorite);
        return;
    }
    if (b == SDL_CONTROLLER_BUTTON_X && page == Computers) {
        action(Add);
        return;
    }
    if (b == SDL_CONTROLLER_BUTTON_Y && page == Computers) {
        action(Global);
        return;
    }
    if (b == SDL_CONTROLLER_BUTTON_START && page == Library) {
        action(Play);
        return;
    }
    if (b == SDL_CONTROLLER_BUTTON_START && page == Computers && pc()) {
        action(Connect);
        return;
    }
    if (b == SDL_CONTROLLER_BUTTON_START && page == Editor) {
        action(Save);
        return;
    }
    if (b == SDL_CONTROLLER_BUTTON_START && page == Options) {
        action(Apply);
        return;
    }
    if (b == SDL_CONTROLLER_BUTTON_B || b == SDL_CONTROLLER_BUTTON_START) {
        int k = focus;
        action(k);
        if (repeats(k) && !c.mods) {
            c.repeatButton = b;
            repeatAction = k;
            repeatDue = SDL_GetTicks() + 440;
        }
        return;
    }
    if (b >= 11 && b <= 14)
        navigate((b == 14) - (b == 13), (b == 12) - (b == 11));
}
void App::touch(int type, int x, int y, SDL_FingerID id) {
    auto &c = input;
    if (page == Picker && rangeField(picking)) {
        if (type == SDL_FINGERDOWN && v.hit(x, y) == Slider && sliderFinger == -1)
            sliderFinger = id;
        if (sliderFinger != -1) {
            if (sliderFinger != id)
                return;
            if (type == SDL_FINGERUP) {
                sliderFinger = -1;
                return;
            }
            picked = (std::clamp(x - 60, 0, 520) * specs[picking].max + 260) / 520;
            focus = Slider;
            dirty = true;
            return;
        }
    }
    if (type == SDL_FINGERDOWN) {
        int k = v.hit(x, y);
        if (k < 0 || c.finger != -1)
            return;
        if (page == Library && k >= PickApp && k < PickApp + 3) {
            auto rows = listing();
            int i = offset + k - PickApp;
            if (i < int(rows.size())) {
                focus = k;
                selectGame(rows[i].id);
            }
            return;
        }
        if (page == Playing && k == DragPad) {
            c.finger = id;
            c.mx = x;
            c.my = y;
            c.distance = 0;
            c.downAt = SDL_GetTicks();
            dragStarted = false;
            if (tool == Trackpad && current[Absolute]) {
                auto area = pointerArea(video);
                SDL_Point pos{x, y};
                if (!SDL_PointInRect(&pos, &area)) {
                    c.finger = -1;
                    return;
                }
                c.motion(x - area.x + 20, y - area.y + 568, area.w, area.h, true, current[Speed], true);
                c.mx = x;
                c.my = y;
                c.distance = 0;
                dirty = true;
            }
        } else {
            focus = k;
            action(k);
            if (repeats(k) && !c.mods) {
                fingerButton = id;
                repeatAction = k;
                repeatDue = SDL_GetTicks() + 440;
            }
        }
    } else if (type == SDL_FINGERUP) {
        if (id == fingerButton) {
            repeatAction = 0;
            fingerButton = -1;
        }
        if (id != c.finger || c.finger == -1)
            return;
        if (dragStarted && c.dragging)
            c.toggleDrag();
        else if (tool == Trackpad && current[Tap] && c.distance < 8 && SDL_GetTicks() - c.downAt < 300)
            c.click(BUTTON_LEFT);
        c.finger = -1;
        dirty = true;
    } else if (page == Playing && c.finger != -1 && id == c.finger) {
        if (tool == Zoom && c.locked)
            return;
        bool absolute = current[Absolute] || tool == Zoom;
        if (absolute && tool == Trackpad) {
            auto area = pointerArea(video);
            int distance = c.distance + std::abs(x - c.mx) + std::abs(y - c.my);
            c.motion(x - area.x + 20, y - area.y + 568, area.w, area.h, true, current[Speed], true);
            c.mx = x;
            c.my = y;
            c.distance = distance;
            dirty = true;
        } else
            c.motion(x, y, tool == Zoom ? 600 : 468, tool == Zoom ? 272 : 256, absolute, current[Speed],
                     tool == Trackpad);
    }
}
void App::update() {
    Uint32 now = SDL_GetTicks();
    checkNetwork(now);
    libraryCover(now);
    if (task.valid() && task.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
        finishJob();
    if (result >= 0)
        return;
    if (page == Countdown && SDL_TICKS_PASSED(now, deadline)) {
        restart = {selected, expected, tries + 1, quick, keepDisplay};
        result = 42;
        return;
    }
    if ((task.valid() || page == WakeWait || page == Countdown || page == Discover) &&
        now / 200 != animation) {
        animation = now / 200;
        dirty = true;
    }
    if (repeatAction && SDL_TICKS_PASSED(now, repeatDue)) {
        repeatDue = now + 85;
        action(repeatAction);
    }
    if (!live)
        return;
    if (media::ended) {
        stopLive();
        expected = game;
        fail("Stream interrupted", true);
        return;
    }
    if (page == Playing && tool == Trackpad) {
        if (input.shortcut(current, now))
            setTool(Quick);
        if (input.finger != -1 && !input.dragging && input.distance < 8 && now - input.downAt >= 450) {
            input.toggleDrag();
            dragStarted = true;
            dirty = true;
        }
    }
    if (tool == Zoom && !input.locked && SDL_TICKS_PASSED(now, zoomAt)) {
        zoomAt = now + 100;
        dirty = true;
    }
    if (now - meter >= 1000) {
        if (tool == Zoom && page == Playing) {
            int skips = media::skips;
            slowZoom = skips - zoomSkips >= 3 ? slowZoom + 1 : 0;
            zoomSkips = skips;
            if (slowZoom >= 2) {
                setTool(Quick);
                notice = "Zoom paused after repeated frame skips.";
            }
        }
        int total = media::frames;
        fps = shown * 1000 / (now - meter);
        decoded = (total - lastDecoded) * 1000 / (now - meter);
        lastDecoded = total;
        shown = 0;
        meter = now;
        history.push_back(fps);
        if (history.size() > 30)
            history.pop_front();
        uint32_t ms = 0, dev = 0;
        rtt = LiGetEstimatedRttInfo(&ms, &dev) ? std::to_string(ms) + " ms" : "--";
        queues = "Queue    " + std::to_string(LiGetPendingVideoFrames()) + " video frames    /    " +
                 std::to_string(LiGetPendingAudioDuration()) + " ms audio";
        dirty = true;
    }
}
