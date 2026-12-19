#pragma once
#include "preferences.h"
#include <poll.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <chrono>
#include <cstring>
#include <atomic>
#include <future>
#include <thread>

namespace net {
struct FD {
    int fd = -1;
    ~FD() {
        if (fd >= 0)
            close(fd);
    }
};
inline sockaddr_in endpoint(const string &ip, int port) {
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &a.sin_addr);
    return a;
}
// A single short reachability check. Never call gs_init or touch pairing data.
inline bool reachable(const string &ip) {
    if (!validAddress(ip))
        return false;
    FD s{socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0)};
    auto a = endpoint(ip, 47989);
    if (s.fd < 0)
        return false;
    if (!connect(s.fd, (sockaddr *)&a, sizeof a))
        return true;
    if (errno != EINPROGRESS)
        return false;
    pollfd entry{s.fd, POLLOUT, 0};
    int error = 0;
    socklen_t len = sizeof error;
    return poll(&entry, 1, 450) > 0 && !getsockopt(s.fd, SOL_SOCKET, SO_ERROR, &error, &len) && !error;
}
inline std::array<unsigned char, 102> magic(const string &mac) {
    std::array<unsigned char, 102> packet{};
    if (!macValid(mac))
        return packet;
    packet.fill(255);
    for (int i = 0; i < 96; i++)
        packet[i + 6] = std::stoi(mac.substr((i % 6) * 2, 2), nullptr, 16);
    return packet;
}
inline bool wake(const Computer &pc) {
    if (!validAddress(pc.ip) || !macValid(pc.mac))
        return false;
    ifaddrs *interfaces = nullptr;
    if (getifaddrs(&interfaces))
        return false;
    auto dst = endpoint(pc.ip, 9);
    bool found = false;
    for (auto *p = interfaces; p; p = p->ifa_next) {
        if (!p->ifa_addr || p->ifa_addr->sa_family != AF_INET || !p->ifa_netmask ||
            !(p->ifa_flags & IFF_BROADCAST) || !(p->ifa_flags & IFF_UP))
            continue;
        auto mask = ((sockaddr_in *)p->ifa_netmask)->sin_addr.s_addr;
        auto local = ((sockaddr_in *)p->ifa_addr)->sin_addr.s_addr;
        if (mask && ((local ^ dst.sin_addr.s_addr) & mask) == 0) {
            dst.sin_addr.s_addr = local | ~mask;
            found = true;
            break;
        }
    }
    freeifaddrs(interfaces);
    if (!found)
        return false;
    auto data = magic(pc.mac);
    int enable = 1;
    FD s{socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0)};
    return s.fd >= 0 && !setsockopt(s.fd, SOL_SOCKET, SO_BROADCAST, &enable, sizeof enable) &&
           sendto(s.fd, data.data(), data.size(), 0, (sockaddr *)&dst, sizeof dst) == (ssize_t)data.size();
}

// Only use a DNS-SD instance whose SRV target has a matching IPv4 record.
// Discovery results are suggestions. Authentication still uses the saved pin.
struct Discovery {
    std::map<string, string> targets, addresses;
    static string name(const unsigned char *b, size_t n, size_t &pos) {
        string value;
        size_t off = pos;
        bool jumped = false;
        for (int count = 0; count < 64 && off < n; count++) {
            int len = b[off++];
            if (!len) {
                if (!jumped)
                    pos = off;
                return value;
            }
            if ((len & 192) == 192 && off < n) {
                if (!jumped)
                    pos = off + 1;
                jumped = true;
                off = ((len & 63) << 8) | b[off];
                continue;
            }
            if (len > 63 || off + len > n || value.size() + len > 254)
                break;
            if (!value.empty())
                value += '.';
            for (int j = 0; j < len; j++)
                value += char(std::tolower(b[off++]));
        }
        pos = n + 1;
        return {};
    }
    void read(const unsigned char *b, size_t n) {
        if (n < 12 || !(b[2] & 128))
            return;
        auto u = [&](size_t i) { return int(b[i]) * 256 + b[i + 1]; };
        size_t at = 12;
        for (int i = 0; i < u(4); i++) {
            name(b, n, at);
            if (at + 4 > n)
                return;
            at += 4;
        }
        int total = u(6) + u(8) + u(10);
        const string suffix = "._nvstream._tcp.local";
        for (int i = 0; i < total && at < n; i++) {
            auto owner = name(b, n, at);
            if (at + 10 > n || owner.empty())
                return;
            int type = u(at), len = u(at + 8);
            at += 10;
            if (at + len > n)
                return;
            if (type == 1 && len == 4 && addresses.size() < 64) {
                char ip[INET_ADDRSTRLEN]{};
                if (inet_ntop(AF_INET, b + at, ip, sizeof ip) && validAddress(ip))
                    addresses[owner] = ip;
            }
            if (type == 33 && len > 6 && targets.size() < 64 && u(at + 4) == 47989 &&
                owner.size() > suffix.size() &&
                owner.compare(owner.size() - suffix.size(), suffix.size(), suffix) == 0) {
                size_t p = at + 6;
                auto host = name(b, n, p);
                if (p == at + len && !host.empty())
                    targets[host] = cleanLabel(owner.substr(0, owner.size() - suffix.size()), 32);
            }
            at += len;
        }
    }
    std::map<string, string> results() const {
        std::map<string, string> r;
        for (auto &[host, label] : targets)
            if (addresses.count(host))
                r[addresses.at(host)] = label;
        return r;
    }
};
inline std::map<string, string> discover(const std::atomic<bool> &cancel) {
    Discovery d;
    FD s{socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0)};
    if (s.fd < 0)
        return {};
    const unsigned char query[] = {0,   1,   0,   0,   0,   1,   0,   0,   0,   0,  0,    0,   9,
                                   '_', 'n', 'v', 's', 't', 'r', 'e', 'a', 'm', 4,  '_',  't', 'c',
                                   'p', 5,   'l', 'o', 'c', 'a', 'l', 0,   0,   12, 0x80, 1};
    auto dst = endpoint("224.0.0.251", 5353);
    using namespace std::chrono;
    auto end = steady_clock::now() + seconds(3);
    for (int i = 0; !cancel && steady_clock::now() < end; i++) {
        if (i == 0 || i == 15)
            sendto(s.fd, query, sizeof query, 0, (sockaddr *)&dst, sizeof dst);
        pollfd p{s.fd, POLLIN, 0};
        if (poll(&p, 1, 100) > 0) {
            unsigned char buf[4096];
            auto len = recv(s.fd, buf, sizeof buf, 0);
            if (len > 0)
                d.read(buf, len);
        }
    }
    return d.results();
}
} // namespace net
