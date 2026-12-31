"""배포본을 만든다. 결과는 work/dist/에, 개인판은 private/dist/에 둔다.

  python tools/dist.py              윈도우용 zip과 공개판 APK
  python tools/dist.py --personal   개인판 APK만. 원본 데이터가 들어 있으므로 남에게 주지 않는다

윈도우판 빌드 도구와 안드로이드 SDK, 서명 키가 필요하다 (docs/BUILD.md). private/ELCID가 있으면 공개하는 파일에
원본 데이터가 섞이지 않았는지도 확인한다.
"""
import argparse
import getpass
import re
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT, BUILD = ROOT / "work/dist", ROOT / "work/build-dist"
WINDOWS = ["dks.exe", "SDL3.dll", "NanumMyeongjo-ExtraBold.ttf", "neodgm.ttf"]
APK_ALLOWED = re.compile(r"(AndroidManifest\.xml|classes\d*\.dex|resources\.arsc|res/.+|META-INF/.+"
                         r"|lib/(arm64-v8a|x86_64)/(libSDL3|libmain|libc\+\+_shared)\.so|assets/(NanumMyeongjo-ExtraBold\.ttf|neodgm\.ttf|THIRD-PARTY\.txt|dexopt/.+))")


def step(*cmd):
    if subprocess.run([str(c) for c in cmd], cwd=ROOT).returncode:
        sys.exit("빌드하지 못했습니다")


def members(path):
    with zipfile.ZipFile(path) as z:
        return {n: z.read(n) for n in z.namelist()}


def leaks(files):
    """원본 파일의 조각이나 만든 사람의 계정 이름이 들어 있는 곳"""
    found, pieces, game = [], [], ROOT / "private/ELCID"
    for f in sorted(game.iterdir()) if game.exists() else []:
        d = f.read_bytes()
        for at in range(0, len(d) - 48, max(48, len(d) // 40)):
            if len(set(d[at:at + 48])) > 20:  # 0만 이어지는 곳처럼 어디에나 있는 것은 뺀다
                pieces.append((f.name, at, d[at:at + 48]))
    user = getpass.getuser().encode()
    for name, d in files.items():
        found += [f"{name}: {src}의 {at}번째 바이트" for src, at, p in pieces if p in d]
        if len(user) > 3 and user in d:
            found.append(f"{name}: 계정 이름")
    return found, len(pieces)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--personal", action="store_true")
    a = ap.parse_args()
    version = re.search(r"project\(dks VERSION ([\d.]+)", (ROOT / "CMakeLists.txt").read_text(encoding="utf-8"))[1]
    if a.personal:  # android.py personal --install과 같은 서명이라 서로 덮어 설치할 수 있다
        step(sys.executable, "tools/android.py", "personal")
        to = ROOT / "private/dist" / f"elcid-개인판-{version}.apk"
        to.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(ROOT / "work/android/app/outputs/apk/personal/debug/app-personal-debug.apk", to)
        print(f"{to.relative_to(ROOT)}  {to.stat().st_size / 1e6:.1f}MB")
        return
    step(sys.executable, "tools/build.py", "--dir", BUILD, "--target", "dks", "--", "-DCMAKE_BUILD_TYPE=Release")
    step(sys.executable, "tools/android.py", "pub", "--release")
    OUT.mkdir(parents=True, exist_ok=True)
    made = [OUT / f"elcid-{version}-windows.zip", OUT / f"elcid-{version}-android.apk"]
    with zipfile.ZipFile(made[0], "w", zipfile.ZIP_DEFLATED) as z:
        for n in WINDOWS:
            z.write(BUILD / n, f"elcid-{version}/{n}")
        z.write(ROOT / "LICENSE", f"elcid-{version}/LICENSE.txt")
        z.write(ROOT / "licenses/THIRD-PARTY.txt", f"elcid-{version}/THIRD-PARTY.txt")
        text = (ROOT / "docs/PLAY.txt").read_text(encoding="utf-8").replace("\n", "\r\n")
        z.writestr(f"elcid-{version}/읽어보기.txt", b"\xef\xbb\xbf" + text.encode())
    apk = ROOT / "work/android/app/outputs/apk"
    shutil.copyfile(apk / "pub/release/app-pub-release.apk", made[1])
    files = {**members(made[0]), **members(made[1])}
    extra = [n for n in members(made[1]) if not APK_ALLOWED.fullmatch(n)]
    bad, tried = leaks(files)
    if bad or extra:
        for f in made:
            f.unlink()
        sys.exit("배포하면 안 되는 것이 있어 지웠습니다:\n  " + "\n  ".join(bad + [f"모르는 파일 {n}" for n in extra]))
    print(f"원본 데이터 조각 {tried}개가 공개 파일 {len(files)}개에 없음" if tried else "private/ELCID가 없어 원본 데이터가 섞였는지는 확인하지 못함")
    for f in made:
        print(f"{f.relative_to(ROOT)}  {f.stat().st_size / 1e6:.1f}MB")


if __name__ == "__main__":
    main()
