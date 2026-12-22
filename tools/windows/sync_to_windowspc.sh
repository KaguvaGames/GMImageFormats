#!/bin/bash
# Copies the repo (with extgen's generated CMake files, without build outputs) from this laptop to the Windows PC
# (into the folder ${1:-C:\gmx\gmimageformats}). Run tools/mac/pull_generated.sh first after an extgen run.
set -e
cd "$(dirname "$0")/../../.."
D=${1:-C:\\gmx\\gmimageformats}
ssh -n windowspc "if not exist $D mkdir $D"
tar cf - --exclude=out --exclude='_work*' --exclude='*.dll' --exclude='*.dylib' --exclude='*.so' --exclude='*.zip' \
  --exclude='*.xcframework' --exclude=.git GMImageFormats \
  | ssh windowspc "cd /d $D && tar xf -"
