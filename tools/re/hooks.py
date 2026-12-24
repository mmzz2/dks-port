"""game.h에 선언된 함수를 원본 주소와 짝지어 src/game/hooks.cpp를 만든다."""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import tds  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
NOT_ORIGINAL = {"callGame", "gameMain", "openLump", "unported", "speedtest"}  # speedtest는 일부러 다르게 만들었다
NO_RETURN = {"sexsop"}  # 원본이 반환값을 정하지 않는 때가 있어 반환값은 비교하지 않는다


def main():
    exe = tds.Exe(tds.DEFAULT_EXE)
    addr = {name: (seg, off) for name, seg, off, _ in exe.functions()}
    names = re.findall(r"^[\w*]+ (\w+)\(", (ROOT / "src/game/game.h").read_text("utf-8"), re.M)
    out = ["// tools/re/hooks.py가 만든 파일. 옮긴 함수와 원본 함수의 주소를 짝지어 비교에 쓴다",
           '#include "../dev/cpu.h"', '#include "game.h"', "", "void addGameHooks() {"]
    for n in names:
        if n in NOT_ORIGINAL:
            continue
        seg, off = addr["_" + n]
        if n in NO_RETURN:
            out.append(f'    addHook({{0x{seg:04X}, 0x{off:04X}, "{n}", hook::Wrap<&{n}>::call, true, 0}});')
        else:
            out.append(f"    HOOK(0x{seg:04X}, 0x{off:04X}, {n}, true);")
    (ROOT / "src/game/hooks.cpp").write_text("\n".join(out) + "\n}\n", "utf-8", newline="\n")
    print(len(out) - 5, "함수")


if __name__ == "__main__":
    main()
