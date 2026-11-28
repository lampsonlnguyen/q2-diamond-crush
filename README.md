# Diamond Crush

Native Bejeweled recreation for Q2 Pod, using Q2 Zuma / Carbon-66 Challenger Deep resource infrastructure. Supply your own original `Bejeweled 1.0.ipg`; no original game assets are distributed.

## Install
Download the tested CI artifact from Actions (or a tagged prerelease), unzip the inner `q2-diamond-crush.zip`, copy `.diamond-crush` to the SD root, and put the IPG beside `q2app`. Launch Games > Diamond Crush. Includes 52px, 40px and 96px white transparent Home preview icons for Q2 Pod 1.9.6.

Classic and Action modes, automatic saves, best scores, hints, sound effects, optional music. Use the wheel to move, Centre to select/swap, Return to pause. Touch two adjacent gems to swap. See [optional music setup](docs/music.md).

## Build
`make check && make app && make preview`, then `./build.sh` and `python3 tools/check_package.py dist/q2-diamond-crush.zip`. Requires Clang, LLD, GCC, Python, zip and ALSA development files on Linux. Tag `v*` to run the prerelease workflow.

## Known limitations
Recreated gems, approximate scoring and timing, hardware validation and performance measurements pending. No claims of exact iPod emulation or stable hardware release.
