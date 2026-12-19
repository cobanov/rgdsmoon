// Exercise the actual launch/resume query builder without a PC, keys or a network.
#include "../src/controls.h"
extern "C" {
#include <http.h>
}

static std::string expectedMode;
static bool resume, match, checked, audio;
extern "C" int __wrap_http_request(char *url, PHTTP_DATA) {
    const std::string query(url);
    checked = query.find(resume ? "/resume?" : "/launch?") != std::string::npos &&
              query.find("&mode=" + expectedMode + "&") != std::string::npos &&
              query.find(audio ? "&localAudioPlayMode=1&" : "&localAudioPlayMode=0&") != std::string::npos &&
              query.find(match ? "&sops=1&" : "&sops=0&") != std::string::npos;
    return GS_FAILED; // Stop before any streaming or pairing.
}
int media::start(SERVER_INFORMATION &, STREAM_CONFIGURATION &) {
    std::abort();
}

int main() {
    Host h;
    h.games = {{1, "Desktop"}};
    h.server.unsupported = true;
    h.address = "127.0.0.1";
    h.server.serverInfo.address = h.address.data();
    for (int width : {640, 1024})
        for (bool continuing : {false, true}) {
            resume = continuing;
            h.server.currentGame = resume ? 1 : 0;
            int i = 0;
            for (auto p : streamProfiles(width, width * 3 / 4)) {
                const char *modes[] = {width == 640 ? "640x480x30" : "1024x768x30", "640x360x30",
                                       "854x480x30", "1024x576x30"};
                match = i == 0;
                expectedMode = modes[i++];
                checked = false;
                audio = false;
                if (h.launch(0, p) || !checked || h.config.bitrate != p.kbps)
                    return 1;
                Settings s = defaults();
                auto automatic = videoProfile(s, width, width * 3 / 4, i - 1);
                if (automatic.fps != (width == 1024 ? 60 : 30))
                    return 1;
                s[FrameRate] = 2;
                expectedMode.replace(expectedMode.size() - 2, 2, "60");
                s[Resolution] = i - 1;
                s[HostSound] = 1;
                s[Bitrate] = 3;
                s[MatchPC] = match ? 2 : 1;
                audio = true;
                match = !match;
                checked = false;
                if (h.launch(0, videoProfile(s, width, width * 3 / 4)) || !checked ||
                    h.config.bitrate != 3000 || h.config.fps != 60)
                    return 1;
                s[FrameRate] = 1;
                expectedMode.replace(expectedMode.size() - 2, 2, "30");
                checked = false;
                if (h.launch(0, videoProfile(s, width, width * 3 / 4)) || !checked || h.config.fps != 30)
                    return 1;
            }
        }
    puts("Launch and resume passed for both native panels and all fallback modes.");
}
