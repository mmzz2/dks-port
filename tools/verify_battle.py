"""전투를 원본 코드와 비교한다. 같은 상태, 같은 입력으로 전투 한 판을 원본 코드와 이식판에서 따로 끝까지 돌려
보인 모든 화면과 그 시각, 끝났을 때의 메모리(체력, 상태, 난수, 물건…)가 모두 같은지 본다.

  python tools/verify_battle.py              고루 뽑은 일부
  python tools/verify_battle.py --full       전부
  python tools/verify_battle.py cast_ boss   이름이나, _로 끝나면 그렇게 시작하는 것 전부
  python tools/verify_battle.py --deep [이름]  함수마다 따로 비교한다. 다른 곳을 찾을 때 쓴다

원본 게임 폴더(private/ELCID)가 필요하다. 하나라도 다르면 종료 코드 1.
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
sys.path.insert(0, str(ROOT / "tools"))
import saves  # noqa: E402
import verify_field as field  # noqa: E402

EXE, OUT = ROOT / "work/build/dks_dev.exe", ROOT / "work/verify_battle"
START = 47500  # 필드에 나온 뒤
SEXS, OP, GP, BAG, SB, BOSS, MET = 0x910, 0xB4C, 0xC2A, 0xD5E, 0xD06, 0x41E, 0x8BF
SLOTS = (1, 2, 4)
MOUSE = 0xDB8  # 마우스가 있는지
L1, L6 = field.data("LBR1"), field.data("LBR6")
DS, STACK, FILES = 0x49B20, 0xD0000, 0xC0000
SHRINK = 38  # 적에게 쓰면 원본이 엉뚱한 메모리를 그린다. 이식판은 고쳤으므로 자기편에게 쓰는 것만 비교한다
JOBS = []


def spell(n):
    return L6[(n - 1) * 49:n * 49]


def add(name, n, keys="", mode=0, slot=2, until=400000, pokes=None, casts=None, seed=0):
    JOBS.append(dict(name=name, n=n, mode=mode, keys=keys, slot=slot, until=until, pokes=pokes or {}, casts=casts, seed=seed))


def script(r, first, until, auto=False):
    """전투 명령을 아무렇게나 고른다. 첫 창에서는 first번째(0 싸운다, 1 자동, 2 달아난다)"""
    t, out = START + 1500, []

    def do(*ks, gap=170):
        nonlocal t
        for k in ks:
            out.append(f"{t}:{k}")
            t += gap

    do(*field.pick(first + 1))  # 커서는 첫 줄보다 위에서 시작한다
    if auto:  # 끝까지 맡기거나, 도중에 끼어든다
        if r.random() < .7:
            return " ".join(out)
        t += r.randint(5000, 40000)
    while t < until:
        t += r.choice([0, 100, 400])
        x = r.random()
        if x < .45:
            do(*r.choice([["space"], ["down", "space"], ["right", "space"], ["right", "down", "space"]]))
            for _ in range(r.randint(0, 3)):
                do(r.choice(["up", "down", "left", "right", "enter"]))
            do("space")
        elif x < .8:
            do("space")
        elif x < .95:
            do(r.choice(["up", "down", "left", "right"]))
        else:
            do("esc")
    return " ".join(out)


def items(r, until):
    """도구 창을 열어 쓰거나 그만두기를 되풀이한다"""
    t, out = START + 1500, []

    def do(*ks, gap=150):
        nonlocal t
        for k in ks:
            out.append(f"{t}:{k}")
            t += gap

    do("down", "space")
    while t < until:
        t += r.choice([300, 900])
        do(*["right"] * 12, "down", "space")
        t += 300
        x = r.random()
        if x < .15:
            do("esc")
        elif x < .3:  # 차고 있는 장비
            do(*["right"] * r.randint(20, 30), *field.pick(r.randint(1, 8)))
        else:
            do(*field.pick(r.randint(1, 14)))
        t += 300
        do(*[r.choice(["down", "up", "enter"]) for _ in range(r.randint(0, 2))], r.choice(["space", "space", "space", "esc"]))
        if r.random() < .3:
            do("esc", "esc")
    return " ".join(out)


def mouse(r, until):
    """마우스로 명령과 대상을 고른다"""
    t, out = START + 1500, ["47600:300,170,0"]
    while t < until:
        x, y = r.choice([(230, 290), (230, 310), (410, 290), (410, 310), (300, 180), (r.randint(210, 560), r.randint(20, 320)), (r.randint(0, 639), r.randint(0, 349))])
        b = r.choice([1, 1, 1, 1, 2])
        out += [f"{t}:{x},{y},0", f"{t + 60}:{x},{y},{b}", f"{t + 160}:{x},{y},0"]
        t += r.choice([400, 900])
    return " ".join(out)


def party(r, strong=None):
    """아군의 능력, 익힌 기술, 상태, 가진 물건을 바꾼다"""
    p = {}
    scale = strong if strong is not None else r.choice([1, 1, 3, 10])
    for i in range(5):
        for k in range(8):
            v = min(r.randint(20, 90) * scale * (4 if k < 2 else 1), 9999 if k < 2 else 900)
            cur = v if k or r.random() < .6 else r.randint(1, v)
            p[SEXS + 0x34 * i + 4 * k] = struct.pack("<2h", v, cur)
        known = [n for n in range(1, 129) if spell(n)[0] and spell(n)[2] < 4 and n != SHRINK]
        p[GP + 20 * i] = bytes(r.choice(known) if r.random() < .8 else 0 for _ in range(20))
        if r.random() < .3:
            p[OP + 20 * i + r.randint(12, 19)] = b"\1"
    if r.random() < .3:
        p[SEXS + 0x34 * r.randint(1, 4)] = bytes(4)
    p[BAG] = bytes(x for _ in range(45) for x in (r.randint(1, 60), 5))
    return p


def jobs():
    ok = [n for n in range(len(L1) // 8) if any(L1[n * 8 + k] > 7 for k in range(6))]
    for i in range(240):
        r = random.Random(i)
        kind = r.choice(["hand", "hand", "auto", "auto", "flee"])
        strong = r.choice([None, None, 1, 20])
        pokes = party(r, strong) if r.random() < .8 else {}
        add(f"{kind}_{i}", r.choice(ok), script(r, {"hand": 0, "auto": 1, "flee": 2}[kind], 110000, kind == "auto"),
            r.choice([0, 0, 1]), r.choice(SLOTS), 250000 if kind == "auto" else 110000, pokes, seed=i * 977)
    for i, n in enumerate((255, 256, 2, 3, 25)):  # 이야기에서 부르는 전투
        for k in range(2):
            r = random.Random(n * 10 + k)
            add(f"story_{n}{k}", n, script(r, 1, 200000, True), int(n == 2), 2, 200000, party(r, 20 if k == 0 else 1), seed=k)
    for i in range(12):  # 도구, 레벨 업, 보스에게 지기, 마우스
        r = random.Random(5000 + i)
        add(f"item_{i}", r.choice(ok), items(r, 110000), 0, r.choice(SLOTS), 110000, party(r, 5))
        p = party(r, 60)
        for k in range(5):
            p[SEXS + 0x34 * k + 40] = struct.pack("<h", 60)  # 다음 레벨까지
            p[OP + 20 * k + 4] = bytes([r.choice([5, 20, 40, 60, 80, 96, 97])])
        add(f"levelup_{i}", r.choice(ok), script(r, 1, 1, False), 0, r.choice(SLOTS), 250000, p)
        p = party(r, 1)
        for k in range(5):
            p[SEXS + 0x34 * k] = struct.pack("<2h", 60, r.randint(0, 9))
        add(f"boss_{i}", r.randint(0, 29), script(r, 1, 1, False), 0, r.choice(SLOTS), 250000, p)
        add(f"mouse_{i}", r.choice(ok), "", 0, r.choice(SLOTS), 90000, {**party(r, 5), MOUSE: b"\1\0"})
        JOBS[-1]["mouse"] = mouse(r, 90000)
    exists = [n for n in range(1, len(L6) // 49 + 1) if spell(n)[0]]
    foes = [n for n in ok if sum(L1[n * 8 + k] > 7 for k in range(6)) >= 3]
    for i in range(0, len(exists), 6):  # 모든 기술을 양쪽에서
        for side in range(2):
            r, casts = random.Random(i * 2 + side), []
            for s in exists[i:i + 6]:
                me, foe = r.randint(0, 4), 5
                own, other = (me, foe) if side == 0 else (foe, me)
                casts.append((s, own, me if s == SHRINK else own if spell(s)[2] != 3 and struct.unpack("<2h", spell(s)[45:49])[0] > 0 else other))
            p = {SEXS + 0x34 * a + 4 * k: struct.pack("<2h", *([9000] * 2 if k < 2 else [200] * 2)) for a in range(5) for k in range(8)}
            add(f"cast_{side}_{exists[i]}", r.choice(foes), " ".join(f"{t}:space" for t in range(START, 300000, 900)), 0, r.choice(SLOTS), 300000, p, casts, i)


def run(job, mode, tag, extra=()):
    base = OUT / f"{job['name']}.{tag}"
    cmd = [EXE, "--mode", mode, "--state", OUT / f"{job['slot']}.state", "--battle", f"{job['n']},{job['mode']}", "--keys", job["keys"], "--limit", str(job["until"])]
    if job["casts"]:
        cmd += ["--cast", " ".join("%d,%d,%d" % c for c in job["casts"])]
    if "mouse" in job:
        cmd += ["--mouse", job["mouse"]]
    for at, b in job["pokes"].items():
        cmd += ["--poke", f"{at:x}={b.hex()}"]
    if mode != "verify":
        cmd += ["--no-pixels", "--frames", f"{base}.frames", "--dump", f"{base}.dump"]
    if mode == "run":
        cmd += ["--release"]
    try:
        p = subprocess.run([*cmd, *extra], cwd=ROOT, capture_output=True, encoding="utf-8", errors="replace", timeout=120)
        return p.returncode, p.stdout + p.stderr, base
    except subprocess.TimeoutExpired:
        return -1, "끝나지 않음", base


def check(job):
    t = time.time()
    codes, bases = [], []
    for mode in ("original", "run"):
        code, out, base = run(job, mode, mode)
        codes.append((code, out)), bases.append(base)
    why, crash = [], False
    if codes[0][0] == 3:  # 원본의 sai가 스택을 덮어쓰고 죽는 경우. sai만 고친 원본과 비교한다
        crash = True
        codes[0] = run(job, "original", "original", ["--native", "sai"])[:2]
    if codes[0][0] or codes[1][0]:
        why.append(f"종료 코드 {[c for c, _ in codes]} " + " / ".join(o.strip()[-200:] for _, o in codes))
    else:
        if codes[0][1] != codes[1][1]:
            why.append(" / ".join(o.strip().replace("\n", " ") for _, o in codes))
        if (a := Path(f"{bases[0]}.frames").read_bytes()) != (b := Path(f"{bases[1]}.frames").read_bytes()):
            why.append("화면이 다름: " + first_frame(a, b))
        a, b = (bytearray(Path(f"{x}.dump").read_bytes()) for x in bases)
        for d in (a, b):  # 비교하지 않는 곳 (cpu.cpp의 ignoreFiles와 같다)
            for at, n in ((STACK, 0x10000), (FILES, 400), (DS + 0x30AC, 4), (DS + 0x332E, 16)):
                d[at:at + n] = bytes(n)
        if a != b:
            diff = [i for i in range(len(a)) if a[i] != b[i]]
            why.append(f"메모리 {len(diff)}곳이 다름: " + " ".join(f"DS:{i - DS:04x}" if 0 <= i - DS < 0x3400 else f"{i:05x}" for i in diff[:8]))
    for x in bases:
        for s in (".frames", ".dump"):
            Path(f"{x}{s}").unlink(missing_ok=True)
    return job, why, codes[0][1], round(time.time() - t, 1), crash


def first_frame(a, b):
    def frames(d):
        i, out = 0, []
        while i < len(d):
            h = struct.unpack_from("<4I", d, i)
            i += 16 + (48 + 640 * 350 if h[3] else 0)
            out.append(h[:3])
        return out
    x, y = frames(a), frames(b)
    k = next((i for i, (p, q) in enumerate(zip(x, y)) if p != q), min(len(x), len(y)))
    return f"{k}번째, 원본 {x[k:k + 1]} 이식 {y[k:k + 1]} (모두 {len(x)}, {len(y)})"


def prepare():
    OUT.mkdir(parents=True, exist_ok=True)

    def one(slot):
        f = OUT / f"{slot}.lbr3"
        saves.make(f, slot)
        subprocess.run([EXE, "--mode", "original", "--lbr3", f, "--keys", field.BOOT, "--state-out", str(START), OUT / f"{slot}.state"], cwd=ROOT, check=True, capture_output=True)
    with ThreadPoolExecutor(3) as ex:
        list(ex.map(one, SLOTS))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--full", action="store_true")
    ap.add_argument("--deep", action="store_true")
    ap.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) - 1))
    ap.add_argument("names", nargs="*")
    a = ap.parse_args()
    jobs()
    todo = [j for j in JOBS if j["name"] in a.names or any(n.endswith("_") and j["name"].startswith(n) for n in a.names)] if a.names else JOBS if a.full else JOBS[::12] if a.deep else JOBS[::6]
    t = time.time()
    prepare()
    if a.deep:
        bad, never = 0, None
        with ThreadPoolExecutor(a.jobs) as ex:
            for j, (code, out, _) in zip(todo, ex.map(lambda j: run(j, "verify", "deep", ["--checks", "4", "--native", "sai"]), todo)):
                if code:
                    bad += 1
                    print(f"## {j['name']}: 종료 코드 {code}\n" + out[:1500])
                if u := re.search(r"불리지 않음:(.*)", out):
                    never = set(u[1].split()) if never is None else never & set(u[1].split())
        print("어디에서도 불리지 않음:", *sorted(never or []))
        print(f"{len(todo)}개 가운데 {bad}개 실패 ({time.time() - t:.0f}초)")
        return int(bad > 0)
    bad, crashed, results, slow = 0, 0, {}, []
    with ThreadPoolExecutor(a.jobs) as ex:
        for j, why, out, sec, crash in ex.map(check, todo):
            crashed += crash
            slow.append((sec, j["name"]))
            key = out.split("결과 ")[1].split()[0] if "결과 " in out else "기술" if j["casts"] else "시간 끝"
            results[key] = results.get(key, 0) + 1
            if why:
                bad += 1
                print(f"## {j['name']}: " + "\n   ".join(why))
    print("전투 결과(1 달아남, 2 패배, 3 승리):", ", ".join(f"{k} {n}" for k, n in sorted(results.items())), f"| 원본은 죽는 전투 {crashed}")
    print("오래 걸린 것:", *sorted(slow, reverse=True)[:5])
    print(f"{len(todo)}개 가운데 {bad}개 실패 ({time.time() - t:.0f}초)")
    return int(bad > 0)


if __name__ == "__main__":
    sys.exit(main())
