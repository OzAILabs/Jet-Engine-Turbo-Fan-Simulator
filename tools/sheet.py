"""Puts several pictures from shots/ on one sheet: python tools/sheet.py out.jpg a.png b.png ... [--cols=2] [--w=900]"""
import sys
from pathlib import Path
from PIL import Image
root = Path(__file__).resolve().parent.parent / "shots"
a = [x for x in sys.argv[2:] if not x.startswith("--")]
o = dict(x[2:].split("=") for x in sys.argv[2:] if x.startswith("--"))
c, w = int(o.get("cols", 2)), int(o.get("w", 900))
im = [Image.open(root / x).convert("RGB") for x in a]
im = [i.resize((w, i.height * w // i.width), Image.LANCZOS) for i in im]
h = max(i.height for i in im)
s = Image.new("RGB", (c * w, ((len(im) + c - 1) // c) * h))
for k, i in enumerate(im):
    s.paste(i, (k % c * w, k // c * h))
s.save(root / sys.argv[1], quality=90)
