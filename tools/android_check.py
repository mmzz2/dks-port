"""안드로이드 기기나 에뮬레이터에서 게임이 PC와 똑같이 도는지 확인한다.

  python tools/android_check.py -s emulator-5580
  python tools/android_check.py -s emulator-5580 --play   play.py가 남긴 새 게임부터 결말까지의 키 기록을 기기에서 다시 돌려 비교

오프닝 전체와 필드·메뉴·이야기 몇 가지를 가상 시간으로 돌려 보인 화면을 모두 기록하고, 음악의 OPL2 출력도 만들어 PC의 것과 바이트 단위로 비교한다.
기기가 지원하는 ABI(arm64-v8a, x86_64)마다 확인하며, 하나라도 다르면 종료 코드 1. 원본 데이터를 기기의 임시 폴더에 복사했다가 지운다.
"""
import argparse
import hashlib
import json
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import verify_field as field
from verify import SCRIPTS

FIELD = ["walk_10", "walk_43", "menu_14", "menu_45", "shop1_48", "shop4_126", "item_memory", "boat_2", "dead_58", "story_01_story_0", "story_15_fgtft", "story_25_mfkgo2", "story_44_newfrd",
         "battle_15_fgtft", "battle_35_sonik_3", "battle_44_newfrd"]

ROOT = Path(__file__).resolve().parents[1]
SDK = Path(os.environ.get("ANDROID_HOME", ""))
NDK, CMAKE = SDK / "ndk/28.2.13676358", SDK / "cmake/3.31.6/bin"
PLAY = ROOT / "work/play"
REMOTE = "/data/local/tmp/dks-check"
EXE = ".exe" if os.name == "nt" else ""


def build(abi):
    out = ROOT / "work/android" / f"dev-{abi}"
    cmake = str(CMAKE / f"cmake{EXE}")
    for cmd in ([cmake, "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={(CMAKE / f'ninja{EXE}').as_posix()}", "-S", str(ROOT), "-B", str(out),
                 f"-DCMAKE_TOOLCHAIN_FILE={(NDK / 'build/cmake/android.toolchain.cmake').as_posix()}",
                 f"-DANDROID_ABI={abi}", "-DANDROID_PLATFORM=24", "-DANDROID_STL=c++_static"], [cmake, "--build", str(out), "--target", "dks_dev"]):
        r = subprocess.run(cmd, capture_output=True, text=True, errors="replace")
        if r.returncode:
            sys.exit(r.stdout + r.stderr)
    return out / "dks_dev"


def play(adb, abi, binary, jobs):
    """새 게임부터 결말까지를 구간마다 다시 돌려 모든 화면의 시각과 CRC, 저장 파일이 PC와 같은지 본다"""
    links = json.loads((PLAY / "chain.json").read_text())
    if not links[-1].get("end"):
        sys.exit("결말까지의 기록이 없습니다. tools/play.py --from 0을 먼저 돌리세요")
    ks = range(len(links))
    last_key = {k: int((PLAY / f"{k:03}.keys").read_text().split()[-2]) for k in ks}

    def args(k, at, start):
        limit = last_key[k] // 1000 + (2500 if k < len(links) - 1 else 60000)  # 마지막 구간은 결말에서 스스로 끝난다
        return ["--release", "--lbr3", start, "--replay", f"{at}{k:03}.keys", "--limit", str(limit), "--no-pixels"]

    def pc(k):
        name = ROOT / "work/android" / f"play-{k:03}"
        start = PLAY / f"{k:03}.lbr3" if k else ROOT / "private/ELCID/LBR3"
        subprocess.run([str(ROOT / "work/build/dks_dev.exe"), *args(k, f"{PLAY.as_posix()}/", str(start)), "--frames", f"{name}.f", "--save-out", f"{name}.s"], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
        out = []
        for ext in "fs":
            p = Path(f"{name}.{ext}")
            out.append(hashlib.sha256(p.read_bytes()).hexdigest())
            p.unlink()
        return out

    def device(k):
        cmd = " ".join(args(k, "", f"{k:03}.lbr3" if k else "ELCID/LBR3"))
        text = adb("shell", f"cd {REMOTE} && ./dev-{abi} --data ELCID {cmd} --frames p{k}.f --save-out p{k}.s >/dev/null; sha256sum p{k}.f p{k}.s; rm -f p{k}.f p{k}.s")
        return [line.split()[0] for line in text.splitlines()]

    adb("push", str(binary), f"{REMOTE}/dev-{abi}")
    adb("shell", "chmod", "755", f"{REMOTE}/dev-{abi}")
    adb("push", str(ROOT / "private/ELCID"), REMOTE + "/")
    adb("push", *[str(PLAY / f"{k:03}.keys") for k in ks], *[str(PLAY / f"{k:03}.lbr3") for k in ks if k], REMOTE + "/")
    order = sorted(ks, key=lambda k: -last_key[k])  # 긴 것부터 시작해야 빨리 끝난다
    with ThreadPoolExecutor(jobs) as phone, ThreadPoolExecutor(jobs) as desk:
        got, want = {k: phone.submit(device, k) for k in order}, {k: desk.submit(pc, k) for k in order}
        bad = [k for k in ks if got[k].result() != want[k].result()]
    print(f"{abi}: 새 게임부터 결말까지 {len(links)}구간 가운데 {len(links) - len(bad)}구간 일치 {bad or ''}")
    return bool(bad)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-s", dest="serial", help="기기 번호 (adb devices)")
    ap.add_argument("--play", action="store_true", help="완주 기록을 기기에서 다시 돌린다")
    ap.add_argument("--jobs", type=int, default=6)
    a = ap.parse_args()
    if not NDK.exists():
        sys.exit(f"NDK가 없습니다: {NDK}")
    base = [str(SDK / f"platform-tools/adb{EXE}"), *(["-s", a.serial] if a.serial else [])]

    def adb(*args):
        return subprocess.run([*base, *args], check=True, capture_output=True, encoding="utf-8", errors="replace").stdout

    have = adb("shell", "getprop", "ro.product.cpu.abilist").strip().split(",")
    abis = [x for x in ("arm64-v8a", "x86_64") if x in have]
    if a.play:
        abi = abis[0]
        binary = build(abi)
        adb("shell", "mkdir", "-p", REMOTE)
        try:
            sys.exit(play(adb, abi, binary, a.jobs))
        finally:
            adb("shell", "rm", "-rf", REMOTE)
    keys, limit = SCRIPTS["opening"]
    field.field_jobs(), field.item_jobs(), field.world_jobs(), field.story_jobs(), field.battle_jobs()
    jobs = {j["name"]: j for j in field.JOBS if j["name"] in FIELD}
    if len(jobs) != len(FIELD):
        sys.exit(f"없는 상황: {set(FIELD) - set(jobs)}")
    for n in FIELD:
        field.command(jobs[n], "run")  # 시험용 세이브를 만든다

    def pc(kind):
        out = ROOT / "work" / f"check-{kind}.bin"
        exe = str(ROOT / "work/build/dks_dev.exe")
        cmd = [exe, "--lbr3", str(field.OUT / f"{kind}.lbr3"), "--release", *jobs[kind]["args"], "--keys", jobs[kind]["keys"], "--limit", str(jobs[kind]["until"]), "--frames", str(out)] if kind in jobs else [
            exe, "--keys", keys, "--limit", str(limit), "--frames", str(out)] if kind == "frames" else [exe, "music", "private/ELCID", str(out), "30000"]
        subprocess.run(cmd, cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
        digest = hashlib.sha256(out.read_bytes()).hexdigest()
        out.unlink()
        return digest

    def device(abi, kind):
        out = f"{REMOTE}/{kind}-{abi}"
        run = (f"--data ELCID --lbr3 {kind}.lbr3 --release {' '.join(jobs[kind]['args'])} --keys '{jobs[kind]['keys']}' --limit {jobs[kind]['until']} --frames {out}") if kind in jobs else f"--data ELCID --keys '{keys}' --limit {limit} --frames {out}" if kind == "frames" else f"music ELCID {out} 30000"
        return adb("shell", f"cd {REMOTE} && ./dev-{abi} {run} >/dev/null && sha256sum {out}").split()[0]

    with ThreadPoolExecutor(6) as pool:
        binaries = dict(zip(abis, pool.map(build, abis)))
        adb("shell", "mkdir", "-p", REMOTE)
        try:
            adb("push", str(ROOT / "private/ELCID"), REMOTE + "/")
            adb("push", *[str(field.OUT / f"{n}.lbr3") for n in FIELD], REMOTE + "/")
            for abi, path in binaries.items():
                adb("push", str(path), f"{REMOTE}/dev-{abi}")
                adb("shell", "chmod", "755", f"{REMOTE}/dev-{abi}")
            kinds = ("frames", "music", *FIELD)
            want = {k: pool.submit(pc, k) for k in kinds}
            got = {(abi, k): pool.submit(device, abi, k) for abi in abis for k in kinds}
            bad = 0
            for (abi, k), f in got.items():
                same = f.result() == want[k].result()
                bad += not same
                print(f"{abi:10} { {'frames': '오프닝', 'music': '음악'}.get(k, k):18} {'일치' if same else '다름'}")
        finally:
            adb("shell", "rm", "-rf", REMOTE)
    sys.exit(bool(bad) or not abis)


if __name__ == "__main__":
    main()
