"""callGame이 부르는 이야기 함수의 표(src/game/stories.inc)를 만든다. game.h에 선언된 것만 넣는다."""
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import tds  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]


def main():
    exe = tds.Exe(tds.DEFAULT_EXE)
    code = {(s, o): n[1:] for n, s, o in exe.symbols if s != tds.DATA_SEG}
    have = set(re.findall(r"^[\w*]+ (\w+)\(\)", (ROOT / "src/game/game.h").read_text("utf-8"), re.M))
    out, missing = [], []
    for table, n in ((0xCE, 14), (0xEC4, 27)):
        for i in range(n):
            off, seg = struct.unpack("<HH", exe.data(table + i * 4, 4))
            name = code[seg, off]
            line = f"GO(0x{seg:04X}, 0x{off:04X}, {name}),"
            if name not in have:
                missing.append(name)
            elif line not in out:
                out.append(line)
    (ROOT / "src/game/stories.inc").write_text("// tools/re/stories.py가 만든 파일\n" + "\n".join(out) + "\n", "utf-8", newline="\n")
    print(len(out), "개. 없는 것:", " ".join(missing) or "없음")


if __name__ == "__main__":
    main()
