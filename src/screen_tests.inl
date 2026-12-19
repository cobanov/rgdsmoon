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
            auto snap = [&](string name) {
                a.render();
                for (auto &h : v.hits) {
                    if (h.x < 0 || h.x + h.w > 640 || h.y < 480 || h.y + h.h > 960 ||
                        v.hit(h.x + h.w / 2, h.y + h.h / 2) != h.action || v.hit(h.x, h.y) != h.action ||
                        v.hit(h.x + h.w - 1, h.y + h.h - 1) != h.action) {
                        fprintf(stderr, "Broken target on %s (%d)\n", name.c_str(), h.action);
                        return false;
                    }
                }
                return !SDL_SaveBMP(s, (name + "-" + std::to_string(width) + ".bmp").c_str());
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
            a.action(App::Plus + Bitrate);
            if (!snap("settings"))
                return screenFailure(__LINE__);
            a.action(App::Back);
            if (a.page != App::Confirm || !snap("unsaved"))
                return screenFailure(__LINE__);
            a.action(App::Back);
            a.action(App::Category + 2);
            for (int j = 0; j < 3; ++j) {
                if (!snap("input" + std::to_string(j)))
                    return screenFailure(__LINE__);
                a.action(App::Next);
            }
            a.action(App::Apply);
            if (a.profile().kbps != 1000 || a.profile().w != width || a.profile().h != s->h / 2)
                return screenFailure(__LINE__);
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
            a.action(App::Quit);
            if (a.page != App::Confirm || !snap("confirm"))
                return screenFailure(__LINE__);
            a.action(App::Play);
            if (a.page != App::Confirm)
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
                a.tool = App::Tool(i);
                if (!snap(names[i]))
                    return screenFailure(__LINE__);
            }
            a.tool = App::Keyboard;
            for (int j = 1; j <= 2; ++j) {
                a.keys = j;
                if (!snap("keys" + std::to_string(j)))
                    return screenFailure(__LINE__);
            }
            a.tool = App::Trackpad;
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
    puts("Both panels passed input, profile, library, history and touch layout checks.");
    return 0;
}
