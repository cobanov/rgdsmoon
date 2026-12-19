# RGDSMoon development plan

**19 December 2026 · v0.7.0 release** for BananaOS on RG DS and RG DS Plus. The baseline was v0.1.1 at `921bfe9`.

**First outcome** — Open Moonlight, select a saved computer and launch or resume an app. A returning player should never have to retype a known address or rebuild a video profile after disconnecting.

## v0.7.0 release

- [Release assets](https://github.com/cobanov/rgdsmoon/releases/tag/v0.7.0) and [BananaOS Store submission](https://github.com/Bananalinux/BananaLinux/pull/581) are tracked separately. The older milestones below describe development builds.
- Video settings offer Auto, 30 FPS and 60 FPS globally and per PC. Auto requests 60 FPS on Plus and 30 FPS on RG DS. Launch and Resume use the same profile. The client reads v1 settings and saves the new frame rate in v2. Older clients may open newer metadata read-only.
- The lower trackpad now measures 520 × 316 logical units, up from 468 × 256. Direct pointer mode fits the stream aspect ratio inside the new pad. Both screen sizes passed layout and navigation checks.
- The Plus reported two 1024 × 768 panels at 60 Hz. The installed v0.7.0 build passed native H.264 decoding and 80 offscreen renders. A separate 12-second on-device test decoded and drew 720 motion frames offscreen at 6 Mbps with zero skips and a 13.7 ms p95 decode time.
- Earlier live Plus tests verified 1024 × 768 on Launch and Resume at 30 FPS with a 60 Hz Windows desktop and confirmed monitor restoration. Sustained live 60 FPS, physical touch accuracy and the original RG DS still need hardware measurements.

## v0.6.0 interface update

- **Computers** uses one connection row per PC. The three-dot button opens PC options. Clear history, clear covers and Forget are under Manage data.
- **Library** separates touch selection from Play. A running app has one primary Resume action. Refresh, session resolution, PC settings and confirmed remote Quit are under More. L and R turn pages.
- **Settings** has five labeled tabs. Global switches change the draft. Per-PC choices can inherit the global value. Sliders support drag and precise D-pad adjustment. Done accepts a slider change and Save commits the draft. Cancel preserves the earlier value.
- **Streaming** keeps Trackpad, Keyboard and Tools visible. Tools contains live volume, pointer speed, mute, Settings, Zoom, Statistics and Disconnect. The top screen remains available for video.
- The renderer measures text, wraps long titles and keeps focus rings outside touch targets. The retained storage schema and the pairing protocol are unchanged.
- [Screen tests](src/screen_tests.inl) check text bounds, intersections, duplicate actions, D-pad reachability, slider gestures, cancel, inheritance and session menus. The Plus ran 78 offscreen renders with its installed Inter font using temporary files. The native and widescreen samples, input, model, request and dummy audio tests passed. Both simulated Store profiles passed the v0.5.0 upgrade and rollback.
- Still verify the visible panels, touch feel and controller behavior during a real Sunshine session. The existing BananaOS libcurl version metadata warning appeared during offline testing.

## v0.5.0 implementation and verification

| Area | Evidence from Debian 13 ARM64 | Still to verify |
|---|---|---|
| Foundation, T01–T03 | [Model tests](scripts/model-test.cpp) cover a read-only directory, interrupted writes using a file size limit, malformed and future files, legacy migration, duplicate records, isolated profiles, verified moves and pending removal. ASan and UBSan passed on this test. | Physical card faults, real host key rotation, pairing cancellation and reboot |
| Requests, T04–T05 | [Wrapped requests](scripts/request-test.cpp) cover both panels, native and fallback Launch and Resume, independent display requests, bitrate and host audio. [Status fixtures](scripts/input-test.cpp) include malformed, busy, free and revoked responses. | Desktop change and restore on the last disconnect. Host-side audio behavior |
| Interface, T06–T07 | [Screen fixtures](src/screen_tests.inl) produce 28 views per panel size, including missing favorites, changed identity and keyboard pages. Synthetic responses cover late cancellation, host selection and retry exhaustion. PNG tests include corrupt, oversized, resized and evicted images. | Actual Sunshine asset endpoint and app lists, slow transfers and hardware navigation |
| Input, T08–T09 | [Input tests](scripts/input-test.cpp) intercept controller, shortcut, pointer and modifier events. [Audio tests](scripts/audio-test.cpp) feed Opus into SDL dummy audio and repeat with no audio device. | Host keyboard layout, audible output, real drags, sleep, hotplug and physical controls |
| Network, T10–T11 | Local DNS-SD parser tests cover compressed, truncated, repeated and cyclic records. Wake packet bytes and retry limits are checked offline. [Metrics](src/metrics.h) provide opt-in per-session timing via `RGDSMOON_METRICS=1`. | Real multicast, sleeping PC, access point loss, 15-minute streams and 10 reconnect cycles per model |
| Store, T12 | [Store test](scripts/test-store.py) ran with actual v0.1.1 and v0.5.0 ZIPs on both simulated BananaOS 0.8.0 profiles. Install, icon, corrupted archive rejection, upgrade, remove, reinstall, data retention and rollback passed. | Launch from the physical Apps menu, reboot and private backup before any real upgrade |

### Build notes

- The existing ARM64 container used the verified v0.1.0 source bundle with the same patched vendor tree. Moonlight Embedded `7754442`, Common C `b126e48`, ENet `dea6fb5` and FFmpeg 7.1.3 remain pinned. System libpng is now required.
- Both ZIPs are under 4 MiB. A single local development run took 10.49 ms for the first legacy BMP and 10.78 ms for the first candidate BMP. These are synthetic renderer measurements. They exclude device initialization. Both binaries decoded and scaled both 60-frame test samples. No live frame-rate conclusion follows from them.
- Each authenticated operation owns one future. An attempt number, selected PC, originating page and cancellation flag guard the result. A fresh process isolates later authenticated connections. A pending operation blocks a second authenticated job. The UI discards a cancelled result before it can change the selected PC.
- The discovery implementation uses a three-second, user-initiated IPv4 mDNS query and SRV/A matching on Sunshine’s default port. It requires no system discovery daemon. A discovered address is only a suggestion. The public key must authenticate a move. If verification fails the original record stays intact.
- Fixed one-to-one button swaps avoid duplicate remote mappings. Relative zoom uses an estimated pointer. Zoom pauses after two consecutive seconds with at least three presentation skips each. Automatic bitrate means preset values. This build exposes H.264 at 30 FPS only.
- The Plus reconnected on 19 December. Isolated checks passed on BananaOS 0.8.0. No installed profiles were used. The regular RG DS and an idle Sunshine test PC remain outstanding. The private backup was verified before upgrading the Plus.
- The staged v0.5 media and description passed Store simulation. The Store PR now tracks the latest release.

### RG DS Plus verification on 19 December 2026

The packaged v0.5.0 executable from `7b6efe0` passed a SHA-256 check before execution. The installed v0.1.1 binary matched the previous release ZIP. BananaOS reported two 1024 × 768 panels. These measurements use disposable working directories on the same physical Plus.

| Check | v0.1.1 | v0.5.0 |
|---|---:|---:|
| ZIP size in bytes | 3,814,401 | 3,919,262 |
| First synthetic BMP appeared | 28.6 ms | 35.4 ms |
| Peak process RSS during the fixture suite | 22,316 KiB | 23,272 KiB |
| Synthetic stacked views | 8 | 56 |
| Native 1024 × 768 H.264 decode and scale | 4.5 ms/frame | 4.6 ms/frame |
| 640 × 360 H.264 scaled to 1024 × 576 | 10.6 ms/frame | 10.7 ms/frame |

The decoder rows show the median of three 60-frame runs per preset using the same repeated sample. The first BMP time is one process-start observation with 1 ms polling. RSS covers different workloads because the candidate renders more views. Neither fixture measures the Apps menu cold launch, physical display timing, input latency or a network stream.

- The candidate rendered all 56 views with the BananaOS font. SDL recognized the handheld gamepad and reported a mapping. The screen tests used offscreen surfaces. Physical button labels, touch precision, live sound and suspend remain open.
- Wrapped request, model, input and dummy-device Opus tests passed on the Plus. An isolated failed key write left no partial identity. A separate temporary exFAT directory passed migration, preferences, favorites, an interrupted-save fixture, forget and future-schema protection across three process launches.
- BananaOS libcurl reported missing version metadata. The offline suite completed. Live HTTPS and Sunshine are still required. The scaler reported a software conversion path.
- The isolated test files were removed. The installed v0.1.1 data directory remained outside the test directories.

### RG DS Plus installation on 19 December 2026

Updated only the Plus from v0.1.1 to v0.5.0 on BananaOS 0.8.0. Verified the previous package, decrypted the private backup in memory and compared every file before deployment. Replaced only the executable, README and VERSION. Verified the installed files against the candidate ZIP and confirmed the complete data directory was unchanged.

The installed executable passed native and widescreen H.264 checks, 56 offscreen renders and controller detection. The Apps launcher, icon and version were verified again after cleanup. The first normal GUI launch will import the previous address and saved server key. Confirm the Computers screen, live Sunshine connection and desktop restoration next. No other handheld was updated.

## Roadmap

| Milestone | What the player gains | Depends on | Exit test |
|---|---|---|---|
| [Foundation](#foundation) | A safe upgrade from the existing installation | v0.1.1 | Reproduce the baseline and migrate old data in isolation |
| [v0.2.0](#computers-and-settings) | Saved PCs, persistent settings and manual recovery | Foundation | Reboot, switch between two PCs, keep each profile and retry a failure |
| [v0.3.0](#app-library) | Artwork, favorites, recent games and reliable resume | Stable PC identity and session state | Identical app IDs on different PCs keep separate histories |
| [v0.4.0](#streaming-controls) | Keyboard, drag, zoom and quick settings during a stream | Input ownership, preferences and library return path | Complete a desktop task using only the handheld |
| [v0.5.0](#discovery-and-recovery) | Discovery, wake, bounded reconnect and diagnostics | Host management, manual recovery and input cleanup | Pass controlled interruptions and sustained device tests |

**Quick links** · [Screen contract](#screen-contract) · [Test matrix](#verification-matrix) · [Delivery and rollback](#delivery-and-rollback) · [Implementation batches](#suggested-implementation-batches) · [Reference projects](#design-sources)

## Previous behavior at v0.1.1

| Area | Confirmed at `921bfe9` | Consequence |
|---|---|---|
| [Navigation](src/app.h) | Opens an IPv4 keypad. Hosts returns there. Apps appear four per page. | Move the keypad under Add PC. Keep manual entry available without discovery. |
| [Connection](src/host.h) | Writes the last address after initialization, before pairing and app retrieval. A running app replaces the list with Resume. | Separate an attempt from a successful authenticated connection. Preserve access to the active session. |
| [Pairing](client.patch) | One client identity and separate server keys indexed by address. | Editing a name or address must not silently assign trust to a different PC. |
| [Process lifetime](launch.sh) | Exit code 42 starts a fresh process because the embedded library retains global state. | Persist preferences before returning and test a real process restart. |
| [Video](src/media.h) | Native 1024×768 on Plus or 640×480 on RG DS. Fallbacks are 640×360, 854×480 and 1024×576. All use software H.264 at a target of 30 FPS and stereo audio. | Preserve these presets. Separate resolution, bitrate and the request to change the PC display. |
| [Controls](src/app.h) | Relative touchpad, click buttons, scrolling, Esc, controller forwarding, FPS, audio status and confirmed disconnect already exist. | Keep them accessible when adding new tools. |
| [Rendering](src/main.cpp) | One SDL surface contains two stacked 4:3 panels. Input uses a 640×960 logical space. | Only the upper half receives video. Test every screen at both physical sizes. |

The installed Plus build reached Sunshine and passed a local 60-frame H.264 sample at about 4.6 ms per frame. That number measures offline decoding and scaling. Live pairing, desktop changes, restoration, input latency, audio and sustained performance require separate checks. Regular RG DS performance remains unverified on physical hardware.

## Interaction rules

1. **Computers opens first.** Focus the last successful PC. Connecting requires a deliberate action. Settings remains available while offline.
2. **Use defaults with per-PC overrides.** A PC inherits each global setting until the player changes that field. Show both the effective value and its origin.
3. **Reserve the upper screen for the stream.** Before connecting it shows context. While playing, place controls and optional metrics below.
4. **Support touch and physical controls.** A player must be able to add an address, pair, navigate, cancel, retry and disconnect using buttons alone.
5. **Protect the remote session.** Disconnect ends only the local stream. Quit app on PC names the computer and app, requests confirmation and defaults to Cancel. Retry, wake and switching PCs never issue Quit.
6. **Keep simple fallbacks.** Manual entry, text lists, the original input layout, basic video presets and manual Retry must work when optional features fail.

### Screen contract

| Screen | Upper panel | Lower panel | Back action |
|---|---|---|---|
| Computers | Selected PC, status, last app, profile | PC list, Connect, Add PC, Settings, PC actions | Exit Moonlight |
| Add or Edit PC | Input guidance and validation | Name, IPv4, Save, Connect, Cancel | Discard draft after confirmation when dirty |
| Pair | PC name and instructions | Temporary PIN, progress, Cancel | Return to selected PC |
| Settings | Help and effective value | Categories, Apply, Reset | Offer Save, Discard or Continue editing |
| Library | Cover, title, active session | Resume, Favorites, Recent, All, Refresh | Computers with focus restored |
| Starting or Retry | PC, app and stage | Progress, Cancel, Retry when safe | Cancel pending work |
| Streaming | Remote video only | Trackpad, Keyboard, Quick settings | Close active tool first |
| Disconnect or Quit | Current PC and app | Consequence, Cancel and confirmed action | Cancel |

Reuse the existing night artwork, type and focus colors. Label status in words as well as color. Give each modal its own focus. Consume its closing input before restoring the underlying screen.

## Foundation

### F1 · Record the baseline

- [ ] Record the source revision, device model, BananaOS version and vendor revisions. Rebuild with [prepare.sh](prepare.sh). Verify [client.patch](client.patch) reached the compiled sources. A stale build tree previously produced different pairing behavior.
- [ ] Run the current screen, request, decoder, controller, failed-write and Store tests. Capture address, library, PIN and controls views with synthetic data only. Record cold start time, memory and package size.
- [ ] On a test PC, capture the original desktop resolution and refresh rate. Test Launch and Resume at the native profile. Disconnect the last client and record the actual restored mode. Record any host limitation separately from client failures.
- [x] Retain the installed version and a private backup of its data for rollback. Use disposable profiles for automation. Do not copy pairing material into fixtures or artifacts.

**Pass when** the baseline is reproducible, hardware gaps are recorded and rollback is possible without touching another app.

### F2 · Separate screen state from persistent state

- [x] Keep [src/main.cpp](src/main.cpp) responsible for the SDL lifecycle and presentation. Keep [src/view.h](src/view.h) responsible for layout and hit areas. Avoid network calls or file writes in draw functions.
- [x] Introduce small modules when needed. Suggested responsibilities are `preferences` for defaults, `computers` for saved PCs, `session` for connection state, `library` for app metadata and `input` for control modes.
- [x] Treat the focused PC, the last successful PC, the active PC and a form draft as separate values. Use stable IDs rather than list positions. Keep scroll offsets and unsaved edits in memory.
- [x] Give each connection attempt an ID and cancellation flag. Apply results only when the PC, page and attempt still match. Keep SDL work on the main thread. A worker must not retain references to a closed screen.
- [x] Keep one active authenticated session. Preserve the launcher's process reset on host changes. Save preferences before reset and clear transient input and tasks. Ensure a failed connection cannot restart itself in a loop.

**Pass when** a late reply from PC A cannot open its library after selection moves to PC B, and a fresh process can reconstruct the home screen.

### F3 · Storage and migration

Use the existing Store-preserved `data/` directory. Start with a single versioned document for related metadata so the selected PC and host list cannot drift apart. Use a small bounded parser available in both the build container and BananaOS. Record the license and footprint of any new dependency.

| Proposed record | Fields and rules |
|---|---|
| Root | Schema version, global settings, last successful PC ID, optional preferred PC ID, PC records |
| PC | Stable local ID, display name, normalized address, optional verified server identifier, last success time, optional wake information, overrides |
| Library item | PC ID and Sunshine app ID, favorite flag, last successful play time, title and optional artwork cache key |
| Session only | Temporary PIN, attempt ID, reachability, held inputs and decoder counters. Never persist these. |
| Existing trust data | Keep the client identity and server pins outside preferences. Never copy secret material into the document. |

- [x] Validate types, field lengths, addresses, ranges, duplicate IDs and references. Treat a missing file as a new installation. Preserve malformed and newer schemas, explain the issue and offer a read-only session.
- [x] Write beside the destination, flush, close and atomically replace the file. Preserve the prior valid state if a write fails. Test a full card, read-only directory, interrupted save and immediate restart.
- [x] On first migration, read `data/last-host` and recognize `host-<IPv4>.pub` records. Import valid unique addresses once. Treat an unverified last address as a suggestion. Recheck stored trust before showing a verified pairing.
- [x] Leave original identity files and pins intact. Record migration completion in the same successful save. Reopening an interrupted migration must not duplicate entries. Never resurrect an intentionally forgotten PC.
- [x] Keep disposable artwork separate from identity data. Exclude personal information from ZIPs, screenshots, crash reports, logs and source bundles.

**Pass when** clean, single-address, several-pin, unpaired, malformed, newer-schema and interrupted-migration fixtures survive two restarts with the expected records and unchanged identities.

## Computers and settings

**v0.2.0 · Deliver a reliable daily connection flow.** H1 requires F3. H2 and H3 build on H1. S1 can begin with saved fixtures while H2 is underway. S2 and S3 need a working connection. R1 is required before release.

### H1 · Computers home

- [x] Replace the initial address page with a selected list of saved PCs. Show the name, latest known status and last successful connection. Keep Add PC and Settings visible. An empty list focuses Add PC.
- [x] Focus the preferred PC if explicitly set, otherwise the last successful PC, otherwise the first saved PC. Never change focus because a background check completes.
- [x] Give reachability and trust independent labels. Reachability can be Unknown, Checking, Online or Unreachable. Trust can be Unpaired, Saved, Verified or Identity changed. An unreachable PC can still have saved pairing information.
- [x] Show only actions relevant to the selection. Keep Connect primary. Put Rename, Edit address, Set preferred and Forget under a secondary menu. Show a short empty-state explanation instead of an empty list.
- [x] Resolve a successful PC only after authentication and a valid application-list response. A valid empty list should show a helpful empty state. A cancelled PIN, probe or failed request cannot claim last success.
- [x] Keep the first screen interactive without waiting for network checks. Use lightweight, read-only availability checks for saved PCs. Do not use the current state-writing `Host::connect` as a background probe.

**Acceptance** — With two saved PCs and one unpaired suggestion, start offline, open Settings, bring one PC online and confirm focus stays put. Connect to PC B, restart the launcher and confirm B is selected unless an explicit preferred PC exists.

### H2 · Add, edit and forget a computer

- [x] Reuse the numeric keypad for IPv4. Support digit entry, dot, backspace, clear, confirm and cancel with touch and controller. Reject invalid octets and duplicate normalized addresses. Highlight an existing match rather than creating a duplicate.
- [x] Provide a small local name editor with a default generated label. Do not block v0.2 on the streaming keyboard planned for v0.4. Handle long names and duplicate labels by showing the address on the selected detail screen.
- [x] Separate Save from Connect. Keep a draft isolated until saved. Renaming preserves all history, preferences and pins. Changing an address creates an unverified candidate until the player verifies the target.
- [x] If the identity matches by an authenticated check, retain the original local ID and metadata. If it cannot be established, offer a new PC record and leave the original intact. Never copy the prior key to the new address solely because a name matches.
- [x] Confirm Forget by PC name. Explain which local favorites, overrides, cached artwork and trust data will be removed. Keep every other PC and the shared client identity. Distinguish local removal from revoking access on Sunshine.
- [x] Make partial removal recoverable. Persist a pending removal before deleting PC-specific files, finish it on restart and never allow a stale pin or imported address to recreate the PC silently.

**Acceptance** — Add two PCs with similar names, cancel an edit, rename one, reject an invalid address, change one address and forget only the other. Restart after each operation. Verify all unrelated files and settings remain intact.

### H3 · Pairing, authentication and session boundaries

- [x] Use the existing PIN flow with the PC name, instructions, visible progress and Cancel. Keep the temporary PIN out of logs and saved records. Prevent repeated button presses from opening parallel pairing attempts.
- [x] Distinguish an offline PC, an expired PIN, denied pairing, a changed server key and an authenticated PC with no configured apps. Give each a useful recovery action.
- [x] Stop on an identity mismatch. Explain how to verify the host, then offer an explicitly confirmed local reset and re-pair. Never retry an identity mismatch automatically.
- [x] Ensure cancelled requests cannot commit a late success. Network cancellation must not freeze rendering. Allow the transport to finish cleanup before starting another authenticated session.
- [ ] Preserve existing pairing on upgrade. On PCs that still trust this client, reconnect without another PIN. Test what happens when the PC revokes this client.
- [x] Preserve the current Resume and confirmed Quit controls while the richer library is pending. Disconnect returns to the selected computer without ending the remote app.

**Acceptance** — Complete pairing, close the app, reopen and reconnect. Cancel a separate pairing, then reproduce timeout, key mismatch and revocation with disposable test identities. No case may overwrite another PC's trust.

### S1 · Persistent Settings

- [x] Add a Settings entry on Computers and a This PC settings action on the selected computer. Render the inherited value beside each override. Resetting an override restores inheritance. Reset all settings must never clear PCs, pairing or app history.
- [x] Use one draft per visit. Left and Right adjust values. Show an Apply action and a change summary on exit. On save failure keep the draft available, explain the failure and keep the last working profile.
- [x] Keep common controls visible and advanced options collapsed. Each field must have a working effect before it is exposed. Show controls for discovery, remapping, reconnect and diagnostics only when their implementation lands.
- [x] Compute effective settings in one place. Start with device defaults, then apply saved global values, PC overrides and temporary session choices. Show temporary choices as session-only.

| Setting | Initial behavior | When a change takes effect |
|---|---|---|
| Resolution | Native upper panel plus existing 360p, 480p and 576p options. Show dimensions and aspect ratio. | Next connection |
| Bitrate | Preset default or manual Mbps. Initial native values are 6 Mbps on Plus and 2.4 Mbps on RG DS. | Next connection |
| Frame rate | Display 30 FPS as the fixed baseline. Expose higher rates only after D4. | Next connection |
| Match PC resolution | Default on for Native, off for widescreen fallbacks. Allow explicit override. | Launch or Resume |
| Audio | Local volume and mute, separate Play audio on PC preference. Preserve existing local playback by default. | Local changes live, host audio on reconnect |
| Input | Pointer speed, tap to click, natural or reversed scrolling, restore defaults. | Immediately after Apply |
| General | Preferred PC, remember last successful connection, compact status visibility. | Next visit or immediately where relevant |

### S2 · Video and host display behavior

- [x] Replace assumptions about four fixed profile indices with validated values. Keep Y as a quick profile selector. Display the actual dimensions instead of an ambiguous height alone. Keep a quick selection temporary unless the player explicitly saves it.
- [ ] Allow a bitrate decrease without changing 4:3 resolution. Show the effective bitrate before starting. Clamp values to tested device ranges. Reject impossible combinations and explain which field needs correction.
- [x] Pass the effective width, height, frame rate, bitrate and host display request into both Launch and Resume. Continue using H.264. Keep the stacked framebuffer height out of stream negotiation.
- [x] Preserve aspect ratio when the selected stream and panel differ. Center the video, map touch coordinates only inside the active picture and clear old pixels after a mode change.
- [x] Explain that matching the desktop is a request to Sunshine. Do not edit host-wide settings from the handheld. If the PC declines or lacks the requested mode, offer a retry with matching disabled. Do not report the requested resolution as a measured PC mode.
- [x] Extend [scripts/request-test.cpp](scripts/request-test.cpp) with native and fallback presets, manual bitrate, host matching on and off, local audio, override removal and invalid settings. Check the effective stream configuration as well as the outgoing request.

**Acceptance** — Lower only the bitrate on Plus and confirm the outgoing request remains 1024×768. Repeat on RG DS at 640×480. Check host matching enabled and disabled for both Launch and Resume. Check the desktop directly before, during and after a live session.

### S3 · Sound and pointer behavior

- [x] Implement local gain and mute where decoded audio enters the SDL queue. Keep mute distinct from audio device failure. Avoid clipping, stale queued audio after unmute and unbounded queue growth.
- [ ] Make Play audio on PC independent from local mute. Verify the actual behavior of the test host and document unsupported combinations.
- [x] Replace the fixed pointer multiplier with a saved speed. Keep fractional movement between events. Respect tap threshold, tap-to-click and scroll direction. Preserve explicit click buttons.
- [ ] Verify quiet, loud, muted and missing-audio-device cases. Confirm settings persist across restart and a host-specific adjustment never leaks to another PC.

### R1 · Manual recovery in the first release

| Failure | Primary action | Preserve |
|---|---|---|
| Unreachable PC or timeout | Retry or Edit address | PC entry and pairing |
| Pairing expired | Start a fresh pairing | Other PCs and their keys |
| Identity changed | Stop and review identity | Original pin until confirmed reset |
| Empty library | Refresh or return to Computers | Authenticated PC |
| App launch rejected | Return to library with reason | Selected app and profile |
| Stream interrupted | Retry after rechecking the active session | Remote app, PC and settings |
| Storage failure | Retry save or continue for this session | Last valid saved state |

- [x] Keep the failed stage and a short user-facing explanation. Offer Retry without requiring re-entry of the address. Cancel invalidates the pending request.
- [x] On retry, ask the host which app is running. Offer Resume for the same app. If another app is active, explain the conflict. Never terminate it or launch a second copy implicitly.
- [x] Clear old audio, reset held inputs and tear down the previous connection before another attempt. Use the process boundary if the library requires it.

**v0.2 release gate** — Pass tests T01–T06 and T12 below. Demonstrate the complete return path with buttons alone and touch alone. Preserve all working v0.1.1 fallback profiles.

## App library

**v0.3.0 · Make the next launch faster.** Start with reliable text and session actions, then add persistent favorites and artwork. The library must remain usable if image loading fails.

### L1 · List, refresh and resume

- [x] Separate the running-session descriptor from the applications returned by Sunshine. Replace the current single-item substitution with a prominent Resume action above the library when the host permits browsing.
- [x] Show All, Favorites and Recent. Hide empty secondary sections or give them a useful explanation. A single-app PC still gets a clear launch action, without redundant navigation.
- [x] Maintain focus by PC and app ID across refresh, sorting and page changes. Fall back to the nearest remaining item if one disappears. Test empty, one, four, five and large lists.
- [x] Add manual Refresh, a cancellable loading state and a retryable error. Keep the prior list visible as cached data until a fresh response arrives. Do not present stale availability as live.
- [x] Keep Quit app on PC separate from Disconnect. Put it behind a named confirmation. Refresh session state after success, rejection or a timeout. A read-only library failure must never become a quit request.

### L2 · Favorites and recent apps

- [x] Key every record by local PC ID and Sunshine app ID. Preserve favorites when titles change. An app on another PC with the same numeric ID is unrelated.
- [x] Support a visible favorite toggle and a controller shortcut. Reflect changes in All and Favorites immediately and roll back the display if persistence fails.
- [x] Move an app to Recent only after its first displayed frame. Deduplicate Resume entries. Start with eight recent apps per PC. Allow clearing recent history without touching favorites or pairing.
- [x] Mark missing favorites as unavailable after a confirmed refresh. Offer removal. If the app returns with the same ID, restore access. Do not transfer records based on a matching title alone.
- [x] Show the last playable app on Computers. A quick-launch action must still check identity and active-session conflicts.

### L3 · Cover art

- [ ] Confirm the artwork request and response format with a disposable Sunshine host. The current wrapper exposes app listing, launch and quit. Verify how to retrieve artwork and where to enforce existing host trust before adding a request.
- [x] Render a title fallback immediately. Load the focused cover first and prefetch only nearby entries. Prefer a single large upper-screen cover with legible lower-screen text rows.
- [x] Cap response bytes, decoded dimensions, worker count and cache size. Start with one loader and a 16 MiB disk budget per PC. Measure on both models before increasing it. Use generated file IDs instead of app names as paths.
- [x] Store thumbnails in a disposable per-PC cache. Write complete files before replacing older ones. Evict least recently used entries, expose Clear artwork cache and keep identity and favorite records out of eviction.
- [x] Ignore delayed images from a previous host or selection. Treat missing, oversized, invalid and slow artwork as recoverable. Stop unnecessary background downloads before streaming.

**v0.3 release gate** — Pass T07 and repeat T03 and T06. Show two PCs with duplicate app IDs, unavailable artwork, a renamed favorite and a running app. Confirm the list stays responsive during refresh.

## Streaming controls

**v0.4.0 · Keep the game visible while controlling the PC.** Build the input boundary first. All new controls share it.

### I1 · Input ownership and menu access

- [x] Use explicit modes for Gameplay, Trackpad, Keyboard, Quick settings, Magnifier and Confirmation. Keep physical gamepad forwarding in normal play. Consume local navigation events while an overlay owns focus.
- [x] Provide a visible lower-screen menu handle and an optional configurable controller chord. Prototype holding Start and Select together for 500 ms. Verify ordinary short presses still reach the game and a recognized shortcut does not also trigger a remote action.
- [x] Release remote buttons, axes, triggers, keys, modifiers and mouse buttons on mode change, focus loss, suspend, disconnect and controller removal. Require a neutral state before forwarding held controls again.
- [x] Preserve the existing disconnect confirmation. Back closes the current tool first. A tap that closes an overlay must not click the remote desktop underneath it.

### I2 · Trackpad and direct pointer

- [x] Keep relative motion as default. Support tap, explicit left and right click, hold-and-drag, scroll and release outside the pad. Cancel a gesture when its owning finger disappears.
- [x] Add an optional absolute pointer mode with a visible mapped area. Translate lower-panel positions to the active image, account for letterboxing and clamp edges. Evaluate `LiSendMousePositionEvent` against the pinned library.
- [x] Expose live speed and scroll direction controls. Offer a desktop-friendly layout with drag lock and a clear indicator when a button is held. Provide an always-reachable release action.
- [ ] Test a file drag, text selection, scrollbar movement, fine pointer positioning and screen corners at both native sizes and a widescreen fallback.

### I3 · On-screen keyboard

- [x] Start with letters, digits, punctuation, Space, Enter, Tab, Esc, Backspace, Delete and arrows. Include Shift, Ctrl, Alt and a second page for function and navigation keys.
- [x] Support one-shot and visibly latched modifiers with a Clear action. Support repeat for editing and navigation keys only. Prevent repeated shortcuts and accidental modifier lock.
- [ ] Use physical key events for shortcuts and a supported text path for characters. Check `LiSendKeyboardEvent2` and `LiSendUtf8TextEvent` on the pinned dependency. Test English and Turkish input, including dotted and dotless I. Document any host-layout restriction.
- [x] Keep the keyboard usable from the D-pad. Provide an obvious way to return to the trackpad. Never retain typed text, copy it into logs or expose it in screenshots.
- [ ] Validate Alt+Tab, Ctrl+A, Ctrl+C, Ctrl+V, Shift+arrow, Esc, held Backspace and recovery after a disconnect with Ctrl held.

### I4 · Quick settings, remapping and accessibility

- [x] Offer volume, mute, pointer speed and basic status immediately. Put resolution, bitrate, frame rate and host changes under Next connection. Never interrupt a live game simply because a setting was highlighted.
- [x] Separate local UI bindings from remote controller mappings. Start with ABXY swaps, trigger and shoulder mapping, stick inversion, dead zones and reset. Show both physical labels and resulting PC actions.
- [x] Detect duplicate bindings. Retain a recovery shortcut and touch access to Reset even when the custom mapping is unusable. Store overrides per PC using the settings model.
- [x] Provide a lower-screen magnifier centered on the pointer, with adjustable zoom and a region lock. Use the most recent decoded frame. Limit updates while static, avoid a second decode and disable the tool gracefully if it causes missed frames.
- [x] Add a compact performance toggle with displayed FPS, audio status and stream dimensions. Keep unavailable measurements explicitly unavailable. D3 adds the full breakdown.

**v0.4 release gate** — Pass T08 and T09. Type text, drag an item, zoom, adjust volume, resume controller play and disconnect without stuck keys or unintended remote commands. Compare frame pacing with the overlay open and closed.

## Discovery and recovery

**v0.5.0 · Reduce network troubleshooting without making it a prerequisite for play.**

### D1 · Discover PCs

- [x] Evaluate the discovery interface available in the pinned Moonlight libraries and BananaOS. Prototype local service discovery on a controlled LAN with one Sunshine host. Keep Add by IPv4 permanently available for routed or filtered networks.
- [x] Offer a user-initiated scan with progress, cancellation and a finite timeout. Group repeated advertisements. Keep discovered records separate from saved, verified PCs.
- [x] Never pair, launch, transfer trust or replace an address solely because a device advertises the same name. Confirm an address change through H2. Offer a clear rescan action when Wi-Fi returns.
- [ ] Test no network, no discovery service, duplicate hostnames, a changed address, a sleeping PC and a manually reachable PC missing from discovery.

### D2 · Wake-on-LAN

- [x] Offer Wake only for a configured machine with a validated wake destination. Explain that host firmware, adapter settings and network support must allow wake. Never infer wake capability from the offline label alone.
- [x] Require explicit Wake. Send once, throttle repeat presses, show progress, cancel waiting on request and recheck reachability for a bounded period. Start with a 30-second window.
- [x] Report success only when the PC responds. Leave Connect under player control. If waking fails, retain the PC and provide Retry or Back without prompting to re-pair.
- [ ] Verify on a supported sleeping test machine. Separately test invalid configuration, an already-awake PC and a network that does not forward wake traffic.

### D3 · Diagnostics and reconnect

- [x] Track decoded and displayed FPS separately. Include frame skips in the presentation buffer, audio queue duration, negotiated dimensions, requested bitrate, decode time and available network measurements. Distinguish requested bitrate from measured traffic.
- [x] Evaluate the pinned library's `LiGetEstimatedRttInfo`, `LiGetPendingVideoFrames` and `LiGetPendingAudioDuration`. Label round-trip time accurately. Do not describe it as end-to-end controller latency. Never infer packet loss from a low display FPS.
- [x] Refresh the diagnostics view at most once per second. Keep a bounded history of numeric samples. Redact host names, addresses, PINs, keys, session URLs and typed text from exported diagnostics.
- [x] Extend R1 with optional automatic recovery for unintentional interruptions only. Start with three cancellable retries after 1, 2 and 4 seconds. Show the next attempt and offer manual Retry when exhausted.
- [x] Recheck identity and the active app before resuming. Stop on a changed key, revoked access, a different active session or missing app. Never reconnect after intentional disconnect or remote Quit. Do not replay stale controller events.
- [ ] Test access-point loss, host restart, handheld sleep, host sleep, pairing revocation, changed app, manual cancellation and repeated reconnect cycles. Verify old workers cannot update the new stream.

### D4 · Performance and quality policy

- [ ] Retain native 30 FPS as the reference. Compare all presets under identical motion, host settings and network conditions. Record decode and presentation time, missed frames, audio gaps, memory, temperature where available and button response.
- [x] Start automatic bitrate selection with tested preset values and explicit low-bandwidth alternatives. A recommendation can adjust bitrate independently of aspect ratio. Expose live adaptation only if the pinned transport supports it and measurements show stable behavior.
- [ ] Evaluate 60 FPS independently on each model and resolution. A 30 FPS frame has about 33.3 ms and a 60 FPS frame about 16.7 ms for the full path. Measure sustained presentation and audio before offering a higher target. Keep an immediate return to 30 FPS.
- [ ] Treat hardware decoding and extra codecs as feasibility work. Confirm the platform exposes a supported decoder, verify licensing and measure latency and power consumption before scheduling implementation. Do not advertise unsupported toggles.

**v0.5 release gate** — Pass T10 and T11. Keep manual connection, retry and the original decoder path working even when discovery, wake, telemetry or optional high-performance modes are unavailable.

## Verification matrix

Run T12 for every release and retain each earlier gate as a regression check. Use synthetic PC names, dummy identities and deterministic host responses in automation. Repeat critical journeys on hardware. Mark a case as blocked if a device or host is unavailable, and record exactly what was verified in its place.

| ID | Scenario | Actions | Expected result | First gate |
|---|---|---|---|---|
| T01 | Clean and legacy startup | Launch empty, last-address only, multiple pins, partial migration and newer schema fixtures twice | No duplicate entries, no invented trust, no overwritten unknown files | 0.2 |
| T02 | Persistence and failure | Save two PCs, edit one, simulate failure on write, close and replacement, reboot | Last valid profile survives. Player sees what failed. Identity unchanged | 0.2 |
| T03 | Pairing and selection | Connect A then B. Cancel C. Change A's host key in the fixture. Forget B | Last success stays correct, changed key blocks connection, unrelated records survive | 0.2 |
| T04 | Request correctness | Launch and resume at both native sizes and all fallbacks. Vary bitrate, host matching and host audio independently | Each requested field matches the effective profile. No stacked video dimensions | 0.2 |
| T05 | Host display | Record the PC mode, connect, resume, disconnect last client, repeat with matching disabled | Confirm actual desktop behavior and restoration. Document unsupported host modes and fallback | 0.2 |
| T06 | Navigation and manual recovery | Use touch only, then controller only. Test slow responses, cancellation, network loss and Retry | Focus, host and settings survive. No unintended Quit, stale UI or duplicate launch | 0.2 |
| T07 | Library isolation | Use duplicate IDs, a renamed app, missing artwork, removed favorite and cache exhaustion | Host lists stay independent, stale images never replace the selection, text remains usable | 0.3 |
| T08 | Desktop controls | Drag, scroll, type, switch tools, magnify, remap controls and release held keys on interruption | Correct pointer coordinates and balanced key presses and releases | 0.4 |
| T09 | In-stream adjustments | Mute, change volume and pointer speed, change a next-session field, reset bindings | Live changes are immediate. Deferred changes wait. Stream continues | 0.4 |
| T10 | Network lifecycle | Discover duplicates, wake a supported PC, sleep the handheld, interrupt Wi-Fi and cancel a retry | Bounded waits, explicit wake, no silent identity change or loop | 0.5 |
| T11 | Sustained streaming | Run the benchmark below with and without overlay. Repeat on both models when available | Report frame pacing, audio, memory and recovery by model and preset | 0.5 |
| T12 | Store lifecycle | Install, simulate a damaged download, upgrade with saved preferences, remove, reinstall | Each model shows one working Moonlight tile with the correct icon. No identity data ships. Player data survives | Every release |

### Test layers

1. **Model tests** — Use temporary directories, a fake clock and a fake host transport. Cover schema migration, preference merging, stable selection, address validation, stale results, backoff, history ordering and input release. Run without a network.
2. **Request tests** — Keep the existing wrapped HTTP boundary. Assert Launch and Resume arguments without emitting a real request. Replace transport responses with test fixtures for failure handling.
3. **Screen tests** — Extend `--screens` for empty, populated, offline, changed-key, settings, library, controller and keyboard states. Render 640×960 and 1024×1536 stacked surfaces. Check focus order, touch centers, boundaries, modal capture, clipping and long labels.
4. **Media tests** — Test native and widescreen H.264 samples, audio device loss, queue growth and overlay toggling. Check that geometry and touch transforms agree. Keep decoder timing separate from live performance.
5. **Device tests** — Run the packaged ARM64 binary on the Plus, then the regular model when accessible. Verify both panels, physical button labels, font availability, launch from Apps, suspend and return to BananaOS. Test the installed build again after a reboot.

### Reproducible commands

Run these from the repository root in the Debian ARM64 build environment described in [README.md](README.md). Use a clean build directory or a verified source bundle. The standalone test invocation is useful during development. Packaging reruns the suite.

```sh
./prepare.sh
./build.sh
./scripts/test.sh
./scripts/package.sh
version=$(cat VERSION)
python3 scripts/test-store.py "$STORE_CLI" "$CATALOG_JSON" "dist/rgdsmoon-$version-aarch64.zip" dist/rgdsmoon-0.1.1-aarch64.zip
```

Set `STORE_CLI` to the BananaOS-patched Store script and `CATALOG_JSON` to a catalog containing the matching app. Use an isolated Store root. Confirm the test compares the packaged icon and checks that private data is absent. The dummy-key fixture also checks saved PC metadata retention.

### Hardware benchmark

- [ ] Use the same host app, repeatable scene, network location, sound level and display profile. Record build and host versions. Capture idle and active memory after a short warm-up.
- [ ] Run at least 15 minutes of real-time native streaming per physical model, with desktop text, fast camera motion, controller play and sustained audio. Repeat the worst case with the overlay enabled and a lower-bitrate fallback.
- [ ] Record median and 95th-percentile decode/presentation times, displayed FPS, interruptions, memory growth and visible or audible failures. Describe the method and any unavailable counters.
- [ ] Repeat 10 connect/disconnect cycles, including cancellation during startup and one host restart. Check that the next connection has working controls and sound, no held buttons, no orphan workers and no accumulating audio delay.
- [x] Treat crashes, lost pairing data, incorrect remote commands, endless retry loops and stuck input as release blockers. If an optional profile cannot hold its target, keep it experimental or unavailable on that model.

## Delivery and rollback

- [x] Update the version, README, controller guide, host display notes and screenshots to match the tested interface. Remove the old Store guidance to start at 360p once the matching package is ready.
- [x] Verify the ARM64 archive, expected executable paths and permissions, Store icon, launcher and dependency notices. Generate a matching source bundle with the pinned vendor sources, patches and required library sources. Verify release checksums.
- [x] Use a disposable prior-version installation for upgrade testing. Confirm settings persist after normal exit, restart and Store update. Confirm removal retains the documented data directory. Inspect the archive file list for accidental client data.
- [x] Keep a compatible previous package and a private copy of pre-migration metadata. Test rollback in isolation. Do not downgrade the schema in place or overwrite a newer trust store with stale keys. Preserve both copies on incompatibility.
- [x] Record what was tested on physical hardware versus simulated devices. Treat repository publication, Store submission and personal-device installation as separate operations. Check the current [Store submission](https://github.com/Bananalinux/BananaLinux/pull/581) before any requested publication.
- [x] Update this plan with checked tasks, evidence, open issues and the next handoff. Separate benchmark results by device and retain the last known-good build reference.

## Suggested implementation batches

| Order | Scope | Review checkpoint |
|---|---|---|
| 1 | F1–F3, H1 | Existing installations boot into a usable Computers view and survive restart |
| 2 | H2–H3, R1 | Add, pair, edit, forget, cancel and retry on two test PCs |
| 3 | S1–S3 | Persistent profiles and independent display matching close v0.2 |
| 4 | L1–L2 | Text library, safe resume, favorites and recent apps work before artwork |
| 5 | L3 | Artwork failures degrade gracefully and the cache stays within budget |
| 6 | I1–I3 | Button ownership, desktop pointer and keyboard work as a complete task |
| 7 | I4 | Live settings, remapping, magnifier and recovery controls close v0.4 |
| 8 | D1–D2 | Discovery and explicit Wake work alongside manual connection |
| 9 | D3–D4 | Recovery and measured performance close v0.5 |

## Design sources

These are behavioral references. Retain RGDSMoon's existing visual language and evaluate performance on the target hardware.

- [NextUI Moonlight Pak v0.1.0](https://github.com/richieszemeredi/nextui-moonlight-pak/blob/v0.1.0/src/config.c) informed named PC records, active selection and saved quality settings on a handheld with the same 1024×768 panel size.
- [Moonlight N3DS v3.0.1](https://github.com/zoeyjodon/moonlight-N3DS/blob/v3.0.1/src/input/touch/MenuTouchHandler.cpp) informed the lower-screen pointer, keyboard and magnifier modes.
- [Vita Moonlight 1.0.0](https://github.com/xyzz/vita-moonlight/blob/1.0.0/README.md) informed discovery, wake, bitrate choices and configurable shortcuts.
- [Moonlight Switch v1.5.0 favorites](https://github.com/XITRIX/Moonlight-Switch/blob/v1.5.0/app/src/favorite_tab.cpp) and [in-game controls](https://github.com/XITRIX/Moonlight-Switch/blob/v1.5.0/app/src/ingame_overlay_view.cpp) informed per-PC favorites and live adjustments.
- [Sunshine display configuration](https://docs.lizardbyte.dev/projects/sunshine/latest/md_docs_2configuration.html#dd_configuration_option) explains why the host's actual resolution and restoration must be checked independently of the stream request.
- [Pinned Moonlight Common C interface](https://github.com/moonlight-stream/moonlight-common-c/blob/b126e481a195fdc7152d211def17190e3434bcce/src/Limelight.h) is the starting point for input, queue and timing support. Confirm runtime behavior on each platform.
