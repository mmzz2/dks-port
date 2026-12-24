"""안드로이드 기기나 에뮬레이터에서 게임이 PC와 똑같이 도는지 확인한다.

  python tools/android_check.py -s emulator-5580

오프닝 전체를 가상 시간으로 돌려 보인 화면을 모두 기록하고, 음악의 OPL2 출력도 만들어 PC의 것과 바이트 단위로 비교한다.
기기가 지원하는 ABI(arm64-v8a, x86_64)마다 확인하며, 하나라도 다르면 종료 코드 1. 원본 데이터를 기기의 임시 폴더에 복사했다가 지운다.
"""
import argparse
import hashlib
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from verify import SCRIPTS

ROOT = Path(__file__).resolve().parents[1]
SDK = Path(os.environ.get("ANDROID_HOME", ""))
NDK, CMAKE = SDK / "ndk/28.2.13676358", SDK / "cmake/3.31.6/bin"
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


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-s", dest="serial", help="기기 번호 (adb devices)")
    a = ap.parse_args()
    if not NDK.exists():
        sys.exit(f"NDK가 없습니다: {NDK}")
    base = [str(SDK / f"platform-tools/adb{EXE}"), *(["-s", a.serial] if a.serial else [])]

    def adb(*args):
        return subprocess.run([*base, *args], check=True, capture_output=True, encoding="utf-8", errors="replace").stdout

    have = adb("shell", "getprop", "ro.product.cpu.abilist").strip().split(",")
    abis = [x for x in ("arm64-v8a", "x86_64") if x in have]
    keys, limit = SCRIPTS["opening"]

    def pc(kind):
        out = ROOT / "work" / f"check-{kind}.bin"
        exe = str(ROOT / "work/build/dks_dev.exe")
        cmd = [exe, "--keys", keys, "--limit", str(limit), "--frames", str(out)] if kind == "frames" else [exe, "music", "private/ELCID", str(out), "30000"]
        subprocess.run(cmd, cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
        digest = hashlib.sha256(out.read_bytes()).hexdigest()
        out.unlink()
        return digest

    def device(abi, kind):
        out = f"{REMOTE}/{kind}-{abi}"
        run = f"--data ELCID --keys '{keys}' --limit {limit} --frames {out}" if kind == "frames" else f"music ELCID {out} 30000"
        return adb("shell", f"cd {REMOTE} && ./dev-{abi} {run} >/dev/null && sha256sum {out}").split()[0]

    with ThreadPoolExecutor(6) as pool:
        binaries = dict(zip(abis, pool.map(build, abis)))
        adb("shell", "mkdir", "-p", REMOTE)
        try:
            adb("push", str(ROOT / "private/ELCID"), REMOTE + "/")
            for abi, path in binaries.items():
                adb("push", str(path), f"{REMOTE}/dev-{abi}")
                adb("shell", "chmod", "755", f"{REMOTE}/dev-{abi}")
            kinds = ("frames", "music")
            want = {k: pool.submit(pc, k) for k in kinds}
            got = {(abi, k): pool.submit(device, abi, k) for abi in abis for k in kinds}
            bad = 0
            for (abi, k), f in got.items():
                same = f.result() == want[k].result()
                bad += not same
                print(f"{abi:10} {'화면' if k == 'frames' else '음악'} {'일치' if same else '다름'}")
        finally:
            adb("shell", "rm", "-rf", REMOTE)
    sys.exit(bool(bad) or not abis)


if __name__ == "__main__":
    main()
