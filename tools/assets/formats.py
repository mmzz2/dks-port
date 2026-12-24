"""원본 데이터 파일 형식. 설명은 docs/FORMATS.md 참고."""
import struct
import sys
from functools import lru_cache
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
GAME = ROOT / "private" / "ELCID"
sys.path.insert(0, str(HERE.parent / "re"))


@lru_cache(None)
def raw(name):
    return (GAME / name).read_bytes()


@lru_cache(None)
def exe():
    from tds import Exe
    return Exe(GAME / "DKS.EXE")


def u16(b, off=0, n=None):
    return np.frombuffer(b, "<u2", count=-1 if n is None else n, offset=off)


# ── 인덱스가 붙은 묶음 파일 ─────────────────────────────────────────────

ARCHIVES = ["BBM.0", "BBM.1", "BGTO.0", "DEMO.0", "DITO.0", "DITO.1", "DITO.2",
            "MOHO.0", "MOHO.1", "MOSTER.0", "MOSTER.1", "SOUND.0", "VOC.0"]
FIRST = {"DITO.2": 1}       # 0번 칸이 비어 있고 쓰레기 값이 들어 있음


@lru_cache(None)
def index(name):
    """{번호: (오프셋, 크기)}. 오프셋은 하위 + 상위 × 65535 (65536 아님).

    데이터가 빈틈없이 이어지는 동안만 유효하다. 그 뒤 칸에는 쓰레기 값이 남아 있다.
    DEMO.0은 첫 오프셋이 300이지만 표는 105칸(630바이트)이라 첫 그림 앞부분과 겹친다.
    """
    d, wide = raw(name), name == "BGTO.0"
    step = 8 if wide else 6

    def read(i):
        lo, hi, size = struct.unpack_from("<3H", d, i * step)
        if wide:
            size += struct.unpack_from("<H", d, i * step + 6)[0] * 65535
        return lo + hi * 65535, size

    entries, last = {}, None
    for i in range(FIRST.get(name, 0), len(d) // step):
        off, size = read(i)
        if size == 0xFFFF and not wide:             # 잘못된 칸 (MOSTER.0 46번, VOC.0 25번)
            continue
        if last is not None:
            gap = off - sum(entries[last])
            if not (0 <= gap < 70000 if wide else abs(gap) <= 2):
                break
        if not size or off + size > len(d) + 2:
            break
        entries[i] = (off, size)
        last = i
    return entries


def entry(name, i):
    off, size = index(name)[i]
    return raw(name)[off:off + size]


# ── 그림 ────────────────────────────────────────────────────────────────

@lru_cache(None)
def palettes():
    """DGROUP의 기본 팔레트 2개. [팔레트][색] = (r, g, b), 원본은 6비트."""
    ch = [np.frombuffer(exe().data(o, 32), np.uint8).reshape(2, 16) for o in (0xDE6, 0xE06, 0xE26)]
    return (np.stack(ch, -1).astype(int) * 255 // 63).astype(np.uint8)


def _planes(rows, msb_first):
    """rows[높이][플레인][바이트] -> 색 번호 배열"""
    bits = np.unpackbits(rows, axis=2)
    order = (3, 2, 1, 0) if msb_first else (0, 1, 2, 3)
    return sum(bits[:, k].astype(np.uint8) << p for k, p in enumerate(order))


def image_size(b, off=0):
    """BGI 이미지의 (폭, 높이, 전체 바이트 수)"""
    w, h = struct.unpack_from("<2H", b, off)
    w, h = w + 1, h + 1
    return w, h, 4 + (w + 7) // 8 * 4 * h


def image(b, off=0):
    """BGI getimage 형식: u16 폭-1, u16 높이-1, 줄마다 플레인 3,2,1,0"""
    w, h, size = image_size(b, off)
    rows = np.frombuffer(b, np.uint8, size - 4, off + 4).reshape(h, 4, -1)
    return _planes(rows, True)[:, :w]


def mask(b, off=0):
    """마스크: u8 바이트 폭, u8 높이, 1비트 그림. True = 배경이 비치는 곳"""
    w, h = b[off], b[off + 1]
    return np.unpackbits(np.frombuffer(b, np.uint8, w * h, off + 2).reshape(h, w), axis=1).astype(bool)


def screen(b, width, height):
    """BGTO 화면 그림: 헤더 없이 줄마다 플레인 0,1,2,3"""
    n = width // 8 * 4 * height
    b = b[:n].ljust(n, b"\0")
    return _planes(np.frombuffer(b, np.uint8).reshape(height, 4, -1), False)


def tile(b, k):
    """40×30 맵 타일: 플레인 0,1,2,3을 통째로 150바이트씩"""
    rows = np.frombuffer(b, np.uint8, 600, k * 600).reshape(4, 30, 5).transpose(1, 0, 2)
    return _planes(rows, False)


SPRITE = 0x2F4              # 40×30 그림 604 + 마스크 152


def sprite(b, k):
    return image(b, k * SPRITE), mask(b, k * SPRITE + 0x25C)


def overlays(i):
    """BBM.1의 전경 스프라이트. 7번은 마스크 형식이 다른 옛 데이터이고 어느 맵도 쓰지 않는다"""
    b = entry("BBM.1", i)
    return [] if i == 7 else [sprite(b, k) for k in range(len(b) // SPRITE)]


def lan(i):
    """대화 얼굴 80×68. 한 칸은 2738바이트이고 뒤 18바이트는 쓰이지 않음"""
    return screen(raw("LAN.0")[i * 0xAB2:], 80, 68)


def frames(name, i):
    """MOSTER, MOHO의 한 칸을 [(그림, 마스크)]로 나눈다.

    MOSTER 0~7(동료)은 9장이 고정 간격이고, 나머지는 한 장이다. 그림 뒤에 2바이트가 남기도 한다.
    """
    pic, msk = entry(name + ".0", i), entry(name + ".1", i)
    if name == "MOSTER" and i < 8:
        return [(image(pic, k * 0x524), mask(msk, k * 0x14A)) for k in range(9)]
    if len(pic) - image_size(pic)[2] not in (0, 2) or 2 + msk[0] * msk[1] != len(msk):
        raise ValueError(f"{name} {i}: 크기가 맞지 않음")
    return [(image(pic), mask(msk))]


# ── 글 ──────────────────────────────────────────────────────────────────

# SSF.0: (시작, 종류, 개수, 간격, 내용). 마지막 6바이트는 설정(지연값, 소리, 음악)이다
SSF = [(0x0, "image", 1, 0x166, "마우스 커서"), (0x166, "mask", 1, 0x5A, "마우스 커서"),
       (0x1C0, "image", 4, 0xAC, "창 모서리"), (0x470, "image", 1, 0xB4, "손가락"), (0x524, "mask", 1, 0x2E, "손가락"),
       (0x552, "image+mask", 3, 0x2F4, "말풍선"), (0xE2E, "image+mask", 12, 0x16E, "말풍선 속 표시"),
       (0x1F56, "image+mask", 1, 0x2F4, "상자"), (0x224A, "mask", 10, 0x20, "숫자"),
       (0x238A, "image", 1, 0x25E, "텐트"), (0x25E8, "mask", 1, 0x5D, "miss 글자")]


def ssf():
    """SSF.0의 그림: [(내용, 그림 또는 None, 마스크 또는 None)]"""
    b, out = raw("SSF.0"), []
    for start, kind, n, step, name in SSF:
        for o in range(start, start + n * step, step):
            pic = image(b, o) if "image" in kind else None
            msk = mask(b, o + (image_size(b, o)[2] if "image" in kind else 0)) if "mask" in kind else None
            out.append((name, pic, msk))
    return out


GLYPHS = "".join((HERE / "glyphs.txt").read_text(encoding="utf-8").split("\n"))


@lru_cache(None)
def hero_codes():
    return [int(v) for v in struct.unpack("<4h", exe().data(0xDBA, 8))]


def messages(q):
    """글자 코드 배열의 목록. q는 0(본문), 1(이름 등), 2(후반 본문)"""
    text, pos = u16(raw(f"RPGTXT.{q}")), u16(raw(f"RPGTXT.{q}S"))
    return [text[a:b] for a, b in zip(pos[:-1], pos[1:])]


def decode(codes, hero=None):
    """0 줄바꿈, 1 공백, 2~9 무시, 10 주인공 이름 글자(4개 순환), 11 이상 글꼴 번호+10"""
    name = [GLYPHS[c] if c >= 0 else "" for c in hero_codes()] if hero is None else hero
    out, k = [], 0
    for c in map(int, codes):
        if c == 0:
            out.append("\n")
        elif c == 1:
            out.append(" ")
        elif c == 10:
            out.append(name[k])
            k = (k + 1) % 4
        elif c > 10:
            out.append(GLYPHS[c - 10])
    return "".join(out)


# ── 맵 ──────────────────────────────────────────────────────────────────

def map_info(i):
    """LBR7의 한 칸 (70바이트). openwalk()가 읽는 순서"""
    b = raw("LBR7")[i * 70:i * 70 + 70]
    keys = [("ba", 6), ("bb", 6), ("exits_x", 8), ("wvo", 8), ("dtbm", 4), ("music", 1), ("volume", 1),
            ("exits", 8), ("wcolors", 7), ("wlcome", 16), ("gkan", 5)]
    out, p = {}, 0
    for k, n in keys:
        out[k] = b[p:p + n]
        p += n
    out.update(map=out["dtbm"][0], tiles=out["dtbm"][1], tiles2=out["dtbm"][2], overlay=out["dtbm"][3],
               npc=out["wvo"][0] == 1, npc_set=out["wvo"][1], music=out["music"][0], volume=out["volume"][0])
    return out


def map_tiles(m):
    """맵이 쓰는 타일 전체. 두 번째 타일 세트는 번호가 0이 아닐 때만 첫 세트 뒤에 붙는다."""
    b = entry("BBM.0", m["tiles"]) + (entry("BBM.0", m["tiles2"]) if m["tiles2"] else b"")
    return [tile(b, k) for k in range(len(b) // 600)]


def map_layers(i, npc):
    """(타일, 충돌·출입구, 전경·이벤트, NPC 시작 위치)"""
    b = entry("DITO.0", i)
    w, h = u16(b, 0, 2) + 1
    w, h = int(w), int(h)
    b1, pos = entry("DITO.1", i), None
    if npc:
        pos, b1 = u16(b1, 0, 12), b1[24:]
    grid = lambda x: np.frombuffer(x, np.uint8, w * h).reshape(h, w)
    return grid(b[4:]), grid(b1), grid(entry("DITO.2", i)), pos


# ── 컷신 스크립트 ───────────────────────────────────────────────────────

SCRIPT_GROUPS = ["tatacov", "filecov", "walkcov", "colorcov", "texcov", "putocov", "mohocov", "tokbas"]


def screen_sizes():
    """BGTO 그림의 {번호: (폭, 높이)}. 파일에는 크기가 없어 그리는 쪽(코드, 스크립트)에서 모은다."""
    out = {0: (640, 90), 20: (400, 316)}            # load_fight, mapop
    for i in range(90):
        for g, op, a in script(i):
            if (g, op) == (2, 11):
                out.setdefault(a[0], (a[3], a[4]))
            elif (g, op) == (6, 13):
                out.setdefault(a[3], (a[6], a[7]))
    for i, (_, size) in index("BGTO.0").items():
        out.setdefault(i, (640, size // 320))
    return out


def script(i):
    """DLM.0 한 편: [(묶음 번호 1~8, 명령 번호, 인자 13개)]. 최대 100줄, 줄마다 s16 15개"""
    d = np.frombuffer(raw("DLM.0"), "<i2", 1500, i * 3000).reshape(100, 15)
    out = []
    for line in d:
        if line[0] == 0:
            break
        out.append((int(line[0]), int(line[1]), [int(v) for v in line[2:]]))
    return out


# ── 고정 크기 표 ────────────────────────────────────────────────────────

TABLES = {  # 파일: (시작, 칸 크기, 칸 수, 내용)
    "LBR": (0, 92, 111, "인물·몬스터 능력치"),
    "LBR0": (0, 21, 800, "레벨 상승치 (인물 8명 × 레벨 100)"),
    "LBR1": (0, 8, 1350, "전투 편성"),
    "LBR2": (0, 10, 250, "진행도별 이동 연출"),
    "LBR2+": (2500, 63, 255, "장소별 맵 변경"),
    "LBR3": (0, 7510, 1, "세이브 (헤더 10 + 1500 × 5)"),
    "LBR3+": (7510, 32, 50, "얼굴 그림 대화"),
    "LBR3++": (9110, 4, 100, "암호표"),
    "LBR3+++": (9510, 12, 30, "맵에서 조사하는 지점 (LBR7의 gkan 번호)"),
    "LBR5": (0, 28, 160, "도구·장비"),
    "LBR6": (0, 49, 288, "기술·마법"),
    "LBR7": (0, 70, 256, "맵 목록"),
    "LBR8": (0, 224, 100, "NPC 배치"),
    "LBR9": (0, 184, 50, "맵 이벤트 물건"),
}


def table(key):
    start, size, count, _ = TABLES[key]
    d = raw(key.rstrip("+"))
    return [d[start + k * size:start + (k + 1) * size] for k in range(count)]
