#!/bin/bash
# Copies the repo's sources with extgen's generated files (no build outputs) from this laptop to the Mac mini (~/Github/GMImageFormats).
set -e
cd "$(dirname "$0")/../../.."
tar cf - --exclude=out --exclude='_work*' --exclude='*.dll' --exclude='*.dylib' --exclude='*.so' --exclude='*.zip' \
  --exclude='*.xcframework' --exclude=.git GMImageFormats \
  | ssh macmini 'mkdir -p ~/Github && cd ~/Github && tar xf -'
