"""Mean brightness of the middle of pictures in shots/, to catch black frames: python tools/bright.py a.png b.png"""
import sys
from pathlib import Path
from PIL import Image, ImageStat
root = Path(__file__).resolve().parent.parent / "shots"
for n in sys.argv[1:]:
    i = Image.open(root / n).convert("L"); w, h = i.size
    print(n, i.size, round(ImageStat.Stat(i.crop((int(w*.25), int(h*.15), int(w*.75), int(h*.8)))).mean[0], 1))
