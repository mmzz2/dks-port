"""안드로이드판을 빌드한다. 결과는 work/android/에 만든다.

  python tools/android.py                    개인판(원본 데이터 포함)과 공개판
  python tools/android.py personal           개인판만
  python tools/android.py personal --install 연결된 기기에 설치까지
  python tools/android.py pub --release      배포용으로 서명한 것
  python tools/android.py --make-key         배포용 서명 키를 private/android/에 만든다(한 번만)
"""
import argparse
import hashlib
import os
import re
import secrets
import shutil
import subprocess
import sys
import urllib.request
import zipfile
from pathlib import Path

import pixelfont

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


def prepare_assets():
    """글꼴은 PC판과 같은 것(cmake/deps.cmake에 적힌 주소와 해시)을 쓴다"""
    text = (ROOT / "cmake/deps.cmake").read_text(encoding="utf-8")
    name = "NanumMyeongjo-ExtraBold.ttf"
    url, sha = re.search(rf"dks_file\({re.escape(name)} (\S+)\s+(\w+)\)", text).groups()
    url = url.replace("${FONTS}", re.search(r"set\(FONTS (\w+)\)", text)[1])
    path = ROOT / "work/third_party/dl" / name
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        print(f"{url} 받는 중")
        urllib.request.urlretrieve(url, path)
    if hashlib.sha256(path.read_bytes()).hexdigest() != sha:
        sys.exit(f"해시가 다릅니다: {path}")
    to = PROJECT / ".sdl/assets"
    to.mkdir(parents=True, exist_ok=True)
    for f in (path, ROOT / "licenses/THIRD-PARTY.txt"):
        shutil.copyfile(f, to / f.name)


def make_key():
    folder = ROOT / "private/android"
    store, props = folder / "release.jks", folder / "keystore.properties"
    if store.exists() or props.exists():
        sys.exit(f"이미 있습니다: {folder}. 키를 바꾸면 설치된 앱에 덮어 설치할 수 없습니다")
    home = os.environ.get("JAVA_HOME")
    keytool = Path(home) / "bin" / ("keytool.exe" if os.name == "nt" else "keytool") if home else "keytool"
    folder.mkdir(parents=True, exist_ok=True)
    word = secrets.token_urlsafe(24)
    r = subprocess.run([keytool, "-genkeypair", "-keystore", store, "-alias", "dks", "-keyalg", "RSA", "-keysize", "4096", "-validity", "18250",
                        "-dname", "CN=dks-port", "-storepass:env", "DKS_STOREPASS"], env={**os.environ, "DKS_STOREPASS": word})
    if r.returncode:
        sys.exit("키를 만들지 못했습니다")
    props.write_text(f"storeFile={store.name}\nstorePassword={word}\nkeyAlias=dks\n", encoding="utf-8")
    print(f"{folder}에 키를 만들었습니다. 잃어버리면 앱을 덮어 설치할 수 없으니 다른 곳에도 보관하세요")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("flavor", nargs="?", choices=["personal", "pub"], help="빼면 둘 다")
    ap.add_argument("--install", action="store_true")
    ap.add_argument("--release", action="store_true", help="배포용으로 서명")
    ap.add_argument("--make-key", action="store_true", help="배포용 서명 키를 만든다")
    a = ap.parse_args()
    if a.make_key:
        return make_key()
    if a.release and not (ROOT / "private/android/keystore.properties").exists():
        sys.exit("서명 키가 없습니다. 먼저 python tools/android.py --make-key")
    flavors = [a.flavor] if a.flavor else ["personal", "pub"]
    if "personal" in flavors and not (ROOT / "private/ELCID/DKS.EXE").exists():
        sys.exit("개인판에는 private/ELCID/가 필요합니다. 공개판만 만들려면 pub을 지정하세요")
    env = dict(os.environ)
    if not env.get("ANDROID_HOME") and not (PROJECT / "local.properties").exists():
        sys.exit("ANDROID_HOME에 Android SDK 경로를 지정하세요")
    prepare_sdl()
    prepare_assets()
    if "personal" in flavors:
        pixelfont.make(PROJECT / ".sdl/assets-personal")  # 저해상도 글꼴
    kind = "release" if a.release else "debug"
    verb = "install" if a.install else "assemble"
    gradlew = PROJECT / ("gradlew.bat" if os.name == "nt" else "gradlew")
    r = subprocess.run([str(gradlew), "-p", str(PROJECT), *[f"{verb}{f.capitalize()}{kind.capitalize()}" for f in flavors]], env=env)
    for f in flavors:
        for apk in (ROOT / "work/android/app/outputs/apk" / f / kind).glob("*.apk"):
            print(f"{apk.relative_to(ROOT)}  {apk.stat().st_size / 1e6:.1f}MB")
    sys.exit(r.returncode)


if __name__ == "__main__":
    main()
