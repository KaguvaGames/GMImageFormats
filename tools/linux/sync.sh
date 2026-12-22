#!/bin/bash
# Copies the repo's sources (no build outputs) from this laptop to the Ubuntu VM (~/Github/GMImageFormats).
# sync.sh core copies only the C++ sources, the tests and their files.
set -e
cd "$(dirname "$0")/../../.."
E=GMImageFormats/source/GMImageFormats_gml/extensions/GMImageFormats/source
FROM=GMImageFormats
[ "$1" = core ] && FROM="GMImageFormats/tests $E/src $E/third_party GMImageFormats/source/GMImageFormats_gml/datafiles/gmif_tests"
tar cf - --exclude=out --exclude='_work*' --exclude='*.dll' --exclude='*.dylib' --exclude='*.so' --exclude='*.zip' \
  --exclude='*.xcframework' --exclude='*.wasm' --exclude=.git $FROM | ssh ubuntuvm 'mkdir -p ~/Github && cd ~/Github && tar xf -' 2>/dev/null
