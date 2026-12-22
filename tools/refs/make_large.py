"""The large picture for the speed part of the self-test: 4032 x 3024 (a 12-megapixel phone photo), the same scene as
photo.png with a little grain so the coders have real work. Writes <work>/src/large.png; encode_linux.sh and
encode_mac.sh then make large.webp/.avif/.jxl/.jpg/.heic from it."""
import random, sys
from pathlib import Path
from PIL import Image
W = Path(sys.argv[1] if len(sys.argv) > 1 else '.')
w, h = 4032, 3024
src = (Path(__file__).parent / 'make_originals.py').read_text(encoding='utf-8')
ns = {}
exec(src.split('\ndef alpha(')[0], ns)   # only the imports and photo()
im = ns['photo'](w, h)
random.seed(7)
noise = Image.effect_noise((w, h), 12).convert('RGB')
im = Image.blend(im, noise, 0.06)
(W / 'src').mkdir(parents=True, exist_ok=True)
im.save(W / 'src/large.png')
print('large.png', im.size)
