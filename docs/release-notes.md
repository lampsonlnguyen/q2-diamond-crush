## Diamond Crush 1.3.0

- **Languages:** the game now shows the language Q2 Pod is set to, in 33 languages besides English: menus, options, the practice lesson and error screens. There is nothing to set up, and English looks exactly as before.
- Words drawn as pictures in your own game file (Excellent, Game Over) stay in English. The translations have not been checked by native speakers of every language; `lang/README.md` says how to correct one.

## Diamond Crush 1.2.1

- Match Q2 Pod's System settings > Controls > Wheel sensitivity (10–200%, default 50%) for menus and the game board. Read Q2POD WHEELSENSITIVITY from /mnt/data/config.ini at launch.
- Use the firmware's fixed-point travel threshold, preserve fractional movement, reset on reversal and retain bounded menu navigation. No list acceleration on the small game menus or board.
- Touch and controller behavior unchanged. Physical-device sensitivity comparison remains pending.
- Works from either app folder: on Q2 Pod 2.0.6 and later the App Store can keep Diamond Crush in `.q2/apps/diamond-crush/` instead of `.diamond-crush/` at the card's root (`relocatable=1`). Your IPG, gem art and saves move with it.
- Fixes the Q2 build, which had stopped linking since the wheel-sensitivity change (`isspace` was missing from the link stubs), so 1.2.1 could not be published until now.

## Diamond Crush 1.2.0

Official release for Q2 Pod 1.9.6 and later, incorporating the improvements from the 1.2.0 beta series.

### What's new
- Redesigned scenic menus using original IPG board scenery, the approved graphical logo, dark translucent panels and gold selection highlights with a gemstone marker.
- Embedded verified CC0 gemstone atlas: missing or corrupted external gem files no longer prevent play. Existing valid player-derived art takes priority.
- Improved clickwheel menu navigation, themed resource error screens and original readable game scenery, messages, score digits and sound cues.
- Classic and Action modes, automatic saves and backup recovery, system/game audio selection, Bluetooth Classic controller integration via Devices, and Q2 Pod Home preview icons.
- No changes to the saved-game format.

### Installation
1. Download q2-diamond-crush.zip and merge its .diamond-crush directory into the SD root.
2. Place your own Bejeweled 1.0.ipg beside q2app. Keep existing saves, optional custom gems, music and audio settings.
3. Install Devices via the Q2 Pod App Store if installing manually.
4. Launch Games > Diamond Crush.

### Validation and limitations
Publishing requires host tests, nine game-loop scenarios, address/undefined-behavior sanitizer checks, MIPS compilation and strict package validation. The official release designation does not imply complete physical-device or Bluetooth certification. The menu is a new visual treatment, not an exact original menu reproduction; the default gems are licensed alternatives. Bluetooth LE-only controllers are not supported. Original game data is not redistributed.
