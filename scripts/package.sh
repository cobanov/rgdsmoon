#!/bin/sh
# Run after prepare.sh and build.sh on Debian 13 ARM64.
set -eu
cd "$(dirname "$0")/.."
test "$(uname -s)-$(uname -m)" = Linux-aarch64
./scripts/test.sh
version=$(cat VERSION)
mkdir -p dist
archive="rgdsmoon-$version-aarch64.zip"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
app=$tmp/rgdsmoon
mkdir -p "$app/assets" "$app/licenses"
cp launch.sh README.md LICENSE VERSION "$app/"
cp assets/icon.png "$app/assets/"
cp build/cmake/rgdsmoon "$app/moon"
strip "$app/moon"
chmod 755 "$app/launch.sh" "$app/moon"
cp build/vendor/common/enet/LICENSE "$app/licenses/enet"
cp build/vendor/common/LICENSE.txt "$app/licenses/moonlight-common-c"
cp /usr/share/doc/libopus-dev/copyright "$app/licenses/opus"
cp /usr/share/doc/uuid-dev/copyright "$app/licenses/uuid"
tar -xOf build/ffmpeg-7.1.3.tar.xz ffmpeg-7.1.3/COPYING.LGPLv2.1 > "$app/licenses/ffmpeg"
(cd "$tmp" && zip -q -X -r "$archive" rgdsmoon)
mv "$tmp/$archive" dist/
(cd dist && sha256sum "$archive" > "$archive.sha256" && cat "$archive.sha256")
