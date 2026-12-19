# <img src="assets/icon.png" width="40" alt=""> Moonlight for RG DS

Stream an app or a game from a PC running [Sunshine](https://github.com/LizardByte/Sunshine) to an Anbernic RG DS or RG DS Plus running BananaOS. The upper screen shows the PC. Use the lower screen as a trackpad and the handheld controls as player one.

<p align="center">
  <img src="docs/computers.png" width="30%" alt="Saved computers">
  <img src="docs/library.png" width="30%" alt="Choosing an app and resolution">
  <img src="docs/settings.png" width="30%" alt="Video settings on the lower screen">
</p>

**[v0.7.0](https://github.com/cobanov/rgdsmoon/releases/tag/v0.7.0)** adds a larger trackpad and a frame rate setting for each PC. Auto targets 60 FPS on RG DS Plus and 30 FPS on RG DS. Actual frame rates depend on the host, network and handheld.

<p align="center">
  <img src="docs/controls.png" width="30%" alt="Expanded trackpad with scrolling and click controls">
  <img src="docs/frame-rate.png" width="30%" alt="Frame rate choices">
  <img src="docs/keyboard.png" width="30%" alt="Touch keyboard">
</p>

## Install

Select **Moonlight** in the BananaOS Store once the [catalog entry](https://github.com/Bananalinux/BananaLinux/pull/581) is available. The [ARM64 release ZIP](https://github.com/cobanov/rgdsmoon/releases/latest) is the package used by the Store. It contains the launcher and binary for BananaOS. Extracting the ZIP by itself does not create a menu entry.

## Connect

1. Open **Computers** and choose **Add PC** or **Discover**. Use Sunshine’s default ports on a trusted LAN. The three-second discovery scan finds local IPv4 advertisements where multicast is available. You can always enter an IPv4 address manually.
2. Choose **Save** to keep the address, or **Save and connect** to continue. The first pairing shows a code to enter on the PC in Sunshine’s **PIN** tab. Online means the service answered. A saved key is verified during the encrypted connection.
3. Choose a computer by tapping its row. In the library, tap a title under **All apps**, **Favorites** or **Recent**, then **Play** or **Resume**. Open **More** to refresh, change session video, adjust PC settings or quit an app on the PC. **Play last app** in PC options rechecks the host before starting. Only a displayed frame adds an entry to the eight most recent apps.
4. H.264 defaults to **1024 × 768 at 60 FPS** on Plus and **640 × 480 at 30 FPS** on RG DS. Choose **Settings → Video → Frame rate** for Auto, 30 FPS or 60 FPS. PC settings can override the global choice. Save and reconnect to apply changes. Auto uses the panel model, so if playback is uneven, try 30 FPS. Try reducing bitrate before changing shape. The 640 × 360, 854 × 480 and 1024 × 576 presets leave the desktop alone by default. A quick resolution choice lasts for this session.
5. Open **Tools**, choose **Disconnect** and confirm. The remote app stays open. **Quit app on PC** closes it after a separate confirmation. Save work first.

### Controls

| Screen | Controller or touch action |
|---|---|
| Menus | Use the D-pad to move, B to select and A to return. These are SDL button names. Physical labels still need a device check. |
| Computers | Tap a PC to connect. The three dots open PC options, including **Manage data** for history, covers and Forget. X adds a PC, Y opens Settings and Start connects. L and R turn pages. |
| Library | X toggles a favorite, Y cycles the session resolution and Start plays the selected app. L and R turn pages. A missing favorite can be removed. |
| Settings | Tap a switch or open a row to choose a value. Drag a slider or use Left and Right, then select Done. Save or Start applies the draft. Back lets you keep editing, discard or save. Reset all asks before restoring defaults or inheritance. |
| Gameplay | The controller goes to the PC. Hold Start and Select together for half a second to open Tools. L + R and touch-only are alternatives. The lower tabs and Guide button remain available. |
| Trackpad | Drag to move, tap to click, hold still to start a drag or tap Drag lock. Release ends a locked drag. Direct pointer mode shows the mapped area. |
| Keyboard | Tap Shift, Ctrl or Alt once for the next key and twice to latch. Release clears modifiers. Cycle the symbol and function pages for Turkish characters, arrows and function keys. Shortcuts use physical key events. Unicode input depends on host support. |
| Zoom | Pan by touch, select 2× to 4× and lock a region. Relative mode estimates pointer position. The tool reuses video frames and pauses after repeated skips. |
| Statistics | Compare decoded and displayed FPS, skipped presentations, requested bitrate, queue estimates and network RTT. Dashes indicate unavailable readings. |

### Settings and recovery

Global settings apply to all PCs unless overridden in **PC settings**. A default field follows the global value. Video and host sound changes take effect on the next connection. While streaming, Tools gives direct access to volume, mute and pointer speed. Open Tools → Settings for scroll direction, status and other preferences. Button swaps are one-to-one and only affect remote gameplay.

For Wake, enter a 12-digit hexadecimal MAC in **Edit name or address**. **Wake PC** sends one local broadcast on a matching subnet and waits up to 30 seconds for a response. It never launches an app. A PC and network configured for Wake-on-LAN are required.

Optional automatic reconnect waits 1, 2 and 4 seconds after an interruption. It resumes only the same running app on a verified PC. A changed identity or revoked pairing stops recovery. Use Cancel to stop waiting. If a display request fails, retry with matching disabled.

### Windows display matching

Launch and Resume send the native panel dimensions and request display matching. A 1024 × 768 stream can still show a scaled 2560 × 1440 desktop if Windows rejects the monitor mode. Check the captured monitor and its refresh rate in the Sunshine log.

1. In [Sunshine display configuration](https://docs.lizardbyte.dev/projects/sunshine/latest/md_docs_2configuration.html#dd_configuration_option), select the intended monitor. Use `verify_only` for an already active monitor. An inactive virtual screen needs activation. Choose `ensure_active` to keep other displays enabled or `ensure_only_display` to temporarily turn them off.
2. Set `dd_resolution_option = auto` and `dd_config_revert_on_disconnect = enabled`. Confirm **Match PC display** is Automatic with the Native preset, or On.
3. Check that Windows offers the requested resolution **and** refresh rate on that monitor. Automatic refresh asks for 60 Hz at 60 FPS and 30 Hz at 30 FPS. A virtual monitor may need 1024 × 768 added to its [driver mode list](https://github.com/VirtualDrivers/Virtual-Display-Driver). For a physical screen, use a supported mode.
4. To stream 30 FPS with a 60 Hz desktop, set both resolution and refresh rate to Auto and add a [mixed mode remapping](https://docs.lizardbyte.dev/projects/sunshine/latest/md_docs_2configuration.html#dd_mode_remapping) for 1024 × 768 at 30 FPS to 1024 × 768 at 60 Hz. Keep other existing rules. Alternatively, disable refresh adjustment if the current rate is supported at the requested resolution.
5. After saving, restart Sunshine when the host session can safely end. Reconnect and check **Desktop resolution** in the log. Disconnect the last client and confirm the previous monitor, resolution and refresh rate return. Host settings also affect other Moonlight clients.

### Pairing and storage

The Store keeps the private client identity and saved public keys in `data/` through updates and removal. Keep a private backup before upgrading. Revoke the client in Sunshine before giving away the card.

`data/computers.conf` holds up to 32 saved PCs, preferences and app history. Version 0.7.0 reads the older profile format and saves frame rate preferences in format 2. Back up the data directory before downgrading. Migration imports legacy last-address and host-key filenames once. The legacy address is a suggestion. Invalid or newer metadata opens read-only. Preserve it and use a compatible version for recovery. Only previously paired PCs can connect in that mode. Artwork under `data/art/` is disposable and capped at 16 MiB per PC.

Check **Sunshine key changed** on the PC before using **Review local trust**. A confirmed reset removes only the selected saved server key. Editing an address offers a check against the old key. An unverified address can be saved as a separate PC. Forget removes that local PC’s metadata, server key and covers. Server-side revocation is separate.

## Build on Debian 13 ARM64

The app uses BananaOS's SDL2 panel driver and Inter font. Run these commands from the repository root.

```sh
sudo apt-get install build-essential git ca-certificates curl patch xz-utils cmake pkg-config libopus-dev libsdl2-dev libsdl2-ttf-dev libssl-dev libpng-dev libexpat1-dev uuid-dev libcurl4-openssl-dev fonts-dejavu-core ffmpeg zip
./prepare.sh
./build.sh
./scripts/package.sh
```

The package script runs the offline tests, then creates a versioned ZIP and SHA-256 checksum in `dist/`. It stages an explicit list of files and never copies pairing data. The release also includes a source bundle. It contains the patched sources in `build/vendor`, FFmpeg's source archive, and Debian source packages for the statically linked Opus and UUID libraries in `debian-sources/`. With the development packages installed, run `./build-ffmpeg.sh` in place of `./prepare.sh` when using that bundle. Then run the two remaining commands.

## Tests

`./scripts/test.sh` tests text and touch bounds, D-pad reachability, slider gestures, switches, per-PC overrides at both panel sizes, input validation, video decoding, controller detection and a failed private key write. Set `UI_FONT` to a font path or `TEST_FRAME` to a single 640 × 360 H.264 test frame to override the defaults.

To test the release with the BananaOS Store manager and the catalog containing this app, run

```sh
python3 scripts/test-store.py /path/to/rocknixds-store /path/to/store/catalog.json dist/rgdsmoon-0.7.0-aarch64.zip dist/rgdsmoon-0.1.0-aarch64.zip
```

The Store test uses temporary directories for both models. Supply a previous ZIP to exercise upgrade and rollback. It checks tile media, checksum rejection, reinstall and preservation of dummy pairing and profile files.

For live measurements, launch the GUI with `RGDSMOON_METRICS=1 ./launch.sh`. Each stopped stream prints one numeric summary. Decode includes scaling. Presentation covers the frame blit through the SDL surface update. It excludes time spent waiting for input or rendering the panel UI. Percentiles use 0.1 ms bins capped at 500 ms. The time window starts at the first presentation and ends after teardown. RSS is sampled at configuration and after teardown. Queue resets do not measure audible gaps. No host names, credentials or typed text appear in the metrics line.

For live tests use a disposable working directory. The executable stores its identity relative to that directory. Use `moon --pair HOST` to pair and `moon --probe HOST` to read app IDs. Use `moon --stream-test HOST APP_ID [30|60]` to start or resume that app with the Plus profile (60 FPS by default), measure decoding for eight seconds and disconnect. This headless test excludes presentation. The host app remains open.

## Sources and licenses

This independent client is distributed under [GPLv3](LICENSE). It uses [Moonlight Embedded 2.7.1](https://github.com/moonlight-stream/moonlight-embedded/tree/v2.7.1) and its pinned moonlight-common-c and ENet submodules. The local patch changes pairing, saved identities, server key checks, response limits, timeouts and cancellation. The media pipeline uses [FFmpeg](https://ffmpeg.org/) 7.1.3, Opus and SDL2. Artwork uses system libpng. Notices for bundled libraries are in the package's `licenses/` directory.
