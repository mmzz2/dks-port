"""원본 파일의 SHA-256 목록을 만들거나(--write) 검사한다. 목록에는 이름·크기·해시만 들어간다."""
import argparse
import hashlib
import sys
from pathlib import Path
from tds import ROOT

ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument("--dir", type=Path, default=ROOT / "private" / "ELCID")
ap.add_argument("--file", type=Path, default=ROOT / "tools" / "re" / "original.sha256")
ap.add_argument("--write", action="store_true")
a = ap.parse_args()
now = {p.name.upper(): (hashlib.sha256(p.read_bytes()).hexdigest(), p.stat().st_size)
       for p in sorted(a.dir.iterdir()) if p.is_file()}
if a.write:
    a.file.write_text("".join(f"{h}  {n}  {s}\n" for n, (h, s) in now.items()), encoding="ascii", newline="\n")
    print(f"{len(now)}개 기록 -> {a.file}")
    sys.exit()
want = {n: (h, int(s)) for h, n, s in (l.split() for l in a.file.read_text().splitlines())}
bad = [f"없음: {n}" for n in want if n not in now]
bad += [f"다름: {n}" for n in want if n in now and now[n] != want[n]]
bad += [f"목록에 없음: {n}" for n in now if n not in want]
print("\n".join(bad) or f"{len(want)}개 모두 일치")
sys.exit(bool(bad))
