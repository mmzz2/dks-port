"""시험용 세이브를 만들고 읽는다. 결과에는 원본 LBR3의 내용이 들어 있으므로 work/에만 둔다.

  python tools/saves.py                    원본 세이브 다섯 칸의 요약
"""
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LBR3 = ROOT / "private/ELCID/LBR3"
HEAD = [("daitay", 1), ("daitaybk", 1), ("mes", 1), ("speed", 2), ("moneys", 2), ("gofaxy", 2), ("aa", 2), ("keyss", 2), ("nokey", 2)]
BLOCKS = [(0x910, 260), (0xC2A, 100), (0xD06, 40), (0xD5E, 90), (0xB4C, 100), (0x404, 20), (0x716, 256), (0x308C, 30), (0x8B8, 10), (0xDBA, 8), (0x905, 5), (0x38E, 2), (0x512, 512)]


def where(name):
    """세이브 한 칸에서 변수의 위치. 이름(HEAD)이나 데이터 세그먼트 주소"""
    at = 0
    for n, size in HEAD:
        if n == name:
            return at
        at += size
    for ds, size in BLOCKS:
        if not isinstance(name, str) and ds <= name < ds + size:
            return at + name - ds
        at += size
    raise KeyError(name)


def make(path, slot=0, **changes):
    """원본의 slot을 첫 칸에 복사하고 고친다. pokes={주소: 바이트열}, 나머지는 HEAD의 이름"""
    d = bytearray(LBR3.read_bytes())
    d[10:1510] = d[10 + slot * 1500:1510 + slot * 1500]
    for a, b in changes.pop("pokes", {}).items():
        at = 10 + where(a)
        d[at:at + len(b)] = b
    for k, v in changes.items():
        at = 10 + where(k)
        size = dict(HEAD)[k]
        d[at:at + size] = (v & (256 ** size - 1)).to_bytes(size, "little")
    d[0], d[1] = d[10], max(1, d[10 + where(0x8B9)])
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(d)
    return path


def main():
    d = LBR3.read_bytes()
    for i in range(5):
        s = d[10 + i * 1500:1510 + i * 1500]
        w = lambda n: struct.unpack_from("<H", s, where(n))[0]
        party = [(struct.unpack_from("<2H", s, where(0x910 + k * 0x34)), s[where(0xB4C + k * 20 + 4)] + 1) for k in range(5)]
        print(i + 1, "칸 표시", d[i * 2:i * 2 + 2].hex(), "맵", s[where(0x8B8)], "단계", s[where(0x8B9)], "칸", w("aa"), "돈", w("moneys"), "체력·레벨", party)


if __name__ == "__main__":
    main()
