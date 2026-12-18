# <img src="assets/icon.png" width="40" alt=""> Moonlight for RG DS

A native C++ client for Sunshine on BananaOS. The upper screen displays the stream. The lower touchscreen works as a relative trackpad and provides mouse buttons, scrolling and Escape. The built-in gamepad is forwarded as controller one.

## Use

Launch Moonlight, enter the PC’s IPv4 address and tap **Connect**. Use the default Sunshine ports on a trusted local network. On first connection enter the four-digit code in Sunshine’s PIN tab. Choose an app or resume the session already running. The resolution button cycles through 360p, 480p and 576p at a target of 30 FPS. Start at 360p on the RG DS Plus. This build uses software H.264 decoding.

**Disconnect** leaves the remote app running. **Quit app on PC** on the resume screen stops it after confirmation. Save any work first.

This is a temporary test build. Keep its folder in RAM under `/run/banana/rgdsmoon`. Pairing data in `data/` includes a private client key. Do not share it. Restarting the handheld clears the temporary install and requires pairing again.

## Build on Debian 13 ARM64

Install the compiler and headers, then build from the repository root.

```sh
sudo apt-get install build-essential git ca-certificates curl patch xz-utils cmake pkg-config libopus-dev libsdl2-dev libsdl2-ttf-dev libssl-dev libexpat1-dev uuid-dev libcurl4-openssl-dev
./prepare.sh
./build.sh
```

Copy `build/cmake/rgdsmoon` to the app folder as `moon` together with `launch.sh`. Run the launcher from the BananaOS menu while it owns the displays. The target uses BananaOS's SDL2 panel driver and Inter font.

## Tests

Run in a temporary directory. The screen tests create sample BMP files. The H.264 test expects one sample frame.

```sh
./moon --screens /usr/share/banana/banana/fonts/Inter-SemiBold.ttf
ffmpeg -f lavfi -i testsrc2=size=640x360:rate=30 -frames:v 1 -pix_fmt yuv420p -c:v libx264 -preset ultrafast -tune zerolatency -x264-params slices=3 -f h264 test.264
./moon --test test.264
```

The CLI also supports `--probe HOST` for server status and app IDs and `--pair HOST` for interactive pairing. `--stream-test HOST APP_ID` starts or resumes that app, decodes for eight seconds and disconnects without recording the stream. The host session remains active.

## Sources

The client uses [Moonlight Embedded 2.7.1](https://github.com/moonlight-stream/moonlight-embedded/tree/v2.7.1) and its pinned moonlight-common-c and ENet submodules. The local patch adjusts client identity, private key storage, timeouts and cancellation. The media pipeline uses [FFmpeg](https://ffmpeg.org/) 7.1.3, Opus and SDL2. This project is distributed under GPLv3. See LICENSE.
