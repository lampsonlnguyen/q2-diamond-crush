QUICK START: Install the game, then copy your own Bejeweled 1.0.ipg into /.diamond-crush on the SD card. Start Diamond Crush. Title and licensed default gems are bundled. No gem preparation needed. Existing valid gems.dct is preferred; if both gem files are missing or invalid, the executable uses its identical embedded CC0 atlas. Music conversion remains optional.

Copy .diamond-crush to the SD card root. Place your own Bejeweled 1.0.ipg inside it beside q2app. Copy title.dct from the approved landscape artwork pack into the same directory if it is not already included. A missing title file displays an explicit startup notice instead of silently skipping the title. Launch from Games. Return pauses; hold Return to exit. Physical-device validation remains ongoing.

Optional gems.dct: place beside q2app for original-manual screenshot-derived textures. Prepare on a host with tools/prepare_assets.py and your own IPG plus the exact approved title.dct; not the original full-resolution sprites.

The approved title.dct supplies the animated title and menu header. The scenic menu uses original board scenery; menu.dct is ignored. Exact original menu art remains unresolved.

Volume uses Q2 Pod native requests where supported. Brightness uses temporary minimum dim; the firmware restores system brightness on exit. Original Game Music Auto is not yet supported.

Options > Audio Source: Game or System. System mode leaves music to Q2 Pod and mutes game sound. Requires firmware audio=2 support. The preference is saved independently of game saves. Touch/swipe or wheel/Centre controls the board while system music owns playback keys.

A missing/invalid external gem atlas falls back to embedded CC0 gems. A missing or invalid original sprite bank shows an actionable error. Return exits without overwriting the save.

Optional alternative: gems-cc0.dct (Bondoki CC0) works when no valid local gems.dct is present. Local original-derived gems take priority. Keep the provenance JSON with the alternative atlas. Original IPG still required.

Save recovery: keep diamond-save.dat and diamond-save.dat.bak during updates. The previous validated checkpoint is used only if the main save is missing or damaged. Action mode also saves every 10 seconds. Sudden power loss can still lose the last checkpoint; normal Return-hold exit is preferable.

For a complete private installation ZIP use tools/assemble_private.py from the repository. Do not redistribute the private bundle: it contains your own original resources. Merge into SD root and keep your saved game files.

Bluetooth controllers: Q2 Pod 1.9.6+ with Devices installed from App Store (needs=devices). Pair in System settings > Bluetooth. D-pad/left stick: move; A: select; direction while selected: swap; B/View/Menu: cancel/back/pause; Xbox: Return, hold to exit. Release/repress directions to move again. Bluetooth Classic supported by Devices; Bluetooth LE-only devices are not supported. Wheel and touch still work. If raw controller input is unavailable, restart Q2 and check Devices is installed.

Resource notices use the game's menu style: NO BEJEWELED .IPG means the file is absent; WRONG .IPG means it is unreadable, damaged or missing required resources. The legacy MISSING GEM TEXTURES notice is retained for diagnostics; the embedded atlas now prevents missing external gem files from causing it. Follow the on-screen SD folder instructions; press Return or Centre to leave. See diamond-crush.log for details.
