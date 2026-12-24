"""Visual Studio 환경을 찾아 PC판을 빌드한다. 결과는 work/build/에 만든다."""
import argparse
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
VSWHERE = Path(os.environ.get("ProgramFiles(x86)", "")) / "Microsoft Visual Studio/Installer/vswhere.exe"

ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument("--dir", type=Path, default=ROOT / "work" / "build")
ap.add_argument("--target", default="all")
ap.add_argument("defs", nargs="*", help="CMake에 넘길 -D 인자")
a = ap.parse_args()
vs = subprocess.run([VSWHERE, "-latest", "-property", "installationPath"], capture_output=True, text=True).stdout.strip()
if not vs:
    sys.exit("Visual Studio 2022가 필요합니다")
bat = Path(vs) / "VC/Auxiliary/Build/vcvars64.bat"
out = subprocess.run(f'cmd /s /c ""{bat}" >nul && set"', capture_output=True, text=True, errors="replace").stdout
env = dict(line.split("=", 1) for line in out.splitlines() if "=" in line)
tools = Path(vs) / "Common7/IDE/CommonExtensions/Microsoft/CMake"
cmake, ninja = tools / "CMake/bin/cmake.exe", tools / "Ninja/ninja.exe"
if a.defs or not (a.dir / "build.ninja").exists():
    r = subprocess.run([cmake, "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}", "-S", ROOT, "-B", a.dir, *a.defs], env=env)
    if r.returncode:
        sys.exit(r.returncode)
sys.exit(subprocess.run([cmake, "--build", a.dir, "--target", a.target], env=env).returncode)
