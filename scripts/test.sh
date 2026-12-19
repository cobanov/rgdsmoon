#!/bin/sh
# Offline checks. Do not read or replace a real pairing.
set -eu
cd "$(dirname "$0")/.."
exe=$PWD/build/cmake/rgdsmoon
"$PWD/build/cmake/request-test"
"$PWD/build/cmake/model-test"
"$PWD/build/cmake/audio-test"
font=${UI_FONT:-/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf}
input_test=$PWD/build/cmake/input-test
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
if [ -n "${TEST_FRAME:-}" ]; then
    cp "$TEST_FRAME" "$tmp/test.264"
else
    ffmpeg -loglevel error -f lavfi -i testsrc2=size=640x360:rate=30 -frames:v 1 -pix_fmt yuv420p \
        -c:v libx264 -preset ultrafast -tune zerolatency -x264-params slices=3 -f h264 "$tmp/test.264"
fi
cd "$tmp"
"$input_test"
"$exe" --screens "$font"
RGDSMOON_METRICS=1 "$exe" --test test.264
if [ -n "${NATIVE_FRAME:-}" ]; then
    "$exe" --test-native "$NATIVE_FRAME"
elif command -v ffmpeg >/dev/null; then
    ffmpeg -loglevel error -f lavfi -i testsrc2=size=1024x768:rate=30 -frames:v 1 -pix_fmt yuv420p \
        -c:v libx264 -preset ultrafast -tune zerolatency -x264-params slices=3 -f h264 native.264
    "$exe" --test-native native.264
fi
"$exe" --pad
for mode in --probe --pair --stream-test --screens --test --test-native --unknown; do
    rc=0
    "$exe" "$mode" || rc=$?
    test "$rc" = 2
done
test ! -e data
# A failed close must not leave an installed certificate without its private key.
mkdir data
ln -s /dev/full data/key.pem.new
rc=0
"$exe" --probe 127.0.0.1 >log || rc=$?
test "$rc" = 1
test ! -e data/client.pem
test ! -e data/key.pem
test -s data/uniqueid.dat
echo "Command dispatch and failed key write passed"
