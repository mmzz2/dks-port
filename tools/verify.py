"""옮긴 함수를 원본 코드와 비교한다. 입력 대본마다 함수를 나눠 여러 프로세스에서 동시에 돌린다.

원본 게임 폴더(private/ELCID)가 필요하다. 하나라도 다르면 종료 코드 1.
"""
import argparse
import os
import re
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EVERY3 = " ".join(f"{t}:space" for t in range(60000, 600000, 3000))
SCRIPTS = {  # 이름: (입력, 가상 시간)
    "opening": ("7000:space 9000:down 9300:space 10500:down 10800:space 12500:down 12800:space 17000:down 17300:space "
                "25000:space 41000:down 41500:space " + EVERY3, 415000),
}

# 마우스만으로 하는 대본: 타이틀, 암호 세 번, 새 게임, 대사 넘기기. 오른쪽 단추(취소)도 섞는다
def clicks(*events):
    return " ".join(f"{t}:{x},{y},{b} {t + 120}:{x},{y},0" for t, x, y, b in events)


MOUSE = {"mouse": clicks((7000, 320, 175, 1), (9500, 420, 170, 1), (12500, 420, 210, 1), (13000, 420, 150, 2), (16000, 420, 250, 1), (20000, 320, 175, 1),
                         (24000, 320, 175, 1), (33000, 300, 265, 1), (41500, 300, 265, 1), *[(t, 300, 200, 1 + t // 2500 % 2) for t in range(45000, 110000, 2500)])}
SCRIPTS["mouse"] = ("", 110000)
SCRIPTS["load"] = ("7000:space 9000:down 9300:space 10500:down 10800:space 12500:down 12800:space 17000:down "
                   "17300:space 25000:space 41000:down 41200:down 41500:space 43000:down 43500:space 45000:down 45500:space", 60000)  # 세이브 이어 하기


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--exe", type=Path, default=ROOT / "work/build/dks_dev.exe")
    ap.add_argument("--checks", type=int, default=40, help="함수마다 처음 몇 번을 비교할지. 그 뒤로는 2의 거듭제곱 번째만")
    ap.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) - 2))
    ap.add_argument("--only", help="이 함수만")
    ap.add_argument("script", nargs="*", default=[])
    a = ap.parse_args()
    names = a.script or list(SCRIPTS)
    shards = 1 if a.only else max(1, a.jobs // len(names))
    start, runs = time.time(), []
    for n in names:
        keys, limit = SCRIPTS[n]
        for i in range(shards):
            cmd = [a.exe, "--mode", "verify", "--keys", keys, "--limit", str(limit), "--checks", str(a.checks), "--shard", f"{i}/{shards}"]
            if a.only:
                cmd += ["--only", a.only]
            if n in MOUSE:
                cmd += ["--mouse", MOUSE[n]]
            runs.append((n, i, subprocess.Popen(cmd, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, encoding="utf-8", errors="replace")))
    bad, never = False, None
    for n in names:
        missing = set()
        seen = total = 0
        for name, i, p in runs:
            if name != n:
                continue
            out = p.communicate()[0]
            m = re.search(r"비교한 함수 (\d+)/(\d+)", out)
            if p.returncode or not m:
                bad = True
                print(out[:3000])
            if m:
                seen, total = seen + int(m[1]), total + int(m[2])
            u = re.search(r"불리지 않음:(.*)", out)
            missing |= set(u[1].split()) if u else set()
            print(f"  {n} {i + 1}/{shards} 끝 ({time.time() - start:.0f}초)", flush=True)
        print(f"{n}: {seen}/{total}개 함수 비교")
        never = missing if never is None else never & missing
    print("어느 대본에서도 불리지 않음:", " ".join(sorted(never or [])) or "없음")
    print("불일치 있음" if bad else "모두 일치")
    return int(bad)


if __name__ == "__main__":
    sys.exit(main())
