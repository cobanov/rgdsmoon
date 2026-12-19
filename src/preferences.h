#pragma once
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <vector>

namespace fs = std::filesystem;
using std::string;
inline bool validAddress(const string &address) {
    in_addr ip{};
    if (address.size() > 15 || inet_pton(AF_INET, address.c_str(), &ip) != 1)
        return false;
    unsigned first = ntohl(ip.s_addr) >> 24;
    return first > 0 && first < 224 && first != 127 && address.find('\0') == string::npos;
}
inline bool macValid(const string &s) {
    if (s.size() != 12 || s == "000000000000")
        return false;
    return s.find_first_not_of("0123456789ABCDEFabcdef") == string::npos &&
           !(std::stoi(s.substr(0, 2), nullptr, 16) & 1);
}
inline string pinPath(const string &ip) {
    return "data/host-" + ip + ".pub";
}
inline bool pinned(const string &ip) {
    return validAddress(ip) && access(pinPath(ip).c_str(), F_OK) == 0;
}
inline bool atomicSave(const string &path, const string &bytes) {
    string tmp = path + ".XXXXXX";
    int fd = mkstemp(tmp.data());
    if (fd < 0)
        return false;
    size_t n = 0;
    while (n < bytes.size()) {
        ssize_t count = write(fd, bytes.data() + n, bytes.size() - n);
        if (count < 0 && errno == EINTR)
            continue;
        if (count <= 0)
            break;
        n += count;
    }
    bool ok = n == bytes.size() && fsync(fd) == 0;
    if (close(fd) || !ok || rename(tmp.c_str(), path.c_str())) {
        unlink(tmp.c_str());
        return false;
    }
    int dir = open(fs::path(path).parent_path().c_str(), O_RDONLY | O_DIRECTORY);
    if (dir >= 0) {
        fsync(dir);
        close(dir);
    }
    return true;
}
enum Option {
    Resolution,
    Bitrate,
    MatchPC,
    Volume,
    Muted,
    HostSound,
    Speed,
    Tap,
    Reverse,
    Absolute,
    SwapAB,
    SwapXY,
    SwapShoulders,
    InvertY,
    Deadzone,
    Chord,
    Compact,
    Remember,
    Reconnect,
    FrameRate,
    OptionsCount
};
struct OptionSpec {
    const char *label;
    int max, initial;
};
inline constexpr std::array<OptionSpec, OptionsCount> specs{{{"Resolution", 3, 0},
                                                             {"Bitrate", 20, 0},
                                                             {"Match PC display", 2, 0},
                                                             {"Volume", 10, 10},
                                                             {"Mute", 1, 0},
                                                             {"Play on PC", 1, 0},
                                                             {"Pointer speed", 8, 4},
                                                             {"Tap to click", 1, 1},
                                                             {"Reverse scrolling", 1, 0},
                                                             {"Absolute pointer", 1, 0},
                                                             {"Swap A / B", 1, 0},
                                                             {"Swap X / Y", 1, 0},
                                                             {"Swap L/R and ZL/ZR", 1, 0},
                                                             {"Invert stick Y", 1, 0},
                                                             {"Stick dead zone", 5, 0},
                                                             {"Menu shortcut", 2, 0},
                                                             {"Show status", 1, 1},
                                                             {"Remember last PC", 1, 1},
                                                             {"Auto reconnect", 1, 0},
                                                             {"Frame rate", 2, 0}}};
using Settings = std::array<int, OptionsCount>;
inline Settings defaults(bool inherit = false) {
    Settings s{};
    for (int i = 0; i < OptionsCount; i++)
        s[i] = inherit ? -1 : specs[i].initial;
    return s;
}
struct Item {
    string title;
    bool star = false;
    int64_t played = 0;
};
struct Computer {
    int id = 0;
    string ip, name, mac;
    int64_t success = 0;
    Settings overrides = defaults(true);
    std::map<int, Item> apps;
    void recent(int app, const string &title, int64_t now) {
        auto &item = apps[app];
        item.title = title;
        for (auto &entry : apps)
            now = std::max(now, entry.second.played + 1);
        item.played = now;
        std::vector<std::pair<int64_t, int>> order;
        for (auto &[id, it] : apps)
            if (it.played)
                order.emplace_back(it.played, id);
        std::sort(order.rbegin(), order.rend());
        for (size_t i = 8; i < order.size(); ++i)
            apps[order[i].second].played = 0;
        prune();
    }
    void prune() {
        for (auto i = apps.begin(); i != apps.end();)
            if (!i->second.played && !i->second.star)
                i = apps.erase(i);
            else
                ++i;
    }
};
inline string cleanLabel(string name, size_t max = 128) {
    for (auto &c : name)
        if ((unsigned char)c < 32 || c == 127)
            c = ' ';
    if (name.size() > max) {
        while (max && ((unsigned char)name[max] & 0xc0) == 0x80)
            --max;
        name.resize(max);
    }
    return name;
}
struct Preferences {
    static constexpr auto file = "data/computers.conf";
    static constexpr int limit = 32;
    Settings global = defaults();
    int last = 0, preferred = 0, nextId = 1, removing = 0;
    bool readOnly = false;
    std::vector<Computer> pcs;
    Computer *find(int id) {
        for (auto &p : pcs)
            if (p.id == id)
                return &p;
        return nullptr;
    }
    int byAddress(const string &ip) const {
        for (auto &p : pcs)
            if (p.ip == ip)
                return p.id;
        return 0;
    }
    int selected() const {
        return preferred ? preferred : global[Remember] && last ? last : pcs.empty() ? 0 : pcs.front().id;
    }
    Settings effective(int id) {
        Settings values = global;
        if (auto *p = find(id))
            for (int i = 0; i < OptionsCount; i++)
                if (p->overrides[i] >= 0)
                    values[i] = p->overrides[i];
        return values;
    }
    int add(const string &ip, const string &name = "") {
        if (!validAddress(ip) || byAddress(ip) || pcs.size() >= limit || nextId >= 1000000000)
            return 0;
        auto &p = pcs.emplace_back();
        p.id = nextId++;
        p.ip = ip;
        p.name = name.empty() ? ip : cleanLabel(name, 32);
        return p.id;
    }
    string encode() const {
        std::ostringstream o;
        o << "RGDSM 2 " << nextId << ' ' << last << ' ' << preferred << ' ' << removing << ' ' << pcs.size()
          << '\n';
        auto writeSettings = [&](const Settings &s) {
            for (int x : s)
                o << x << ' ';
            o << '\n';
        };
        writeSettings(global);
        for (auto &p : pcs) {
            o << p.id << ' ' << p.ip << ' ' << std::quoted(p.name) << ' ' << std::quoted(p.mac) << ' '
              << p.success << ' ' << p.apps.size() << '\n';
            writeSettings(p.overrides);
            for (auto &[id, it] : p.apps)
                o << id << ' ' << it.star << ' ' << it.played << ' ' << std::quoted(it.title) << '\n';
        }
        o << "END\n";
        return o.str();
    }
    static constexpr int maxBytes = 2 * 1024 * 1024;
    bool parse(const string &bytes) {
        if (bytes.size() > maxBytes || bytes.find('\0') != string::npos)
            return false;
        std::istringstream in(bytes);
        string magic;
        int version, n;
        if (!(in >> magic >> version >> nextId >> last >> preferred >> removing >> n) || magic != "RGDSM" ||
            (version != 1 && version != 2) || nextId < 1 || nextId > 1000000000 || n < 0 || n > limit)
            return false;
        auto settings = [&](Settings &s, int low) {
            // v1 ends after Reconnect. Older profiles inherit the panel default.
            s = defaults(low < 0);
            const int count = version == 1 ? FrameRate : OptionsCount;
            for (int i = 0; i < count; i++)
                if (!(in >> s[i]) || s[i] < low || s[i] > specs[i].max)
                    return false;
            return true;
        };
        if (!settings(global, 0))
            return false;
        for (int i = 0; i < n; i++) {
            Computer p;
            int count;
            if (!(in >> p.id >> p.ip >> std::quoted(p.name) >> std::quoted(p.mac) >> p.success >> count) ||
                p.id < 1 || p.id >= nextId || find(p.id) || byAddress(p.ip) || !validAddress(p.ip) ||
                p.name.empty() || cleanLabel(p.name, 32) != p.name || (!p.mac.empty() && !macValid(p.mac)) ||
                p.success < 0 || count < 0 || count > 256 || !settings(p.overrides, -1) ||
                p.overrides[Remember] != -1)
                return false;
            for (int j = 0; j < count; j++) {
                int id;
                Item item;
                if (!(in >> id >> item.star >> item.played >> std::quoted(item.title)) || id < 1 ||
                    p.apps.count(id) || item.played < 0 || item.played > 99999999999LL ||
                    cleanLabel(item.title) != item.title)
                    return false;
                p.apps.emplace(id, item);
            }
            pcs.push_back(std::move(p));
        }
        if (!(in >> magic) || magic != "END" || !(in >> std::ws).eof())
            return false;
        return (!preferred || find(preferred)) && (!last || find(last)) && (!removing || find(removing));
    }
    bool save() const {
        if (readOnly)
            return false;
        auto bytes = encode();
        return Preferences{}.parse(bytes) && atomicSave(file, bytes);
    }
    // Only call after the original key authenticated this candidate.
    bool moveVerified(int id, const string &ip, const string &name, const string &mac) {
        auto *p = find(id);
        if (readOnly || !p || !validAddress(ip) || byAddress(ip) || pinned(ip) || !pinned(p->ip))
            return false;
        string old = pinPath(p->ip), target = pinPath(ip);
        std::error_code ec;
        if (!fs::copy_file(old, target, fs::copy_options::none, ec))
            return false;
        auto next = *this;
        auto &updated = *next.find(id);
        updated.ip = ip;
        updated.name = name.empty() ? ip : name;
        updated.mac = mac;
        if (!next.save()) {
            unlink(target.c_str());
            return false;
        }
        *this = std::move(next);
        // An interrupted move can leave an extra pin, never a missing current pin.
        unlink(old.c_str());
        return true;
    }
    // Record the deletion before removing a trust file. Never re-import a tombstone.
    bool forget(int id) {
        auto *p = find(id);
        if (!p || readOnly || (removing && removing != id))
            return false;
        int previous = removing;
        removing = id;
        if (!save()) {
            removing = previous;
            return false;
        }
        if (unlink(pinPath(p->ip).c_str()) && errno != ENOENT)
            return false;
        std::error_code ec;
        fs::remove_all("data/art/" + std::to_string(id), ec);
        if (ec)
            return false;
        Preferences after = *this;
        if (after.last == id)
            after.last = 0;
        if (after.preferred == id)
            after.preferred = 0;
        after.removing = 0;
        after.pcs.erase(
            std::remove_if(after.pcs.begin(), after.pcs.end(), [id](auto &x) { return x.id == id; }),
            after.pcs.end());
        if (!after.save())
            return false;
        *this = std::move(after);
        return true;
    }
    bool load() {
        *this = Preferences{};
        if (mkdir("data", 0700) && errno != EEXIST) {
            readOnly = true;
            return false;
        }
        struct stat st{};
        if (!lstat(file, &st)) {
            Preferences tmp;
            std::ifstream f(file, std::ios::binary);
            if (!S_ISREG(st.st_mode) || st.st_size > maxBytes || !f) {
                readOnly = true;
                return false;
            }
            string data(st.st_size, 0);
            if (!f.read(data.data(), data.size()) || !tmp.parse(data)) {
                readOnly = true;
                return false;
            }
            *this = std::move(tmp);
            if (removing && !forget(removing)) {
                readOnly = true;
                return false;
            }
            return true;
        }
        if (errno != ENOENT) {
            readOnly = true;
            return false;
        }
        string old;
        std::ifstream legacy("data/last-host");
        legacy >> std::setw(17) >> old;
        if (validAddress(old))
            add(old);
        std::error_code ec;
        for (fs::directory_iterator i("data", ec), end; i != end && !ec; i.increment(ec)) {
            auto name = i->path().filename().string();
            if (name.size() > 9 && name.find("host-") == 0 && name.substr(name.size() - 4) == ".pub") {
                auto ip = name.substr(5, name.size() - 9);
                if (validAddress(ip) && !byAddress(ip) && !add(ip)) {
                    readOnly = true;
                    return false;
                }
            }
        }
        if (ec || !save()) {
            readOnly = true;
            return false;
        }
        return true;
    }
};
