## Quick start
Install Diamond Crush from the App Store or release ZIP, then copy your own `Bejeweled 1.0.ipg` into `/.diamond-crush` on the SD card. Launch the game. The approved title and licensed Bondoki CC0 gem atlas are included. No separate gem preparation is needed. Existing valid original-derived `gems.dct` takes precedence if present; otherwise bundled `gems-cc0.dct` works automatically. The executable also embeds the same verified CC0 atlas directly in the executable, so missing or corrupt external gem files cannot prevent play. Original music conversion is optional; original WAV cues are read from the IPG. Historical development notes below describe older builds that required separate gems.

# Diamond Crush

Native Bejeweled recreation for Q2 Pod, using Q2 Zuma / Carbon-66 Challenger Deep resource infrastructure. Supply your own original `Bejeweled 1.0.ipg`; no original game assets are distributed.

## Install
Download the tested CI artifact from Actions (or an official tagged release), unzip the inner `q2-diamond-crush.zip`, copy `.diamond-crush` to the SD root, and put the IPG beside `q2app`. Launch Games > Diamond Crush. Includes 52px, 40px and 96px white transparent Home preview icons for Q2 Pod 1.9.6.

Classic and Action modes, automatic saves, best scores, hints, sound effects, optional music. Use the wheel to move, Centre to select/swap, Return to pause. Touch two adjacent gems to swap. See [optional music setup](docs/music.md).

## Languages

Diamond Crush shows the language Q2 Pod is set to (System settings → Language), in 33 languages besides English. Words drawn as pictures in your own game file (Excellent, Game Over) stay in English. [lang/README.md](lang/README.md) says how to correct a translation.

## Build
`make check && make app && make preview`, then `./build.sh` and `python3 tools/check_package.py dist/q2-diamond-crush.zip`. Requires Clang, LLD, GCC, Python, zip and ALSA development files on Linux. Tag `vX.Y.Z` to run the official release workflow only after the exact approved title.dct is committed; the release validator requires it.

## Known limitations
Manual-derived gem textures, approximate scoring and timing, hardware validation and performance measurements pending. No claims of exact iPod emulation or stable hardware release.

## Optional approved title artwork
Copy `title.dct` from the supplied artwork pack beside `q2app`. The game uses the actual approved purple logo and green landscape, independently animated center gem and moving orbital highlights. Without the pack the game shows an explicit missing-artwork notice. For local regeneration, `python3 tools/prepare_title.py approved.png card` (requires Pillow, NumPy and OpenCV). The build includes `card/title.dct` when present. No mockup or original art is embedded in the repository. Run `build/title-preview card/title.dct 0 title.ppm` for a real renderer preview.

## Original executable port (active direction)
The existing native application is a compatibility prototype, not a faithful binary port. See [original execution plan](docs/original-executable-port.md) and run the read-only preflight tool before starting the upstream original-game runner.

## Optional original-manual-derived gem textures (historical alpha setup)
Run `python3 tools/prepare_gems.py 'Bejeweled 1.0.ipg' card/gems.dct --preview gems.png` (Pillow). Or generate the same file directly in the installed card folder. The source is the player's exact English manual screenshot, not the original sprite atlas; the mask and upsampling are recreated. The alpha renderer requires a valid atlas and no longer draws procedural substitute gems. No proprietary pixels are committed or included in public build packages. Original high-resolution atlas recovery remains outstanding.

## Fidelity policy
Only the name and approved title screen are intentionally customized. Gameplay, menus, sound, art and animations should match the original; the current neutral menu and incomplete gem/animation resources are temporary, not approved redesigns. `menu.dct` is no longer used or packaged. Original WAV match, large-match, cascade, start and game-over cues are loaded from the supplied IPG. Their trigger mapping is reconstructed from observed gameplay and filenames, not an exact recovered original event table.

## Loading screen installation
The approved animated title appears before IPG decoding and remains visible for at least 0.75 seconds, independent of queued input. Animation is capped at about 17 frames/s, and the decoded title buffers are released before the menu appears. If `title.dct` is absent or invalid, an explicit notice appears. Put the approved 286220-byte `title.dct` (SHA-256 `dcad34dd7614cfb08870682addf058fca28c345d7f17020544f9987986c505e8`) beside `q2app` on the SD card. To include it in every build, commit that file as `card/title.dct`; CI warns when it is missing and validates the file format when present. The exact approved title is now committed as card/title.dct (41dc52e); ordinary builds include it.

## Fidelity diagnostics
`make board-preview` builds a host-only screenshot tool using the actual gameplay renderer. Run `build/board-preview /path/to/.diamond-crush /tmp/board.ppm 42 0` (0 Classic, 1 Action). No saves are changed. `python3 tools/inspect_original.py 'Bejeweled 1.0.ipg'` inventories the original RO sprite banks and WAV format. Original sound effects now retain their PCM16 mono/stereo layout; existing optional unsigned mono music remains compatible. This increases effect memory compared with the lossy 8-bit conversion. No visual changes or newly distributed proprietary assets.

Music now streams from a fixed 32 KiB sample buffer. The optional new stereo PCM pack preserves the source sample rate and stereo layout; legacy mono PCM remains supported. See [music preparation](docs/music.md).
## Q2 native controls
The Volume menu uses the firmware's card-game volume interface when it acknowledges the query. Options expose Game Music On/Off, Set Effects Volume, Brightness (System/Minimum) and Show Hints. Brightness is a temporary Q2 Pod dim request, not a persistent setting or arbitrary brightness slider. The original Auto mode depends on coexistence with system music; `audio=1` currently stops system playback, so Auto is not yet offered. Menu artwork remains a temporary fallback. No save format change.

## Audio source (Q2 Pod audio=2)
Options > Audio Source switches between Game (original sound effects and optional game music) and System (leave playback to Q2 Pod; game sounds muted). The selection persists in `audio-source.cfg`, independent of DC02 saves. The app waits for the firmware's audio grant before opening ALSA and closes the mixer/PCM before returning ownership. Local-player playback is restored by firmware; Spotify/radio may remain paused. Touch/swipe or wheel/Centre still operate the board in System mode; playback keys may belong to the system. This is an explicit source setting, not exact original automatic music coexistence. Requires Q2 Pod firmware supporting audio=2; older builds may be silent or have legacy exclusive audio. No root access, no audio mixing across separate PCM owners.

See [alpha integration checklist](docs/alpha-integration.md) before tagging a release; a successful build does not establish original-game parity or physical audio routing.

## One-step local resource setup
Install Pillow and run `python3 tools/prepare_assets.py 'Bejeweled 1.0.ipg' /path/to/.diamond-crush --title /path/to/title.dct` after merging the alpha build onto your SD card. The helper checks the approved title hash, validates the IPG archive, prepares the manual-derived gem textures only if missing/invalid, and preserves an existing valid atlas, saves and audio preference. Music preparation is optional and separate. The original full-resolution menu and gem assets remain unavailable. The tagged release gate now refuses to publish if the approved title is absent; ordinary CI alphas can still be built without it.

## Original runtime texture capture
See [Fliwheel capture workflow](docs/fliwheel-texture-capture.md). The opt-in host-only hook captures decoded original RGBA uploads, updates, and sampled live texture state from a legally readable original bundle. It does not change Q2 runtime dependencies. Texture maps must be explicitly reviewed before import. No runtime captures have been obtained from the supplied protected IPG.

## Optional downloadable CC0 gemstone alternative
Bondoki's [Rotating Gems for Match3](https://opengameart.org/content/rotating-gems-for-match3) (CC0) supplies seven distinct colored gem sprites. The separate `Download CC0 gem alternative` workflow downloads the source and converts one normal frame per color into a 21,960-byte `gems-cc0.dct` with provenance and a preview. Local `gems.dct` always takes precedence. To try the alternative, retain a backup of local `gems.dct` and rename it temporarily. No game rules, original backgrounds, title or menus are modified. The alternative is not the original artwork; visual review is pending. Original IPG is still required. Regular builds remain offline-capable.

## Resource loading hardening
The IPG loader now checks central directory bounds, local headers, compression method, member sizes and CRC before accepting assets. Stored resources use a single allocation; initial board and sprite decoding share the same secondary RO read. Original-derived `gems.dct` remains preferred over the optional CC0 atlas. No change to art, gameplay, saves or title. Limits are 8 MiB per compressed or decoded member, 1 MiB central directory and 4096 entries, chosen for the 128 MB Q2. ZIP64/multi-disk archives are not supported. See [resource loader tests](docs/resource-loading.md).

## Animation rendering optimization
Gem textures are scaled once to the native 33-pixel draw size, transparent row margins are skipped, clipping is computed per sprite, and alpha blending uses exact integer arithmetic. Fade/shrink effects precompute source columns. The renderer retains original pixel sampling and nominal animation timing; original-derived gems remain first choice. Host tests compare 4,000 mixed clipped/faded draws pixel for pixel against the prior algorithm and benchmark 200 boards. The 30,954-byte cache is a small intentional RAM tradeoff; no measured physical-Q2 speedup is claimed. See [renderer optimization](docs/renderer-performance.md).

## Idle redraw and panel damage tracking
The Action timer uses a meter-only update when the visible bar height or warning color changes; full sparkle/hint frames use 100ms Action / 180ms Classic idle cadence, and score gain retains 33ms cadence. The Q2 backend tracks changes for both framebuffer pages and redraws the union needed by the hidden page, without another full-screen cache. Exit logs record full/partial update counts and pixels written for hardware measurements. See [idle rendering](docs/idle-rendering.md).

## Audio handoff reliability
Late grants after cancellation are explicitly returned at a bounded retry rate (500 ms), without opening PCM or overwriting pending music requests. Failed returns also retry at that rate. The USB selector now requires one identifiable USB-Audio card rather than guessing card 1. Mixer teardown (including ALSA drop/close and DAC mute) stays on the worker thread; only successful join permits firmware ownership return. Partial PCM writes are completed before advancing the next chunk. No changes to game art, timing, preferences or save format. See [audio reliability notes](docs/audio-reliability.md).

## Save and resume recovery
`diamond-save.dat` remains DC02 compatible; the previous validated checkpoint is retained in `diamond-save.dat.bak`. Startup uses it only if the primary is missing or corrupt. File contents are flushed before atomic rename; directory fsync is attempted and an unsupported/failed sync is logged. Identical checkpoints avoid SD writes. Live Action games checkpoint every 10 seconds in addition to completed moves, pause, settings, game-over and normal exit; tutorial play does not save. Backup recovery can roll progress back one checkpoint, and abrupt power loss on a FAT card is not guaranteed recoverable. Preserve both files during updates. See [save recovery](docs/save-recovery.md).

## Original menu navigation and typography
The English IPG manual confirms the main menu order; Fliwheel's 2026-08-28 Action probe confirms uppercase Classic/Action labels and an underline moving with wheel selection. The temporary native menu now uses uppercase text with a selection underline instead of invented rounded buttons. Rows are centered according to item count, touch targets share the drawing geometry, and Back restores the previous menu selection. Native controls and audio options are retained. Exact font, colors, menu textures and original positioning remain unverified; the neutral background and host font are still approximations. Preview the actual renderer with `build/board-preview --menu /tmp/menu.ppm 0 0 0` (page, selected row, active save). See [menu fidelity](docs/menu-fidelity.md).

## Gameplay fidelity and timing
The original English manual confirms 10/20/30 points for sets of 3/4/5 and double/triple cascade rewards, a full Bonus Bar for advancement, no Classic timer and increasing Action drain/point values. Core scoring and animation now use shared award functions with saturating score arithmetic. Action swaps, including rejected swaps, charge measured animation time at the settled move boundary without advancing the hint clock; menu, start and level overlays remain paused. Exact scoring above level 1, cascade multiplier mapping, timer scale and bonus gains remain provisional. See [gameplay evidence](docs/gameplay-fidelity.md).

## Private integrated alpha installation
All host checks and MIPS compilation passed at 24cb4cc. To combine a downloaded CI artifact with your own local resources in one private ZIP, run `python3 tools/assemble_private.py q2-diamond-crush.zip 'Bejeweled 1.0.ipg' private-install.zip --title title.dct --gems gems.dct --music` (omit `--gems` to derive from the recognized English manual, or omit `--music` if ffmpeg is unavailable). The helper accepts the outer Actions artifact or inner ZIP, checks the manifest and MIPS ELF, uses only allowlisted build files, validates original assets, stages in a temporary directory, preserves executable permissions and checks the final ZIP. It never writes to an installed card or includes saves. Merge into SD root, retain both save files. **Do not publish the private ZIP**: it includes the player-owned IPG and optional decoded music. Public CI packages remain free of original game assets; the approved custom title is now bundled. See [private integration](docs/private-integration.md).

## End-to-end host regression
`make session-driver && python3 tools/session_smoke.py` exercises production game_main with a virtual clock, synthetic resources, scripted key/wheel/touch input, real save files and real panel rotation/page tracking. Cases: backup recovery and valid swipe, pause/options and audio-source round trip, Action autosave and simulated forced exit, missing assets preserving saved progress. It checks every partial frame against full rotation and rejects writes outside declared damage. Both CI and tag workflow run it. Audio selection is mocked; no physical Q2, ALSA, Bluetooth or actual IPG execution is claimed. Input processing is bounded at 64 events per iteration and stops on quit. See [integration testing](docs/session-integration.md).

## Long-session and memory diagnostics
The target log now records Linux RSS, peak RSS and virtual size at startup, after resource/title transitions, every 60 seconds, and at shutdown. Unknown fields are -1, not zero. Original cue allocations are reported in PCM bytes. Reloading already decoded cues is idempotent. Host session regression includes 96 consecutive Classic matches spanning levels, with deterministic final board, score and bonus assertions and per-frame panel checks. `make session-sanitize && ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 python3 tools/session_smoke.py build/session-driver-sanitize` runs the same four scenarios with AddressSanitizer and UndefinedBehaviorSanitizer. Host readings include test buffers and sanitizers; they are not Q2 memory measurements. See [memory diagnostics](docs/memory-diagnostics.md).

## Finalize a release candidate with approved title
A tested CI artifact can be turned into an upgrade ZIP with `python3 tools/finalize_release.py ci-artifact.zip title.dct q2-diamond-crush-rc.zip --artifact-sha256 EXPECTED_SHA256`. The helper validates the original artifact, requires the exact approved title, excludes alternate and player-owned assets, preserves tested executable bytes and runs the existing strict package validator. This does not create or publish a release. Merge the resulting ZIP into SD root, retaining original IPG, gems, music and saves. The v1.1.0 tag's publish job failed solely on the missing title in its checkout; native/target builds and sanitizer tests passed. See [release readiness](docs/release-readiness.md).

## Complete private asset audit
Run `python3 tools/review_original_assets.py 'Bejeweled 1.0.ipg' /tmp/bejeweled-review` (new output directory). Builds and uses the production RO decoders to export all accessible planes and RGBA sprites, labeled paginated sheets, exact source/pixel hashes, and a WAV/music catalog cross-referenced with the current cue table. The supplied IPG contains eight planes, twelve sprite banks (76 descriptors), 69 WAVs and three M4A tracks. This is a local inspection workflow, not an asset install or automatic event assignment. The original menu/font and full-resolution gem textures have not been identified in readable RO resources. Keep output private; do not add it to the card or repository. CI exercises the audit using synthetic resources.

The [verified readable-resource audit](docs/readable-asset-audit.md) records actual local decode results and the remaining fidelity blocker. The eleven localized message banks are not gemstone or menu animation banks.

## Bluetooth controllers (Q2 Pod 1.9.6 + Devices)
Install [Devices](https://github.com/DiamondBond/q2-devices) from the Q2 Pod App Store. Diamond Crush declares `needs=devices`; Q2 Pod 1.9.6 installs the dependency with the game and manages the service. Pair a supported Bluetooth Classic controller in System settings → Bluetooth. The game binds `/tmp/q2-devices.pad` and reads Devices' `p BUTTONS LX LY RX RY LT RT` reports. D-pad or left stick moves in four directions (no row wrap); A selects a gem or menu item, then direction swaps an armed gem with its neighbor. B, View or Menu cancels/pauses/backs out. Xbox/Guide remains Q2 Pod Return, including firmware hold-to-exit. Clickwheel, touchscreen and native media routing remain intact. Direction presses are edge-triggered with stick hysteresis; release and press again for another cell. No automatic held repeats or Bluetooth LE/keyboard typing support. If the raw socket is occupied, native controls remain available; reboot after an unclean termination if a stale socket prevents raw binding. See [controller integration](docs/devices-controller.md).

## Official release automation
The release workflow supports an explicit `release/vX.Y.Z` branch or a matching `vX.Y.Z` tag. It checks the executable version, runs the full test suite and package validation, then publishes a normal GitHub release marked latest. Branch builds create the tag at the exact tested commit and never rewrite an existing tag. Normal main pushes only run CI. Release notes are in [docs/release-notes.md](docs/release-notes.md); beta notes are retained as historical records.

## Beta 2: menu wheel navigation
Q2 Pod 1.9.2 and 1.9.6 send signed raw wheel travel (200 units per turn), not discrete detent events. Menus now accumulate fractional travel at the existing five-unit threshold, cap each datagram to one row, discard excess on a completed step, stop at list boundaries instead of wrapping to Exit, and clear fractional state on reversal and navigation transitions. Board wheel motion retains its previous behavior. Up to 80 menu wheel events per launch are logged as `Menu wheel: page=... raw=... row=... remainder=...` for emulator/device comparison. Six production game-loop scenarios include the new menu regression. The previous user-provided 1.9.2 emulator run passed gameplay, save/restore and missing-resource handling; raw menu traces were unavailable, so the precise source of the inconsistent emulator deltas and actual hardware response still need confirmation.

## Game-styled resource notices
Missing IPG, unreadable/wrong IPG, and missing gem atlas use separate native Diamond Crush-styled screens, matching the menu font and navy palette. All are available without original resources or the title file, show the exact SD folder `/.diamond-crush`, and allow Return/Centre to leave without modifying saves. Detailed errors are logged in `diamond-crush.log`. Preview with `make board-preview` then `build/board-preview --notice /tmp/notice.ppm 0` (0 missing IPG, 1 wrong IPG, 2 missing gems). Nine integration scenarios exercise the error paths as well as gameplay. This is an original UI treatment, not recovered Bejeweled menu artwork.
