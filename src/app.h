#pragma once
#include "controls.h"
#include "network.h"
#include "covers.h"
#include <deque>
#include <optional>

struct App {
    enum Page {
        Computers,
        Details,
        Editor,
        Discover,
        WakeWait,
        Options,
        Confirm,
        Connecting,
        Loading,
        Pairing,
        Library,
        Starting,
        Playing,
        Failed,
        Quitting,
        Stopping,
        Countdown,
        Verifying,
        Picker,
        LibraryMenu,
        Maintenance
    };
    enum Tool { Trackpad, Keyboard, Quick, Zoom, Stats, Disconnect };
    enum Action {
        None = 0,
        Back,
        Connect,
        Add,
        Edit,
        Save,
        SaveConnect,
        Name,
        Address,
        Mac,
        Remove,
        Preferred,
        Scan,
        Wake,
        Global,
        Local,
        Apply,
        Discard,
        Reset,
        ClearCache,
        ClearHistory,
        Previous,
        Next,
        Refresh,
        Quit,
        QuitYes,
        ForgetYes,
        TrustYes,
        Retry,
        Review,
        Stop,
        Quality,
        Favorite,
        Play,
        Clear,
        Erase,
        Shift,
        PageKeys,
        Done,
        Drag,
        Left,
        Right,
        Esc,
        Up,
        Down,
        DragPad,
        ModShift,
        ModCtrl,
        ModAlt,
        ClearMods,
        ZoomLock,
        ZoomLevel,
        BackToPad,
        DisconnectYes,
        ChangePC,
        VerifyPC,
        RetryDisplay,
        PlayLast,
        ShowApps,
        MenuActions,
        ManageData,
        Slider,
        Inherit,
        ResetYes,
        SessionVideo,
        Row = 100,
        PickApp = 200,
        Section = 300,
        Category = 400,
        Setting = 500,
        Choice = 600,
        Manage = 800,
        Character = 700,
        ToolTab = 900,
        Key = 1000,
        TextKey = 1400
    };
    struct Restart {
        int pc = 0, app = 0, tries = 0, quick = -1;
        bool keepDisplay = false;
    };
    View &v;
    Preferences db, draft;
    Host host;
    Controls input;
    Page page = Computers, origin = Computers, afterSettings = Computers;
    Tool tool = Trackpad;
    Restart restart;
    int result = -1, selected = 0, first = 0, focus = None, dialog = None, editing = 0, field = Address,
        keys = 0;
    int dialogFocus = None, settingsFocus = None;
    Page pickerFrom = Options;
    int picking = 0, picked = 0;
    SDL_FingerID sliderFinger = -1;
    int category = 0, filter = 0, offset = 0, game = 0, quick = -1, expected = 0, tries = 0;
    bool live = false, dirty = true, local = false, shift = false, sessionUsed = false, testing = false;
    bool playIdle = false, keepDisplay = false, failedStart = false, hasFrame = false, changedKey = false,
         refreshing = false;
    string name, address, mac, notice, prompt, detail, failedStage, activeName;
    Settings current = defaults();
    Profile video{};
    Computer *pc() { return db.find(selected); }
    int panelH() const { return v.out->h / 2; }
    Profile profile() {
        auto p = videoProfile(db.effective(selected), v.w, panelH(), quick);
        if (keepDisplay)
            p.matchDisplay = false;
        return p;
    }
    int lastGame() {
        int result = 0;
        int64_t latest = 0;
        if (pc())
            for (auto &[id, item] : pc()->apps)
                if (item.played > latest) {
                    result = id;
                    latest = item.played;
                }
        return result;
    }
    struct Attempt {
        uint64_t id = 0;
        int pc = 0;
        Page stage = Computers;
    } active;
    uint64_t epoch = 0;
    std::future<bool> task;
    std::future<covers::Image> coverTask;
    covers::Image cover;
    int coverId = 0, fetching = 0, deferred = 0, prefetched = 0;
    Uint32 coverDue = 0, meter = 0, zoomAt = 0, deadline = 0, wakeAgain = 0;
    int shown = 0, lastDecoded = 0, fps = 0, decoded = 0;
    string rtt = "--", queues = "--";
    std::deque<int> history;
    int zoomSkips = 0, slowZoom = 0;
    std::map<string, bool> online;
    std::future<bool> probe;
    string probing;
    size_t probeCursor = 0;
    Uint32 nextProbe = 0;
    std::atomic<bool> cancelScan{false};
    std::future<std::map<string, string>> scan;
    std::vector<std::pair<string, string>> found;
    int repeatAction = 0;
    Uint32 repeatDue = 0;
    SDL_FingerID fingerButton = -1;
    bool dragStarted = false, connectAfterSave = false;
    Uint32 animation = 0;
    std::vector<string> characters;

    explicit App(View &view, bool fixture = false) : v(view), testing(fixture) {
        if (!fixture && !db.load())
            notice = "Storage unavailable. Read only.";
        selected = db.selected();
        focus = selected ? Row : Add;
        if (selected)
            first = indexOf(selected) / 4 * 4;
    }
    int indexOf(int id) {
        for (size_t i = 0; i < db.pcs.size(); i++)
            if (db.pcs[i].id == id)
                return int(i);
        return 0;
    }
    bool commit(Preferences next) {
        if (db.readOnly) {
            db = std::move(next);
            notice = "Read only. Session changes only.";
            return true;
        }
        if (!testing && !next.save()) {
            notice = "Save failed. Previous settings kept.";
            dirty = true;
            return false;
        }
        db = std::move(next);
        return true;
    }
    void go(Page p, int f = None) {
        page = p;
        focus = f;
        dirty = true;
        notice.clear();
        repeatAction = 0;
        fingerButton = sliderFinger = -1;
        v.hits.clear();
    }
    void home() {
        if (sessionUsed) {
            restart = {db.readOnly ? 0 : selected, 0, 0, -1};
            result = 42;
            return;
        }
        if (!pc())
            selected = db.selected();
        first = indexOf(selected) / 4 * 4;
        go(Computers, selected ? Row + indexOf(selected) - first : Add);
        if (db.readOnly)
            notice = "Storage unavailable. Read only.";
    }
    void ask(int yes, string title, string msg) {
        origin = page;
        dialogFocus = focus;
        dialog = yes;
        prompt = std::move(title);
        detail = std::move(msg);
        go(Confirm, Back);
    }
    void edit(int id, string ip = "", string label = "") {
        editing = id;
        auto *p = db.find(id);
        address = p ? p->ip : ip;
        name = p ? p->name : label;
        mac = p ? p->mac : "";
        field = id ? Name : Address;
        keys = 0;
        shift = false;
        go(Editor, Character);
    }
    bool savePC() {
        if (!validAddress(address)) {
            notice = "Enter a valid IPv4 address";
            return false;
        }
        if (!mac.empty() && !macValid(mac)) {
            notice = "Wake needs 12 hex digits";
            return false;
        }
        int duplicate = db.byAddress(address);
        if (duplicate && duplicate != editing) {
            notice = "Already saved. Select it in Computers.";
            return false;
        }
        auto next = db;
        int id = editing;
        if (!id || next.find(id)->ip != address) {
            // A new address never inherits a previous server's trust or history.
            id = next.add(address, name);
            if (!id) {
                notice = "Computer list full";
                return false;
            }
        }
        auto &p = *next.find(id);
        p.name = name.empty() ? address : name;
        p.mac = mac;
        if (!commit(std::move(next)))
            return false;
        selected = id;
        first = indexOf(id) / 4 * 4;
        return true;
    }
    void settings(bool perPC) {
        afterSettings = page;
        settingsFocus = focus;
        local = perPC;
        draft = db;
        category = 0;
        go(Options, Category);
    }
    Settings &values() { return local ? draft.find(selected)->overrides : draft.global; }
    bool edited() {
        return (editing ? address != pc()->ip || mac != pc()->mac || name != pc()->name
                        : !address.empty() || !name.empty() || !mac.empty());
    }
    bool rangeField(int k) const { return k == Volume || k == Bitrate || k == Speed || k == Deadzone; }
    void setValue(int key, int value) {
        if (page == Options) {
            values()[key] = value;
        } else if (page == Playing && tool == Quick && pc()) {
            auto next = db;
            next.find(selected)->overrides[key] = value;
            if (commit(std::move(next))) {
                current[key] = db.effective(selected)[key];
                media::gain = current[Muted] ? 0 : current[Volume];
            }
        }
    }
    void chooseSetting(int key) {
        int value = page == Options ? values()[key] : current[key];
        if (specs[key].max == 1 && (page == Playing || !local)) {
            setValue(key, !value);
            return;
        }
        pickerFrom = page;
        picking = key;
        picked = value;
        go(Picker, rangeField(key) ? Slider : value < 0 ? Inherit : Choice + value);
    }
    void finishPicker(bool save) {
        if (pickerFrom == LibraryMenu) {
            go(LibraryMenu, SessionVideo);
            if (save)
                quick = picked;
            return;
        }
        go(pickerFrom, Setting + picking);
        if (save)
            setValue(picking, picked);
    }
    void settingRow(int key, int value, int def, int y, int height);
    void drawPicker();
    void drawSettings();
    void drawProfile(const string &title, const string &first, const string &second);
    void drawLibrary();
    void returnFromSettings() {
        go(afterSettings, settingsFocus);
        if (page == Library)
            alignLibrary();
    }
    void applySettings() {
        if (!commit(draft)) {
            go(Options, Apply);
            notice = "Save failed. Your draft is still here.";
            return;
        }
        if (live) {
            auto next = db.effective(selected);
            for (int k = Volume; k < OptionsCount; k++)
                if (k != HostSound && k != FrameRate)
                    current[k] = next[k];
            media::gain = current[Muted] ? 0 : current[Volume];
        }
        quick = -1;
        keepDisplay = false;
        if (live) {
            if (!testing)
                input.release();
            tool = Quick;
        }
        returnFromSettings();
        notice = db.readOnly ? "Session only. Storage is read only." : "Settings saved";
    }
    // Only one authenticated job owns libgamestream at a time. Changing
    // computers goes through a process reset, including after a failed attempt.
    template <class F> void begin(Page p, F work) {
        interrupt = false;
        active = {++epoch, selected, p};
        go(p, Back);
        task = std::async(std::launch::async, std::move(work));
    }
    void connect(int resumeId = 0, int attempt = 0) {
        if (!pc() || db.removing == selected) {
            notice = "Finish removing this record before connecting.";
            return;
        }
        if (db.readOnly && (!pinned(pc()->ip) || access("data/client.pem", R_OK) ||
                            access("data/key.pem", R_OK) || access("data/uniqueid.dat", R_OK))) {
            notice = "Read only. Use a previously paired address.";
            return;
        }
        if (sessionUsed) {
            restart = {selected, resumeId ? resumeId : -1, attempt, quick};
            result = 42;
            return;
        }
        sessionUsed = true;
        expected = resumeId;
        tries = attempt;
        host.address = pc()->ip;
        begin(Connecting, [this] { return host.connect(); });
    }
    void fail(string reason, bool network = false) {
        failedStage = page == Connecting ? "Connect"
                      : page == Loading  ? "Library"
                      : page == Pairing  ? "Pairing"
                      : page == Quitting ? "Quit app"
                      : page == Starting ? "Start stream"
                      : page == Playing  ? "Stream"
                                         : "Connection";
        changedKey = reason == "Sunshine key changed" || reason == "Pairing revoked";
        if (network && !playIdle && !db.readOnly && expected > 0 && db.effective(selected)[Reconnect] &&
            tries < 3 && !changedKey) {
            deadline = SDL_GetTicks() + (1000u << tries);
            go(Countdown, Back);
        } else
            go(Failed, changedKey ? Back : Retry);
        notice = std::move(reason);
    }
    void requestList(bool refresh = false) {
        refreshing = refresh;
        bool needs = !host.server.paired;
        begin(needs ? Pairing : Loading, [this] { return host.list(); });
    }
    std::vector<Game> listing() {
        std::vector<Game> out;
        auto *p = pc();
        if (!p)
            return out;
        if (filter == 0)
            out = host.games;
        else {
            for (auto &[id, item] : p->apps)
                if (filter == 1 ? item.star : item.played > 0) {
                    auto it = std::find_if(host.games.begin(), host.games.end(),
                                           [&](auto &g) { return g.id == id; });
                    out.push_back({id, it == host.games.end() ? item.title : it->name});
                }
            if (filter == 2)
                std::sort(out.begin(), out.end(), [p](auto &a, auto &b) {
                    return p->apps.at(a.id).played > p->apps.at(b.id).played;
                });
        }
        if (filter == 0 && host.server.currentGame) {
            auto it = std::find_if(out.begin(), out.end(),
                                   [&](auto &g) { return g.id == host.server.currentGame; });
            if (it != out.end())
                std::rotate(out.begin(), it, it + 1);
        }
        return out;
    }
    string title(int id) {
        for (auto &g : host.games)
            if (g.id == id)
                return g.name;
        if (pc() && pc()->apps.count(id))
            return pc()->apps.at(id).title;
        return "Current app";
    }
    void selectGame(int id) {
        if (game != id) {
            coverId = prefetched = 0;
            cover = {};
            coverDue = SDL_GetTicks() + 200;
        }
        game = id;
        dirty = true;
    }
    void alignLibrary() {
        auto x = listing();
        if (x.empty()) {
            offset = 0;
            selectGame(0);
            focus = Section + filter;
            return;
        }
        int index = std::clamp(offset, 0, int(x.size()) - 1);
        for (int i = 0; i < int(x.size()); i++)
            if (x[i].id == game)
                index = i;
        offset = index / 3 * 3;
        selectGame(x[index].id);
        focus = PickApp + index - offset;
    }
    void favorite() {
        if (!game)
            return;
        auto next = db;
        auto &p = *next.find(selected);
        if (!p.apps.count(game) && p.apps.size() >= 248) {
            notice = "Remove a favorite first.";
            return;
        }
        auto &it = p.apps[game];
        it.star = !it.star;
        it.title = title(game);
        p.prune();
        if (commit(std::move(next)))
            alignLibrary();
    }
    void play() {
        if (!game || !host.idsInList(game)) {
            notice = "App unavailable. Refresh the library.";
            return;
        }
        int running = host.server.currentGame;
        if (running && running != game) {
            notice = "Another app is running. Resume or quit it first.";
            return;
        }
        int index = 0;
        while (host.games[index].id != game)
            index++;
        current = db.effective(selected);
        video = profile();
        activeName = title(game);
        media::configure(v.w, panelH());
        media::gain = current[Muted] ? 0 : current[Volume];
        begin(Starting, [this, index, running, p = video] {
            return host.check(running) && !interrupt && host.launch(index, p);
        });
    }
    void cancel() {
        ++epoch;
        cancelScan = true;
        interrupt = true;
        if (page == Starting && media::stage)
            LiInterruptConnection();
        if (task.valid()) {
            origin = page;
            go(Stopping);
            return;
        }
        home();
    }
    void finishJob() {
        bool ok = task.get();
        dirty = true;
        if (active.id != epoch || active.pc != selected || active.stage != page) {
            if (active.stage == Pairing)
                unlink(pinPath(host.address).c_str());
            if (ok && active.stage == Starting)
                media::stop();
            home();
            return;
        }
        if (page == Verifying) {
            if (ok) {
                if (!db.moveVerified(editing, address, name, mac)) {
                    go(Editor);
                    notice = "Could not save. Original PC kept.";
                    return;
                }
                if (connectAfterSave)
                    connect();
                else
                    home();
            } else {
                go(Editor);
                ask(ChangePC, "Identity unverified", "Keep the original and add a separate PC?");
            }
            return;
        }
        if (!ok) {
            if (refreshing && page == Loading && host.error != "Pairing revoked" &&
                host.error != "Sunshine key changed") {
                go(Library);
                alignLibrary();
                notice = "Refresh failed. Showing saved list.";
                refreshing = false;
                return;
            }
            failedStart = page == Starting;
            if (failedStart)
                expected = game;
            fail(host.error, page == Connecting || page == Loading ||
                                 (page == Starting && tries > 0 && host.error == "Stream setup failed"));
            return;
        }
        if (page == Connecting) {
            if (!host.server.paired && db.readOnly) {
                fail("Read only. Pairing unavailable.");
                return;
            }
            if (!host.server.paired && (pinned(pc()->ip) || expected)) {
                fail("Pairing revoked");
                return;
            }
            requestList();
            return;
        }
        if (page == Quitting) {
            if (db.readOnly) {
                home();
                return;
            }
            restart = {selected, -1, 0, -1};
            result = 42;
            return;
        }
        if (page == Loading || page == Pairing) {
            refreshing = false;
            go(Library);
            alignLibrary();
            auto next = db;
            next.last = selected;
            auto &p = *next.find(selected);
            p.success = std::time(nullptr);
            for (auto &g : host.games)
                if (p.apps.count(g.id))
                    p.apps[g.id].title = g.name;
            commit(std::move(next));
            if (expected) {
                int id = expected;
                expected = 0;
                bool okToPlay = host.server.currentGame == id || (playIdle && !host.server.currentGame);
                playIdle = false;
                if (okToPlay && host.idsInList(id)) {
                    filter = 0;
                    selectGame(id);
                    alignLibrary();
                    play();
                } else
                    notice = "Session changed. Choose an app.";
            }
            return;
        }
        if (page == Starting) {
            history.clear();
            live = true;
            hasFrame = false;
            input = {};
            tool = Trackpad;
            go(Playing);
            meter = SDL_GetTicks();
            shown = lastDecoded = fps = decoded = 0;
            v.box(0, 0, 640, 480, black);
            input.pad.send();
        }
    }
    void displayed() {
        shown++;
        if (hasFrame)
            return;
        hasFrame = true;
        tries = 0;
        auto next = db;
        next.find(selected)->recent(game, activeName, std::time(nullptr));
        commit(std::move(next));
    }
    void releaseInputs() {
        repeatAction = 0;
        fingerButton = sliderFinger = -1;
        if (live)
            input.release();
    }
    void stopLive() {
        if (!live)
            return;
        releaseInputs();
        live = false;
        media::stop();
    }
    void libraryCover(Uint32 now) {
        if (coverTask.valid()) {
            if (coverTask.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
                return;
            auto value = coverTask.get();
            interrupt = false;
            if (deferred) {
                int key = deferred;
                deferred = 0;
                action(key);
                return;
            }
            if (page == Library && fetching == game) {
                coverDue = now + 400;
                cover = std::move(value);
                coverId = game;
                dirty = true;
            }
        }
        if (testing || db.readOnly || page != Library || !game || !host.idsInList(game) ||
            !SDL_TICKS_PASSED(now, coverDue))
            return;
        fetching = game;
        if (coverId == game) {
            if (prefetched == game)
                return;
            prefetched = game;
            auto rows = listing();
            auto it = std::find_if(rows.begin(), rows.end(), [this](auto &g) { return g.id == game; });
            if (it == rows.end() || ++it == rows.end() || !host.idsInList(it->id))
                return;
            fetching = it->id;
        }
        coverTask = std::async(std::launch::async, [this, id = fetching, pcId = selected] {
            return covers::fetch(host, pcId, id, false);
        });
    }
    void checkNetwork(Uint32 now);
    void render();
    void action(int key);
    void controller(const SDL_Event &e);
    void touch(int type, int x, int y, SDL_FingerID id);
    void navigate(int dx, int dy);
    void setTool(Tool t);
    void keyboard(bool editor);
    void drawTools();
    void gameAction(int key);
    void update();
    void close() {
        cancelScan = true;
        interrupt = true;
        if (coverTask.valid())
            coverTask.wait();
        if (task.valid()) {
            if (page == Starting && media::stage)
                LiInterruptConnection();
            bool ok = task.get();
            if (page == Pairing || (page == Stopping && origin == Pairing))
                unlink(pinPath(host.address).c_str());
            if (ok && (page == Starting || (page == Stopping && origin == Starting)))
                live = true;
        }
        stopLive();
    }
};
#include "panels.inl"
#include "events.inl"
