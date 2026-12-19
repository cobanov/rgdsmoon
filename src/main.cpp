#include "app.h"
#include <unistd.h>
#include <signal.h>
#include <cstring>
#include <cstdio>

static int cli(char **argv) {
    media::configure(1024, 768);
    std::string action = argv[1];
    if (action == "--pad") {
        if (SDL_Init(SDL_INIT_GAMECONTROLLER))
            return 1;
        for (int i = 0; i < SDL_NumJoysticks(); i++) {
            char guid[33];
            SDL_JoystickGetGUIDString(SDL_JoystickGetDeviceGUID(i), guid, sizeof(guid));
            printf("%s %s mapped=%d\n", SDL_JoystickNameForIndex(i), guid, SDL_IsGameController(i));
        }
        SDL_Quit();
        return 0;
    }
    if (action == "--test" || action == "--test-native")
        return media::selfTest(argv[2], action == "--test-native");
    if (action != "--probe" && action != "--pair" && action != "--stream-test")
        return 2;
    Host host;
    host.address = argv[2];
    if (!host.connect()) {
        puts(host.error.c_str());
        return 1;
    }
    if (!host.server.paired) {
        if (action != "--pair") {
            puts("Sunshine reached. Needs pairing.");
            return 3;
        }
        printf("PIN %s\n", host.pin);
        fflush(stdout);
    }
    if (!host.list()) {
        puts(host.error.c_str());
        return 1;
    }
    for (auto &g : host.games)
        printf("App %d: %s\n", g.id, g.name.c_str());
    if (action != "--stream-test")
        return 0;
    int index = -1;
    for (size_t i = 0; i < host.games.size(); ++i)
        if (host.games[i].id == atoi(argv[3]))
            index = int(i);
    if (index < 0 || (host.server.currentGame && host.server.currentGame != host.games[index].id) ||
        !host.check(host.server.currentGame))
        return 2;
    SDL_Init(SDL_INIT_AUDIO | SDL_INIT_TIMER);
    auto settings = defaults();
    if (argv[4])
        settings[FrameRate] = std::string(argv[4]) == "60" ? 2 : 1;
    auto profile = videoProfile(settings, 1024, 768);
    if (!host.launch(index, profile)) {
        printf("%s: stage %d\n", host.error.c_str(), int(media::stage));
        return 1;
    }
    // Exclude connection startup and teardown from the measured decode rate.
    for (int i = 0; i < 50 && !media::ended && !media::frames; ++i)
        SDL_Delay(100);
    const auto started = SDL_GetTicks64();
    const int initial = media::frames.load();
    while (initial && !media::ended && SDL_GetTicks64() - started < 8000)
        SDL_Delay(10);
    const auto elapsed = SDL_GetTicks64() - started;
    const int decoded = media::frames.load() - initial;
    printf("Target: %d FPS. Decoded: %.2f FPS over %.2f seconds.\n", profile.fps,
           elapsed ? 1000.0 * decoded / elapsed : 0.0, elapsed / 1000.0);
    media::stop();
    printf("Frames: %d. Audio samples: %d. Termination: %d\n", int(media::frames), int(media::samples),
           int(media::ended));
    SDL_Quit();
    return decoded > 0 && !media::ended ? 0 : 1;
}

#include "screen_tests.inl"

static int gui(App::Restart &resume) {
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER))
        return 1;
    SDL_InitSubSystem(SDL_INIT_AUDIO);
    SDL_DisplayMode mode{};
    if (SDL_GetCurrentDisplayMode(0, &mode))
        return 1;
    SDL_Window *window = SDL_CreateWindow("Moonlight", 0, 0, mode.w, mode.h, 0);
    SDL_Surface *s = window ? SDL_GetWindowSurface(window) : nullptr;
    if (!s || s->h != s->w * 3 / 2)
        return 1;
    int rc = 0;
    {
        View v(s, "/usr/share/banana/banana/fonts/Inter-SemiBold.ttf");
        if (!v.small || !v.body || !v.night || !v.label || !v.title || !v.code)
            return 1;
        SDL_GameController *pad = nullptr;
        for (int n = 0; n < SDL_NumJoysticks() && !pad; n++)
            if (SDL_IsGameController(n))
                pad = SDL_GameControllerOpen(n);
        App a(v);
        if (auto *pc = a.db.find(resume.pc)) {
            a.selected = pc->id;
            a.home();
            a.quick = resume.quick;
            a.keepDisplay = resume.keepDisplay;
            if (resume.app == -1)
                a.connect();
            else if (resume.app > 0 && pinned(pc->ip))
                a.connect(resume.app, resume.tries);
        }
        while (a.result < 0) {
            a.update();

            bool update = a.dirty;
            if (a.dirty)
                a.render();
            auto before = Timings::Clock::now();
            bool frame = a.live && media::draw(s);
            if ((frame || update) && SDL_UpdateWindowSurface(window) == 0 && frame) {
                media::metrics.presented(before);
                a.displayed();
            }
            SDL_Event e;
            if (!SDL_WaitEventTimeout(&e, a.live ? 3 : 33))
                continue;
            switch (e.type) {
            case SDL_QUIT:
                a.result = 0;
                break;
            case SDL_WINDOWEVENT:
                if (e.window.event == SDL_WINDOWEVENT_EXPOSED)
                    a.dirty = true;
                if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
                    a.releaseInputs();
                break;
            case SDL_APP_WILLENTERBACKGROUND:
                a.releaseInputs();
                break;
            case SDL_CONTROLLERDEVICEREMOVED:
                a.releaseInputs();
                if (pad && !SDL_GameControllerGetAttached(pad)) {
                    SDL_GameControllerClose(pad);
                    pad = nullptr;
                }
                break;
            case SDL_CONTROLLERDEVICEADDED:
                if (!pad && SDL_IsGameController(e.cdevice.which))
                    pad = SDL_GameControllerOpen(e.cdevice.which);
                break;
            case SDL_CONTROLLERBUTTONDOWN:
            case SDL_CONTROLLERBUTTONUP:
            case SDL_CONTROLLERAXISMOTION:
                a.controller(e);
                break;
            case SDL_FINGERDOWN:
            case SDL_FINGERUP:
            case SDL_FINGERMOTION:
                a.touch(e.type, e.tfinger.x * 640, e.tfinger.y * 960, e.tfinger.fingerId);
                break;
            case SDL_MOUSEBUTTONDOWN:
            case SDL_MOUSEBUTTONUP:
                a.touch(e.type == SDL_MOUSEBUTTONDOWN ? SDL_FINGERDOWN : SDL_FINGERUP,
                        e.button.x * 640 / s->w, e.button.y * 960 / s->h, 0);
                break;
            case SDL_MOUSEMOTION:
                if (e.motion.state & SDL_BUTTON_LMASK)
                    a.touch(SDL_FINGERMOTION, e.motion.x * 640 / s->w, e.motion.y * 960 / s->h, 0);
                break;
            }
        }
        rc = a.result;
        resume = a.restart;
        a.close();
        if (pad)
            SDL_GameControllerClose(pad);
    }
    SDL_DestroyWindow(window);
    return rc;
}

int main(int argc, char **argv) {
    umask(077);
    signal(SIGPIPE, SIG_IGN);
    App::Restart resume;
    if (argc == 7 && std::string(argv[1]) == "--return") {
        resume = {atoi(argv[2]), atoi(argv[3]), atoi(argv[4]), atoi(argv[5]), bool(atoi(argv[6]))};
        if (resume.pc < 1 || resume.app < -1 || resume.tries < 0 || resume.tries > 3 || resume.quick < -1 ||
            resume.quick > 3)
            return 2;
        argc = 1;
    }
    if (argc > 1) {
        std::string mode = argv[1];
        if ((mode == "--pad" && argc == 2) ||
            ((mode == "--test" || mode == "--test-native" || mode == "--probe" || mode == "--pair") &&
             argc == 3) ||
            (mode == "--stream-test" && (argc == 4 || (argc == 5 && (std::string(argv[4]) == "30" ||
                                                                      std::string(argv[4]) == "60")))))
            return cli(argv);
        if (mode != "--screens" || argc != 3)
            return 2;
    }
    if (TTF_Init())
        return 1;
    int result = argc == 3 ? screenTest(argv[2]) : gui(resume);
    if (result == 1)
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
    TTF_Quit();
    SDL_Quit();
    if (result == 42 && resume.pc > 0) {
        // Start with fresh libgamestream state. No credentials cross exec.
        execl("/proc/self/exe", "moon", "--return", std::to_string(resume.pc).c_str(),
              std::to_string(resume.app).c_str(), std::to_string(resume.tries).c_str(),
              std::to_string(resume.quick).c_str(), resume.keepDisplay ? "1" : "0", (char *)nullptr);
    }
    return result;
}
