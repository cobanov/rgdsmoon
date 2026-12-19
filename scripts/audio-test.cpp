// Compile the callbacks here so the production executable has no test hooks.
#include "../src/media.cpp"
#include <cstdio>
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            std::fprintf(stderr, "Audio failure at line %d\n", __LINE__);                                    \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)

int main() {
    using namespace media;
    OPUS_MULTISTREAM_CONFIGURATION cfg{48000, 2, 1, 1, 240, {0, 1}};
    int error = 0;
    auto *encoder =
        opus_multistream_encoder_create(48000, 2, 1, 1, cfg.mapping, OPUS_APPLICATION_AUDIO, &error);
    CHECK(encoder && error == OPUS_OK);
    std::vector<int16_t> wave(480);
    for (int i = 0; i < 480; i++)
        wave[i] = int16_t((i / 2 % 48 - 24) * 900);
    unsigned char packetBytes[4096];
    auto send = [&] {
        int n = opus_multistream_encode(encoder, wave.data(), 240, packetBytes, sizeof packetBytes);
        if (n <= 0)
            return false;
        int prev = samples;
        play(reinterpret_cast<char *>(packetBytes), n);
        return samples - prev == 240;
    };
    SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);
    CHECK(SDL_Init(SDL_INIT_AUDIO) == 0);
    CHECK(audioInit(0, &cfg, nullptr, 0) == 0 && sound);
    SDL_PauseAudioDevice(device, 1);
    for (int i = 0; i < 36; i++)
        CHECK(send());
    CHECK(metrics.audioResets > 0 && SDL_GetQueuedAudioSize(device) <= 48000 * 4 / 12 + 960);
    gain = 0;
    CHECK(send() && SDL_GetQueuedAudioSize(device) == 0);
    gain = 1;
    CHECK(send() && SDL_GetQueuedAudioSize(device) == 960);
    int quiet = *std::max_element(pcm.begin(), pcm.end());
    gain = 10;
    CHECK(send() && quiet > 0 && *std::max_element(pcm.begin(), pcm.end()) > quiet * 5);
    releaseAudio();
    SDL_Quit();
    CHECK(audioInit(0, &cfg, nullptr, 0) == 0 && !sound && send());
    releaseAudio();
    opus_multistream_encoder_destroy(encoder);
    puts("Opus, local volume, mute, queue reset and missing audio device passed.");
}
