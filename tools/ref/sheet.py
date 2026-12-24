"""화면 그림들을 한 장으로 모은다. 예: python tools/ref/sheet.py work/shots/a work/shots/a.png"""
import sys
from pathlib import Path

from PIL import Image, ImageDraw

src, dst = Path(sys.argv[1]), sys.argv[2]
cols, step = int(sys.argv[3]) if len(sys.argv) > 3 else 4, int(sys.argv[4]) if len(sys.argv) > 4 else 1
files = sorted(src.glob("*.bmp"))[::step]
out = Image.new("RGB", (cols * 324, -(-len(files) // cols) * 192), (60, 60, 60))
d = ImageDraw.Draw(out)
for k, f in enumerate(files):
    x, y = k % cols * 324, k // cols * 192
    out.paste(Image.open(f).convert("RGB").resize((320, 175)), (x, y + 13))
    d.text((x, y), f.stem, fill=(255, 255, 0))
out.save(dst)
