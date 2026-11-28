# Original executable port — current acceptance gate

The native C implementation is a compatibility prototype, not the target port. No new replacement art or independent gameplay changes should be made. Preserve the prototype history while pursuing the original executable.

## Verified local archive
Bejeweled 1.0, GUID 55555, platform 1, build 2563296, Executables/Bejeweled_1_1_2563296.bin: 791416 bytes, SHA-256 93542ae0c4e6600919355bbe17151b604b0fd09fc658bbd5e15d31d77a7aed1a. First four bytes be1bfa55, not eapp. First 64 KiB Shannon entropy approximately 7.9975 bits/byte; .sinf sidecar exists. This is consistent with protected executable data, not proof of a particular cipher. No usable plaintext game image has been provided. No attempt is made to remove DRM, obtain keys or redistribute game files.

## Original execution reference
fliwheel, pinned research commit 110e74aaf509de62e32f0b1fcb7d6c301b69769a:
https://github.com/xXJSONDeruloXx/fliwheel/tree/110e74aaf509de62e32f0b1fcb7d6c301b69769a
Bejeweled report: docs/games/55555_bejeweled.md; Action route: docs/game_tests/20260828_bejeweled_action_mode_probe.md. Upstream reports live original Classic and Action boards, swap/refill, audio events and timer progression, not complete save/game-over verification. We have not reproduced those runs locally. The desktop runner uses a Rust ARMv4T interpreter and software GL rasterizer. Its mapped work RAM, guest heap and hardware-stub windows are each 64 MiB (192 MiB virtual guest address backing if dense), before textures and process overhead. Actual RSS must be measured. Stock Q2 has only 128 MiB total, shared with firmware, so unmodified desktop runtime is not a suitable Q2 package. Plan sparse zero-filled guest memory, bounded texture allocations, a headless framebuffer/input/ALSA adapter, and a MIPS toolchain feasibility spike. Confirm licenses before vendoring any upstream code. Rust MIPS support and actual performance are unverified.

## Host preflight
Run python3 tools/ipg_preflight.py 'Bejeweled 1.0.ipg'. For a legally obtained readable bundle directory run python3 tools/ipg_preflight.py /path/to/55555 --require-ready. An eapp header is only a preliminary gate, not proof of valid executable or playable content.
With a built upstream eapp runner, run sh tools/original_oracle.sh /path/to/eapp /path/to/55555 /path/to/new-capture-directory. The wrapper uses the upstream documented Action input sequence, headless mode, and bounded execution; logs, frame hashes, PPM captures and peak RSS remain local. Compare the actual captured scenes to the recording. No headless output or successful target boot has been verified.

## Gates
1. Obtain a readable original eApp from an authorized copy; stop if unavailable.
2. Reproduce original desktop gameplay, verify original art and capture menu, tutorial, Classic and Action.
3. Measure and reduce guest memory before targeting MIPS. Avoid shrinking virtual addresses arbitrarily.
4. Adapt platform I/O only, retaining original game rendering, timing, asset uploads and rules.
5. Check original game saves and audio, exact Q2 controls, screen orientation and exit behavior.
6. Only after parity, apply approved title/landscape and icons without replacing the original game UI.
7. Benchmark on physical Q2, package and release after acceptance. Never silently substitute the C prototype.

Alternative research: DogParty/iPodClickWheelRecomps provides a static-recompilation precedent for other titles (not Bejeweled as of inspection); full iPod firmware emulation is a heavier fallback. Neither is a verified Bejeweled-on-Q2 solution.
