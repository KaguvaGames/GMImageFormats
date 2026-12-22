#!/bin/bash
# Step 2 of the reference files, on Linux (Ubuntu 24.04: apt install webp libavif-bin libjxl-tools imagemagick).
# Encodes the originals with each format's own tools and decodes the lossy ones with each format's own decoder: our
# decoders must give the same pixels as theirs. Usage: encode_linux.sh <work folder> (src/ in, ref/ out)
set -e
cd "$1"
S=src; R=ref
# WebP: libwebp's cwebp, img2webp, dwebp
cwebp -quiet -lossless -exact $S/alpha.png -o $R/alpha_lossless.webp
cwebp -quiet -q 80 $S/photo.png -o $R/photo_lossy.webp
cwebp -quiet -q 85 -alpha_q 100 $S/alpha.png -o $R/alpha_lossy.webp
cwebp -quiet -lossless -metadata icc $S/p3.png -o $R/p3_icc.webp
img2webp -loop 3 -lossless -d 100 $S/anim_0.png $S/anim_1.png $S/anim_2.png -d 150 $S/anim_3.png -d 100 $S/anim_4.png -d 200 $S/anim_5.png -o $R/anim.webp
dwebp -quiet $R/photo_lossy.webp -o $R/photo_lossy.webp.png
dwebp -quiet $R/alpha_lossy.webp -o $R/alpha_lossy.webp.png
# AVIF: libavif's avifenc / avifdec (with aom)
avifenc -q 60 -s 6 -c aom $S/photo.png $R/photo_lossy.avif >/dev/null
avifenc -q 70 -s 6 -c aom $S/alpha.png $R/alpha_lossy.avif >/dev/null
avifenc -l -s 6 -c aom $S/alpha.png $R/alpha_lossless.avif >/dev/null
avifenc -q 70 -s 6 -d 10 -y 444 -c aom $S/photo.png $R/photo_10bit.avif >/dev/null
avifenc -l -s 6 -c aom $S/p3.png $R/p3_icc.avif >/dev/null
avifenc -q 70 -s 6 -c aom --cicp 9/16/9 $S/photo.png $R/photo_hdr_pq.avif >/dev/null
avifenc -l -s 8 -c aom --timescale 1000 --duration 100 $S/anim_0.png $S/anim_1.png $S/anim_2.png --duration 150 $S/anim_3.png \
  --duration 100 $S/anim_4.png --duration 200 $S/anim_5.png $R/anim.avif >/dev/null
for f in photo_lossy alpha_lossy photo_10bit; do avifdec -d 8 $R/$f.avif $R/$f.avif.png >/dev/null; done
# JPEG XL: libjxl's cjxl / djxl
cjxl --quiet -d 0 $S/alpha.png $R/alpha_lossless.jxl
cjxl --quiet -d 1.5 $S/photo.png $R/photo_lossy.jxl
cjxl --quiet -d 0 $S/p3.png $R/p3_icc.jxl
cjxl --quiet -d 0 $R/anim.gif $R/anim.jxl
djxl --quiet $R/photo_lossy.jxl $R/photo_lossy.jxl.png
# PNG with an ICC profile; JPEG; PSD (ImageMagick)
cp $S/p3.png $R/p3_icc.png
convert $S/photo.png -quality 85 $R/photo.jpg
convert $R/photo.jpg $R/photo.jpg.png
convert $S/photo.png -quality 85 -profile $S/p3.icc $R/p3_icc_tagged.jpg 2>/dev/null || true
python3 "$(dirname "$0")/make_psd.py" $S/alpha.png $R/alpha.psd  # as Photoshop saves it (ImageMagick's has no white blended in)
ls -l $R
# the large picture for the speed part (src/large.png from make_large.py)
if [ -f $S/large.png ]; then
  cwebp -quiet -q 80 $S/large.png -o $R/large.webp
  avifenc -q 60 -s 6 -c aom $S/large.png $R/large.avif >/dev/null
  cjxl --quiet -d 1.5 $S/large.png $R/large.jxl
  convert $S/large.png -quality 85 $R/large.jpg
fi
