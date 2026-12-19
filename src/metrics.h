#pragma once
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <cstdio>
#include <fstream>
#include <string>

// Thread ownership is split between decode and SDL. Read totals only after
// stopping the connection. Each 100 us histogram saturates at 500 ms.
struct Timings {
    using Clock = std::chrono::steady_clock;
    struct Distribution {
        std::array<unsigned, 5001> bins{};
        unsigned n = 0;
        void add(int us) {
            ++bins[std::clamp(us / 100, 0, 5000)];
            ++n;
        }
        double percentile(unsigned p) const {
            if (!n)
                return -1;
            unsigned goal = (n * p + 99) / 100, seen = 0;
            for (size_t i = 0; i < bins.size(); i++)
                if ((seen += bins[i]) >= goal)
                    return i / 10.0;
            return 500;
        }
    };
    Distribution decode, present;
    bool enabled = false;
    Clock::time_point started{};
    int initialKiB = -1, audioResets = 0;
    static int rss() {
        std::ifstream file("/proc/self/status");
        std::string line;
        while (std::getline(file, line))
            if (line.rfind("VmRSS:", 0) == 0)
                return std::atoi(line.c_str() + 6);
        return -1;
    }
    void begin() {
        *this = {};
        const char *value = std::getenv("RGDSMOON_METRICS");
        enabled = value && std::string(value) == "1";
        if (enabled)
            initialKiB = rss();
    }
    void presented(Clock::time_point before) {
        if (!enabled)
            return;
        if (!present.n)
            started = before;
        present.add(
            int(std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - before).count()));
    }
    void report(int skips, bool interrupted) {
        if (!enabled)
            return;
        double seconds = present.n ? std::chrono::duration<double>(Clock::now() - started).count() : 0;
        std::printf("metrics seconds=%.2f decoded=%u shown=%u fps=%.2f decode_p50_ms=%.1f decode_p95_ms=%.1f "
                    "present_p50_ms=%.1f present_p95_ms=%.1f skips=%d audio_queue_resets=%d "
                    "start_rss_kib=%d end_rss_kib=%d interrupted=%d\n",
                    seconds, decode.n, present.n, seconds ? present.n / seconds : 0, decode.percentile(50),
                    decode.percentile(95), present.percentile(50), present.percentile(95), skips, audioResets,
                    initialKiB, rss(), int(interrupted));
        std::fflush(stdout);
    }
};
