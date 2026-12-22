#!/bin/bash
# Compiles the extension to WebAssembly on the Mac (emsdk) and makes GMImageFormats.js here. From the laptop, Git Bash.
set -e
cd "$(dirname "$0")/../.."
bash tools/mac/sync_to_mac.sh
tar cf - source/GMImageFormats_gml/extensions/GMImageFormats/source/code_gen | ssh macmini 'cd ~/Github/GMImageFormats && tar xf -'
ssh macmini "~/tools/heavy.sh bash -s" <<'R'
set -e -o pipefail
source ~/tools/emsdk/emsdk_env.sh >/dev/null 2>&1
export PATH="$(ls -d ~/tools/cmake-*/CMake.app/Contents/bin | head -1):$PATH"
O=/tmp/gmimageformats_wasm; rm -rf $O
emcmake cmake -S ~/Github/GMImageFormats/tools/web -B $O -DCMAKE_BUILD_TYPE=Release -G "Unix Makefiles" >/dev/null
cmake --build $O --parallel 4 2>&1 | grep -E "error|warning: " -A3 | grep -v third_party | head -40 || true
cmake --build $O --parallel 4 >/dev/null
ls -la $O/GMImageFormats.wasm
R
mkdir -p _work/web
scp -q macmini:/tmp/gmimageformats_wasm/GMImageFormats.wasm _work/web/
ssh macmini 'rm -rf /tmp/gmimageformats_wasm'
python tools/web/make_web.py _work/web/GMImageFormats.wasm
python tools/web/make_web.py --yy
