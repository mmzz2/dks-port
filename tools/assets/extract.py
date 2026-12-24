"""원본 리소스를 모두 꺼내 work/extracted/ 에 저장한다. 원작 저작물이므로 커밋하지 않는다."""
import argparse
import json
import shutil
import wave
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image

import formats as F

KEY = (255, 0, 255)         # 시트에서 투명한 곳
SCRIPT_TEXT = {1: 3, 2: 0, 3: 0}    # texcov 명령 번호: 대사 번호가 든 인자


def rgb(px, pal=0):
    return (F.palettes()[pal] if isinstance(pal, int) else pal)[px]


LOGO = (0, *range(5, 17), 104)      # 시작 화면(mfknew, hwpmak)이 팔레트 1로 띄우는 DEMO 그림


def scene_palettes():
    """컷신이 띄우는 그림의 실제 색. {("BGTO.0"나 "DEMO.0", 번호): 팔레트}

    컷신은 그림을 올린 뒤 팔레트 1을 직접 고쳐 쓰고 화면을 켠다. 여러 번 켜면 마지막 색을 쓴다.
    """
    pal, out = F.palettes()[1].copy(), {("DEMO.0", i): 1 for i in LOGO}
    for i in range(len(F.raw("DLM.0")) // 3000):
        loaded, shown = [], False
        for g, op, a in F.script(i):
            if g == 2 and op in (10, 11):
                if shown:
                    loaded, shown = [], False
                loaded.append(("DEMO.0", a[1]) if op == 10 else ("BGTO.0", a[0]))
            elif g == 4 and op in (8, 9, 10):       # 색 1~13의 R, G, B
                pal[1:14, op - 8] = [min(v, 63) * 255 // 63 for v in a[:13]]
            elif (g, op) == (4, 11):                # 색 14. 색 15는 흰색이 된다
                pal[14], pal[15] = [min(v, 63) * 255 // 63 for v in a[:3]], 255
            elif (g, op) == (4, 1) and a[0]:
                shown = True
                if a[1] == 1:
                    out.update({k: pal.copy() for k in loaded})
    return out


def cut(pic, msk):
    """그림에 마스크를 적용. 원본처럼 배경 AND 마스크, OR 그림이라 마스크가 빈 곳만 불투명"""
    h, w = max(pic.shape[0], msk.shape[0]), max(pic.shape[1], msk.shape[1])
    p, m = np.zeros((h, w), np.uint8), np.ones((h, w), bool)
    p[:pic.shape[0], :pic.shape[1]] = pic
    m[:msk.shape[0], :msk.shape[1]] = msk
    out = rgb(p).copy()
    out[m & (p == 0)] = KEY
    return out


def sheet(pics, cols, bg=KEY, gap=2):
    h, w = max(p.shape[0] for p in pics), max(p.shape[1] for p in pics)
    rows = -(-len(pics) // cols)
    cols = min(cols, len(pics))
    out = np.full((rows * (h + gap), cols * (w + gap), 3), bg, np.uint8)
    for k, p in enumerate(pics):
        y, x = k // cols * (h + gap), k % cols * (w + gap)
        out[y:y + p.shape[0], x:x + p.shape[1]] = p
    return out


def save(path, a):
    path.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(a).save(path)


def images(out):
    for i in F.index("BBM.0"):
        b = F.entry("BBM.0", i)
        save(out / f"tiles/{i:03}.png", sheet([rgb(F.tile(b, k)) for k in range(len(b) // 600)], 16))
    for i in F.index("BBM.1"):
        if F.overlays(i):
            save(out / f"overlay/{i:03}.png", sheet([cut(*s) for s in F.overlays(i)], 12))
    for name, cols in (("MAT.0", 8), ("MFMK.0", 16)):
        b = F.raw(name)
        save(out / f"sprites/{name}.png", sheet([cut(*F.sprite(b, k)) for k in range(len(b) // F.SPRITE)], cols))
    for name in ("MOSTER", "MOHO"):
        for i in F.index(name + ".0"):
            save(out / f"{name.lower()}/{i:03}.png", sheet([cut(*f) for f in F.frames(name, i)], 9))
    pals = scene_palettes()
    for i, (w, h) in F.screen_sizes().items():
        if i in F.index("BGTO.0"):
            save(out / f"screens/{i:03}.png", rgb(F.screen(F.entry("BGTO.0", i), w, h), pals.get(("BGTO.0", i), 0)))
    save(out / "sprites/SSF.0.png", sheet(
        [rgb(p) if m is None else cut(p, m) if p is not None else rgb(np.where(m, 15, 0)) for _, p, m in F.ssf()], 12))
    save(out / "sprites/LAN.0.png", sheet([rgb(F.lan(i)) for i in range(8)], 8))
    glyphs = np.unpackbits(np.frombuffer(F.raw("RPGTXT.FNT"), np.uint8)).reshape(-1, 15, 16) * 15
    save(out / "sprites/font.png", sheet([rgb(g) for g in glyphs], 40, (0, 0, 0)))


def demo_kind(b):
    """DEMO.0은 그림, 마스크, 헤더 없는 화면이 섞여 있다"""
    if F.image_size(b)[2] in (len(b), len(b) - 2):
        return "image"
    if 2 + b[0] * b[1] == len(b):
        return "mask"
    return "raw"


def demo(out):
    kinds, pals = {}, scene_palettes()
    for i in F.index("DEMO.0"):
        b = F.entry("DEMO.0", i)
        kinds[i] = k = demo_kind(b)
        pal = pals.get(("DEMO.0", i), 0)
        px = {"image": lambda: rgb(F.image(b), pal),
              "mask": lambda: rgb(np.where(F.mask(b), 0, 15).astype(np.uint8)),
              "raw": lambda: rgb(F.screen(b, 640, len(b) // 320), pal)}[k]()
        save(out / f"demo/{i:03}_{k}.png", px)
    return kinds


def maps(out):
    infos = []
    for i in range(256):
        m = F.map_info(i)
        if m["map"] not in F.index("DITO.2"):
            continue
        base, block, event, npc = F.map_layers(m["map"], m["npc"])
        tiles = F.map_tiles(m)
        over = F.overlays(m["overlay"]) if m["overlay"] in F.index("BBM.1") else []
        h, w = base.shape
        px = np.zeros((h * 30, w * 40), np.uint8)
        for y, x in np.ndindex(h, w):
            cell = tiles[base[y, x]] if base[y, x] < len(tiles) else np.zeros((30, 40), np.uint8)
            k = int(event[y, x]) - 2
            if 0 <= k < min(23, len(over)):     # 전경 그림
                pic, msk = over[k]
                cell = cell.copy()
                a = cell[:pic.shape[0], :pic.shape[1]]
                a[:] = np.where(msk[:pic.shape[0], :pic.shape[1]], a, 0) | pic
            px[y * 30:y * 30 + 30, x * 40:x * 40 + 40] = cell
        img = Image.fromarray(rgb(px))
        (out / "maps").mkdir(parents=True, exist_ok=True)
        img.resize((max(1, img.width // 2), max(1, img.height // 2)), Image.BOX).save(out / f"maps/{i:03}.png")
        info = {k: (list(v) if isinstance(v, bytes) else int(v)) for k, v in m.items()}
        info.update(id=i, w=w, h=h, npc_pos=None if npc is None else npc.tolist(),
                    block=[bytes(r).hex() for r in block], event=[bytes(r).hex() for r in event])
        infos.append(info)
    (out / "maps/maps.json").write_text(json.dumps(infos, ensure_ascii=False, indent=1), encoding="utf-8")
    return len(infos)


def texts(out):
    (out / "text").mkdir(parents=True, exist_ok=True)
    msgs = [[F.decode(m) for m in F.messages(q)] for q in range(3)]
    for q, ms in enumerate(msgs):
        (out / f"text/rpgtxt{q}.tsv").write_text(
            "".join(f"{i}\t{m!r}\n".replace("'", "") for i, m in enumerate(ms)), encoding="utf-8")
    (out / "script").mkdir(exist_ok=True)
    for i in range(len(F.raw("DLM.0")) // 3000):
        q, lines = 0, []
        for g, op, a in F.script(i):
            while a and a[-1] == 0:
                a = a[:-1]
            note = ""
            if (g, op) == (5, 4):
                q = a[0] if a else 0
            elif g == 5 and op in SCRIPT_TEXT:
                t = (a + [0] * 13)[SCRIPT_TEXT[op]]
                note = "  # " + repr(msgs[q][t]) if 0 <= t < len(msgs[q]) else "  # ?"
            lines.append(f"{F.SCRIPT_GROUPS[g - 1]}.{op} {' '.join(map(str, a))}{note}\n")
        (out / f"script/{i:02}.txt").write_text("".join(lines), encoding="utf-8")
    return sum(map(len, msgs))


# 사운드 블래스터 ADPCM. 표가 맞으면 무음에서 기준선이 128로 돌아온다 (check.py가 확인). 코덱 번호: (단계별 증분, 단계 이동, 한 바이트에서 코드를 꺼내는 법)
ADPCM = {
    1: ([d * s for s in (range(0, 8), range(1, 16, 2), range(2, 31, 4), range(4, 61, 8))
         for s, d in [(x, 1) for x in s] + [(x, -1) for x in s]],
        [0, 0, 0, 0, 0, 16, 16, 16] * 2 + [-16, 0, 0, 0, 0, 16, 16, 16] * 4 + [-16, 0, 0, 0, 0, 0, 0, 0] * 2,
        lambda c: (c >> 4, c & 15)),
    2: ([d * s for s in ((0, 1, 2, 3), (1, 3, 5, 7), (2, 6, 10, 14), (4, 12, 20, 28), (8, 24, 40, 56))
         for s, d in [(x, 1) for x in s] + [(x, -1) for x in s]],
        [0, 0, 0, 8] * 2 + [-8, 0, 0, 8] * 6 + [-8, 0, 0, 0] * 2,
        lambda c: (c >> 5, c >> 2 & 7, (c & 2) << 1 | c & 1)),
    3: ([d * s for s in ((0, 1), (1, 3), (2, 6), (4, 12), (8, 24), (16, 48))
         for s, d in [(x, 1) for x in s] + [(x, -1) for x in s]],
        [0, 4] * 2 + [-4, 4] * 8 + [-4, 0] * 2,
        lambda c: (c >> 6, c >> 4 & 3, c >> 2 & 3, c & 3)),
}


def adpcm(b, codec):
    """첫 바이트가 기준값인 ADPCM을 8비트 PCM으로"""
    delta, shift, codes = ADPCM[codec]
    ref, step, out = b[0], 0, bytearray()
    for c in b[1:]:
        for code in codes(c):
            k = min(max(code + step, 0), len(delta) - 1)
            ref = min(max(ref + delta[k], 0), 255)
            step = max(step + shift[k], 0)
            out.append(ref)
    return bytes(out)


def voc_pcm(b):
    """VOC를 (샘플레이트, 8비트 PCM)으로"""
    p, rate, pcm = int(F.u16(b, 20, 1)[0]), 0, b""
    while p < len(b) and b[p]:
        kind, n = b[p], int.from_bytes(b[p + 1:p + 4], "little")
        body = b[p + 4:p + 4 + n]
        if kind == 1:
            data = adpcm(body[2:], body[1]) if body[1] else body[2:]
            rate, pcm = 1000000 // (256 - body[0]), pcm + data
        elif kind == 2:
            pcm += body
        elif kind == 3:
            pcm += b"\x80" * (int(F.u16(body, 0, 1)[0]) + 1)
        p += 4 + n
    return rate, pcm


def sounds(out):
    (out / "sound").mkdir(parents=True, exist_ok=True)
    for i in F.index("SOUND.0"):
        (out / f"sound/{i:02}.cmf").write_bytes(F.entry("SOUND.0", i))
    for i in F.index("VOC.0"):
        rate, pcm = voc_pcm(F.entry("VOC.0", i))
        with wave.open(str(out / f"sound/voice{i:02}.wav"), "wb") as w:
            w.setparams((1, 1, rate, 0, "NONE", ""))
            w.writeframes(pcm)


def tables(out):
    (out / "table").mkdir(parents=True, exist_ok=True)
    names = [F.decode(m) for m in F.messages(0)]
    title = {"LBR5": lambda i: names[99 + i], "LBR6": lambda i: names[(i + 256) if i < 128 else (i - 28)]}
    for key, (_, _, _, desc) in F.TABLES.items():
        rows = "".join(f"{i}\t{title.get(key, lambda i: '')(i)}\t{r.hex(' ')}\n" for i, r in enumerate(F.table(key)))
        (out / f"table/{key.replace('+', '_')}.tsv").write_text(f"# {desc}\n{rows}", encoding="utf-8")


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--out", type=Path, default=F.ROOT / "work" / "extracted")
    a = ap.parse_args()
    out = a.out
    for d in ("tiles", "overlay", "sprites", "moster", "moho", "screens", "demo", "maps", "text", "script", "sound", "table"):
        shutil.rmtree(out / d, ignore_errors=True)      # 이 스크립트가 만드는 폴더만 비운다
    with ProcessPoolExecutor(4) as pool:        # 서로 독립이라 동시에 돌린다
        jobs = [pool.submit(f, out) for f in (maps, images, demo, texts, sounds, tables)]
        n, _, kinds, t, _, _ = [j.result() for j in jobs]
    print(f"맵 {n}곳, 메시지 {t}개, DEMO {({k: list(kinds.values()).count(k) for k in set(kinds.values())})}, "
          f"파일 {sum(1 for p in out.rglob('*') if p.is_file())}개 -> {out}")
    print("DEMO 헤더 없는 항목:", [i for i, k in kinds.items() if k == "raw"])


if __name__ == "__main__":
    main()
