#pragma once
#include "media.h"
#include "preferences.h"
extern "C" {
#include <client.h>
#include <http.h>
int rgds_verify_move(char *, const char *);
int rgds_current(PSERVER_DATA);
int rgds_asset(PSERVER_DATA, int, PHTTP_DATA);
#include <errors.h>
}
#include <arpa/inet.h>
#include <openssl/rand.h>
#include <fstream>
#include <vector>
#include <thread>
#include <algorithm>
#include <cstdio>
#include <sys/stat.h>

inline std::atomic<bool> interrupt{false};
extern "C" int cancelled() {
    return interrupt.load();
}

struct Game {
    int id;
    std::string name;
};
struct Host {
    SERVER_DATA server{};
    STREAM_CONFIGURATION config{};
    std::string address, error;
    std::vector<Game> games;
    char pin[5]{};

    bool fail(const char *reason) {
        error = reason;
        return false;
    }
    bool connect() {
        in_addr ip{};
        if (inet_pton(AF_INET, address.c_str(), &ip) != 1)
            return fail("Enter an IPv4 address");
        mkdir("data", 0700);
        if (gs_init(&server, address.data(), 47989, "data", 0, true) != GS_OK)
            return fail(gs_error && std::string(gs_error) == "Sunshine key changed"
                            ? gs_error
                            : "Check the address and Sunshine");

        if (!server.paired) {
            unsigned short n;
            do {
                if (RAND_bytes((unsigned char *)&n, sizeof(n)) != 1)
                    return fail("PIN generation failed");
            } while (n >= 60000);
            snprintf(pin, sizeof(pin), "%04u", unsigned(n % 10000));
        }
        return true;
    }
    bool status() {
        int running = rgds_current(&server);
        if (running == -2)
            return fail("Pairing revoked");
        if (running < 0)
            return fail(gs_error && string(gs_error) == "Sunshine key changed"
                            ? gs_error
                            : "Could not verify the session");
        server.currentGame = running;
        return true;
    }
    bool check(int expected) {
        return status() && (server.currentGame == expected || fail("Session changed. Refresh the library"));
    }
    bool list() {
        if (!server.paired) {
            if (interrupt)
                return false;
            auto started = std::chrono::steady_clock::now();
            int rc = gs_pair(&server, pin);
            if (rc == GS_IO_ERROR)
                return fail("Could not save the pairing key");
            if (rc != GS_OK) {
                if (std::chrono::steady_clock::now() - started >= std::chrono::seconds(145))
                    return fail("PIN expired. Retry for a new code.");
                if (gs_error && string(gs_error) == "Pairing failed")
                    return fail("Pairing refused. Check the PIN and retry.");
                return fail("Pairing interrupted. Check Sunshine.");
            }
        }
        if (interrupt || !status())
            return false;
        PAPP_LIST list = nullptr;
        if (gs_applist(&server, &list) != GS_OK)
            return fail("Could not read the app list");
        std::vector<Game> fresh;
        std::set<int> ids;
        for (auto app = list; app;) {
            if (app->name && app->id > 0 && fresh.size() < 1024 && ids.insert(app->id).second)
                fresh.push_back({app->id, cleanLabel(app->name)});
            auto next = app->next;
            free(app->name);
            free(app);
            app = next;
        }
        std::reverse(fresh.begin(), fresh.end());
        games = std::move(fresh);
        if (server.currentGame && !idsInList(server.currentGame))
            games.push_back({server.currentGame, "Current session"});
        return true;
    }
    bool idsInList(int id) const {
        return std::any_of(games.begin(), games.end(), [&](const Game &g) { return g.id == id; });
    }
    bool launch(int index, Profile profile) {
        LiInitializeStreamConfiguration(&config);
        config.width = profile.w;
        config.height = profile.h;
        config.fps = profile.fps;
        config.bitrate = profile.kbps;
        config.packetSize = 1024;
        config.streamingRemotely = STREAM_CFG_AUTO;
        config.audioConfiguration = AUDIO_CONFIGURATION_STEREO;
        config.supportedVideoFormats = VIDEO_FORMAT_H264;
        config.encryptionFlags = ENCFLG_ALL;
        config.colorSpace = COLORSPACE_REC_709;
        // Sunshine honors the requested mode on launch and resume when SOPS is set.
        if (gs_start_app(&server, &config, games.at(index).id, profile.matchDisplay, profile.hostAudio, 1) !=
            GS_OK)
            return fail("Sunshine could not start this app");
        if (interrupt)
            return false;
        if (media::start(server.serverInfo, config) != 0)
            return fail("Stream setup failed");
        return true;
    }
};
