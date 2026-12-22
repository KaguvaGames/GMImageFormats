#!/bin/bash
# Copies the repo's sources (no build outputs) from this laptop to the Mac mini (~/Github/GMImageFormats).
set -e
cd "$(dirname "$0")/../../.."
tar cf - --exclude=out --exclude='_work*' --exclude='*.dll' --exclude='*.dylib' --exclude='*.so' --exclude='*.zip' \
  --exclude='*.xcframework' --exclude=code_gen --exclude='CMakePresets.json' --exclude=cmake --exclude=.git GMImageFormats \
  | ssh macmini 'mkdir -p ~/Github && cd ~/Github && tar xf -'
