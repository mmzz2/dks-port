"""원본 데이터가 formats.py의 설명과 맞는지 검사한다. 하나라도 어긋나면 종료 코드 1."""
import collections
import sys

import numpy as np

import extract as X
import formats as F

fails = []


def check(name, ok, note=""):
    print(f"{'OK  ' if ok else 'FAIL'} {name} {note}")
    if not ok:
        fails.append(name)


TAIL = {"BGTO.0": 65536, "VOC.0": 65535}     # 쓰이지 않는 꼬리. docs/FORMATS.md 참고
for a in F.ARCHIVES:
    ix = F.index(a)
    items = sorted(ix.values())
    rest = len(F.raw(a)) - max(o + s for o, s in items)
    holes = sum(max(0, q[0] - (p[0] + p[1])) for p, q in zip(items, items[1:]))
    check(f"인덱스 {a}", rest == TAIL.get(a, 0) and holes == (133772 if a == "BGTO.0" else 0),
          f"{len(ix)}개, 빈 구간 {holes}, 꼬리 {rest}")

# BBM.1 7번은 형식이 다른 옛 데이터 (어느 맵도 쓰지 않음)
for a, size, known in [("BBM.0", 600, {}), ("BBM.1", F.SPRITE, {7: 720})]:
    odd = {i: s % size for i, (o, s) in F.index(a).items() if s % size}
    check(f"{a} 칸 크기", odd == known, str(odd or ""))
for a, size in [("MAT.0", F.SPRITE * 8), ("MFMK.0", F.SPRITE), ("LAN.0", 0xAB2), ("DLM.0", 3000), ("RPGTXT.FNT", 30)]:
    check(f"{a} 칸 크기", len(F.raw(a)) % size == 0, f"{len(F.raw(a)) / size:g}칸")
for a, known in [("MAT.0", []), ("MFMK.0", [26, 30])]:     # 두 장은 40×29, 38×30
    odd = [k for k in range(len(F.raw(a)) // F.SPRITE) if F.raw(a)[k * F.SPRITE:][:4] != b"\x27\0\x1d\0"]
    check(f"{a} 40×30", odd == known, str(odd or ""))

for g in ("MOSTER", "MOHO"):
    bad, n = [], 0
    for i in F.index(g + ".0"):
        try:
            n += len(F.frames(g, i))
        except (KeyError, ValueError, IndexError) as e:
            bad.append((i, str(e)))
    check(f"{g} 그림과 마스크", not bad, f"{n}장 {bad[:12]}")

used = collections.Counter(int(c) for q in range(3) for m in F.messages(q) for c in m)
check("글자 코드", max(used) - 10 < len(F.GLYPHS), f"최대 {max(used) - 10}, 대응표 {len(F.GLYPHS)}자")
for q in range(3):
    last = int(F.u16(F.raw(f"RPGTXT.{q}S"))[-1])
    check(f"RPGTXT.{q}", 0 <= len(F.raw(f"RPGTXT.{q}")) // 2 - last < 60, f"메시지 {len(F.messages(q))}개")

size = collections.Counter()
for k, (start, n, count, _) in F.TABLES.items():
    size[k.rstrip("+")] += n * count
for k, n in size.items():
    check(f"표 {k}", n == len(F.raw(k)), f"{n}/{len(F.raw(k))}")

bad, maps = [], [i for i in range(256) if F.map_info(i)["map"] in F.index("DITO.2")]
for i in maps:
    m = F.map_info(i)
    w, h = F.u16(F.entry("DITO.0", m["map"]), 0, 2).astype(int) + 1
    extra = [len(F.entry(f"DITO.{k}", m["map"])) - int(w * h) for k in range(3)]
    tiles = len(F.map_tiles(m))
    top = int(F.map_layers(m["map"], m["npc"])[0].max())
    if extra != [4, 24 * m["npc"], 4] or top >= tiles:
        bad.append((i, m["map"], extra, top, tiles))
# 148번 맵의 (0, 18), (0, 19) 두 칸은 원본 데이터의 타일 번호가 255다
check("맵 3겹 크기와 타일 번호", bad == [(148, 148, [4, 24, 4], 255, 106)], f"{len(maps)}곳 {bad[:9]}")
ops = collections.Counter((g, op) for i in range(90) for g, op, _ in F.script(i))
check("스크립트 명령", all(1 <= g <= 8 for g, _ in ops), f"{sum(ops.values())}줄, 명령 {len(ops)}종")
check("음악 CMF", all(F.entry("SOUND.0", i)[:4] == b"CTMF" for i in F.index("SOUND.0")), f"{len(F.index('SOUND.0'))}곡")
check("음성 VOC", all(F.entry("VOC.0", i)[:19] == b"Creative Voice File" for i in F.index("VOC.0")), f"{len(F.index('VOC.0'))}개")
# ADPCM 표가 틀리면 오차가 쌓여 기준선이 128에서 내내 벗어난다. 10등분한 구간 평균의 이탈을 재되,
# 11번처럼 녹음이 찌그러진 음성은 큰 소리 구간의 평균만 치우치므로 중앙값을 쓴다
drift = {}
for i in F.index("VOC.0"):
    pcm = np.frombuffer(X.voc_pcm(F.entry("VOC.0", i))[1], np.uint8)
    drift[i] = float(np.median([abs(p.mean() - 128) for p in np.array_split(pcm, 10)]))
check("음성 디코딩 기준선", max(drift.values()) < 10, f"최대 이탈 {max(drift.values()):.1f} ({max(drift, key=drift.get)}번)")
end = [s for s, *_ in F.SSF[1:]] + [0x2645]
check("SSF.0 빈틈없음", all(s + n * step == e for (s, _, n, step, _), e in zip(F.SSF, end))
      and len(F.raw("SSF.0")) == 0x2645 + 6)
demo = {a[1] for i in range(90) for g, op, a in F.script(i) if (g, op) == (2, 10)}
code = {*range(17), 0x34, *range(0x2C, 0x34), 72, 73, 74, 75, 76, 77, 78, 104}    # 코드가 직접 부르는 그림
check("DEMO.0 쓰임새", demo | code == set(F.index("DEMO.0")), str(set(F.index("DEMO.0")) - demo - code or ""))
sys.exit(bool(fails))
