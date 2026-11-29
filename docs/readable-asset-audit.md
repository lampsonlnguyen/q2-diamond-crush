# Original Bejeweled 1.0 readable resource audit

The supplied local IPG (SHA256 6c74192a94b480787af685332c5ed09fdd63cd3b21d7f4731091536f9555b092) has 105 ZIP members; all CRCs passed. An independent local Python decoder following the production RO RGB565/packed RGBA4444 rules successfully decoded all eight planes and all 76 sprite descriptors. This does not imply the new C/Python review command has already passed on the actual IPG; synthetic smoke coverage is in CI.

## Verified image content

| Resource | Content | Current use |
| --- | --- | --- |
| game1 aPLN 1–6 | Six 320x240 landscapes | Level backgrounds |
| game2 aPLN 1 | 240x240 checkerboard | Game board |
| game2 aPLN 2 | 320x240 yellow-green landscape | Not assigned; original event/menu use not established |
| game2 aBST 1 | English messages | Used |
| game2 aBST 2–11 | French, Italian, German, Spanish, Japanese, Dutch, Danish, Norwegian, Swedish, Finnish messages, in order | Not selected by current English UI |
| game2 aBST 12 | Ten score digits | Used |

All eleven message banks have IDs 162–167: no moves, time expired, game over, level, go, excellent. Bank 12 has IDs 169–178. Contact sheets were visually reviewed. No full menu alphabet, gem tiles, or dedicated animation frames were identified in these banks. The standalone original loading image is not a substitute for the approved custom title. Remaining aSTM/aRIL/aGML entries are small metadata, not verified extra raster resources.

## Audio

All 24 runtime cue names exist. The IPG contains 69 WAVs and three M4A tracks. The 45 WAVs not referenced by the current cue table consist of 42 language-specific variants and click.wav, motherlode.wav, whirlpool.wav. Do not map those three effects to invented events; confirm actual original triggers first. All three music tracks already have optional local PCM preparation. Adding all unused cues to RAM would not improve proven fidelity.

## Next steps

The accessible RO audit is complete, not the whole visual port. Keep existing original-manual-derived gems as preferred until authorized readable runtime textures are available. Use the existing Fliwheel capture hook with a readable original bundle for menu/gem/font/animation recovery and event mapping. No need to repeat the same RO inventory. Do not publish the private PNGs or original audio. Approved card/title.dct, gameplay, saves, and audio mapping remain unchanged. Current milestone can move to measured original gameplay traces and Bluetooth controller integration while full-resolution asset recovery remains blocked.
