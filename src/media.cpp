#include "media.h"
extern "C" {
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <opus/opus_multistream.h>
}
#include <algorithm>
#include <mutex>
#include <vector>
#include <fstream>
#include <cstdio>
#include <chrono>

namespace media {
std::atomic<int> frames{0}, samples{0}, ended{0}, stage{0};
std::atomic<bool> sound{false};
std::atomic<int> gain{10}, decodeUs{0}, skips{0}, frameWidth{0}, frameHeight{0};
static AVCodecContext *codec;
static AVFrame *frame;
static AVPacket *packet;
static SwsContext *scale;
static std::mutex lock;
static std::vector<uint32_t> next, ready, front;
static int screenW, screenH, outW, outH, displayed;
static SDL_AudioDeviceID device;
static OpusMSDecoder *opus;
static int channels, frameSamples;
static std::vector<int16_t> pcm;
static CONNECTION_LISTENER_CALLBACKS callbacks;
static DECODER_RENDERER_CALLBACKS video;
static AUDIO_RENDERER_CALLBACKS audio;

void configure(int width, int height) {
    metrics.begin();
    screenW = width;
    screenH = height;
    displayed = 0;
    skips = 0;
    decodeUs = 0;
    frameWidth = 0;
    frameHeight = 0;
    frames = 0;
    samples = 0;
    ended = 0;
    stage = 0;
}
static void releaseVideo() {
    avcodec_free_context(&codec);
    av_frame_free(&frame);
    av_packet_free(&packet);
    sws_freeContext(scale);
    scale = nullptr;
}
static int setup(int format, int w, int h, int, void *, int) {
    if (format != VIDEO_FORMAT_H264 || w < 1 || h < 1 || w > 1920 || h > 1080)
        return -1;
    const AVCodec *decoder = avcodec_find_decoder(AV_CODEC_ID_H264);
    codec = avcodec_alloc_context3(decoder);
    frame = av_frame_alloc();
    packet = av_packet_alloc();
    if (!decoder || !codec || !frame || !packet) {
        releaseVideo();
        return -1;
    }
    codec->thread_type = FF_THREAD_SLICE;
    codec->thread_count = 3;
    codec->flags |= AV_CODEC_FLAG_LOW_DELAY;
    codec->max_pixels = 2048 * 1152;
    if (avcodec_open2(codec, decoder, nullptr) < 0) {
        releaseVideo();
        return -1;
    }
    outW = std::min(screenW, screenH * w / h);
    outH = std::min(screenH, screenW * h / w);
    for (auto b : {&next, &ready, &front})
        b->resize(outW * outH + 64);
    return 0;
}
static int submit(PDECODE_UNIT unit) {
    if (unit->fullLength <= 0 || unit->fullLength > 8 * 1024 * 1024)
        return DR_NEED_IDR;
    auto began = std::chrono::steady_clock::now();
    av_packet_unref(packet);
    if (av_new_packet(packet, unit->fullLength) < 0)
        return DR_NEED_IDR;
    int n = 0;
    for (auto p = unit->bufferList; p; p = p->next) {
        if (p->length < 0 || p->length > unit->fullLength - n)
            return DR_NEED_IDR;
        memcpy(packet->data + n, p->data, p->length);
        n += p->length;
    }
    if (n != unit->fullLength || avcodec_send_packet(codec, packet) < 0)
        return DR_NEED_IDR;
    int rc;
    while ((rc = avcodec_receive_frame(codec, frame)) == 0) {
        scale = sws_getCachedContext(scale, frame->width, frame->height, (AVPixelFormat)frame->format, outW,
                                     outH, AV_PIX_FMT_BGRA, SWS_FAST_BILINEAR, nullptr, nullptr, nullptr);
        if (!scale)
            return DR_NEED_IDR;
        uint8_t *dst[] = {reinterpret_cast<uint8_t *>(next.data()), nullptr, nullptr, nullptr};
        int pitch[] = {outW * 4, 0, 0, 0};
        if (sws_scale(scale, frame->data, frame->linesize, 0, frame->height, dst, pitch) != outH)
            return DR_NEED_IDR;
        // Keep just the newest decoded frame. Never hold the lock while scaling or presenting.
        std::lock_guard<std::mutex> guard(lock);
        frameWidth = frame->width;
        frameHeight = frame->height;
        int us =
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - began)
                .count();
        if (metrics.enabled)
            metrics.decode.add(us);
        decodeUs = frames ? (decodeUs * 7 + us) / 8 : us;
        next.swap(ready);
        ++frames;
    }
    return rc == AVERROR(EAGAIN) ? DR_OK : DR_NEED_IDR;
}
bool draw(SDL_Surface *screen) {
    {
        std::lock_guard<std::mutex> guard(lock);
        if (!frames || displayed == frames)
            return false;
        skips += frames - displayed - 1;
        front.swap(ready);
        displayed = frames;
    }
    auto *img =
        SDL_CreateRGBSurfaceWithFormatFrom(front.data(), outW, outH, 32, outW * 4, SDL_PIXELFORMAT_ARGB8888);
    if (!img)
        return false;
    SDL_SetSurfaceBlendMode(img, SDL_BLENDMODE_NONE);
    SDL_Rect r{(screenW - outW) / 2, (screenH - outH) / 2, outW, outH};
    int result = SDL_BlitSurface(img, nullptr, screen, &r);
    SDL_FreeSurface(img);
    return result == 0;
}
// Called on the SDL thread. front is stable until the next draw().
bool magnify(SDL_Surface *screen, SDL_Rect dst, int x, int y, int zoom) {
    if (!displayed || front.empty())
        return false;
    auto *img =
        SDL_CreateRGBSurfaceWithFormatFrom(front.data(), outW, outH, 32, outW * 4, SDL_PIXELFORMAT_ARGB8888);
    if (!img)
        return false;
    SDL_SetSurfaceBlendMode(img, SDL_BLENDMODE_NONE);
    int w = std::min(outW, dst.w / zoom), h = std::min(outH, dst.h / zoom);
    SDL_Rect src{std::clamp(x * outW / 640 - w / 2, 0, outW - w),
                 std::clamp(y * outH / 480 - h / 2, 0, outH - h), w, h};
    bool ok = SDL_BlitScaled(img, &src, screen, &dst) == 0;
    SDL_FreeSurface(img);
    return ok;
}
static int audioInit(int, POPUS_MULTISTREAM_CONFIGURATION cfg, void *, int) {
    channels = cfg->channelCount;
    frameSamples = cfg->samplesPerFrame;
    int err = 0;
    opus = opus_multistream_decoder_create(cfg->sampleRate, channels, cfg->streams, cfg->coupledStreams,
                                           cfg->mapping, &err);
    if (!opus)
        return -1;
    pcm.resize(frameSamples * channels);
    SDL_AudioSpec spec{};
    spec.freq = cfg->sampleRate;
    spec.channels = channels;
    spec.format = AUDIO_S16SYS;
    spec.samples = 512;
    device = SDL_OpenAudioDevice(nullptr, 0, &spec, nullptr, 0);
    if (device)
        SDL_PauseAudioDevice(device, 0);
    sound = device != 0;
    return 0; // Video remains usable if the audio device is busy.
}
static void play(char *data, int len) {
    int count = opus_multistream_decode(opus, reinterpret_cast<unsigned char *>(data), len, pcm.data(),
                                        frameSamples, 0);
    if (count <= 0)
        return;
    samples += count;
    if (!device)
        return;
    if (SDL_GetQueuedAudioSize(device) > 48000 * channels * 2U / 12) {
        SDL_ClearQueuedAudio(device);
        ++metrics.audioResets;
    }
    int volume = gain.load();
    if (!volume) {
        SDL_ClearQueuedAudio(device);
        return;
    }
    if (volume < 10)
        for (int i = 0; i < count * channels; i++)
            pcm[i] = int(pcm[i]) * volume / 10;
    SDL_QueueAudio(device, pcm.data(), count * channels * 2);
}
static void releaseAudio() {
    if (device)
        SDL_CloseAudioDevice(device);
    device = 0;
    sound = false;
    if (opus)
        opus_multistream_decoder_destroy(opus);
    opus = nullptr;
}
int start(SERVER_INFORMATION &server, STREAM_CONFIGURATION &config) {
    LiInitializeConnectionCallbacks(&callbacks);
    callbacks.stageStarting = [](int n) { stage = n; };
    callbacks.connectionTerminated = [](int n) { ended = n ? n : 1; };
    LiInitializeVideoCallbacks(&video);
    video.setup = setup;
    video.submitDecodeUnit = submit;
    video.cleanup = releaseVideo;
    video.capabilities = CAPABILITY_SLICES_PER_FRAME(3);
    LiInitializeAudioCallbacks(&audio);
    audio.init = audioInit;
    audio.cleanup = releaseAudio;
    audio.decodeAndPlaySample = play;
    return LiStartConnection(&server, &config, &callbacks, &video, &audio, nullptr, 0, nullptr, 0);
}
void stop() {
    bool interrupted = ended != 0;
    LiStopConnection();
    metrics.report(skips, interrupted);
}
int selfTest(const char *path, bool native) {
    std::ifstream f(path, std::ios::binary);
    std::vector<char> bytes((std::istreambuf_iterator<char>(f)), {});
    if (bytes.empty() ||
        setup(VIDEO_FORMAT_H264, native ? screenW : 640, native ? screenH : 360, 30, nullptr, 0))
        return 1;
    LENTRY entry{};
    entry.data = bytes.data();
    entry.length = bytes.size();
    DECODE_UNIT unit{};
    unit.bufferList = &entry;
    unit.fullLength = entry.length;
    auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < 60; i++)
        if (submit(&unit) != DR_OK)
            break;
    double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    auto *s = SDL_CreateRGBSurfaceWithFormat(0, screenW, screenH, 32, SDL_PIXELFORMAT_ARGB8888);
    bool ok = s && draw(s) && !draw(s) && frames == 60 && front[0] != front[outW - 1];
    if (native)
        ok = ok && outW == screenW && outH == screenH && codec->width == outW && codec->height == outH;
    if (ok) {
        auto before = Timings::Clock::now();
        ok = magnify(s, {0, 0, 320, 180}, 639, 479, 3) && skips == 59;
        metrics.presented(before);
        if (metrics.enabled)
            ok = ok && metrics.decode.n == 60 && metrics.present.n == 1 &&
                 metrics.decode.percentile(50) <= metrics.decode.percentile(95);
    }
    if (s)
        SDL_FreeSurface(s);
    printf("H264 %dx%d, %d frames, %.1f ms/frame incl. scale, %s\n", outW, outH, int(frames), 1000 * dt / 60,
           ok ? "PASS" : "FAIL");
    releaseVideo();
    return !ok;
}
} // namespace media
