"""원본 게임을 DOSBox-X에서 실행한다. 이식판과 비교할 기준 화면·소리를 만드는 용도.

  python tools/ref/dosbox.py                         직접 플레이
  python tools/ref/dosbox.py --seconds 60 --capture  60초 동안 녹화하고 종료
  python tools/ref/dosbox.py --scenario slot1        scenarios.py의 입력으로 녹화 (매번 원본 상태에서 시작)
  ... --keys "-w 12 -p 1.5 space space esc"          AUTOTYPE 인자 (키 자동 입력)

게임은 세이브 파일(LBR3)을 고쳐 쓰므로 private/의 원본이 아니라 work/dosbox/<이름>/ELCID 복사본을 쓴다.
복사본은 --reset 을 줄 때만 원본으로 되돌린다.
"""
import argparse
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

from scenarios import SCENARIOS

ROOT = Path(__file__).resolve().parents[2]
APP = ROOT / "work" / "third_party" / "dosbox-x" / "app"
CONF = """[sdl]
output = surface
autolock = false
[dosbox]
machine = svga_s3
memsize = 16
captures = {captures}
quit warning = false
[render]
aspect = true
[cpu]
core = normal
cputype = 486
cycles = fixed {cycles}
[sblaster]
sbtype = sbpro2
sbbase = 220
irq = 7
dma = 1
oplmode = opl2
[autoexec]
@echo off
mount c "{drive}"
c:
cd ELCID
{clock}
{keys}
{run}
exit
"""


def find_exe():
    if os.environ.get("DOSBOX_X"):
        return Path(os.environ["DOSBOX_X"])
    found = sorted(APP.rglob("dosbox-x.exe"), key=lambda p: "SDL2" in str(p))
    if not found:
        sys.exit("DOSBox-X가 없습니다. docs/ANALYSIS_SETUP.md 를 보세요")
    return found[0]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--name", default="play", help="작업 폴더 이름. 동시에 여러 개 돌릴 때 다르게 준다")
    ap.add_argument("--seconds", type=int, help="이 시간이 지나면 종료")
    ap.add_argument("--capture", action="store_true", help="영상과 소리를 녹화")
    ap.add_argument("--keys", help="AUTOTYPE 인자")
    ap.add_argument("--cycles", type=int, default=12000)
    ap.add_argument("--reset", action="store_true", help="게임 복사본을 원본으로 되돌림 (세이브 사라짐)")
    ap.add_argument("--scenario", choices=SCENARIOS)
    a = ap.parse_args()
    clock = ""
    if a.scenario:
        a.seconds, a.keys = SCENARIOS[a.scenario]
        a.capture = a.reset = True
        a.name = a.scenario if a.name == "play" else a.name
        clock = "date 08-01-1995\ntime 12:00:00"    # 난수 시드가 time()이라 시계를 고정

    exe = find_exe()
    base = ROOT / "work" / "dosbox" / a.name
    game, caps = base / "ELCID", base / "capture"
    if a.reset and game.exists():
        shutil.rmtree(game)
    if not game.exists():
        shutil.copytree(ROOT / "private" / "ELCID", game)
    caps.mkdir(parents=True, exist_ok=True)
    before = set(caps.iterdir())
    conf = base / "dosbox-x.conf"
    conf.write_text(CONF.format(captures=caps, cycles=a.cycles, drive=base, clock=clock,
                                keys=f"autotype {a.keys}" if a.keys else "",
                                run="dx-capture /v /a dks.exe" if a.capture else "dks.exe"), encoding="utf-8")
    cmd = [str(exe), "-conf", str(conf), "-nomenu", "-fastlaunch"]
    if a.seconds:
        cmd += ["-time-limit", str(a.seconds)]
    start = time.time()
    with open(base / "dosbox-x.log", "wb") as log:
        p = subprocess.Popen(cmd, cwd=base, stdout=log, stderr=subprocess.STDOUT)
        try:
            code = p.wait(timeout=a.seconds + 20 if a.seconds else None)
        except subprocess.TimeoutExpired:
            p.kill()            # 직접 띄운 프로세스만 종료
            code = "강제 종료"
    print(f"종료 코드 {code}, {time.time() - start:.0f}초")
    for f in sorted(set(caps.iterdir()) - before):
        print(f"{f}  {f.stat().st_size}")


if __name__ == "__main__":
    main()
