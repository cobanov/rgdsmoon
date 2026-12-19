# <img src="assets/icon.png" width="40" alt=""> Moonlight for RG DS

Stream an app or a game from a PC running [Sunshine](https://github.com/LizardByte/Sunshine) to an Anbernic RG DS or RG DS Plus running BananaOS. The upper screen shows the PC. Use the lower screen as a trackpad and the handheld controls as player one.

<p align="center">
  <img src="docs/address.png" width="30%" alt="Connecting to a PC">
  <img src="docs/library.png" width="30%" alt="Choosing an app and resolution">
  <img src="docs/controls.png" width="30%" alt="Trackpad and mouse controls on the lower screen">
</p>

## Install

Select **Moonlight** in the BananaOS Store once the catalog entry is available. The [ARM64 release ZIP](https://github.com/cobanov/rgdsmoon/releases/latest) is the package used by the Store. It contains the launcher and binary for BananaOS. Extracting the ZIP by itself does not create a menu entry.

## Connect

1. Start Sunshine on a PC on the same trusted network. Use its default ports. Enter the PC’s IPv4 address and tap **Connect**.
2. On the first connection, enter the four digits shown on the handheld in Sunshine’s **PIN** tab on the PC.
3. Choose an app or resume the session. The default matches the top panel at **1024 × 768** on RG DS Plus or **640 × 480** on RG DS. Press Y or tap the resolution button to cycle through 360p, 480p and 576p if software H.264 decoding drops frames. These widescreen profiles leave the host resolution alone. All profiles target 30 FPS.
4. Drag to move the pointer and tap to click. The touch controls include left and right click, scrolling and Escape. The built-in controller goes to the PC.

The default profile asks Sunshine to match the display when you launch or resume. On Windows, the captured display must support the requested resolution. In [Sunshine display configuration](https://docs.lizardbyte.dev/projects/sunshine/latest/md_docs_2configuration.html#dd_configuration_option), set `dd_configuration_option = verify_only`, `dd_resolution_option = auto` and `dd_config_revert_on_disconnect = enabled` to restore the display when the last client disconnects. Set `dd_refresh_rate_option = disabled` to keep your monitor refresh rate. These host settings apply to other clients too. If the host ignores the request, the stream can still have black bars.

**Disconnect** leaves the remote app running. **Quit app on PC** on the resume screen stops it after confirmation. Save any work first.

### Pairing and storage

The Store preserves `data/` across updates and removal. It contains the last address, the client identity including a private key, and the saved public key for each PC. Keep this folder private. A copy of the card can contain a working client identity. Revoke the client in Sunshine before giving away the card.

If **Sunshine key changed** appears, check the PC and address first. After a verified reinstall or replacement, close the client, remove only the matching `data/host-<IPv4>.pub` file from the app folder and pair again. The temporary development build used a separate pairing in RAM. A fresh Store install needs its own PIN.

## Build on Debian 13 ARM64

The app uses BananaOS's SDL2 panel driver and Inter font. Run these commands from the repository root.

```sh
sudo apt-get install build-essential git ca-certificates curl patch xz-utils cmake pkg-config libopus-dev libsdl2-dev libsdl2-ttf-dev libssl-dev libexpat1-dev uuid-dev libcurl4-openssl-dev fonts-dejavu-core ffmpeg zip
./prepare.sh
./build.sh
./scripts/package.sh
```

The package script runs the offline tests, then creates a versioned ZIP and SHA-256 checksum in `dist/`. It stages an explicit list of files and never copies pairing data. The release also includes a source bundle. It contains the patched sources in `build/vendor`, FFmpeg's source archive, and Debian source packages for the statically linked Opus and UUID libraries in `debian-sources/`. With the development packages installed, run `./build-ffmpeg.sh` in place of `./prepare.sh` when using that bundle. Then run the two remaining commands.

## Tests

`./scripts/test.sh` tests screen layout and touch targets at both panel sizes, input validation, video decoding, controller detection and a failed private key write. Set `UI_FONT` to a font path or `TEST_FRAME` to a single 640 × 360 H.264 test frame to override the defaults.

To test the release with the BananaOS Store manager and the catalog containing this app, run

```sh
python3 scripts/test-store.py /path/to/rocknixds-store /path/to/store/catalog.json dist/rgdsmoon-0.1.0-aarch64.zip
```

The test uses temporary directories for both device profiles. It checks media, installation, a damaged download, upgrade, removal and preservation of a dummy key.

For live tests use a disposable working directory. The executable stores its identity relative to that directory. Use `moon --pair HOST` to pair and `moon --probe HOST` to read app IDs. Use `moon --stream-test HOST APP_ID` to start or resume that app, decode for eight seconds and disconnect. The host app remains open.

## Sources and licenses

This independent client is distributed under [GPLv3](LICENSE). It uses [Moonlight Embedded 2.7.1](https://github.com/moonlight-stream/moonlight-embedded/tree/v2.7.1) and its pinned moonlight-common-c and ENet submodules. The local patch changes pairing, saved identities, server key checks, response limits, timeouts and cancellation. The media pipeline uses [FFmpeg](https://ffmpeg.org/) 7.1.3, Opus and SDL2. Notices for bundled libraries are in the package's `licenses/` directory.
