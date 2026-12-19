#pragma once
#include "host.h"
#include <png.h>

namespace covers {
struct Image {
    int w = 0, h = 0;
    std::vector<unsigned char> pixels;
    void draw(SDL_Surface *screen, SDL_Rect area) {
        if (pixels.empty())
            return;
        SDL_Surface *s =
            SDL_CreateRGBSurfaceWithFormatFrom(pixels.data(), w, h, 32, 4 * w, SDL_PIXELFORMAT_RGBA32);
        if (!s)
            return;
        double factor = std::min(double(area.w) / w, double(area.h) / h);
        int a = int(w * factor), b = int(h * factor);
        SDL_Rect dst{area.x + (area.w - a) / 2, area.y + (area.h - b) / 2, a, b};
        SDL_BlitScaled(s, nullptr, screen, &dst);
        SDL_FreeSurface(s);
    }
};
inline Image decode(const string &bytes) {
    Image result;
    if (bytes.empty() || bytes.size() > 4 * 1024 * 1024)
        return result;
    png_image im{};
    im.version = PNG_IMAGE_VERSION;
    if (png_image_begin_read_from_memory(&im, bytes.data(), bytes.size()) && im.width <= 2048 &&
        im.height <= 2048 && im.width * im.height <= 2097152) {
        im.format = PNG_FORMAT_RGBA;
        result.pixels.resize(PNG_IMAGE_SIZE(im));
        if (png_image_finish_read(&im, nullptr, result.pixels.data(), 0, nullptr)) {
            result.w = im.width;
            result.h = im.height;
        } else
            result = {};
    }
    png_image_free(&im);
    return result;
}
// Downsample off the SDL thread. Only small, verified PNGs enter the cache.
inline string thumbnail(Image &image) {
    double scale = std::min(1.0, std::min(640.0 / image.w, 384.0 / image.h));
    int w = std::max(1, int(image.w * scale)), h = std::max(1, int(image.h * scale));
    if (w != image.w || h != image.h) {
        std::vector<unsigned char> pixels(4 * w * h);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                int src = (y * image.h / h) * image.w + (x * image.w / w);
                std::copy_n(image.pixels.data() + src * 4, 4, pixels.data() + 4 * (y * w + x));
            }
        image = {w, h, std::move(pixels)};
    }
    png_image im{};
    im.version = PNG_IMAGE_VERSION;
    im.width = w;
    im.height = h;
    im.format = PNG_FORMAT_RGBA;
    im.flags = PNG_IMAGE_FLAG_FAST;
    png_alloc_size_t n = 0;
    if (!png_image_write_to_memory(&im, nullptr, &n, 0, image.pixels.data(), 0, nullptr))
        return {};
    string encoded(n, 0);
    if (!png_image_write_to_memory(&im, encoded.data(), &n, 0, image.pixels.data(), 0, nullptr))
        return {};
    encoded.resize(n);
    return encoded;
}
inline string folder(int id) {
    return "data/art/" + std::to_string(id);
}
inline void trim(const string &dir, uintmax_t budget = 16 * 1024 * 1024) {
    std::error_code ec;
    std::vector<std::pair<fs::file_time_type, fs::path>> files;
    uintmax_t total = 0;
    for (fs::directory_iterator it(dir, ec), end; it != end && !ec; it.increment(ec)) {
        if (it->path().extension() != ".png" || !it->is_regular_file(ec))
            continue;
        auto size = it->file_size(ec);
        if (ec)
            return;
        total += size;
        files.emplace_back(it->last_write_time(ec), it->path());
    }
    std::sort(files.begin(), files.end());
    for (auto &file : files) {
        if (total <= budget)
            break;
        auto n = fs::file_size(file.second, ec);
        if (!ec && fs::remove(file.second, ec))
            total -= n;
    }
}
// Called from the same serial work queue as authentication and app launch.
inline Image fetch(Host &host, int pc, int app, bool cacheOnly) {
    auto dir = folder(pc), path = dir + "/" + std::to_string(app) + ".png";
    std::error_code ec;
    if (fs::file_size(path, ec) <= 4 * 1024 * 1024 && !ec) {
        std::ifstream f(path, std::ios::binary);
        auto image = decode(string(std::istreambuf_iterator<char>(f), {}));
        if (!image.pixels.empty()) {
            fs::last_write_time(path, fs::file_time_type::clock::now(), ec);
            return image;
        }
    }
    if (cacheOnly || interrupt)
        return {};
    auto *data = http_create_data();
    if (!data)
        return {};
    string bytes;
    if (rgds_asset(&host.server, app, data) == GS_OK && data->size <= 4 * 1024 * 1024)
        bytes.assign(data->memory, data->size);
    http_free_data(data);
    if (interrupt)
        return {};
    Image image = decode(bytes);
    if (!image.pixels.empty()) {
        fs::create_directories(dir, ec);
        bytes = thumbnail(image);
        if (!ec && !interrupt && !bytes.empty() && atomicSave(path, bytes))
            trim(dir);
    }
    return image;
}
} // namespace covers
