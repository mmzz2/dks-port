"""필드·메뉴·이벤트를 원본 코드와 비교한다. 원본 세이브를 고친 시험용 세이브에서 시작해 여러 상황을 동시에 돌린다.

  python tools/verify_field.py              고루 뽑은 일부 (약 1분)
  python tools/verify_field.py --full       전부 (약 1분 반)
  python tools/verify_field.py --release    비교하지 않고 배포판 조건으로 끝까지 돌린다 (약 30초)
  python tools/verify_field.py story_ boat  이름이 이렇게 시작하는 것만 전부

원본 게임 폴더(private/ELCID)가 필요하다. 시험용 세이브는 work/verify_field/에 만든다. 하나라도 다르면 종료 코드 1.
"""
import argparse
import os
import random
import re
import struct
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools/re")]
import saves  # noqa: E402
import tds  # noqa: E402

GAME, OUT = ROOT / "private/ELCID", ROOT / "work/verify_field"
# 타이틀에서 암호를 지나 첫 칸의 세이브를 이어 하기까지. 필드는 46.4초 무렵에 나온다
BOOT = ("7000:space 9000:down 9300:space 10500:down 10800:space 12500:down 12800:space 17000:down 17300:space 25000:space "
        "41000:down 41200:down 41500:space 43500:space 45000:down 45500:space")
START = 48000
BATTLES = ("03_iki_1 04_iki_2 07_lato 09_gtofare 15_fgtft 18_updance 19_updance 20_updance 21_updance 22_updance 25_mfkgo2 26_holykng 28_mdragon_0 "
           "35_sonik_3 37_bigft_0 38_bigft_1 43_anglhs 44_newfrd 44_endlove 45_endft 46_endlove").split()  # 전투가 나오는 이야기
MAP, PROGRESS, BOAT, BAG, TOWNS, DEVICES, PARTY, STATE = 0x8B8, 0x8B9, 0x8BA, 0xD5E, 0x404, 0x716, 0x910, 0xB4C  # 데이터 세그먼트 주소


def data(name):
    return (GAME / name).read_bytes()


def lump(b, i):
    lo, hi, size = struct.unpack_from("<3H", b, i * 6)
    return b[hi * 65535 + lo:][:size]


L7, L8, LB2, DITO = data("LBR7"), data("LBR8"), data("LBR2"), [data(f"DITO.{i}") for i in range(3)]


def size_of(m):  # 맵의 너비와 높이. 월드맵(1)은 LBR7과 상관없이 배치 1을 쓴다
    lay = lump(DITO[0], 1 if m == 1 else L7[m * 70 + 28])
    w = struct.unpack_from("<H", lay)[0] + 1
    return w, (len(lay) - 4) // w


def middle(m, up=0):  # 가운데 칸. up이면 아래에서 그만큼 올라온 줄
    w, h = size_of(m)
    return (h - up if up else h // 2) * w + w // 2


def seq(t, *ks):  # 키를 0.3초마다. 숫자는 그만큼 더 기다림
    out = []
    for k in ks:
        if isinstance(k, int):
            t += k
        else:
            out.append(f"{t}:{k}")
            t += 300
    return " ".join(out), t


def spam(t0, t1, step=500):  # 대사 넘기기
    return " ".join(f"{t}:space" for t in range(t0, t1, step))


def pick(k):
    return ["down"] * k + ["space"]


JOBS = []


def add(name, keys, until, slot=2, checks=6, args=(), pokes=None, **save):
    JOBS.append(dict(name=name, keys=f"{BOOT} {keys}", until=until, slot=slot, checks=checks, args=list(args), save=dict(save, pokes=pokes or {})))


def macro(seed, until, first):  # first로 연 메뉴나 상점에서 아무거나 고르기를 되풀이한다
    r, t, out = random.Random(seed), START, []

    def do(ks):
        nonlocal t
        for k in ks:
            out.append(f"{t}:{k}")
            t += 170
        t += 900

    while t < until:
        do(first)
        for _ in range(r.randint(2, 9)):
            x = r.random()
            if x < .6:
                do(pick(r.randint(1, 3)))
            elif x < .8:
                do(["right"] * r.choice([0, 0, 7, 8, 12, 15]) + pick(r.randint(1, 11)))
            elif x < .9:
                do(["esc"])
            else:
                do(["up"] * r.randint(1, 6) + ["space"])
        for _ in range(3):
            do(["esc"])
    return " ".join(out)


def wander(seed, until):  # 아무 데나 걷고 말 걸고 살핀다
    r, t, out = random.Random(seed), START, []
    while t < until:
        x = r.random()
        if x < .86:
            d = r.choice(["up", "down", "left", "right"])
            for _ in range(r.randint(1, 7)):
                out.append(f"{t}:{d}")
                t += 170
        else:
            out.append(f"{t}:{r.choice(['t', 'd', 'space', 'esc'])}")
            t += 510
    return " ".join(out)


def field_jobs():
    for slot in (0, 1, 2, 4):
        for seed in range(4):
            add(f"walk_{slot}{seed}", wander(seed, 85000), 85000, slot, 8)
    for slot in (1, 4):
        for k in range(1, 9):
            add(f"menu_{slot}{k}", macro(k * 10 + slot, 80000, ["space"] + pick(k)), 80000, slot, 8)
    npc = 0
    for m in range(1, 256):
        r = L7[m * 70:m * 70 + 70]
        if not r[28] or len(lump(DITO[0], r[28])) < 4:
            continue
        w = size_of(m)[0]
        at_map = {MAP: bytes([m]), BOAT: b"\0"}
        if r[20] == 1:  # 상점과 여관 (NPC의 아래 칸에서 말을 건다)
            jobs, xy = L8[r[21] * 0xE0 + 56:][:12], struct.unpack_from("<12H", lump(DITO[1], r[28]))
            for i, j in enumerate(jobs):
                if 1 <= j <= 5:
                    if npc % 4 == 0 or j in (3, 4):
                        add(f"shop{j}_{m}", macro(npc, 80000, ["t"]), 80000, 4, aa=xy[i] + w, pokes=at_map)
                    npc += 1
        seen = set()
        for at, v in enumerate(lump(DITO[2], r[28])):
            if 25 <= v < 45 and v not in seen:  # 25~34 상자, 35~44 장치
                seen.add(v)
                if v >= 35 or at % 7 == 0:
                    add(f"{'chest' if v < 35 else 'device'}_{m}_{at}", macro(at, 70000, ["d"]), 70000, 1, aa=at,
                        pokes={**at_map, DEVICES: b"\1" * 8 + b"\2" * 20 + b"\3" * 8})


def item_jobs():
    def use(name, m, at, item, *after, pokes=None, until=0):
        keys, t = seq(START, "space", 800, *pick(5), 1200, "down", "space", 900, "down", "space", 1500, *after)
        bag = bytes([item, 9]).ljust(90, b"\0")
        add("item_" + name, keys, max(until, t + 6000), aa=at, args=["--nofight"], pokes={MAP: bytes([m, 24]), BAG: bag, TOWNS: b"\1" * 20, **(pokes or {})})

    go = ["space", 800] * 12
    use("map", 58, middle(58), 18, *go)
    use("worldmap", 1, 30 * size_of(1)[0] + 40, 18, *go)
    use("jump_first", 58, middle(58), 7, "space", 3000, *go)
    use("jump_sixth", 58, middle(58), 7, *pick(5), 3000, *go)
    use("jump_cancel", 58, middle(58), 7, "esc", 1000)
    use("camp", 58, middle(58), 13, *go)
    use("make", 58, middle(58), 33, *go)
    use("make_tired", 58, middle(58), 33, *go, pokes={PARTY + 0x34 * 2 + 4: struct.pack("<2h", 100, 5)})
    for i, done in enumerate((b"\0\0", b"\1\0", b"\0\1")):
        use(f"altar{i}", 0x23, 0xBD, 43, *go * 8, pokes={0x8BB: done, STATE + 0x14 * 2 + 4: b"\x19"})
    use("memory", 0x26, 0x1A5, 22, *go * 10)
    for i in (1, 4, 5, 6, 26, 27):
        use(f"heal{i}", 58, middle(58), i, *pick(1), 900, *go)


def world_jobs():
    tiles, (w, h) = lump(DITO[0], 1)[4:], size_of(1)
    shore = [(y * w + x, k) for y in range(8, h - 8) for x in range(9, w - 9) if tiles[y * w + x] != 0x29
             for k, d in (("up", -w), ("down", w), ("left", -1), ("right", 1)) if tiles[y * w + x + d] == 0x29 == tiles[y * w + x + 2 * d]]
    back = {"up": "down", "down": "up", "left": "right", "right": "left"}
    for i, (c, k) in enumerate(shore[::len(shore) // 8][:8]):  # 바닷가에 세워 둔 배를 타고 나갔다 돌아온다
        keys, t = seq(START, *[k] * 6, *[back[k]] * 9, "left", "right", "esc", 900, "esc", 500, *["up"] * 4, *["left"] * 4)
        add(f"boat_{i}", keys, t + 3000, 1, aa=c, gofaxy=c, pokes={MAP: b"\1\x18", BOAT: b"\0"})
    for n, c, k in (("left", 40 * w + 8, "left"), ("right", 41 * w - 9, "right"), ("up", 6 * w + 60, "up"), ("down", (h - 7) * w + 60, "down")):
        for on in (0, 2):  # 가장자리를 넘어 반대쪽으로
            keys, t = seq(START, *[k] * 5)
            add(f"edge_{n}{on}", keys, t + 2000, 1, aa=c, gofaxy=c, daitaybk=2, daitay=8 if on else 1, pokes={MAP: b"\1\x18", BOAT: bytes([on])})
    for m, at in ((58, middle(58)), (1, 30 * w + 40)):  # 독으로 모두 쓰러진다
        poke = {MAP: bytes([m, 24]), BOAT: b"\0"}
        for i in range(5):
            poke[PARTY + 0x34 * i + 2] = struct.pack("<h", 2 if i < 3 else 0)
            poke[STATE + 0x14 * i + 13] = b"\1"
        keys, t = seq(START, "left", "right", "up", "down", "left", "right", 4000, *["space", 800] * 12)
        add(f"dead_{m}", keys, t + 8000, aa=at, pokes=poke)


def story_jobs():
    exe = tds.Exe(tds.DEFAULT_EXE)
    names = {(s, o): n[1:] for n, s, o in exe.symbols if s != tds.DATA_SEG}

    def name(table, i):
        off, seg = struct.unpack("<HH", exe.data(table + i * 4, 4))
        return names[seg, off]

    def story(label, m, p, at, first, until, args=("--nofight",)):
        add("story_" + label, first + " " + spam(48600, until), until, 0 if p < 5 else 2, 2, args, aa=at, pokes={MAP: bytes([m, p]), BOAT: b"\0"})

    steps = exe.data(0xE4C, 90)
    long = {"story_0": 420, "story_5": 300, "help_fala": 300}
    for p in range(45):  # 정해진 맵에 들어가면 시작한다
        m, k = steps[p * 2], steps[p * 2 + 1]
        if m:
            n = name(0xEC4, k)
            story(f"{p:02}_{n}", m, p, middle(m, 7 if m in (21, 31, 111) else 0), "", long.get(n, 260) * 1000)
    for p in range(46):  # 정해진 자리를 밟으면 시작한다
        m, when, a, b, k = struct.unpack_from("<2B3b", LB2, p * 10)
        if m:
            w = size_of(m)[0]
            story(f"{p:02}_{name(0xCE, k)}", m, p, (b + (4 if when == 5 else 6)) * w + (a + 7 if when < 4 else w // 2),
                  "48000:down 48200:down" if when == 5 else "48000:up 48200:up", 600000 if p == 36 else 260000)
    for m, p, b in ((0x22, 24, 20), (0x65, 26, 20), (0x90, 27, 16)):  # 아직 갈 수 없는 곳에서 돌아선다
        w = size_of(m)[0]
        story(f"{p:02}_walkking", m, p, (b + 5) * w + w // 2, "48000:up 48200:up", 65000)
    for p in (44, 46):  # 결말
        story(f"{p}_endlove", 0xB0, p, 700, "", 200000)


FIGHT = ["space"] * 14 + ["down", "space", "down", "space", "esc"]  # 커서는 공격에 놓여 있어 Space만 눌러도 싸운다


def battle_jobs():
    """전투가 나오는 이야기를 건너뛰지 않고 정말 싸운다. 아군은 강하게 해 둔다"""
    strong = {PARTY + 0x34 * i + 4 * k: struct.pack("<2h", *[9000 if k < 2 else 900] * 2) for i in range(5) for k in range(8)}
    for j in [j for j in JOBS if j["name"].startswith("story_") and j["name"][6:] in BATTLES]:
        save = dict(j["save"], pokes={**j["save"]["pokes"], **strong})
        first = [k for k in j["keys"].split() if k.endswith((":up", ":down")) and 48000 <= int(k.split(":")[0]) < 48500]
        keys = " ".join([BOOT, *first, *(f"{t}:{FIGHT[i % len(FIGHT)]}" for i, t in enumerate(range(48500, j["until"], 400)))])
        JOBS.append(dict(j, name="battle_" + j["name"][6:], keys=keys, args=[], save=save))


def command(job, mode, extra=()):
    f = OUT / (job["name"] + ".lbr3")
    saves.make(f, job["slot"], **{k: dict(v) if k == "pokes" else v for k, v in job["save"].items()})
    return [ROOT / "work/build/dks_dev.exe", "--mode", mode, "--lbr3", f, "--keys", job["keys"], "--limit", str(job["until"]), "--checks", str(job["checks"]), "--from", "42500",
            *job["args"], *extra]


def saving():
    """걸어서 셋째 칸에 저장하고, 그 세이브를 이식판과 원본 코드로 불러와 보이는 화면이 모두 같은지 본다"""
    exe, before, after = ROOT / "work/build/dks_dev.exe", OUT / "save_before.lbr3", OUT / "save_after.lbr3"
    saves.make(before, 2)
    keys, t = seq(START, "left", "left", "down", "down", "right", 1500, "space", 800, *pick(7), 1000, *pick(1), 1200, "down", "down", "space", 1200, "down", "space")
    subprocess.run([exe, "--release", "--nofight", "--lbr3", before, "--keys", f"{BOOT} {keys}", "--limit", str(t + 3000), "--save-out", after], check=True, stdout=subprocess.DEVNULL)
    a, b = before.read_bytes(), after.read_bytes()
    changed = {(i - 10) // 1500 for i in range(10, len(a)) if a[i] != b[i]}
    keys, t = seq(43500, "down", "down", "space", 1200, "down", "space", 2500, "left", "up", 900, "space", 900, "esc")
    seen = []
    for mode in ("run", "original"):
        f = OUT / f"save_{mode}.frames"
        subprocess.run([exe, "--mode", mode, "--lbr3", after, "--keys", BOOT.split(" 43500:")[0] + " " + keys, "--limit", str(t + 2000), "--frames", f], check=True, stdout=subprocess.DEVNULL)
        d, i, r = f.read_bytes(), 0, []
        while i < len(d):
            at, ms, crc, full = struct.unpack_from("<4I", d, i)
            i += 16 + (48 + 640 * 350 if full else 0)
            if at > 41000:
                r.append((at, ms, crc))
        seen.append(r)
        f.unlink()
    ok = len(a) == len(b) and changed == {2} and len(seen[0]) > 50 and seen[0] == seen[1]
    print(f"저장하고 불러오기: {'같음' if ok else '다름'} (바뀐 칸 {sorted(changed)}, 화면 {len(seen[0])}개)")
    return ok


def traps():
    """원본에서 주인공이 벽 속에 갇히는 네 곳. 이식판에서만 고쳤으므로 원본과 비교하지 않고, 나온 뒤 걸을 수 있는지 본다"""
    base, ok = 0x1000 * 16 + 0x39B2 * 16, True
    strong = {PARTY + 0x34 * i + 4 * k: struct.pack("<2h", *[9000 if k < 2 else 900] * 2) for i in range(5) for k in range(8)}
    for m, p, at, k, to, spot in ((54, 19, 16 * 28 + 12, "right", 48, 487), (56, 19, 17 * 34 + 22, "down", 52, 1240), (121, 29, 33 * 73 + 33, "down", 120, 1529), (28, 7, 957, "left", 28, 1840)):
        story = m == 28
        t = 900000 if story else 56000
        walk = f"48000:{k} 48300:{k} " + " ".join(f"{x}:{FIGHT[i % len(FIGHT)]}" for i, x in enumerate(range(48500, t, 400))) if story else f"48000:{k}"
        f, out = OUT / f"trap_{m}.lbr3", OUT / f"trap_{m}.dump"
        saves.make(f, 2, aa=at, pokes={MAP: bytes([m, p]), BOAT: b"\0", **(strong if story else {})})
        subprocess.run([ROOT / "work/build/dks_dev.exe", "--release", *([] if story else ["--nofight"]), "--lbr3", f, "--keys", f"{BOOT} {walk}", "--limit", str(t), "--dump", out], check=True, stdout=subprocess.DEVNULL)
        d = out.read_bytes()
        out.unlink()
        w = size_of(to)[0]
        a, b = (struct.unpack_from("<h", d, base + x)[0] for x in (0x246E, 0x2478))
        good = d[base + MAP] == to and (b + 5) * w + a + 7 == spot
        ok &= good
        print(f"갇히는 곳 {m} → {to}: {'고쳐짐' if good else '틀림'} (맵 {d[base + MAP]}, 칸 {(b + 5) * w + a + 7})")
    return ok


def resuming():
    """앱이 남긴 진행에서 이어하면 불러오기로 시작한 것과 같은 상태가 되는지 본다"""
    exe, bad = ROOT / "work/build/dks_dev.exe", []
    jobs = [j for j in JOBS if j["name"].startswith(("walk_", "boat_", "edge_"))]

    def one(j):
        f, a, b = (OUT / f"resume_{j['name']}.{x}" for x in ("lbr3", "a", "b"))
        saves.make(f, j["slot"], **{k: dict(v) if k == "pokes" else v for k, v in j["save"].items()})
        subprocess.run([exe, "--release", "--nofight", "--lbr3", f, "--keys", BOOT, "--limit", "49000", "--resume-out", a], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
        subprocess.run([exe, "--release", "--nofight", "--resume", a, "--keys", "3000:down 3400:space", "--limit", "12000", "--resume-out", b], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
        same = a.stat().st_size > 1000 and a.read_bytes() == b.read_bytes()
        for x in (f, a, b):
            x.unlink()
        return same

    with ThreadPoolExecutor(4) as ex:
        bad = [j["name"] for j, same in zip(jobs, ex.map(one, jobs)) if not same]
    print(f"이어하기: {len(jobs)}곳 가운데 {len(jobs) - len(bad)}곳 같음 {bad or ''}")
    return not bad


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--full", action="store_true")
    ap.add_argument("--release", action="store_true")
    ap.add_argument("--only", help="이 함수만 비교")
    ap.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) - 1))
    ap.add_argument("--times", action="store_true", help="오래 걸린 것 보기")
    ap.add_argument("--list", action="store_true")
    ap.add_argument("names", nargs="*")
    a = ap.parse_args()
    field_jobs(), item_jobs(), world_jobs(), story_jobs(), battle_jobs()
    jobs = [j for j in JOBS if not a.names or j["name"].startswith(tuple(a.names))]
    if not (a.full or a.release or a.names):  # 종류마다 몇 개씩만
        count = {}
        few = {"walk": 4, "menu": 8, "shop1": 1, "shop2": 1, "shop3": 1, "shop4": 1, "shop5": 1, "chest": 1, "device": 3, "item": 7, "boat": 2, "edge": 2, "dead": 1, "battle": 2}
        keep = []
        for j in sorted(jobs, key=lambda j: random.Random(j["name"]).random()):
            kind = j["name"].split("_")[0]
            count[kind] = count.get(kind, 0) + 1
            if kind == "story" or count[kind] <= few[kind]:
                keep.append(j)
        jobs = keep
    if a.list:
        return print("\n".join(j["name"] for j in jobs)) or 0
    OUT.mkdir(parents=True, exist_ok=True)
    jobs.sort(key=lambda j: -j["until"])
    if not a.release:  # 오프닝은 모두 똑같으므로 한 번만 돌리고 그 끝에서 시작한다
        subprocess.run([ROOT / "work/build/dks_dev.exe", "--mode", "original", "--keys", BOOT, "--state-out", "40000", OUT / "start.state"], cwd=ROOT, check=True, capture_output=True)
    state = ["--state", OUT / "start.state"]
    extra = [*state, "--only", a.only] if a.only else ["--nofight", "--release"] if a.release else state

    def run(j):
        if a.release and j["name"].startswith("story"):
            j = dict(j, keys=j["keys"] + " " + spam(j["until"], 600000), until=600000)
        begin = time.time()
        try:
            p = subprocess.run(command(j, "run" if a.release else "verify", extra), cwd=ROOT, capture_output=True, encoding="utf-8", errors="replace", timeout=150)
            took.append((round(time.time() - begin, 1), j["name"]))
            return j, p.returncode, p.stdout + p.stderr
        except subprocess.TimeoutExpired:
            return j, -1, "끝나지 않음"

    t, bad, never, took = time.time(), 0, None, []
    with ThreadPoolExecutor(a.jobs) as ex:
        saved = None if a.names or a.only else ex.submit(saving)
        freed = None if a.names or a.only else ex.submit(traps)
        resumed = None if a.names or a.only else ex.submit(resuming)
        for j, code, out in ex.map(run, jobs):
            u = re.search(r"불리지 않음:(.*)", out)
            if u:
                never = set(u[1].split()) if never is None else never & set(u[1].split())
            if code:
                bad += 1
                out = out or f"종료 코드 {code & 0xFFFFFFFF:#x}"
                print(f"## {j['name']}\n" + (out[:1200] if bad <= 4 else "\n".join(re.findall(r"^불일치 \w+: .*", out, re.M))))
    if not a.release and not a.only:
        print("이 가운데 어디에서도 불리지 않음:", " ".join(sorted(never or [])) or "없음")
    if a.times:
        print(*(f"{s}초 {n}" for s, n in sorted(took, reverse=True)[:25]), sep="\n")
    print(f"{len(jobs)}개 가운데 {bad}개 실패 ({time.time() - t:.0f}초)")
    return int(bad > 0 or saved is not None and not (saved.result() and freed.result() and resumed.result()))


if __name__ == "__main__":
    sys.exit(main())
