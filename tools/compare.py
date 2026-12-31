"""Puts a render beside the reference photograph at the same framing."""
import sys
from PIL import Image, ImageDraw
ref = {'ramp': ('reference/r1.jpg', (0, 50, 1211, 857)), 'face': ('reference/r2.jpg', (0, 0, 1211, 908))}
for n in sys.argv[1].split(','):
    f, box = ref[n]; a = Image.open(f).convert('RGB').crop(box); b = Image.open(f'shots/{n}.png').convert('RGB'); w = 1200; a = a.resize((w, int(a.height*w/a.width)), 3); b = b.resize((w, int(b.height*w/b.width)), 3); s = Image.new('RGB', (w*2+10, min(a.height, b.height))); s.paste(a, (0, 0)); s.paste(b, (w+10, 0)); s.save(f'shots/t/cmp_{n}.jpg', quality=92)
    if len(sys.argv) > 2: Image.blend(a, b.resize(a.size), .5).save(f'shots/t/mix_{n}.jpg', quality=88)
