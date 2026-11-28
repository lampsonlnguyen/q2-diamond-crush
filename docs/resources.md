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
