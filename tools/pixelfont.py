"""개인판에 넣을 저해상도 글꼴을 만든다. 게임 글꼴(RPGTXT.FNT)과 같은 16×15, 글자당 30바이트이고 번호도 같다.

  python tools/pixelfont.py [폴더]     GLYPHS.BIN과 라이선스를 더한 THIRD-PARTY.txt (기본 work/font/)

Neo둥근모(OFL-1.1)를 쓴다. 갈무리14는 ㅇ의 모서리를 조금만 깎아, 게임이 붙이는 흰 그림자와 만나면 ㅁ처럼 보인다.
PC판은 dks --glyphs work/font/GLYPHS.BIN 으로 써 볼 수 있다. Pillow가 필요하다.
"""
import hashlib
import struct
import sys
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
VERSION = "1.601"
FONT = ("neodgm-1.601.ttf", f"https://github.com/neodgm/neodgm/releases/download/v{VERSION}/neodgm.ttf",
        "77305267996073aae07bad9313dad2e306a4128e55bfafbed4c41558fee57b4d")
LICENSE = ("neodgm-1.601-LICENSE.txt", f"https://raw.githubusercontent.com/neodgm/neodgm/v{VERSION}/LICENSE.txt",
           "c1997f54b659ff8bbe2addf4e7f03fb823db7d1b81b043fb2633183b1fc0c2f0")
SIZE = 16  # 이 크기에서 글꼴의 점 하나가 픽셀 하나다


def download(name, url, sha):
    path = ROOT / "work/third_party/dl" / name
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        print(f"{url} 받는 중")
        urllib.request.urlretrieve(url, path)
    if hashlib.sha256(path.read_bytes()).hexdigest() != sha:
        sys.exit(f"해시가 다릅니다: {path}")
    return path


def centers():
    """원본 숫자와 기호가 칸 안에서 놓인 가운데. 원본이 없으면 비운다"""
    path = ROOT / "private/ELCID/RPGTXT.FNT"
    if not path.exists():
        return {}
    d, out = path.read_bytes(), {}
    for i in range(33):
        ink = 0
        for r in struct.unpack_from(">15H", d, i * 30):
            ink |= r
        if ink:
            out[i] = (15 - ink.bit_length() + 1 + 15 - (ink & -ink).bit_length() + 1) / 2
    return out


def make(to):
    from PIL import Image, ImageDraw, ImageFont
    glyphs = "".join((ROOT / "tools/assets/glyphs.txt").read_text(encoding="utf-8").split("\n"))
    font = ImageFont.truetype(str(download(*FONT)), SIZE)
    edge = 8

    def draw(ch):
        im = Image.new("1", (SIZE + edge * 2, SIZE + edge * 2))
        d = ImageDraw.Draw(im)
        d.fontmode = "1"
        d.text((edge, edge), ch, font=font, fill=1)
        return im

    blank = draw("\uffff").tobytes()
    drawn = {ch: draw(ch) for ch in set(glyphs) if ch != " "}
    lost = [ch for ch, im in drawn.items() if not im.getbbox() or im.tobytes() == blank]
    if lost:
        sys.exit(f"글꼴에 없는 글자: {lost}")
    boxes = [drawn[ch].getbbox() for ch in drawn if ch >= "가"]
    left, top, right, bottom = min(b[0] for b in boxes), min(b[1] for b in boxes), max(b[2] for b in boxes), max(b[3] for b in boxes)
    if right - left > 16 or bottom - top > 15:
        sys.exit("한글이 칸보다 큽니다")
    top -= (15 - (bottom - top)) // 2  # 한글을 칸의 가운데에
    middle, data = centers(), b""
    for i, ch in enumerate(glyphs):
        rows = [0] * 15
        if ch != " ":
            x0, y0, x1, y1 = drawn[ch].getbbox()
            x, y = x0 - left, y0 - top
            if i < 33:  # 숫자와 기호. 원본이 놓던 자리에, 칸 안으로
                x = min(max(round(middle.get(i, x + (x1 - x0 - 1) / 2) - (x1 - x0 - 1) / 2), 0), 16 - (x1 - x0))
                y = max(min(y, 15 - (y1 - y0)), 0)
            px = drawn[ch].load()
            for r in range(min(y1 - y0, 15 - y)):
                for c in range(x1 - x0):
                    if px[x0 + c, y0 + r]:
                        rows[y + r] |= 0x8000 >> x + c
        data += struct.pack(">15H", *rows)
    to.mkdir(parents=True, exist_ok=True)
    (to / "GLYPHS.BIN").write_bytes(data)
    line, license = "=" * 70, download(*LICENSE).read_text(encoding="utf-8").replace("\r", "")
    (to / "THIRD-PARTY.txt").write_text((ROOT / "licenses/THIRD-PARTY.txt").read_text(encoding="utf-8").rstrip("\n") +
                                        f"\n\n{line}\nNeo둥근모 {VERSION} (https://github.com/neodgm/neodgm)\n{line}\n\n{license}", encoding="utf-8", newline="\n")
    return len(glyphs)


if __name__ == "__main__":
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "work/font"
    print(f"{make(out)}자 → {out}")
