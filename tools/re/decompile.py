"""심볼 추출부터 디컴파일까지 한 번에 실행한다. 결과: work/re/decomp/*.c

Ghidra 위치는 --ghidra 또는 GHIDRA_HOME, JDK는 --jdk 또는 GHIDRA_JDK 로 지정한다.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path
from tds import DEFAULT_EXE, ROOT

HERE = Path(__file__).resolve().parent
ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
ap.add_argument("--exe", type=Path, default=DEFAULT_EXE)
ap.add_argument("--ghidra", default=os.environ.get("GHIDRA_HOME"))
ap.add_argument("--jdk", default=os.environ.get("GHIDRA_JDK"))
a = ap.parse_args()
if not a.ghidra:
    sys.exit("Ghidra 폴더를 --ghidra 또는 GHIDRA_HOME 으로 지정하세요")
out = ROOT / "work" / "re"
dec, proj, tsv = out / "decomp", out / "ghidra", out / "symbols.tsv"
subprocess.run([sys.executable, HERE / "symbols.py", "--exe", a.exe, "--out", tsv], check=True)
for d in (dec, proj):       # 이 스크립트가 만든 폴더만 비운다
    shutil.rmtree(d, ignore_errors=True)
    d.mkdir(parents=True)
env = dict(os.environ)
if a.jdk:
    env["JAVA_HOME"] = a.jdk
launcher = Path(a.ghidra) / "support" / ("analyzeHeadless.bat" if os.name == "nt" else "analyzeHeadless")
r = subprocess.run([str(launcher), str(proj), "dks", "-import", str(a.exe),
                    "-scriptPath", str(HERE / "ghidra"),
                    "-preScript", "ApplySymbols.java", str(tsv),
                    "-postScript", "DecompileGame.java", str(dec)],
                   env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
log = r.stdout.decode("utf-8", "replace")
(out / "ghidra.log").write_text(log, encoding="utf-8")
for line in re.findall(r"(?:SYMBOLS|DECOMPILE|FAIL|SKIP) .*", log):
    print(line)
m = re.search(r"DECOMPILE ok=(\d+) failed=(\d+)", log)
if r.returncode or not m or m[2] != "0":
    sys.exit(f"실패. 로그: {out / 'ghidra.log'}")
print(f"-> {dec}")
