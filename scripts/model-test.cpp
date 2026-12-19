// Disposable model tests. Never touch an installed data directory.
#include "../src/network.h"
#include <csignal>
#include <sys/resource.h>
#include <sys/wait.h>
#include <iostream>
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            std::cerr << "Failed line " << __LINE__ << " " #x "\n";                                          \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)
int main() {
    char base[] = "/tmp/rgdsmoon-test.XXXXXX";
    CHECK(mkdtemp(base) && chdir(base) == 0);
    struct Cleanup {
        string path;
        ~Cleanup() {
            chdir("/");
            fs::remove_all(path);
        }
    } clean{base};
    Preferences old;
    CHECK(old.parse("RGDSM 1 2 1 0 0 1\n"
                    "0 0 0 9 0 0 4 1 0 0 0 0 0 0 0 0 1 1 0\n"
                    "1 192.0.2.1 \"Desktop\" \"\" 0 1\n"
                    "-1 3 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1\n"
                    "1 1 42 \"Game\"\nEND\n"));
    CHECK(old.global[FrameRate] == 0 && old.find(1)->overrides[FrameRate] == -1);
    CHECK(old.effective(1)[Bitrate] == 3 && old.effective(1)[Volume] == 9 && old.find(1)->apps.at(1).star);
    old.global[FrameRate] = 2;
    old.find(1)->overrides[FrameRate] = 1;
    Preferences upgraded;
    CHECK(upgraded.parse(old.encode()) && upgraded.global[FrameRate] == 2 && upgraded.effective(1)[FrameRate] == 1);
    Preferences db;
    CHECK(db.load() && db.pcs.empty() && !db.selected());
    fs::remove(db.file);
    const string a = "192.0.2.1", b = "192.0.2.2", c = "192.0.2.3";
    CHECK(atomicSave("data/last-host", a + "\n"));
    CHECK(atomicSave(pinPath(b), "fixture"));
    CHECK(atomicSave(pinPath(c), "other"));
    CHECK(atomicSave("data/host-invalid.pub", "invalid"));
    CHECK(db.load() && db.pcs.size() == 3 && !pinned(a) && pinned(b));
    int i = db.byAddress(a), j = db.byAddress(b), k = db.byAddress(c);
    CHECK(i && j && k && !db.add(a) && !db.add("224.0.0.1") && !db.add("127.0.0.1"));
    db.last = j;
    CHECK(db.selected() == j);
    db.preferred = k;
    CHECK(db.selected() == k);
    db.global[Bitrate] = 2;
    db.find(j)->overrides[Bitrate] = 4;
    CHECK(db.effective(j)[Bitrate] == 4 && db.effective(k)[Bitrate] == 2);
    db.find(j)->overrides[Bitrate] = -1;
    CHECK(db.effective(j)[Bitrate] == 2);
    auto &pc = *db.find(j);
    pc.apps[1].star = true;
    for (int n = 1; n <= 12; n++)
        pc.recent(n, "game", 100);
    CHECK(pc.apps.size() == 9 && pc.apps[1].star && !pc.apps[1].played);
    pc.recent(12, "renamed", 100);
    CHECK(pc.apps.size() == 9 && db.find(k)->apps.empty() && db.save());
    auto original = db.encode();
    CHECK(atomicSave("data/computers.conf.part", "truncated") && db.load() && db.encode() == original);
    Preferences invalid = db;
    invalid.global[Volume] = 99;
    CHECK(!invalid.save());
    invalid = db;
    invalid.last = 300;
    CHECK(!invalid.save());
    invalid = db;
    invalid.pcs[1].id = i;
    CHECK(!invalid.save());
    invalid = db;
    invalid.pcs[1].ip = a;
    CHECK(!invalid.save());
    struct rlimit limit{};
    CHECK(!getrlimit(RLIMIT_FSIZE, &limit));
    auto shortDisk = limit;
    shortDisk.rlim_cur = 10;
    signal(SIGXFSZ, SIG_IGN);
    CHECK(!setrlimit(RLIMIT_FSIZE, &shortDisk));
    db.global[Volume] = 2;
    CHECK(!db.save());
    CHECK(!setrlimit(RLIMIT_FSIZE, &limit));
    CHECK(db.load() && db.encode() == original);
    CHECK(chmod(base, 0755) == 0 && chmod("data", 0555) == 0);
    auto child = fork();
    CHECK(child >= 0);
    if (child == 0) {
        if (!geteuid() && setuid(65534))
            _exit(2);
        _exit(db.save() ? 1 : 0);
    }
    int status = 0;
    CHECK(waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 0);
    CHECK(chmod("data", 0700) == 0 && chmod(base, 0700) == 0);
    CHECK(db.load() && db.encode() == original);
    CHECK(db.forget(i) && db.load() && !db.byAddress(a) && db.pcs.size() == 2);
    fs::create_directories("data/art/" + std::to_string(j));
    db.removing = j;
    CHECK(db.save() && db.load() && !db.removing);
    CHECK(!pinned(b) && pinned(c) && db.pcs.size() == 1 && !db.last && db.preferred == k);
    CHECK(!fs::exists("data/art/" + std::to_string(j)));
    db.find(k)->apps[42] = {"Desktop", true, 8};
    CHECK(db.moveVerified(k, a, "Moved", "") && db.load() && db.byAddress(a) == k);
    CHECK(!pinned(c) && pinned(a) && db.find(k)->apps.at(42).star);
    for (auto bytes : {string("RGDSM 2 unknown\n"), original.substr(0, 68)}) {
        CHECK(atomicSave(db.file, bytes) && !db.load() && db.readOnly && !db.save());
        std::ifstream in(db.file);
        CHECK(string(std::istreambuf_iterator<char>(in), {}) == bytes);
    }
    CHECK(macValid("02AABBCCDDEE") && !macValid("010000000000") && !macValid("000000000000"));
    auto packet = net::magic("020304050607");
    for (int n = 0; n < 102; n++)
        CHECK(packet[n] == (n < 6 ? 255 : n % 6 + 2));
    net::Discovery scan;
    std::vector<unsigned char> dns = {0, 0, 128, 0, 0, 0, 0, 2, 0, 0, 0, 0};
    auto label = [&](string s) {
        dns.push_back(s.size());
        dns.insert(dns.end(), s.begin(), s.end());
    };
    label("Studio");
    label("_nvstream");
    label("_tcp");
    label("local");
    dns.insert(dns.end(), {0, 0, 33, 0, 1, 0, 0, 0, 10, 0, 16, 0, 0, 0, 0, 0xbb, 0x75});
    auto pointer = (unsigned char)dns.size();
    label("pc");
    label("local");
    dns.insert(dns.end(), {0, 192, pointer, 0, 1, 0, 1, 0, 0, 0, 10, 0, 4, 192, 0, 2, 9});
    for (size_t n = 0; n < dns.size(); n++)
        scan.read(dns.data(), n);
    CHECK(scan.results().empty());
    for (int n = 0; n < 3; n++)
        scan.read(dns.data(), dns.size());
    CHECK(scan.results().size() == 1 && scan.results().at("192.0.2.9") == "studio");
    const unsigned char loop[] = {192, 0};
    size_t at = 0;
    CHECK(net::Discovery::name(loop, 2, at).empty() && at > 2);
    puts("Migration, validation, interruption, preferences, history, deletion, discovery and Wake packet "
         "passed.");
}
