#!/bin/bash
# Step 3 of the reference files, on a Mac: HEIC with Apple's own encoder (sips), and Apple's decode of it as the
# expected pixels. Usage: encode_mac.sh <work folder> (src/ in, ref/ out)
set -e
cd "$1"
sips -s format heic -s formatOptions 70 src/photo.png --out ref/photo.heic >/dev/null
sips -s format heic -s formatOptions 80 src/alpha.png --out ref/alpha.heic >/dev/null
sips -s format png ref/photo.heic --out ref/photo.heic.png >/dev/null
sips -s format png ref/alpha.heic --out ref/alpha.heic.png >/dev/null
[ -f src/large.png ] && sips -s format heic -s formatOptions 70 src/large.png --out ref/large.heic >/dev/null
ls -l ref/*.heic*
