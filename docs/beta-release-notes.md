## Diamond Crush beta

Native Q2 Pod 1.9.6+ card game with original Bejeweled resource loading. This is a **prerelease**, not a hardware-certified stable version.

### Highlights
- Approved animated Diamond Crush title included.
- Classic and Action modes, original readable scenery, message sprites, score digits, and original audio cues.
- Q2 Devices Bluetooth Classic controller integration (D-pad/left stick, A to select and directional swap, B/View/Menu back, Guide/hold to exit).
- Q2 Pod 1.9.6 Home preview icons, game/system audio selection, save backup recovery and Action autosaves.
- Native and MIPS builds, nine game-loop scenarios, address/undefined-behavior sanitizers, package integrity and exact title verification required by publishing workflow.

### Beta 2 changes
- Clamp menu wheel movement to one row per raw report, stop at list ends, preserve fractional motion and reset it at transitions. Board controls unchanged.
- Log the first 80 menu wheel reports and correct the startup version to 1.2.0-beta.2.
- Added a menu navigation integration scenario. The prior 1.9.2 emulator report passed gameplay but found erratic menu movement; retest on emulator and physical 1.9.6.

- New game-styled NO BEJEWELED .IPG, WRONG .IPG and MISSING GEM TEXTURES screens with exact SD card path and Return/Centre exit. Resource failures leave saved games untouched.

### Installation
1. Download q2-diamond-crush.zip and merge its .diamond-crush folder into the SD root.
2. Keep your own Bejeweled 1.0.ipg and existing gems.dct, optional music folder, diamond-save.dat, diamond-save.dat.bak and audio-source.cfg. For a clean setup, use tools/prepare_assets.py with your own IPG and the included title; see README.
3. Install Devices via Q2 Pod App Store if you install the game manually. The game declares needs=devices for App Store dependency handling.
4. Launch Games > Diamond Crush. Pair Bluetooth Classic controllers in System settings > Bluetooth.

### Known limitations
Physical Q2 performance and Bluetooth operation not yet verified. Bluetooth LE-only controllers are not supported by Devices. No automatic held directional repeats. Gems are derived locally from the original manual; exact full-resolution sprites, original menu font and game timing remain unverified. Original game data is not redistributed. No original executable emulation.
