#pragma once
#include "metrics.h"
#include <SDL.h>
#include <Limelight.h>
#include <array>
#include <atomic>
#include <string>
struct Profile {
    int w, h, kbps;
    bool matchDisplay;
    bool hostAudio = false;
    int fps = 30;
};
// The SDL surface stacks two panels. Only the upper panel receives video.
inline constexpr auto streamProfiles(int width, int panelHeight) {
    return std::array<Profile, 4>{{{width, panelHeight, width >= 1024 ? 6000 : 2400, true},
                                   {640, 360, 1600, false},
                                   {854, 480, 3000, false},
                                   {1024, 576, 4500, false}}};
}
namespace media {
inline Timings metrics;
extern std::atomic<int> frames, samples, ended, stage;
extern std::atomic<bool> sound;
extern std::atomic<int> gain, decodeUs, skips, frameWidth, frameHeight;
bool magnify(SDL_Surface *, SDL_Rect, int, int, int);
void configure(int width, int height);
bool draw(SDL_Surface *screen);
int start(SERVER_INFORMATION &server, STREAM_CONFIGURATION &config);
void stop();
int selfTest(const char *path, bool native);
} // namespace media
