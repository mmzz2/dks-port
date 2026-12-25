"""치트가 하는 일을 확인한다. 꺼져 있을 때 원본과 같은지는 다른 검사(verify*.py, play.py --check)가 본다.

  python tools/verify_cheat.py

원본 게임 폴더(private/ELCID)가 필요하다. 하나라도 어긋나면 종료 코드 1.
"""
import os
import random
import re
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import saves  # noqa: E402
import verify_battle as battle  # noqa: E402
import verify_field as field  # noqa: E402

EXE, OUT = battle.EXE, ROOT / "work/verify_cheat"
SEXS, OP, GP, MONEY = battle.SEXS, battle.OP, battle.GP, 0xC28
AUTO = battle.script(random.Random(0), 1, 1)  # 자동으로 싸운다


def stat(who, k, top, cur=None):
    return {SEXS + 0x34 * who + 4 * k: struct.pack("<2H", top, top if cur is None else cur)}


def party(hp, mp, power, level=20, sick=False):
    p = {}
    for i in range(5):
        for k in range(8):
            p |= stat(i, k, hp if k == 0 else mp if k == 1 else power)
        p |= {OP + 20 * i + 4: bytes([level]), SEXS + 0x34 * i + 40: struct.pack("<2H", 60000, 0)}
        p |= {OP + 20 * i + 13: bytes([sick])}
    return p


def run(name, n, pokes, cheats=(), mode=0, casts=None, until=900000):
    """전투 한 판을 돌리고 (출력, 데이터 세그먼트)를 돌려준다"""
    dump = OUT / f"{name}.dump"
    cmd = [EXE, "--mode", "run", "--release", "--state", battle.OUT / "2.state", "--battle", f"{n},{mode}", "--limit", str(until), "--dump", dump,
           "--keys", " ".join(f"{t}:space" for t in range(battle.START, until, 900)) if casts else AUTO]
    for c in cheats:
        cmd += ["--cheat", c]
    if casts:
        cmd += ["--cast", " ".join("%d,%d,%d" % c for c in casts)]
    for at, b in pokes.items():
        cmd += ["--poke", f"{at:x}={b.hex()}"]
    p = subprocess.run(cmd, cwd=ROOT, capture_output=True, encoding="utf-8", errors="replace", timeout=120)
    if p.returncode:
        raise RuntimeError(f"{name}: {p.stdout}{p.stderr}")
    d = dump.read_bytes()[battle.DS:battle.DS + 0x3400]
    dump.unlink()
    r = re.search(r"결과 (\d)", p.stdout)
    return int(r[1]) if r else 0, d


def cur(d, who, k):
    return struct.unpack_from("<2H", d, SEXS + 0x34 * who + 4 * k)[1]


def money(d):
    return struct.unpack_from("<H", d, MONEY)[0]


def unhurt():
    """약한 일행이 독에 걸린 채로 싸워도 체력이 그대로다"""
    ok = [n for n in range(30, len(battle.L1) // 8) if any(battle.L1[n * 8 + k] > 7 for k in range(6))]
    lost = 0
    for n in random.Random(1).sample(ok, 12):
        p = party(70, 50, 30, sick=True)
        lost += run(f"unhurt{n}a", n, p, until=300000)[0] == 2
        r, d = run(f"unhurt{n}b", n, p, ["unhurt"], until=300000)
        if r == 2 or any(cur(d, i, 0) < 70 for i in range(5)):
            return f"편성 {n}: 결과 {r}, 체력 {[cur(d, i, 0) for i in range(5)]}"
    return "" if lost else "치트 없이도 지지 않아 확인이 되지 않음"


def scripted():
    """져도 이야기가 이어지는 전투는 무적이어도 끝난다"""
    for hp in (100, 300, 3000):
        r, _ = run(f"story{hp}", 2, party(hp, 300, hp // 3), ["unhurt"], 1, until=3000000)
        if r == 0:
            return f"체력 {hp}: 50분이 지나도 끝나지 않음"
    return ""


def mana():
    """마력이 0이어도 기술을 쓰고, 쓴 뒤에도 그대로다"""
    spells = [s for s in range(1, 129) if battle.spell(s)[0] and struct.unpack_from("<h", battle.spell(s), 10)[0] > 0 and struct.unpack_from("<h", battle.spell(s), 45)[0] < 0][:6]
    if not spells:
        return "마력을 쓰는 공격 마법을 찾지 못함"
    for s in spells:
        p = party(9000, 0, 500)
        before = run(f"mana{s}a", 30, p, casts=[(s, 0, 5)], until=120000)[1]
        after = run(f"mana{s}b", 30, p, ["mana"], casts=[(s, 0, 5)], until=120000)[1]
        if cur(after, 0, 1):
            return f"기술 {s}: 마력 {cur(after, 0, 1)}"
        if before == after:
            return f"기술 {s}: 치트를 켜도 쓰지 못함"
    return ""


def hit():
    """적이 받는 피해가 10배다(체력이 0에 닿지 않는 만큼만 비교). 아군이 받는 피해는 그대로다"""
    seen = 0
    for n in (3, 5, 15, 25):  # 체력이 많은 적
        for who, target in ((0, 5), (1, 5), (5, 0)):
            p = party(9000, 900, 900 if who < 5 else 60)
            lost = []
            for cheats in ((), ("hit",)):
                d = run(f"hit{n}_{who}_{len(cheats)}", n, p, cheats, casts=[(1, who, target)], until=120000)[1]
                lost.append(struct.unpack_from("<H", d, SEXS + 0x34 * target)[0] - cur(d, target, 0))
            seen += lost[0] > 0 and who < 5
            most = struct.unpack_from("<H", d, SEXS + 0x34 * target)[0]
            if lost[1] != min(lost[0] * (10 if who < 5 else 1), most, 30000):
                return f"편성 {n}, {who}가 {target}에게: {lost}"
    return "" if seen else "맞은 적이 없어 확인이 되지 않음"


def rewards():
    """돈과 경험치가 10배고, 65535에서 멈춘다"""
    for n in (30, 60, 100):
        for start in (0, 65000):
            p = party(9000, 900, 900) | {MONEY: struct.pack("<H", start)}
            r, a = run(f"reward{n}_{start}a", n, p)
            r2, b = run(f"reward{n}_{start}b", n, p, ["exp", "gold"])
            if (r, r2) != (3, 3):
                return f"편성 {n}: 이기지 못함 {r, r2}"
            exp = [struct.unpack_from("<2H", d, SEXS + 40)[1] for d in (a, b)]
            got = money(a) - start if start == 0 else None
            if start == 0:
                if not got or money(b) != min(got * 10, 65535) or exp[1] != exp[0] * 10:
                    return f"편성 {n}: 돈 {got} → {money(b)}, 경험치 {exp}"
                gain = got
            elif money(b) != min(65000 + gain * 10, 65535):
                return f"편성 {n}: 넘칠 때 돈 {money(b)}"
    return ""


def fewer():
    """한 걸음에 적을 만나는 비율이 1/2, 1/4이다"""
    save = {k: saves.make(OUT / f"walk{k}.lbr3", k) for k in (0, 1, 2, 4)}

    def met(i, cheat):
        out = subprocess.run([EXE, "--release", "--nofight", "--lbr3", save[(0, 1, 2, 4)[i % 4]], "--keys", f"{field.BOOT} {field.wander(i, 200000)}", "--limit", "200000", *cheat],
                             cwd=ROOT, check=True, capture_output=True, encoding="utf-8", env={**os.environ, "DKS_COUNT": "1"}).stdout
        return [int(x) for x in re.search(r"조우 (\d+)/(\d+)", out).groups()]

    with ThreadPoolExecutor(4) as ex:
        a, b, c = ([sum(x) for x in zip(*ex.map(lambda i: met(i, cheat), range(12)))] for cheat in ([], ["--cheat", "half"], ["--cheat", "quarter"]))
    half, quarter = (x[0] / x[1] / (a[0] / a[1]) for x in (b, c))
    print(f"  적을 만난 횟수/걸음 {a[0]}/{a[1]} → {b[0]}/{b[1]} ({half:.2f}배), {c[0]}/{c[1]} ({quarter:.2f}배)")
    return "" if a[0] >= 50 and .35 < half < .65 and .15 < quarter < .35 else "어긋남"


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    battle.prepare()
    checks = [unhurt, scripted, mana, hit, rewards, fewer]
    bad = 0
    with ThreadPoolExecutor(len(checks)) as ex:
        for f, why in zip(checks, ex.map(lambda f: f(), checks)):
            print(f"{'실패' if why else '확인'}: {f.__doc__} {why}")
            bad += bool(why)
    return int(bad > 0)


if __name__ == "__main__":
    sys.exit(main())
