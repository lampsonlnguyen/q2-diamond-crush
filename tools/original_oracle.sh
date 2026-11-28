#!/bin/sh
# Run the original game on a Linux host with a previously built fliwheel runner.
# No proprietary bytes are copied, downloaded or modified by this wrapper.
set -eu
if [ "$#" -ne 3 ]; then
    echo "Usage: $0 /path/to/eapp /path/to/55555 /path/to/new-capture-directory" >&2
    exit 2
fi
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
runner=$1
bundle=$2
out=$3
python3 "$here/ipg_preflight.py" "$bundle" --require-ready
test -x "$runner"
mkdir "$out"
mkdir "$out/textures"
export DC_TEXTURE_CAPTURE_DIR="$(CDPATH= cd -- "$out/textures" && pwd)"
export FLIWHEEL_EXPERIMENTAL_GL_HLE=1
export FLIWHEEL_GL_GATE_B=1
export FLIWHEEL_GL_LIVE_CONTINUOUS=1
export FLIWHEEL_EAPP_INPUT_SCRIPT='wheel=1:30-33,action:60-62,action:842-844,wheel=-1:882-982,bits=0x400000b0:1002-1003,action:1142-1144,wheel=1:1182-1207,bits=0x40000070:1212-1213'
export FLIWHEEL_STARTUP_CAPTURE_DIR="$out"
export FLIWHEEL_STARTUP_CAPTURE_PERIOD=25
export FLIWHEEL_STARTUP_CAPTURE_MAX_FRAMES=1400
export FLIWHEEL_STARTUP_CAPTURE_MAX_DUMPS=80
export FLIWHEEL_EAPP_STOP_FRAME=1400
export RUST_LOG=info
# Record peak RSS and bound wall time; a zero exit alone is not gameplay parity.
/usr/bin/time -v -o "$out/memory.txt" timeout 300 "$runner" "$bundle" --headless --cycles 400000000 >"$out/run.log" 2>&1
test -s "$out/manifest.tsv"
if find "$out/textures" -name "*.dctex" -print -quit | grep -q .; then
    echo "Original texture captures saved under $out/textures"
else
    echo "No texture uploads captured: ensure the patched runner was built." >&2
fi
echo "Inspect captured frames and audio events; this is not a Q2 compatibility pass."
