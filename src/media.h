#pragma once
#include <SDL.h>
#include <Limelight.h>
#include <atomic>
#include <string>
struct Profile { int w,h,kbps; };
inline constexpr Profile profiles[]={{640,360,1600},{854,480,3000},{1024,576,4500}};
namespace media {
extern std::atomic<int> frames, samples, ended, stage;
extern std::atomic<bool> sound;
void configure(int width,int height);
bool draw(SDL_Surface* screen);
int start(SERVER_INFORMATION& server,STREAM_CONFIGURATION& config);
void stop();
int selfTest(const char* path);
}
