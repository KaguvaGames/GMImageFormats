#!/bin/bash
# Builds and runs the tests of the C++ side (Linux or Mac). SAN=address,undefined for the sanitizers.
# Usage: tests/run.sh [core_test|fuzz] [folder of the test files] [more arguments]
set -e
cd "$(dirname "$0")"
export PATH="$(ls -d "$HOME"/tools/cmake-*/CMake.app/Contents/bin 2>/dev/null | head -1):$PATH"
B=${BUILD:-$HOME/gmimageformats_tests/build${SAN:+_san}}
F=""; [ -n "$SAN" ] && F="-fsanitize=$SAN -g -fno-omit-frame-pointer"
cmake -S . -B "$B" -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS="$F" -DCMAKE_CXX_FLAGS="$F" >/dev/null
cmake --build "$B" --parallel ${JOBS:-4} -- -k 2>&1 | grep -E "(error|Error)" -A3 | head -80 || true
cmake --build "$B" --parallel ${JOBS:-4} >/dev/null
export ASAN_OPTIONS=detect_stack_use_after_return=0
perl -e 'alarm shift; exec @ARGV' "${LIMIT:-600}" "$B/${1:-core_test}" "${2:-../source/GMImageFormats_gml/datafiles/gmif_tests}" ${3:-}
