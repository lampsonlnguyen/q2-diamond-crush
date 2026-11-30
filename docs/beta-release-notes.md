## Diamond Crush beta

Native Q2 Pod 1.9.6+ card game with original Bejeweled resource loading. This is a **prerelease**, not a hardware-certified stable version.

### Highlights
- Approved animated Diamond Crush title included.
- Classic and Action modes, original readable scenery, message sprites, score digits, and original audio cues.
- Q2 Devices Bluetooth Classic controller integration (D-pad/left stick, A to select and directional swap, B/View/Menu back, Guide/hold to exit).
- Q2 Pod 1.9.6 Home preview icons, game/system audio selection, save backup recovery and Action autosaves.
- Native and MIPS builds, nine game-loop scenarios, address/undefined-behavior sanitizers, package integrity and exact title verification required by publishing workflow.

### Beta 6 changes
- Scenic menu using original IPG board scenery, a dark translucent panel, approved title header, gold selection underline and gemstone marker. Shared across main, pause, volume and options.
- Existing menu layout, input and game rules preserved. Static redraw on input only; no continuous menu animation.
- This is a new visual treatment, not a recovered original menu.

### Beta 5 changes
- Embed the same verified CC0 gemstones directly in the executable, so missing or corrupt external gem files cannot prevent gameplay. Valid player-derived gems still take priority, followed by the optional external CC0 atlas.
- Test missing/corrupt files, pixel-identical fallback art, local override precedence and the real game loop without external gems.
- Startup version updated to 1.2.0-beta.5. No game rules or title artwork changed.

### Beta 4 changes
- Restore required upstream MIT copyright and license notice under its existing filename; fixes packaging after accidental deletion. No gameplay changes.
- Startup version updated to 1.2.0-beta.4.

### Beta 3 changes
- Bundled verified CC0 gemstone atlas with provenance in every public package. Install the game and copy your own IPG; no extra gem file or conversion required. Existing valid original-derived atlas still wins.
- Package validation requires the bundled atlas and exact verified hash. Clean-install renderer regression uses the actual bundled art.
- Missing gem notice now instructs reinstalling the game rather than preparing a separate atlas.

### Beta 2 changes
- Clamp menu wheel movement to one row per raw report, stop at list ends, preserve fractional motion and reset it at transitions. Board controls unchanged.
- Log the first 80 menu wheel reports and correct the startup version to 1.2.0-beta.2.
- Added a menu navigation integration scenario. The prior 1.9.2 emulator report passed gameplay but found erratic menu movement; retest on emulator and physical 1.9.6.

- New game-styled NO BEJEWELED .IPG, WRONG .IPG and MISSING GEM TEXTURES screens with exact SD card path and Return/Centre exit. Resource failures leave saved games untouched.

### Installation
1. Download q2-diamond-crush.zip and merge its .diamond-crush folder into the SD root.
2. Copy your own Bejeweled 1.0.ipg into .diamond-crush. The included title and default gems work automatically; keep any existing gems.dct, optional music folder, saves and audio-source.cfg.
3. Install Devices via Q2 Pod App Store if you install the game manually. The game declares needs=devices for App Store dependency handling.
4. Launch Games > Diamond Crush. Pair Bluetooth Classic controllers in System settings > Bluetooth.

### Known limitations
Physical Q2 performance and Bluetooth operation not yet verified. Bluetooth LE-only controllers are not supported by Devices. No automatic held directional repeats. Bundled gems are licensed alternatives, while existing original-manual-derived gems are preferred; exact full-resolution sprites, original menu font and game timing remain unverified. Original game data is not redistributed. No original executable emulation.
