#!/bin/sh
set -eu
root=$(pwd)
mkdir -p build
archive=ffmpeg-7.1.3.tar.xz
[ -e build/$archive ] || curl -fLsS --retry 3 "https://ffmpeg.org/releases/$archive" -o build/$archive
echo "f0bf043299db9e3caacb435a712fc541fbb07df613c4b893e8b77e67baf3adbe  build/$archive" | sha256sum -c -
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
tar -xf build/$archive -C "$dir"
cd "$dir/ffmpeg-7.1.3"
./configure --prefix="$root/build/ffmpeg" --disable-everything --disable-autodetect \
 --disable-programs --disable-doc --disable-debug --disable-avformat --disable-avdevice \
 --disable-avfilter --disable-swresample --disable-network --enable-decoder=h264 \
 --enable-parser=h264 --enable-pthreads --enable-pic --enable-static --disable-shared
make -j8
make install
