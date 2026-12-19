static int screenFailure(int line) {
    fprintf(stderr, "Screen check failed on line %d\n", line);
    return 1;
}
static int screenTest(const char *font) {
    for (int width : {640, 1024}) {
        SDL_Surface *s =
            SDL_CreateRGBSurfaceWithFormat(0, width, width * 3 / 2, 32, SDL_PIXELFORMAT_ARGB8888);
        if (!s)
            return screenFailure(__LINE__);
        {
            View v(s, font);
            if (!v.small || !v.body || !v.night || !v.label || !v.title || !v.code)
                return screenFailure(__LINE__);
            App a(v, true);
            v.audit = true;
            auto press = [&](int key) {
                SDL_Event e{};
                e.type = SDL_CONTROLLERBUTTONDOWN;
                e.cbutton.button = key;
                a.controller(e);
                e.type = SDL_CONTROLLERBUTTONUP;
                a.controller(e);
            };
            auto snap = [&](string name, bool save = true) {
                a.render();
                auto problem = [&](const char *problem, int x, int y) {
                    fprintf(stderr, "%s on %s at %d, %d (%d px)\n", problem, name.c_str(), x, y, width);
                    return false;
                };
                for (auto &r : v.labels) {
                    if (r.x < 0 || r.y < 0 || r.x + r.w > width || r.y + r.h > s->h ||
                        (r.y < s->h / 2 && r.y + r.h > s->h / 2))
                        return problem("Text out of panel", r.x, r.y);
                    for (auto &other : v.labels)
                        if (&r != &other && SDL_HasIntersection(&r, &other))
                            return problem("Overlapping labels", r.x, r.y);
                    for (auto &b : v.hits) {
                        SDL_Rect zone{v.px(b.x), v.px(b.y), v.px(b.x + b.w) - v.px(b.x),
                                      v.px(b.y + b.h) - v.px(b.y)};
                        if (SDL_HasIntersection(&r, &zone) &&
                            (r.x < zone.x || r.y < zone.y || r.x + r.w > zone.x + zone.w ||
                             r.y + r.h > zone.y + zone.h))
                            return problem("Text crosses button", r.x, r.y);
                    }
                }
                for (auto &h : v.hits) {
                    SDL_Rect current{h.x, h.y, h.w, h.h};
                    for (auto &b : v.hits) {
                        SDL_Rect other{b.x, b.y, b.w, b.h};
                        if (&b != &h && (SDL_HasIntersection(&current, &other) || b.action == h.action))
                            return problem("Overlapping or duplicate buttons", b.x, b.y);
                    }
                    if (h.x < 0 || h.x + h.w > 640 || h.y < 480 || h.y + h.h > 960 ||
                        v.hit(h.x + h.w / 2, h.y + h.h / 2) != h.action || v.hit(h.x, h.y) != h.action ||
                        v.hit(h.x + h.w - 1, h.y + h.h - 1) != h.action) {
                        fprintf(stderr, "Broken target on %s (%d)\n", name.c_str(), h.action);
                        return false;
                    }
                }
                if (v.shortened && name != "one-app" && name != "long-pc")
                    return problem("Unexpected ellipsis", v.shortened, width);
                // Walk the same directional graph used by the physical pad.
                if (!v.hits.empty() && !(a.page == App::Playing && a.tool == App::Trackpad)) {
                    int initial = a.focus, pc = a.selected, app = a.game, current = a.picked;
                    std::set<int> seen{initial};
                    std::vector<int> todo{initial};
                    while (!todo.empty()) {
                        int id = todo.back();
                        todo.pop_back();
                        for (auto d :
                             {SDL_Point{1, 0}, SDL_Point{-1, 0}, SDL_Point{0, 1}, SDL_Point{0, -1}}) {
                            if (a.page == App::Options && id >= App::Setting &&
                                id < App::Setting + OptionsCount && d.x)
                                continue;
                            a.focus = id;
                            a.navigate(d.x, d.y);
                            if (seen.insert(a.focus).second)
                                todo.push_back(a.focus);
                        }
                    }
                    a.focus = initial;
                    a.selected = pc;
                    a.game = app;
                    a.picked = current;
                    for (auto &h : v.hits)
                        if (!seen.count(h.action))
                            return problem("D-pad unreachable", h.x, h.y);
                }
                return !save || !SDL_SaveBMP(s, (name + "-" + std::to_string(width) + ".bmp").c_str());
            };
            if (!snap("empty") || a.focus != App::Add)
                return screenFailure(__LINE__);
            a.action(App::Scan);
            if (!snap("discovery"))
                return screenFailure(__LINE__);
            a.action(App::Back);
            a.action(App::Add);
            if (!snap("address"))
                return screenFailure(__LINE__);
            a.address = "999.0.0.1";
            a.action(App::Save);
            if (a.notice.empty())
                return screenFailure(__LINE__);
            a.address = "192.0.2.1";
            a.name = "Studio";
            a.action(App::Save);
            a.db.add("192.0.2.2", "Living room");
            a.online["192.0.2.1"] = true;
            if (a.page != App::Computers || !snap("computers"))
                return screenFailure(__LINE__);
            auto base = a.db;
            a.db.find(a.selected)->name = "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW";
            for (int i = 3; i <= 6; i++)
                a.db.add("192.0.2." + std::to_string(i), "Computer");
            if (!snap("long-pc"))
                return screenFailure(__LINE__);
            press(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
            if (a.first != 4 || !snap("page-two"))
                return screenFailure(__LINE__);
            press(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
            a.db = base;
            a.home();
            a.render();
            press(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
            press(SDL_CONTROLLER_BUTTON_B);
            if (a.page != App::Details)
                return screenFailure(__LINE__);
            a.go(App::Details, App::Connect);
            if (!snap("details"))
                return screenFailure(__LINE__);
            a.action(App::Edit);
            a.action(App::Name);
            if (!snap("rename"))
                return screenFailure(__LINE__);
            a.action(App::Mac);
            if (!snap("wake-address"))
                return screenFailure(__LINE__);
            a.action(App::Back);
            a.fail("Sunshine key changed", true);
            if (a.page != App::Failed || !snap("identity"))
                return screenFailure(__LINE__);
            a.action(App::Review);
            a.action(App::Back);
            if (a.page != App::Failed)
                return screenFailure(__LINE__);
            a.home();
            a.action(App::Global);
            a.render();
            press(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
            if (a.focus != App::Setting + Resolution)
                return screenFailure(__LINE__);
            press(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
            press(SDL_CONTROLLER_BUTTON_B);
            if (a.page != App::Picker || a.picking != Bitrate)
                return screenFailure(__LINE__);
            if (!snap("bitrate"))
                return screenFailure(__LINE__);
            a.touch(SDL_FINGERDOWN, 60, 690, 8);
            a.touch(SDL_FINGERMOTION, 320, 698, 8);
            if (a.picked != 10)
                return screenFailure(__LINE__);
            a.touch(SDL_FINGERMOTION, 638, 698, 8);
            a.touch(SDL_FINGERUP, 638, 698, 8);
            if (a.picked != 20 || !snap("slider"))
                return screenFailure(__LINE__);
            a.action(App::Back);
            if (a.values()[Bitrate] != 0)
                return screenFailure(__LINE__);
            a.render();
            press(SDL_CONTROLLER_BUTTON_B);
            if (a.page != App::Picker)
                return screenFailure(__LINE__);
            a.render();
            press(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
            press(SDL_CONTROLLER_BUTTON_B);
            if (a.values()[Bitrate] != 1)
                return screenFailure(__LINE__);
            a.action(App::Setting + FrameRate);
            if (a.page != App::Picker || !snap("frame-rate"))
                return screenFailure(__LINE__);
            a.action(App::Choice + 2);
            if (a.values()[FrameRate] != 2)
                return screenFailure(__LINE__);
            a.action(App::Setting + FrameRate);
            a.action(App::Choice);
            if (!snap("settings"))
                return screenFailure(__LINE__);
            a.action(App::Back);
            if (a.page != App::Confirm || !snap("unsaved"))
                return screenFailure(__LINE__);
            a.action(App::Back);
            for (int j = 0; j < 3; ++j) {
                a.action(App::Category + 2 + j);
                if (!snap("input" + std::to_string(j)))
                    return screenFailure(__LINE__);
            }
            a.action(App::Category + 1);
            a.action(App::Setting + Muted);
            if (!a.values()[Muted] || !snap("audio"))
                return screenFailure(__LINE__);
            a.action(App::Setting + Muted);
            a.action(App::Setting + Volume);
            a.picked = 6;
            if (!snap("volume"))
                return screenFailure(__LINE__);
            a.action(App::Back);
            a.action(App::Apply);
            if (a.profile().kbps != 1000 || a.profile().w != width || a.profile().h != s->h / 2)
                return screenFailure(__LINE__);
            a.go(App::Details);
            a.action(App::ManageData);
            if (!snap("maintenance"))
                return screenFailure(__LINE__);
            a.action(App::Back);
            a.action(App::Local);
            for (int tab = 0; tab < 5; tab++) {
                a.action(App::Category + tab);
                if (!snap("inherited" + std::to_string(tab), false))
                    return screenFailure(__LINE__);
                for (auto k : fieldsFor(tab, true)) {
                    a.action(App::Setting + k);
                    if (a.page != App::Picker || !snap("picker" + std::to_string(k), false))
                        return screenFailure(__LINE__);
                    a.action(App::Back);
                    a.values()[k] = specs[k].max;
                }
                if (!snap("maximum" + std::to_string(tab), false))
                    return screenFailure(__LINE__);
                a.values() = defaults(true);
            }
            a.action(App::Category);
            a.action(App::Setting + Resolution);
            if (!snap("resolution"))
                return screenFailure(__LINE__);
            a.action(App::Choice + 2);
            if (a.values()[Resolution] != 2)
                return screenFailure(__LINE__);
            a.action(App::Setting + Resolution);
            a.action(App::Inherit);
            if (a.values()[Resolution] != -1)
                return screenFailure(__LINE__);
            a.action(App::Category + 1);
            a.action(App::Setting + Muted);
            if (!snap("overrides"))
                return screenFailure(__LINE__);
            a.action(App::Choice + 1);
            a.action(App::Setting + Muted);
            a.action(App::Inherit);
            a.action(App::Back);
            a.action(App::Global);
            a.action(App::Reset);
            if (!snap("reset", false))
                return screenFailure(__LINE__);
            a.action(App::Back);
            a.action(App::Back);
            a.go(App::Pairing);
            strcpy(a.host.pin, "----");
            if (!snap("pin"))
                return screenFailure(__LINE__);
            a.go(App::Library);
            a.alignLibrary();
            if (!snap("empty-library"))
                return screenFailure(__LINE__);
            a.host.games = {{9, string(123, 'X')}};
            a.alignLibrary();
            if (a.game != 9 || !snap("one-app"))
                return screenFailure(__LINE__);
            for (int id = 10; id <= 1024; id++)
                a.host.games.push_back({id, "Test"});
            a.selectGame(1010);
            a.alignLibrary();
            if (a.offset != 999 || a.game != 1010)
                return screenFailure(__LINE__);
            a.offset = 0;
            a.selectGame(0);
            a.host.games = {
                {1, "Desktop"}, {2, "Steam Big Picture"}, {3, "Playnite"}, {4, "Media"}, {5, "Tools"}};
            a.alignLibrary();
            a.action(App::Favorite);
            a.render();
            a.touch(SDL_FINGERDOWN, 243, 712, 3);
            a.touch(SDL_FINGERUP, 243, 712, 3);
            if (a.game != 2 || a.page != App::Library)
                return screenFailure(__LINE__);
            a.touch(SDL_FINGERDOWN, 243, 647, 3);
            a.touch(SDL_FINGERUP, 243, 647, 3);
            if (a.game != 1 || a.page != App::Library)
                return screenFailure(__LINE__);
            if (!snap("library"))
                return screenFailure(__LINE__);
            a.host.games.erase(a.host.games.begin());
            a.action(App::Section + 1);
            if (a.game != 1 || !snap("missing-favorite"))
                return screenFailure(__LINE__);
            a.action(App::Play);
            if (a.notice.empty() || a.page != App::Library)
                return screenFailure(__LINE__);
            a.host.games.insert(a.host.games.begin(), {1, "Desktop"});
            a.action(App::Section);
            a.action(App::Next);
            if (a.game != 4)
                return screenFailure(__LINE__);
            a.action(App::Section + 1);
            if (a.game != 1 || a.listing().size() != 1)
                return screenFailure(__LINE__);
            for (int h : {360, 480, 576, width * 3 / 4}) {
                a.action(App::Quality);
                if (a.profile().h != h)
                    return screenFailure(__LINE__);
            }
            a.host.server.currentGame = 1;
            if (!snap("running"))
                return screenFailure(__LINE__);
            a.action(App::MenuActions);
            if (!snap("library-options"))
                return screenFailure(__LINE__);
            a.action(App::SessionVideo);
            a.action(App::Back);
            if (a.page != App::LibraryMenu)
                return screenFailure(__LINE__);
            a.action(App::Quit);
            if (a.page != App::Confirm || !snap("confirm"))
                return screenFailure(__LINE__);
            a.action(App::Play);
            if (a.page != App::Confirm)
                return screenFailure(__LINE__);
            a.action(App::Back);
            if (a.page != App::LibraryMenu)
                return screenFailure(__LINE__);
            a.action(App::Back);
            if (a.page != App::Library)
                return screenFailure(__LINE__);
            a.db.global[Reconnect] = 1;
            a.expected = 1;
            for (int t = 0; t < 4; t++) {
                a.tries = t;
                a.fail("Interrupted", true);
                if (a.page != (t < 3 ? App::Countdown : App::Failed))
                    return screenFailure(__LINE__);
                if (t < 3) {
                    a.deadline = SDL_GetTicks();
                    a.update();
                    if (a.result != 42 || a.restart.tries != t + 1)
                        return screenFailure(__LINE__);
                    a.result = -1;
                }
            }
            a.fail("Pairing revoked", true);
            if (a.page != App::Failed || !a.changedKey)
                return screenFailure(__LINE__);
            a.expected = 0;
            a.fail("Offline");
            a.action(App::Retry);
            if (a.result != 42 || a.restart.app != -1)
                return screenFailure(__LINE__);
            a.result = -1;
            a.go(App::Playing);
            a.video = a.profile();
            v.box(0, 0, 640, 480, black);
            const char *names[] = {"controls", "keyboard", "quick", "zoom", "stats", "disconnect"};
            for (int i = 0; i < 6; i++) {
                a.setTool(App::Tool(i));
                if (!snap(names[i]))
                    return screenFailure(__LINE__);
            }
            a.setTool(App::Quick);
            a.action(App::Setting + Volume);
            a.picked = 5;
            a.action(App::Done);
            if (a.current[Volume] != 5 || a.page != App::Playing)
                return screenFailure(__LINE__);
            a.live = true;
            a.action(App::Local);
            if (!snap("live-settings", false))
                return screenFailure(__LINE__);
            a.action(App::Category + 1);
            a.action(App::Setting + Volume);
            a.picked = 8;
            a.action(App::Done);
            a.action(App::Back);
            if (!snap("live-confirm", false))
                return screenFailure(__LINE__);
            a.action(App::Apply);
            if (a.page != App::Playing || a.current[Volume] != 8 || a.tool != App::Quick)
                return screenFailure(__LINE__);
            a.live = false;
            a.setTool(App::Keyboard);
            for (int j = 1; j <= 2; ++j) {
                a.keys = j;
                if (!snap("keys" + std::to_string(j)))
                    return screenFailure(__LINE__);
            }
            a.tool = App::Trackpad;
            a.current[Absolute] = 0;
            if (!snap("expanded-pad", false) || v.hit(535, 860) != App::DragPad ||
                v.hit(584, 590) != App::Up || v.hit(584, 710) != App::Down || v.hit(584, 810) != App::Esc)
                return screenFailure(__LINE__);
            a.current[Absolute] = 1;
            if (!snap("direct"))
                return screenFailure(__LINE__);
            a.touch(SDL_FINGERDOWN, 21, 569, 1);
            if (a.input.finger != -1)
                return screenFailure(__LINE__);
            a.go(App::Computers);
            a.sessionUsed = true;
            std::promise<bool> late;
            a.begin(App::Connecting, [f = late.get_future()]() mutable { return f.get(); });
            a.cancel();
            late.set_value(true);
            a.finishJob();
            if (a.result != 42 || a.restart.app != 0 || a.db.last)
                return screenFailure(__LINE__);
            a.result = -1;
            a.sessionUsed = false;
            interrupt = false;
            a.filter = 0;
            a.host.games = {{55, "Test"}};
            a.begin(App::Loading, [] { return true; });
            a.finishJob();
            if (a.db.last != a.selected || a.page != App::Library || a.game != 55)
                return screenFailure(__LINE__);
            auto previous = a.db.last;
            a.selected = 2;
            a.begin(App::Loading, [] { return true; });
            a.selected = previous;
            a.finishJob();
            if (a.db.last != previous || a.page != App::Computers)
                return screenFailure(__LINE__);
            a.selected = 2;
            a.begin(App::Connecting, [] { return false; });
            a.finishJob();
            if (a.page != App::Failed || a.db.last != previous)
                return screenFailure(__LINE__);
        }
        SDL_FreeSurface(s);
    }
    puts("Both panels passed text bounds, D-pad reachability, touch, settings and library checks.");
    return 0;
}
