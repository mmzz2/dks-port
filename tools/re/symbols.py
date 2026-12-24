"""심볼을 work/re/symbols.tsv 로 내보낸다 (이름, 세그먼트, 오프셋). Ghidra 스크립트의 입력."""
import argparse
from pathlib import Path
from tds import DEFAULT_EXE, ROOT, Exe

ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument("--exe", type=Path, default=DEFAULT_EXE)
ap.add_argument("--out", type=Path, default=ROOT / "work" / "re" / "symbols.tsv")
a = ap.parse_args()
exe = Exe(a.exe)
a.out.parent.mkdir(parents=True, exist_ok=True)
a.out.write_text("".join(f"{n}\t{s}\t{o}\n" for n, s, o in exe.symbols), encoding="ascii", newline="\n")
fns = exe.functions()
print(f"심볼 {len(exe.symbols)}개, 게임 함수 {len(fns)}개, 코드 {sum(f[3] for f in fns)}바이트 -> {a.out}")
