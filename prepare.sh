#!/bin/sh
set -eu
if [ ! -d build/upstream ]; then
    git clone --depth 1 -b v2.7.1 --recurse-submodules --shallow-submodules https://github.com/moonlight-stream/moonlight-embedded.git build/upstream
fi
test "$(git -C build/upstream rev-parse HEAD)" = 775444287305849ebdf4736c75298ad0713e2d5d
mkdir -p build/vendor/libgamestream
cp build/upstream/libgamestream/*.[ch] build/vendor/libgamestream/
ln -sfn ../upstream/third_party/moonlight-common-c build/vendor/common
patch -d build/vendor/libgamestream -p0 < client.patch
[ -f build/ffmpeg/lib/libavcodec.a ] || ./build-ffmpeg.sh
