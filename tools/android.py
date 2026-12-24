"""안드로이드판을 빌드한다. 결과는 work/android/에 만든다.

  python tools/android.py                    개인판(원본 데이터 포함)과 공개판
  python tools/android.py personal           개인판만
  python tools/android.py personal --install 연결된 기기에 설치까지
"""
import argparse
import hashlib
import os
import shutil
import subprocess
import sys
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "platform/android"
SDL = "3.4.22"
SDL_ZIP = f"SDL3-devel-{SDL}-android.zip"
SDL_URL = f"https://github.com/libsdl-org/SDL/releases/download/release-{SDL}/{SDL_ZIP}"
SDL_SHA = "803fe14168ce74c638b16a1188d845e893cc52f934795af4cd934861907c3907"


def prepare_sdl():
    aar = PROJECT / ".sdl" / f"SDL3-{SDL}.aar"
    if aar.exists():
        return
    path = ROOT / "work/third_party/dl" / SDL_ZIP
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        print(f"{SDL_URL} 받는 중")
        urllib.request.urlretrieve(SDL_URL, path)
    if hashlib.sha256(path.read_bytes()).hexdigest() != SDL_SHA:
        sys.exit(f"해시가 다릅니다: {path}")
    aar.parent.mkdir(exist_ok=True)
    tmp = aar.with_suffix(".tmp")
    with zipfile.ZipFile(path) as z, z.open(aar.name) as src, open(tmp, "wb") as dst:
        shutil.copyfileobj(src, dst)
    tmp.replace(aar)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("flavor", nargs="?", choices=["personal", "pub"], help="빼면 둘 다")
    ap.add_argument("--install", action="store_true")
    a = ap.parse_args()
    flavors = [a.flavor] if a.flavor else ["personal", "pub"]
    if "personal" in flavors and not (ROOT / "private/ELCID/DKS.EXE").exists():
        sys.exit("개인판에는 private/ELCID/가 필요합니다. 공개판만 만들려면 pub을 지정하세요")
    env = dict(os.environ)
    if not env.get("ANDROID_HOME") and not (PROJECT / "local.properties").exists():
        sys.exit("ANDROID_HOME에 Android SDK 경로를 지정하세요")
    prepare_sdl()
    verb = "install" if a.install else "assemble"
    gradlew = PROJECT / ("gradlew.bat" if os.name == "nt" else "gradlew")
    r = subprocess.run([str(gradlew), "-p", str(PROJECT), *[f"{verb}{f.capitalize()}Debug" for f in flavors]], env=env)
    for f in flavors:
        for apk in (ROOT / "work/android/app/outputs/apk" / f / "debug").glob("*.apk"):
            print(f"{apk.relative_to(ROOT)}  {apk.stat().st_size / 1e6:.1f}MB")
    sys.exit(r.returncode)


if __name__ == "__main__":
    main()
