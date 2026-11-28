# Bejeweled 1.0 IPG resource notes

Observed in the supplied archive (not distributed).

- Both RO files have RESOpRES at offset 60, a big-endian entry count at 76, and 10-byte directory records (four-character kind, 16-bit ID, 32-bit offset).
- game1: six aPLN backgrounds, IDs 1–6, 320x240. Each is 77332 bytes.
- game2: aPLN 1 is a 240x240 checkerboard; aPLN 2 is a 320x240 background.
- aPLN header 20 bytes, then 256 little-endian RGB565 entries, then one palette index per pixel. Dimensions and depth are big-endian.
- game2 aBST banks 1–11 contain six localized message sprites each (IDs 162–167); bank 12 contains ten digit sprites (169–178). Existing Zuma big-endian RGBA4444 sprite decoder produced readable text; little-endian RGBA4444 produced pink artifacts.
- No exposed gem sprite bank was identified. Original gem artwork may reside elsewhere, including the executable, but this is unverified. Do not load or decrypt the executable.
- LCD5 launch file header: little-endian width 320, height 216, stride 640, followed by magic 565L and RGB565 data.
- tweakdata.txt: BaseVelocity=1.0, BaseAccel=0.005, VelocityPerLevel=1.0, AccelPerLevel=0.005. Units not established.

## Host preview

Run make check and make preview. Extract the RO banks from your own IPG locally and use build/plane-preview bank.ro 1 output.ppm. Do not commit extracted resources or rendered images.

Native Q2 platform integration and gem rendering remain pending.

## Original game manual and implementation requirements

The supplied IPG contains Resources/en/Description.xml referencing Resources/en/bejeweled.jpg, a 760x2200 illustrated manual. Eleven localized JPEG manuals are present. The other exposed images are a 2x2 white.tga and 320x240 JPEG iTunesArtwork. The manual provides screenshots, not a standalone gem atlas.

- Wheel scrolling selects a gem; directional taps swap neighboring gems.
- Match three or more gems of the same color, remove them, refill from above, and resolve cascades.
- Base scores for sets of three, four and five are 10, 20 and 30 points. Combos and cascades can double or triple points. Exact multiplier progression and overlapping-match rules remain unknown.
- Filling the bonus bar advances the level and increases scores.
- Classic mode has no timer and ends when no legal moves remain.
- Action mode drains the bonus bar over time; matches replenish it. Higher levels drain faster. Zero ends the game.
- Optional hints show an arrow after several seconds; exact delay unknown.
- Main menu: Start Classic Game, Start Action Game, Volume, Options, Help, High Scores, Exit.
- Options: Game Music Auto/Off/On, effects volume, brightness, hints. Auto prefers existing player music, otherwise game music; Off selects player music; On selects game music.

### Validation backlog

M3: compare decoded backgrounds with manual screenshots; identify original gems or explicitly label independently redrawn substitutes. M4: implement seeded board logic, legal swaps, cascades and scoring; test invalid swap rollback, dead boards and refill. M5: implement both modes, menus and hints; keep unknown timing and multiplier constants configurable. M6: adapt Zuma platform and validate wheel mapping, pause, exit and audio coexistence on Q2. M7/M8: verify persistence, resource failures, memory usage, orientation and hardware controls before release.

These requirements derive from the original manual, not executable analysis. Do not redistribute proprietary resources. Native rendering and gameplay are not completed by this documentation update.
