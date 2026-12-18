#!/bin/sh
set -eu
if [ ! -d build/upstream ]; then
    git clone --depth 1 -b v2.7.1 https://github.com/moonlight-stream/moonlight-embedded.git build/upstream
fi
test "$(git -C build/upstream rev-parse HEAD)" = 775444287305849ebdf4736c75298ad0713e2d5d
git -C build/upstream submodule update --init --recursive --depth 1 -- third_party/moonlight-common-c
common=build/upstream/third_party/moonlight-common-c
test "$(git -C "$common" rev-parse HEAD)" = b126e481a195fdc7152d211def17190e3434bcce
test "$(git -C "$common/enet" rev-parse HEAD)" = dea6fb5414b180908b58c0293c831105b5d124dd
mkdir -p build/vendor/libgamestream
cp build/upstream/libgamestream/*.[ch] build/vendor/libgamestream/
ln -sfn ../upstream/third_party/moonlight-common-c build/vendor/common
patch -d build/vendor/libgamestream -p0 < client.patch
[ -f build/ffmpeg/lib/libavcodec.a ] || ./build-ffmpeg.sh
